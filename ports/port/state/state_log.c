/* state_log.c  The undo log (state_log.h): the state's zones stay live, read-only between marks. A page's first
   write after a mark faults; the handler copies its old bytes into a slot of the log and lets the write go on (a
   system call's write doesn't fault, so log_touch logs those pages before). A page written at HOT_AFTER marks in a
   row is hot (HOT_MOST at most): it stays writable, its bytes copied at each mark instead (a copy costs a fifth of a fault on the
   MiSTer), until it's seen unchanged at COLD_LOOKS marks of one in LOOK_EVERY. Past CHUNK_AFTER faults in a part (a
   load's writes, in long runs) a fault logs the CHUNK pages around it at once. Going back to a mark puts back each
   page's oldest copy in the parts since; the mark's own part is kept, its pages now logged. The slots are a pool kept
   ready at each mark for every page (a handler can't allocate), taken newest-freed first so that the memory in use
   stays near the most a part used. The zones are protected from the first mark. Linux and Windows; elsewhere
   log_start says no and the zones are copied whole. */
#include <stdlib.h>
#include <string.h>

#include "prof.h"
#include "state_log.h"

#if defined(_WIN32)
#include <windows.h>
#define LOG_WATCH 1
#elif defined(__linux__)
#include <signal.h>
#include <sys/mman.h>
#include <unistd.h>
#define LOG_WATCH 1
#else
#define LOG_WATCH 0
#endif

#define ZONES_MOST 16
#define PARTS_MOST 64   /* the marks kept to go back to */
#define HOT_AFTER 2
#define HOT_MOST 256    /* (a load's or a movie's pages written frame after frame fault instead: the log's room) */
#define LOOK_EVERY 4
#define COLD_LOOKS 3
#define CHUNK_AFTER 64
#define CHUNK 16

enum { CLEAN, TAKING, LOGGED }; /* a page's: unwritten since the mark (read-only), being logged, logged (writable) */

typedef struct {
    unsigned char *p;
    uint32_t first, n; /* its pages' numbers among all the zones' */
    void (*restored)(void *p, size_t n);
} ZONE;

typedef struct {
    uint32_t page, slot;
} ENTRY;

static ZONE zone[ZONES_MOST];
static int nzones;
static uint32_t npages;
static int started, armed;
static unsigned char *flag;     /* each page's CLEAN, TAKING or LOGGED */
static unsigned char *hot;
static unsigned char *run;      /* the parts in a row it was logged in */
static unsigned char *quiet;    /* (hot) looks in a row that found it unchanged */
static uint32_t *last_part;     /* the mark of the part it was last logged in */
static uint32_t *touched;       /* the moment a page was last logged, made read-only again or put back */
static uint32_t moments = 1;
static uint32_t *hot_slot;      /* (hot) its copy in the part being written */
static uint32_t *hot_list;
static uint32_t nhot;
static unsigned char *scratch;  /* (a mark's and a load's) */
static uint32_t *seen_slot;
static unsigned char *slots;    /* the pages' old bytes */
static uint32_t nslots;
static uint32_t *free_slot;     /* the slots free, the newest freed last */
static uint32_t nfree;
static ENTRY *entry;            /* the pages logged in order, entry[i % nslots], the parts runs of them */
static uint32_t head;
static struct {
    uint32_t mark, start;
} part[PARTS_MOST];
static int nparts;              /* the last is the one being written */
static uint32_t marks;
static uint32_t faults;         /* in the part being written */
static int lock;

static unsigned char *page_at(uint32_t g)
{
    int z = 0;

    while (g >= zone[z].first + zone[z].n) {
        z++;
    }
    return zone[z].p + (size_t)(g - zone[z].first) * LOG_PAGE;
}

static uint32_t part_end(int k)
{
    return k + 1 < nparts ? part[k + 1].start : head;
}

/* ---- the watch ---- */

static void writable(void *p, size_t n, int w)
{
    prof_in(PROF_PROTECT);
    prof_count(PROF_PROTECTS, 1);
#if defined(_WIN32)
    DWORD was;
    VirtualProtect(p, n, w ? PAGE_READWRITE : PAGE_READONLY, &was);
#elif defined(__linux__)
    mprotect(p, n, w ? PROT_READ | PROT_WRITE : PROT_READ);
#else
    (void)p, (void)n, (void)w;
#endif
    prof_out(PROF_PROTECT);
}

/* a slot taken and page g's bytes copied into it, as the part's next entry */
static uint32_t log_page(uint32_t g)
{
    uint32_t e, s;

    while (__atomic_exchange_n(&lock, 1, __ATOMIC_ACQUIRE)) {
    }
    e = head++;
    s = free_slot[--nfree];
    __atomic_store_n(&lock, 0, __ATOMIC_RELEASE);
    memcpy(slots + (size_t)s * LOG_PAGE, page_at(g), LOG_PAGE);
    touched[g] = moments;
    entry[e % nslots].page = g;
    entry[e % nslots].slot = s;
    return s;
}

static int take(uint32_t g)
{
    unsigned char want = CLEAN;

    return __atomic_compare_exchange_n(&flag[g], &want, TAKING, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}

/* pages from..to-1 (taken by this call) logged and made writable */
static void log_run(uint32_t from, uint32_t to)
{
    uint32_t g;

    for (g = from; g < to; g++) {
        log_page(g);
    }
    writable(page_at(from), (size_t)(to - from) * LOG_PAGE, 1);
    for (g = from; g < to; g++) {
        __atomic_store_n(&flag[g], LOGGED, __ATOMIC_RELEASE);
    }
}

/* the page at a, if in a zone: logged by this call or another's before it returns (past CHUNK_AFTER faults, with
   the pages about it that no one has logged). 0 if not a zone's */
static int logged(uintptr_t a)
{
    uint32_t g;
    int z;

    for (z = 0; z < nzones; z++) {
        if (a - (uintptr_t)zone[z].p < (uintptr_t)zone[z].n * LOG_PAGE) {
            break;
        }
    }
    if (z == nzones) {
        return 0;
    }
    g = zone[z].first + (uint32_t)((a - (uintptr_t)zone[z].p) / LOG_PAGE);
    if (take(g)) {
        uint32_t from = g, to = g + 1;

        prof_in(PROF_FAULT);
        prof_count(PROF_FAULTS, 1);

        if (__atomic_fetch_add(&faults, 1, __ATOMIC_RELAXED) >= CHUNK_AFTER) {
            uint32_t lo = zone[z].first + (g - zone[z].first) / CHUNK * CHUNK, hi = lo + CHUNK;

            hi = hi < zone[z].first + zone[z].n ? hi : zone[z].first + zone[z].n;
            while (from > lo && take(from - 1)) {
                from--;
            }
            while (to < hi && take(to)) {
                to++;
            }
        }
        log_run(from, to);
        prof_out(PROF_FAULT);
    } else {
        while (__atomic_load_n(&flag[g], __ATOMIC_ACQUIRE) == TAKING) {
        }
    }
    return 1;
}

#if defined(_WIN32)
static LONG CALLBACK on_fault(EXCEPTION_POINTERS *x)
{
    const EXCEPTION_RECORD *r = x->ExceptionRecord;

    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2 &&
        r->ExceptionInformation[0] == 1 && logged((uintptr_t)r->ExceptionInformation[1])) {
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static int watch(void)
{
    return AddVectoredExceptionHandler(1, on_fault) != NULL;
}
#elif defined(__linux__)
static struct sigaction before;

static void on_fault(int sig, siginfo_t *si, void *uc)
{
    if (logged((uintptr_t)si->si_addr)) {
        return;
    }
    /* not ours: the handler there was before, or the default (the fault again, now fatal) */
    if (before.sa_flags & SA_SIGINFO) {
        before.sa_sigaction(sig, si, uc);
    } else if (before.sa_handler != SIG_IGN && before.sa_handler != SIG_DFL) {
        before.sa_handler(sig);
    } else {
        signal(sig, SIG_DFL);
    }
}

static int watch(void)
{
    struct sigaction sa;

    if (sysconf(_SC_PAGESIZE) != LOG_PAGE) {
        return 0;
    }
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigemptyset(&sa.sa_mask);
    return sigaction(SIGSEGV, &sa, &before) == 0;
}
#else
static int watch(void)
{
    return 0;
}
#endif

/* ---- the log ---- */

void log_zone(unsigned char *p, size_t pages, void (*restored)(void *p, size_t n))
{
    if (started || nzones == ZONES_MOST || pages == 0) {
        return;
    }
    zone[nzones].p = p;
    zone[nzones].first = npages;
    zone[nzones].n = (uint32_t)pages;
    zone[nzones].restored = restored;
    nzones++;
    npages += (uint32_t)pages;
}

static void *room(size_t n)
{
#if defined(_WIN32)
    return VirtualAlloc(NULL, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#elif defined(__linux__)
    void *p = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    return p != MAP_FAILED ? p : NULL;
#else
    (void)n;
    return NULL;
#endif
}

int log_can(void)
{
    const char *e = getenv("CFJ_STATE_LOG");

    return started || (LOG_WATCH && (e == NULL || strcmp(e, "0") != 0));
}

int log_start(void)
{
    const char *e = getenv("CFJ_STATE_LOG");
    uint32_t i;

    if (started || !LOG_WATCH || nzones == 0 || (e != NULL && !strcmp(e, "0"))) {
        return started;
    }
    nslots = 3 * npages; /* a part's every page, and twice as many again for the parts before it */
    flag = calloc(npages, 1);
    hot = calloc(npages, 1);
    run = calloc(npages, 1);
    quiet = calloc(npages, 1);
    scratch = calloc(npages, 1);
    last_part = calloc(npages, sizeof *last_part);
    touched = calloc(npages, sizeof *touched);
    hot_slot = malloc(sizeof *hot_slot * npages);
    hot_list = malloc(sizeof *hot_list * npages);
    seen_slot = malloc(sizeof *seen_slot * npages);
    free_slot = malloc(sizeof *free_slot * nslots);
    entry = malloc(sizeof *entry * nslots);
    slots = room((size_t)nslots * LOG_PAGE);
    if (flag == NULL || hot == NULL || run == NULL || quiet == NULL || scratch == NULL || last_part == NULL ||
        touched == NULL || hot_slot == NULL || hot_list == NULL || seen_slot == NULL || free_slot == NULL || entry == NULL ||
        slots == NULL || !watch()) {
        return 0;
    }
    for (i = 0; i < nslots; i++) {
        free_slot[i] = nslots - 1 - i; /* the first slots taken first */
    }
    nfree = nslots;
    started = 1;
    return 1;
}

/* the oldest part's slots freed */
static void drop_oldest(void)
{
    uint32_t e;

    for (e = part[0].start; e != part[1].start; e++) {
        free_slot[nfree++] = entry[e % nslots].slot;
    }
    memmove(part, part + 1, sizeof part[0] * (size_t)(nparts - 1));
    nparts--;
}

/* each zone's pages with bit in fl, in runs: fl's bit cleared, made writable (w 1) or read-only (w 0) or left (w -1),
   and (with tell) told to the zone's hook */
static void runs(unsigned char *fl, unsigned char bit, int w, int tell)
{
    int z;

    for (z = 0; z < nzones; z++) {
        uint32_t g = zone[z].first, end = g + zone[z].n;

        while (g < end) {
            uint32_t from;

            if (!(fl[g] & bit)) {
                g++;
                continue;
            }
            for (from = g; g < end && (fl[g] & bit); g++) {
                fl[g] &= (unsigned char)~bit;
            }
            if (w >= 0) {
                writable(page_at(from), (size_t)(g - from) * LOG_PAGE, w);
            }
            if (tell && zone[z].restored != NULL) {
                zone[z].restored(page_at(from), (size_t)(g - from) * LOG_PAGE);
            }
        }
    }
}

/* the part being written closed: its pages logged by a fault made read-only, or hot when logged at HOT_AFTER marks
   in a row; the hot pages seen unchanged at COLD_LOOKS looks read-only again */
static void close_part(void)
{
    int k = nparts - 1, look = marks % LOOK_EVERY == 0;
    uint32_t m = part[k].mark, prev = k > 0 ? part[k - 1].mark : 0, e, i;

    for (e = part[k].start; e != head; e++) {
        uint32_t g = entry[e % nslots].page;

        if (hot[g]) {
            continue;
        }
        run[g] = prev != 0 && last_part[g] == prev && run[g] < 255 ? run[g] + 1 : 1;
        last_part[g] = m;
        if (run[g] >= HOT_AFTER && nhot < HOT_MOST) {
            hot[g] = 1;
            quiet[g] = 0;
            hot_slot[g] = entry[e % nslots].slot;
            hot_list[nhot++] = g;
        } else {
            scratch[g] = 1;
            flag[g] = CLEAN;
            touched[g] = moments;
        }
    }
    for (i = 0; i < nhot;) {
        uint32_t g = hot_list[i];

        if (look) {
            quiet[g] = memcmp(page_at(g), slots + (size_t)hot_slot[g] * LOG_PAGE, LOG_PAGE) ? 0 : quiet[g] + 1;
        }
        if (quiet[g] >= COLD_LOOKS) {
            hot[g] = 0;
            run[g] = 0;
            scratch[g] = 1;
            flag[g] = CLEAN;
            touched[g] = moments;
            hot_list[i] = hot_list[--nhot];
        } else {
            i++;
        }
    }
    runs(scratch, 1, 0, 0);
}

uint32_t log_mark(void)
{
    uint32_t i;
    int z;

    if (!armed) {
        for (z = 0; z < nzones; z++) {
            writable(zone[z].p, (size_t)zone[z].n * LOG_PAGE, 0);
        }
        armed = 1;
    } else {
        close_part();
    }
    if (nparts == PARTS_MOST) {
        drop_oldest();
    }
    part[nparts].mark = ++marks;
    part[nparts].start = head;
    nparts++;
    while (nfree < npages && nparts > 1) {
        drop_oldest();
    }
    for (i = 0; i < nhot; i++) {
        hot_slot[hot_list[i]] = log_page(hot_list[i]);
    }
    faults = 0;
    return marks;
}

static int part_of(uint32_t m)
{
    int k;

    for (k = 0; k < nparts; k++) {
        if (part[k].mark == m) {
            return k;
        }
    }
    return -1;
}

int log_has(uint32_t m)
{
    return started && part_of(m) >= 0;
}

/* each page logged since mark m's part began (scratch bit 1), with its oldest copy's slot; those of its own part
   bit 2 */
static void oldest(int k)
{
    uint32_t e, own = part_end(k) - part[k].start;

    for (e = part[k].start; e != head; e++) {
        uint32_t g = entry[e % nslots].page;

        if (!(scratch[g] & 1)) {
            scratch[g] |= 1;
            seen_slot[g] = entry[e % nslots].slot;
        }
        if (e - part[k].start < own) {
            scratch[g] |= 2;
        }
    }
}

void log_back(uint32_t m)
{
    int k = part_of(m), z;
    uint32_t e, g;

    oldest(k);
    /* the pages read-only now made writable (bit 4), in runs */
    for (g = 0; g < npages; g++) {
        if ((scratch[g] & 1) && flag[g] == CLEAN) {
            scratch[g] |= 4;
        }
    }
    runs(scratch, 4, 1, 0);
    prof_in(PROF_UNLOG);
    for (z = 0; z < nzones; z++) {
        for (g = zone[z].first; g < zone[z].first + zone[z].n; g++) {
            if (scratch[g] & 1) {
                memcpy(page_at(g), slots + (size_t)seen_slot[g] * LOG_PAGE, LOG_PAGE);
                touched[g] = moments;
                prof_count(PROF_UNLOGGED, 1);
            }
        }
    }
    prof_out(PROF_UNLOG);
    /* the later parts' slots freed; the mark's own part kept, its pages logged in it (the hot ones' copies there),
       the rest read-only (bit 8) and not hot (hot since the mark, so among them) */
    for (e = part_end(k); e != head; e++) {
        free_slot[nfree++] = entry[e % nslots].slot;
    }
    head = part_end(k);
    nparts = k + 1;
    nhot = 0;
    for (g = 0; g < npages; g++) {
        if (scratch[g] & 2) {
            flag[g] = LOGGED;
            if (hot[g]) {
                hot_slot[g] = seen_slot[g];
                hot_list[nhot++] = g;
            }
        } else if (scratch[g] & 1) {
            flag[g] = CLEAN;
            hot[g] = 0;
            run[g] = 0;
            scratch[g] |= 8;
        }
    }
    runs(scratch, 8, 0, 0);
    runs(scratch, 1, -1, 1);
    for (g = 0; g < npages; g++) {
        scratch[g] = 0;
    }
    faults = 0;
}

void log_then(uint32_t m, int z, void (*fn)(void *arg, const unsigned char *page), void *arg)
{
    int k = part_of(m);
    uint32_t g;

    if (k >= 0) {
        oldest(k);
    }
    for (g = zone[z].first; g < zone[z].first + zone[z].n; g++) {
        fn(arg, k >= 0 && (scratch[g] & 1) ? slots + (size_t)seen_slot[g] * LOG_PAGE : page_at(g));
    }
    if (k >= 0) {
        memset(scratch, 0, npages);
    }
}

uint32_t log_moment(void)
{
    return ++moments;
}

int log_untouched(const void *p, size_t n, uint32_t moment)
{
    uintptr_t a = (uintptr_t)p;
    uint32_t g, end;
    int z;

    if (!armed || n == 0) {
        return 0;
    }
    for (z = 0; z < nzones; z++) {
        uintptr_t at = a - (uintptr_t)zone[z].p, size = (uintptr_t)zone[z].n * LOG_PAGE;

        if (at < size) {
            if (n > size - at) {
                return 0;
            }
            end = zone[z].first + (uint32_t)((at + n - 1) / LOG_PAGE);
            for (g = zone[z].first + (uint32_t)(at / LOG_PAGE); g <= end; g++) {
                /* (a page writable now may be written at any time) */
                if (__atomic_load_n(&flag[g], __ATOMIC_ACQUIRE) != CLEAN || touched[g] >= moment) {
                    return 0;
                }
            }
            return 1;
        }
    }
    return 0;
}

void log_touch(void *p, size_t n)
{
    uintptr_t a = (uintptr_t)p & ~(uintptr_t)(LOG_PAGE - 1), end = (uintptr_t)p + n;

    if (!armed) {
        return;
    }
    for (; a < end; a += LOG_PAGE) {
        logged(a);
    }
}
