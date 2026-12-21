/* state_trace.c  Which bytes the game carries from one frame to the next, for rollback's smallest state
   (CFJ_STATE_TRACE builds: port/tools/state_trace.py reads what it writes).

   The trace build compiles the game's code, and the host's layers that the game calls, with gcc's thread sanitizer
   calls: every read and write lands here. Each byte of the program's data and bss (the game's data, bss and memory
   among them) gets flags. A byte read before anything wrote it in the same frame is live: its value came from an
   earlier frame. A live byte that changes in play is state. Who touched it is told by the part of the frame then
   running: the logic (all the game's own frame but the parts below), the drawing (GameTrans, SysTrans and the
   foundation's begin, end and flip), the vertical blank's callback, or the host between the game's frames. Writes
   the calls can't see (uncompiled code's, file reads', the DMA's) show as changes with no write seen, found by
   comparing each frame with a copy of the last. A file read's bytes are loaded, not changed, and a frame that read
   a file into the game's memory is a barrier: none of its changes count (the game moving what it loaded is the
   files' doing, not play's). Rollback still keeps all of them; the checksum needn't.

     CFJ_STATE_TRACE=DIR        the trace written there at exit (trace.txt and the flags files)
     CFJ_STATE_TRACE_FROM=N     the first vsync counted (default 1)
     CFJ_STATE_TRACE_TO=N       counting stops at vsync N (default never)
     CFJ_STATE_TRACE_FIGHT=1    only frames in a fight (both players in) counted */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "state_trace.h"

#ifdef _WIN32
#include <windows.h>
#else
extern char __executable_start[];
#endif
#if defined(_WIN32) && defined(__i386__)
#include <intrin.h>
#endif

/* the first flags byte of each byte */
#define W_NOW 0x01   /* written this frame */
#define LIVE_L 0x02  /* read live (before anything wrote it that frame) by the logic */
#define LIVE_D 0x04  /* by the drawing */
#define LIVE_V 0x08  /* by the vertical blank's callback */
#define LIVE_H 0x10  /* by the host */
#define CHANGED 0x20 /* its value changed over a counted frame */
#define READ_L 0x40  /* read by the logic at all */
#define UNSEEN 0x80  /* changed over a counted frame that wrote it nowhere the calls saw */

/* the second: bits 0-3 written by each part in a counted frame (1 << part); bits 4-6 its last writer (a part,
   BY_LOAD or BY_UNSEEN); and FED */
#define LAST(f) (((f) >> 4) & 7)
#define BY_LOAD 4   /* a file read into it (the files layer's state_touch first): its change isn't play's */
#define BY_UNSEEN 5
#define FED 0x80 /* the logic read it live after a writer not the logic's */

enum { P_LOGIC, P_DRAW, P_VSYNC, P_HOST, PARTS };
static const char *const part_names[PARTS + 2] = { "logic", "draw", "vsync", "host", "load", "unseen" };

/* the frames' counts by kind of memory, a 4 KB page each */
enum { K_GDATA, K_GBSS, K_GMEM, K_PORT, KINDS };
static const char *const kind_names[KINDS] = { "game_data", "game_bss", "game_memory", "port" };

#define BLOCK 4096u
#define REGIONS 2

typedef struct {
    unsigned char *lo, *hi;
    const char *name;
    unsigned char *f1, *f2;  /* the flags */
    uint32_t *pc;            /* each byte's last writer, an address in its code */
    unsigned char *copy;     /* the bytes as the last frame left them */
    unsigned char *written;  /* each block: the parts that wrote in it this frame (1 << part) */
    unsigned char *kind;     /* each block's kind */
    unsigned char *ptr;      /* each aligned word: held a pointer into the program or the game's memory when it
                                changed or was written (a host address: not the same on two hosts) */
} REGION;

/* the logic reading a byte live that another part wrote last: where in each one's code */
typedef struct {
    uint32_t wpc, rpc;
    uint32_t part;
    uint32_t count;
    uint32_t first_frame, last_frame;
    uintptr_t first_at;
} FEED;

#define FEEDS 65536

/* the drawing (or the vertical blank's callback) writing the game's data, bss or memory: where in its code, and
   where (16 bytes at a time in the data and bss, 64 KB in the memory) */
typedef struct {
    uint32_t pc, part;
    uintptr_t at;
    uint32_t bytes;
    uint32_t first_frame, last_frame;
} DRAWN;

#define DRAWNS 262144

static REGION regions[REGIONS];
static int nregions, on, started;
static int part = P_LOGIC, host_side = 1;
static int barrier;             /* this frame read a file into the game's memory */
static unsigned barriers;       /* counted frames that did */
static unsigned frame, from = 1, to = ~0u, counted_frames;
static int fight_only, counting, fight_now, fighters[2];
static FEED *feeds;
static unsigned nfeeds, feeds_lost;
static DRAWN *drawns;
static unsigned ndrawns, drawns_lost;
static unsigned char *gmem;     /* the game's memory (its one malloc) */
static unsigned gmem_size;
static uintptr_t image_lo;      /* the program's image's start */
static FILE *frames_out;
static char dir[400];

/* the game's allocations of its frame memory, for the report's names */
#define ALLOCS 512
static struct {
    uintptr_t at;
    unsigned size;
    uint32_t pc;
    unsigned frame;
} allocs[ALLOCS];
static unsigned nallocs;

#if defined(_WIN32) && defined(__i386__)
static unsigned long thread;
#define MINE() (__readfsdword(0x24) == thread)
#define SET_MINE() (thread = __readfsdword(0x24))
#else
static __thread int mine;
#define MINE() mine
#define SET_MINE() (mine = 1)
#endif

#define HERE() (on && MINE())
#define RET ((uint32_t)(uintptr_t)__builtin_return_address(0))
#define NOW (host_side ? P_HOST : part)

extern char _data_start__[], _data_end__[], _bss_start__[], _bss_end__[];
extern char game_data_begin[], game_data_end[], game_bss_begin[], game_bss_end[];

static void *room(size_t n, int zero)
{
    void *p = zero ? calloc(n, 1) : malloc(n);

    if (p == NULL) {
        host_fatal("state trace: no room for %lu bytes of flags", (unsigned long)n);
    }
    return p;
}

static int kind_of(const unsigned char *a)
{
    if (a >= (unsigned char *)game_data_begin && a < (unsigned char *)game_data_end) {
        return K_GDATA;
    }
    if (a >= (unsigned char *)game_bss_begin && a < (unsigned char *)game_bss_end) {
        return K_GBSS;
    }
    if (gmem != NULL && a >= gmem && a < gmem + gmem_size) {
        return K_GMEM;
    }
    return K_PORT;
}

static void add_region(void *lo, void *hi, const char *name)
{
    REGION *r = &regions[nregions++];
    size_t n = (size_t)((char *)hi - (char *)lo), nb = (n + BLOCK - 1) / BLOCK, b;

    r->lo = lo;
    r->hi = hi;
    r->name = name;
    r->f1 = room(n, 1);
    r->f2 = room(n, 1);
    r->pc = room(n * sizeof *r->pc, 1);
    r->copy = room(n, 0);
    r->written = room(nb, 1);
    r->kind = room(nb, 0);
    r->ptr = room(n / 4 + 1, 1);
    memcpy(r->copy, lo, n);
    for (b = 0; b < nb; b++) {
        r->kind[b] = (unsigned char)kind_of(r->lo + b * BLOCK);
    }
    host_log("state trace: %s, %lu KB", name, (unsigned long)(n >> 10));
}

static void report(void);

static void start(void)
{
    const char *e = getenv("CFJ_STATE_TRACE");
    char path[480];

    started = 1;
    if (e == NULL || *e == 0) {
        return;
    }
    snprintf(dir, sizeof dir, "%s", e);
    e = getenv("CFJ_STATE_TRACE_FROM");
    from = e != NULL ? (unsigned)atoi(e) : 1;
    e = getenv("CFJ_STATE_TRACE_TO");
    to = e != NULL ? (unsigned)atoi(e) : ~0u;
    e = getenv("CFJ_STATE_TRACE_FIGHT");
    fight_only = e != NULL && atoi(e) != 0;
    if (gmem == NULL) {
        host_log("state trace: the game's memory isn't known (no game_malloc seen)");
    }
#ifdef _WIN32
    image_lo = (uintptr_t)GetModuleHandleA(NULL);
#else
    image_lo = (uintptr_t)__executable_start;
#endif
    add_region(_data_start__, _data_end__, "data");
    add_region(_bss_start__, _bss_end__, "bss");
    feeds = room(FEEDS * sizeof *feeds, 1);
    drawns = room(DRAWNS * sizeof *drawns, 1);
    snprintf(path, sizeof path, "%s/frames.tsv", dir);
    frames_out = fopen(path, "w");
    if (frames_out != NULL) {
        int k;

        fprintf(frames_out, "vsync\tfight\tpl1\tpl2\tcounted");
        for (k = 0; k < KINDS; k++) {
            fprintf(frames_out, "\t%s_wl\t%s_wd\t%s_wh\t%s_ch\t%s_unseen\t%s_bytes", kind_names[k], kind_names[k],
                    kind_names[k], kind_names[k], kind_names[k], kind_names[k]);
        }
        fprintf(frames_out, "\tbarrier\n");
    }
    SET_MINE();
    atexit(report);
    on = 1;
}

static inline REGION *find(const unsigned char *a)
{
    int i;

    for (i = 0; i < nregions; i++) {
        if (a >= regions[i].lo && a < regions[i].hi) {
            return &regions[i];
        }
    }
    return NULL;
}

static void feed(uint32_t wpc, uint32_t rpc, int by, const unsigned char *at)
{
    uint32_t h = (wpc * 2654435761u) ^ (rpc * 40503u) ^ (uint32_t)by;
    unsigned k;

    for (k = 0; k < FEEDS; k++) {
        FEED *f = &feeds[(h + k) & (FEEDS - 1)];

        if (f->count == 0) {
            if (nfeeds > FEEDS * 3 / 4) {
                feeds_lost++;
                return;
            }
            nfeeds++;
            f->wpc = wpc;
            f->rpc = rpc;
            f->part = (uint32_t)by;
            f->first_frame = frame;
            f->first_at = (uintptr_t)at;
        }
        if (f->wpc == wpc && f->rpc == rpc && f->part == (uint32_t)by) {
            f->count++;
            f->last_frame = frame;
            return;
        }
    }
}

static void drawn(uint32_t pc, int by, const unsigned char *a, size_t n, int kind)
{
    uintptr_t at = (uintptr_t)a & (kind == K_GMEM ? ~(uintptr_t)0xFFFF : ~(uintptr_t)15);
    uint32_t h = (pc * 2654435761u) ^ (uint32_t)(at * 40503u);
    unsigned k;

    for (k = 0; k < DRAWNS; k++) {
        DRAWN *d = &drawns[(h + k) & (DRAWNS - 1)];

        if (d->bytes == 0) {
            if (ndrawns > DRAWNS * 3 / 4) {
                drawns_lost++;
                return;
            }
            ndrawns++;
            d->pc = pc;
            d->part = (uint32_t)by;
            d->at = at;
            d->first_frame = frame;
        }
        if (d->pc == pc && d->at == at) {
            d->bytes += (uint32_t)n;
            d->last_frame = frame;
            return;
        }
    }
}

static void reads(const void *p, size_t n, uint32_t rpc)
{
    const unsigned char *a = p, *end = a + n;
    int now = NOW, fed = 0;

    while (a < end) {
        REGION *r = find(a);
        const unsigned char *stop;

        if (r == NULL) {
            a++;
            continue;
        }
        stop = end < r->hi ? end : r->hi;
        for (; a < stop; a++) {
            size_t i = (size_t)(a - r->lo);
            unsigned char f = r->f1[i];

            if (!counting) {
                continue;
            }
            if (!(f & W_NOW) && now < PARTS) {
                f |= (unsigned char)(LIVE_L << now);
                if (now == P_LOGIC && LAST(r->f2[i]) != P_LOGIC && LAST(r->f2[i]) != BY_LOAD) {
                    r->f2[i] |= FED;
                    if (!fed) {
                        fed = 1;
                        feed(r->pc[i], rpc, LAST(r->f2[i]), a);
                    }
                }
            }
            if (now == P_LOGIC) {
                f |= READ_L;
            }
            r->f1[i] = f;
        }
    }
}

static void writes_by(const void *p, size_t n, uint32_t wpc, int now)
{
    const unsigned char *a = p, *end = a + n;

    while (a < end) {
        REGION *r = find(a);
        const unsigned char *stop;
        size_t b, i;

        if (r == NULL) {
            a++;
            continue;
        }
        stop = end < r->hi ? end : r->hi;
        for (b = (size_t)(a - r->lo) / BLOCK; b <= (size_t)(stop - 1 - r->lo) / BLOCK; b++) {
            r->written[b] |= (unsigned char)(1 << now);
        }
        b = (size_t)(a - r->lo) / BLOCK;
        if (counting && (now == P_DRAW || now == P_VSYNC) && r->kind[b] != K_PORT) {
            drawn(wpc, now, a, (size_t)(stop - a), r->kind[b]);
        }
        for (; a < stop; a++) {
            i = (size_t)(a - r->lo);
            r->f1[i] |= W_NOW;
            r->f2[i] = (unsigned char)((r->f2[i] & 0x8F) | (now << 4));
            r->pc[i] = wpc;
        }
    }
}

static void writes(const void *p, size_t n, uint32_t wpc)
{
    writes_by(p, n, wpc, NOW);
}

/* a value that's an address in the program's image or the game's memory */
static int pointer(uint32_t v)
{
    return (v >= image_lo && v < (uintptr_t)_bss_end__) || (gmem != NULL && v >= (uintptr_t)gmem &&
                                                             v < (uintptr_t)gmem + gmem_size);
}

/* the frame just run is over: its changes found and counted */
void state_trace_frame(void)
{
    unsigned tally[KINDS][6];
    int i, k, counts;

    if (!started) {
        start();
    }
    if (!on) {
        return;
    }
    host_side = 1;
    counts = counting && !barrier;
    memset(tally, 0, sizeof tally);
    for (i = 0; i < nregions; i++) {
        REGION *r = &regions[i];
        size_t n = (size_t)(r->hi - r->lo), nb = (n + BLOCK - 1) / BLOCK, b, j;

        for (b = 0; b < nb; b++) {
            size_t lo = b * BLOCK, hi = lo + BLOCK < n ? lo + BLOCK : n;
            unsigned w = r->written[b], changed = 0, unseen = 0;
            unsigned *c = tally[r->kind[b]];

            if (w == 0 && memcmp(r->copy + lo, r->lo + lo, hi - lo) == 0) {
                continue;
            }
            for (j = lo; j < hi; j++) {
                int wrote = r->f1[j] & W_NOW, by = LAST(r->f2[j]);

                if (r->copy[j] != r->lo[j]) {
                    changed++;
                    if (!wrote) {
                        unseen++;
                        by = BY_UNSEEN;
                        r->f2[j] = (unsigned char)((r->f2[j] & 0x8F) | (BY_UNSEEN << 4));
                        r->pc[j] = 0;
                        if (counts) {
                            r->f1[j] |= UNSEEN;
                        }
                    }
                    if (counts && by != BY_LOAD) {
                        r->f1[j] |= CHANGED;
                        if (pointer(*(const uint32_t *)(r->lo + (j & ~(size_t)3)))) {
                            r->ptr[j / 4] = 1;
                        }
                    }
                    r->copy[j] = r->lo[j];
                }
                if (wrote && counts && by < PARTS) {
                    r->f2[j] |= (unsigned char)(1 << by);
                    if ((j & 3) == 0 && j + 4 <= n && pointer(*(const uint32_t *)(r->lo + j))) {
                        r->ptr[j / 4] = 1;
                    }
                }
                r->f1[j] &= (unsigned char)~W_NOW;
            }
            c[0] += (w & (1 << P_LOGIC)) != 0;
            c[1] += (w & (1 << P_DRAW | 1 << P_VSYNC)) != 0;
            c[2] += (w & (1 << P_HOST)) != 0;
            c[3] += changed != 0;
            c[4] += unseen != 0;
            c[5] += changed;
            r->written[b] = 0;
        }
    }
    if (frames_out != NULL) {
        fprintf(frames_out, "%u\t%d\t%d\t%d\t%d", host_vsyncs, fight_now, fighters[0], fighters[1], counting);
        for (k = 0; k < KINDS; k++) {
            fprintf(frames_out, "\t%u\t%u\t%u\t%u\t%u\t%u", tally[k][0], tally[k][1], tally[k][2], tally[k][3],
                    tally[k][4], tally[k][5]);
        }
        fprintf(frames_out, "\t%d\n", barrier);
    }
    counted_frames += counting;
    barriers += counting && barrier;
    barrier = 0;
    frame++;
    /* the next frame counted or not: in the vsyncs asked, and in a fight if asked (as this frame ended) */
    {
        HOST_FIGHT f;

        on = 0;
        fight_now = host_fight(&f);
        on = 1;
        fighters[0] = fight_now ? f.pl[0].pl_type : -1;
        fighters[1] = fight_now ? f.pl[1].pl_type : -1;
    }
    counting = host_vsyncs + 1 >= from && host_vsyncs + 1 < to && (!fight_only || fight_now);
}

void state_trace_run(void)
{
    host_side = 0;
}

static void write_file(const char *name, int i, const void *p, size_t n)
{
    char path[480];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s_%d.bin", dir, name, i);
    f = fopen(path, "wb");
    if (f == NULL) {
        host_log("state trace: can't write %s", path);
        return;
    }
    fwrite(p, 1, n, f);
    fclose(f);
}

static void report(void)
{
    char path[480];
    FILE *f;
    unsigned i;

    if (!on) {
        return;
    }
    on = 0;
    if (frames_out != NULL) {
        fclose(frames_out);
    }
    snprintf(path, sizeof path, "%s/trace.txt", dir);
    f = fopen(path, "w");
    if (f == NULL) {
        host_log("state trace: can't write %s", path);
        return;
    }
    fprintf(f, "frames %u counted %u from %u to %u fight %d barriers %u\n", frame, counted_frames, from, to,
            fight_only, barriers);
    fprintf(f, "at state_trace_frame %p\n", (void *)state_trace_frame);
    fprintf(f, "kind game_data %p %p\n", (void *)game_data_begin, (void *)game_data_end);
    fprintf(f, "kind game_bss %p %p\n", (void *)game_bss_begin, (void *)game_bss_end);
    fprintf(f, "kind game_memory %p %p\n", (void *)gmem, (void *)(gmem + gmem_size));
    for (i = 0; i < (unsigned)nregions; i++) {
        size_t n = (size_t)(regions[i].hi - regions[i].lo);

        fprintf(f, "region %u %p %lu %s\n", i, (void *)regions[i].lo, (unsigned long)n, regions[i].name);
        write_file("flags", (int)i, regions[i].f1, n);
        write_file("flags2", (int)i, regions[i].f2, n);
        write_file("pcs", (int)i, regions[i].pc, n * sizeof *regions[i].pc);
        write_file("ptrs", (int)i, regions[i].ptr, n / 4 + 1);
        write_file("values", (int)i, regions[i].lo, n);
    }
    for (i = 0; i < nallocs; i++) {
        fprintf(f, "alloc %p %u %08x %u\n", (void *)allocs[i].at, allocs[i].size, allocs[i].pc, allocs[i].frame);
    }
    for (i = 0; i < FEEDS; i++) {
        const FEED *e = &feeds[i];

        if (e->count != 0) {
            fprintf(f, "feed %08x %08x %s %u %u %u %p\n", e->wpc, e->rpc, part_names[e->part], e->count,
                    e->first_frame, e->last_frame, (void *)e->first_at);
        }
    }
    fprintf(f, "feeds_lost %u\n", feeds_lost);
    for (i = 0; i < DRAWNS; i++) {
        const DRAWN *d = &drawns[i];

        if (d->bytes != 0) {
            fprintf(f, "drawn %08x %s %p %u %u %u\n", d->pc, part_names[d->part], (void *)d->at, d->bytes,
                    d->first_frame, d->last_frame);
        }
    }
    fprintf(f, "drawns_lost %u\n", drawns_lost);
    fclose(f);
    host_log("state trace: %u frames, %u counted, written to %s", frame, counted_frames, dir);
}

/* ---- the parts of the frame, by the link's wraps of the game's calls ---- */

#define PART_WRAP(type, name, p)           \
    type __real_##name(void);              \
    type __wrap_##name(void)               \
    {                                      \
        int was = part;                    \
        type r;                            \
        part = p;                          \
        r = __real_##name();               \
        part = was;                        \
        return r;                          \
    }

#define VOID_WRAP(name, p)                 \
    void __real_##name(void);              \
    void __wrap_##name(void)               \
    {                                      \
        int was = part;                    \
        part = p;                          \
        __real_##name();                   \
        part = was;                        \
    }

VOID_WRAP(GameTrans, P_DRAW)
VOID_WRAP(SysTrans, P_DRAW)
VOID_WRAP(flPS2VSyncCallback, P_VSYNC)
PART_WRAP(int, flBeginRender, P_DRAW)
PART_WRAP(int, flEndRender, P_DRAW)
PART_WRAP(int, flFlip, P_DRAW)

/* a file read: the bytes it writes are loaded, and a read into the game's memory makes the frame a barrier (its
   changes not counted: rollback keeps them, but they're the files', not play's) */
int __real_disc_read(int h, uint32_t offset, void *buf, uint32_t size);
int __wrap_disc_read(int h, uint32_t offset, void *buf, uint32_t size)
{
    REGION *r;
    int was = part, n;

    if (!HERE()) {
        return __real_disc_read(h, offset, buf, size);
    }
    r = find(buf);
    if (r != NULL && r->kind[(size_t)((unsigned char *)buf - r->lo) / BLOCK] != K_PORT) {
        barrier = 1;
    }
    part = BY_LOAD;
    n = __real_disc_read(h, offset, buf, size);
    part = was;
    return n;
}

/* a file read's bytes, about to be read into */
void __real_state_touch(void *p, size_t n);
void __wrap_state_touch(void *p, size_t n)
{
    if (HERE()) {
        writes_by(p, n, RET, BY_LOAD);
    }
    __real_state_touch(p, n);
}

void *__real_game_malloc(unsigned int size);
void *__wrap_game_malloc(unsigned int size)
{
    void *p = __real_game_malloc(size);

    if (p != NULL && gmem == NULL) {
        gmem = p;
        gmem_size = size;
    }
    return p;
}

static void *noted(void *p, int size, uint32_t pc)
{
    if (nallocs < ALLOCS) {
        allocs[nallocs].at = (uintptr_t)p;
        allocs[nallocs].size = (unsigned)size;
        allocs[nallocs].pc = pc;
        allocs[nallocs].frame = host_vsyncs;
        nallocs++;
    }
    return p;
}

void *__real_flAllocMemory(int size);
void *__wrap_flAllocMemory(int size)
{
    return noted(__real_flAllocMemory(size), size, RET);
}

void *__real_flAllocMemoryS(int size);
void *__wrap_flAllocMemoryS(int size)
{
    return noted(__real_flAllocMemoryS(size), size, RET);
}

/* ---- the thread sanitizer's calls ---- */

#define ACCESS(N)                                                                  \
    void __tsan_read##N(void *p) { if (HERE()) reads(p, N, RET); }                 \
    void __tsan_write##N(void *p) { if (HERE()) writes(p, N, RET); }               \
    void __tsan_unaligned_read##N(void *p) { if (HERE()) reads(p, N, RET); }       \
    void __tsan_unaligned_write##N(void *p) { if (HERE()) writes(p, N, RET); }     \
    void __tsan_volatile_read##N(void *p) { if (HERE()) reads(p, N, RET); }        \
    void __tsan_volatile_write##N(void *p) { if (HERE()) writes(p, N, RET); }

ACCESS(1)
ACCESS(2)
ACCESS(4)
ACCESS(8)
ACCESS(16)

void __tsan_read_range(void *p, size_t n)
{
    if (HERE()) {
        reads(p, n, RET);
    }
}

void __tsan_write_range(void *p, size_t n)
{
    if (HERE()) {
        writes(p, n, RET);
    }
}

void __tsan_init(void)
{
}

void __tsan_func_entry(void *p)
{
    (void)p;
}

void __tsan_func_exit(void)
{
}

/* the host log's line count, done as asked */
int __tsan_atomic32_fetch_add(volatile int *a, int v, int order)
{
    (void)order;
    return __atomic_fetch_add(a, v, __ATOMIC_SEQ_CST);
}

/* ---- the C library's copies, by the link's wraps ---- */

void *__real_memcpy(void *d, const void *s, size_t n);
void *__real_memmove(void *d, const void *s, size_t n);
void *__real_memset(void *d, int c, size_t n);

void *__wrap_memcpy(void *d, const void *s, size_t n)
{
    if (HERE()) {
        reads(s, n, RET);
        writes(d, n, RET);
    }
    return __real_memcpy(d, s, n);
}

void *__wrap_memmove(void *d, const void *s, size_t n)
{
    if (HERE()) {
        reads(s, n, RET);
        writes(d, n, RET);
    }
    return __real_memmove(d, s, n);
}

void *__wrap_memset(void *d, int c, size_t n)
{
    if (HERE()) {
        writes(d, n, RET);
    }
    return __real_memset(d, c, n);
}
