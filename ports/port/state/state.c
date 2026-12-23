/* state.c  The game's state between frames (state.h): its regions copied out in the order listed, then the game's
   stack. A load copies them back and runs the layers' hooks. The zones' whole pages stay live, kept by the undo log
   (state_log.c): a save marks them, a load puts them back as at its mark; only the bytes either side of those pages
   are copied (all of a zone where the log can't watch). The checksum is of the summed regions, a word at a time, a
   word in this executable counted from its start (a pointer there is then the same on another host's copy). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "state.h"
#include "state_log.h"
#include "../sys/prof.h"

#define REGIONS_MAX 96
#define HOOKS_MAX 16

static struct {
    void *p;
    size_t n;
    const char *name;
    int summed;
    int tested;           /* in the zones' sum (state_add_host_zone's not) */
    const uint32_t *used; /* (state_add_used's) */
    int zone;             /* the log's zone number for its whole pages, or -1: copied whole */
    size_t head, tail;    /* a zone's bytes before its first whole page and after its last, copied */
    void (*restored)(void *p, size_t n);
    unsigned char *first; /* its bytes before the first frame, NULL when they're all 0 (state_keep_first) */
} regions[REGIONS_MAX];
static int nregions;
static size_t region_bytes; /* the room the copies take */
static int ready, logged;
static int first_kept;
static void (*hooks[HOOKS_MAX])(void);
static int nhooks;
static void (*befores[HOOKS_MAX])(void);
static int nbefores;

struct STATE {
    int kept, tag;
    size_t size;
    uint32_t mark; /* the log's, for the zones */
    unsigned char bytes[]; /* (in room of any alignment: GekkoNet's) */
};

static void add(void *p, size_t n, const char *name, int summed)
{
    if (nregions == REGIONS_MAX) {
        host_fatal("state: more than %d regions (%s)", REGIONS_MAX, name);
    }
    regions[nregions].p = p;
    regions[nregions].n = n;
    regions[nregions].name = name;
    regions[nregions].summed = summed;
    regions[nregions].tested = 1;
    regions[nregions].used = NULL;
    regions[nregions].zone = -1;
    regions[nregions].head = n;
    regions[nregions].tail = 0;
    regions[nregions].restored = NULL;
    regions[nregions].first = NULL;
    nregions++;
}

void state_add(void *p, size_t n, const char *name)
{
    add(p, n, name, 0);
}

void state_add_summed(void *p, size_t n, const char *name)
{
    add(p, n, name, 1);
}

void state_add_used(void *p, size_t n, const uint32_t *used, const char *name)
{
    add(p, n, name, 0);
    regions[nregions - 1].used = used;
}

void state_add_zone(void *p, size_t n, const char *name, int summed)
{
    add(p, n, name, summed);
    regions[nregions - 1].zone = 0;
}

void state_add_host_zone(void *p, size_t n, const char *name)
{
    state_add_zone(p, n, name, 0);
    regions[nregions - 1].tested = 0;
}

void state_zone_restored(const void *p, void (*fn)(void *p, size_t n))
{
    int i;

    for (i = 0; i < nregions; i++) {
        if (regions[i].p == p && regions[i].zone >= 0) {
            regions[i].restored = fn;
        }
    }
}

void state_prefault(void)
{
    int i;

    for (i = 0; i < nregions; i++) {
        if (regions[i].zone >= 0) {
            volatile uint8_t *b = regions[i].p;
            size_t k;

            for (k = 0; k < regions[i].n; k += 4096) {
                b[k] = b[k];
            }
        }
    }
}

void state_touch(void *p, size_t n)
{
    log_touch(p, n);
}

uint32_t state_moment(void)
{
    return log_moment();
}

int state_untouched(const void *p, size_t n, uint32_t moment)
{
    return logged && log_untouched(p, n, moment);
}

int state_log_on(void)
{
    return ready ? logged : log_can();
}

/* once, after the lists: the zones' whole pages given to the log (a zone 16-byte aligned, for the checksum's words),
   and the room the copies take */
static void get_ready(void)
{
    int i, z = 0;

    if (ready) {
        return;
    }
    ready = 1;
    for (i = 0; i < nregions; i++) {
        uintptr_t p = (uintptr_t)regions[i].p, a = (p + LOG_PAGE - 1) & ~(uintptr_t)(LOG_PAGE - 1),
                  b = (p + regions[i].n) & ~(uintptr_t)(LOG_PAGE - 1);

        if (regions[i].zone >= 0 && (p & 15) == 0 && b > a) {
            log_zone((unsigned char *)a, (b - a) / LOG_PAGE, regions[i].restored);
            regions[i].zone = z++;
            regions[i].head = a - p;
            regions[i].tail = p + regions[i].n - b;
        } else {
            regions[i].zone = -1;
        }
    }
    logged = log_start();
    for (i = 0; i < nregions; i++) {
        if (!logged && regions[i].zone >= 0) {
            regions[i].zone = -1;
            regions[i].head = regions[i].n;
            regions[i].tail = 0;
        }
        region_bytes += regions[i].head + regions[i].tail;
    }
    host_log("state: %d regions, %u KB copied a save at most%s", nregions, (unsigned)(region_bytes >> 10),
             logged ? ", the zones' pages in the undo log" : "");
}

/* the bytes of region i that a save or load copies: all of it (what's used), or a zone's two ends */
static void copy_out(unsigned char **at, int i)
{
    const unsigned char *p = regions[i].p;

    if (regions[i].zone >= 0) {
        memcpy(*at, p, regions[i].head);
        memcpy(*at + regions[i].head, p + regions[i].n - regions[i].tail, regions[i].tail);
    } else {
        memcpy(*at, p, regions[i].used != NULL ? *regions[i].used : regions[i].n);
    }
    *at += regions[i].head + regions[i].tail;
}

static void copy_in(const unsigned char **at, int i)
{
    unsigned char *p = regions[i].p;

    if (regions[i].zone >= 0) {
        memcpy(p, *at, regions[i].head);
        memcpy(p + regions[i].n - regions[i].tail, *at + regions[i].head, regions[i].tail);
    } else {
        memcpy(p, *at, regions[i].used != NULL ? *regions[i].used : regions[i].n);
    }
    *at += regions[i].head + regions[i].tail;
}

void state_on_load(void (*fn)(void))
{
    if (nhooks == HOOKS_MAX) {
        host_fatal("state: more than %d hooks", HOOKS_MAX);
    }
    hooks[nhooks++] = fn;
}

void state_before(void (*fn)(void))
{
    if (nbefores == HOOKS_MAX) {
        host_fatal("state: more than %d hooks", HOOKS_MAX);
    }
    befores[nbefores++] = fn;
}

static void before(void)
{
    int i;

    for (i = 0; i < nbefores; i++) {
        befores[i]();
    }
}

static int all_zero(const unsigned char *p, size_t n)
{
    return n == 0 || (p[0] == 0 && memcmp(p, p + 1, n - 1) == 0);
}

void state_keep_first(void)
{
    size_t kept = 0;
    int i;

    for (i = 0; i < nregions; i++) {
        if (!all_zero(regions[i].p, regions[i].n)) {
            regions[i].first = malloc(regions[i].n);
            if (regions[i].first == NULL) {
                host_log("state: no room for the game's first data: it can't be started again");
                return;
            }
            memcpy(regions[i].first, regions[i].p, regions[i].n);
            kept += regions[i].n;
        }
    }
    first_kept = 1;
    host_log("state: %u KB kept to start the game again", (unsigned)(kept >> 10));
}

int state_first(void)
{
    int i;

    if (!first_kept) {
        return 0;
    }
    before();
    for (i = 0; i < nregions; i++) {
        if (regions[i].first != NULL) {
            memcpy(regions[i].p, regions[i].first, regions[i].n);
        } else {
            memset(regions[i].p, 0, regions[i].n);
        }
        if (regions[i].restored != NULL) {
            regions[i].restored(regions[i].p, regions[i].n);
        }
    }
    for (i = 0; i < nhooks; i++) {
        hooks[i]();
    }
    return 1;
}

size_t state_most(void)
{
    get_ready();
    return sizeof(STATE) + region_bytes + host_stack_size();
}

STATE *state_new(void)
{
    STATE *s = malloc(state_most());

    if (s != NULL) {
        s->kept = 0;
        s->tag = -1;
    }
    return s;
}

void state_save(STATE *s)
{
    unsigned char *at = s->bytes;
    int i;

    before();
    get_ready();
    prof_in(PROF_COPY);
    for (i = 0; i < nregions; i++) {
        copy_out(&at, i);
    }
    host_stack_save(at);
    prof_out(PROF_COPY);
    s->size = state_most();
    prof_in(PROF_MARK);
    s->mark = logged ? log_mark() : 0;
    prof_out(PROF_MARK);
    s->kept = 1;
}

int state_load(const STATE *s)
{
    const unsigned char *at = s->bytes;
    int i;

    before();
    if (!s->kept || s->size != state_most() || (logged && !log_has(s->mark)) || !host_stack_load(at + region_bytes)) {
        return 0;
    }
    if (logged) {
        log_back(s->mark);
    }
    prof_in(PROF_COPY);
    for (i = 0; i < nregions; i++) {
        copy_in(&at, i);
    }
    prof_out(PROF_COPY);
    for (i = 0; i < nhooks; i++) {
        hooks[i]();
    }
    return 1;
}

void state_unsaved(STATE *s)
{
    s->kept = 0;
}

int state_kept(const STATE *s)
{
    return s->kept;
}

void state_tag(STATE *s, int tag)
{
    s->tag = tag;
}

int state_tag_of(const STATE *s)
{
    return s->tag;
}

/* ---- the checksum ---- */

#ifdef _WIN32
extern char __ImageBase[];
#elif defined(__3DS__)
extern char __start__[], __end__[]; /* (the 3dsx's linker script names them so) */
#else
extern char __executable_start[], _end[];
#endif

void state_image(uint32_t *lo, uint32_t *hi)
{
#ifdef _WIN32
    uint32_t nt, size;

    memcpy(&nt, __ImageBase + 0x3C, 4);
    memcpy(&size, __ImageBase + nt + 0x50, 4); /* the optional header's SizeOfImage */
    *lo = (uint32_t)(uintptr_t)__ImageBase;
    *hi = *lo + size;
#elif defined(__3DS__)
    *lo = (uint32_t)(uintptr_t)__start__;
    *hi = (uint32_t)(uintptr_t)__end__;
#else
    *lo = (uint32_t)(uintptr_t)__executable_start;
    *hi = (uint32_t)(uintptr_t)_end;
#endif
}

uint64_t state_layout(void)
{
    uint32_t lo, hi, w[3];
    uint64_t h = 0xCBF29CE484222325ull;
    int i, k;

    state_image(&lo, &hi);
    for (i = -1; i < nregions; i++) {
        if (i >= 0 && !regions[i].summed) {
            continue;
        }
        w[0] = i < 0 ? hi - lo : (uint32_t)(uintptr_t)regions[i].p - lo;
        w[1] = i < 0 ? 0 : (uint32_t)regions[i].n;
        w[2] = (uint32_t)i;
        for (k = 0; k < 12; k++) {
            h = (h ^ (unsigned char)(w[k / 4] >> k % 4 * 8)) * 0x100000001B3ull;
        }
    }
    return h;
}

/* 32-bit words; a word in the image counted from its start. Four lanes, mixed at the end. Given in pieces, each a
   multiple of 16 bytes but the last */
typedef struct {
    uint32_t a, b, c, d, lo, span;
} SUM;

static void sum_begin(SUM *m, uint32_t h, uint32_t lo, uint32_t span)
{
    m->a = h, m->b = h ^ 0x85EBCA6Bu, m->c = h ^ 0xC2B2AE35u, m->d = h ^ 0x27D4EB2Fu;
    m->lo = lo, m->span = span;
}

static void sum_more(SUM *m, const unsigned char *p, size_t n)
{
    uint32_t a = m->a, b = m->b, c = m->c, d = m->d, lo = m->lo, span = m->span;
    size_t i;

    for (i = 0; i + 16 <= n; i += 16) {
        uint32_t w[4];

        memcpy(w, p + i, 16);
        w[0] -= w[0] - lo < span ? lo : 0;
        w[1] -= w[1] - lo < span ? lo : 0;
        w[2] -= w[2] - lo < span ? lo : 0;
        w[3] -= w[3] - lo < span ? lo : 0;
        a = (a ^ w[0]) * 0x01000193u;
        b = (b ^ w[1]) * 0x01000193u;
        c = (c ^ w[2]) * 0x01000193u;
        d = (d ^ w[3]) * 0x01000193u;
    }
    for (; i < n; i++) {
        a = (a ^ p[i]) * 0x01000193u;
    }
    m->a = a, m->b = b, m->c = c, m->d = d;
}

static uint32_t sum_end(const SUM *m)
{
    uint32_t h = m->a ^ (m->b << 7 | m->b >> 25) ^ (m->c << 13 | m->c >> 19) ^ (m->d << 21 | m->d >> 11);

    h ^= h >> 15;
    return h * 0x2C1B3C6Du;
}

static uint32_t sum_words(uint32_t h, const unsigned char *p, size_t n, uint32_t lo, uint32_t span)
{
    SUM m;

    sum_begin(&m, h, lo, span);
    sum_more(&m, p, n);
    return sum_end(&m);
}

static void sum_page(void *m, const unsigned char *page)
{
    sum_more(m, page, LOG_PAGE);
}

/* the summed regions as they are now, or as a state holds them (a zone's pages as at its mark) */
static uint32_t sum_of(const STATE *s)
{
    const unsigned char *saved = s != NULL ? s->bytes : NULL;
    uint32_t lo, hi, h = 0x811C9DC5u;
    int i;

    state_image(&lo, &hi);
    for (i = 0; i < nregions; i++) {
        if (regions[i].summed && saved != NULL && regions[i].zone >= 0) {
            SUM m;

            sum_begin(&m, h, lo, hi - lo);
            sum_more(&m, saved, regions[i].head);
            log_then(s->mark, regions[i].zone, sum_page, &m);
            sum_more(&m, saved + regions[i].head, regions[i].tail);
            h = sum_end(&m);
        } else if (regions[i].summed) {
            h = sum_words(h, saved != NULL ? saved : regions[i].p, regions[i].n, lo, hi - lo);
        }
        if (saved != NULL) {
            saved += regions[i].head + regions[i].tail;
        }
    }
    return h;
}

void state_dump(const char *prefix)
{
    char name[600];
    FILE *bin, *txt;
    uint32_t lo, hi;
    int i;

    before();
    snprintf(name, sizeof name, "%s.bin", prefix);
    bin = fopen(name, "wb");
    snprintf(name, sizeof name, "%s.txt", prefix);
    txt = fopen(name, "w");
    if (bin != NULL && txt != NULL) {
        state_image(&lo, &hi);
        fprintf(txt, "image %08X %08X\n", (unsigned)lo, (unsigned)hi);
        for (i = 0; i < nregions; i++) {
            if (regions[i].summed) {
                fprintf(txt, "region %08X %u %s\n", (unsigned)(uintptr_t)regions[i].p, (unsigned)regions[i].n,
                        regions[i].name);
                fwrite(regions[i].p, 1, regions[i].n, bin);
            }
        }
    }
    if (bin != NULL) {
        fclose(bin);
    }
    if (txt != NULL) {
        fclose(txt);
    }
}

uint32_t state_sum_now(void)
{
    return sum_of(NULL);
}

uint32_t state_sum_zones(void)
{
    uint32_t h = 0x811C9DC5u;
    int i;

    for (i = 0; i < nregions; i++) {
        if (regions[i].zone >= 0 && regions[i].tested) {
            h = sum_words(h, regions[i].p, regions[i].n, 0, 0);
        }
    }
    return h;
}

uint32_t state_checksum(const STATE *s)
{
    return s->kept && (!logged || log_has(s->mark)) ? sum_of(s) : 0;
}

/* a part of the summed regions as they are now (of parts, by bytes, each a multiple of 16), its sum mixed into h:
   delay-based netplay's running checksum, a part a frame */
uint32_t state_sum_part(uint32_t h, unsigned part, unsigned parts)
{
    uint32_t lo, hi;
    size_t total = 0, from, to, at = 0;
    int i;

    for (i = 0; i < nregions; i++) {
        total += regions[i].summed ? regions[i].n : 0;
    }
    from = total / parts * part & ~(size_t)15;
    to = part + 1 == parts ? total : total / parts * (part + 1) & ~(size_t)15;
    state_image(&lo, &hi);
    for (i = 0; i < nregions && at < to; i++) {
        size_t a, b;

        if (!regions[i].summed) {
            continue;
        }
        a = from > at ? from - at : 0;
        b = to - at < regions[i].n ? to - at : regions[i].n;
        if (a < b) {
            h = sum_words(h, (const unsigned char *)regions[i].p + a, b - a, lo, hi - lo);
        }
        at += regions[i].n;
    }
    return h;
}
