/* gs_pipe.c  The GS side on a thread of its own (gs_pipe.h): a ring of jobs, one sender (the game's thread) and one
   runner. Each job is a header and its data, in 32-byte steps; one that won't fit before the ring's end leaves a
   header that sends the runner back to the start. The counts of bytes sent and run only grow (modulo 2^32): the
   sender waits for room, and for jobs done, by the run count. Each side spins a little before it sleeps. */
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "gs.h"
#include "gs_pipe.h"
#include "host.h"
#include "prof.h"

#ifdef _WIN32
#include <windows.h>
typedef HANDLE pipe_sem;
#define SEM_INIT(s) ((*(s) = CreateSemaphoreA(NULL, 0, 1 << 30, NULL)) != NULL)
#define SEM_WAIT(s) WaitForSingleObject(*(s), INFINITE)
#define SEM_POST(s) ReleaseSemaphore(*(s), 1, NULL)
#else
#include <pthread.h>
#include <semaphore.h>
typedef sem_t pipe_sem;
#define SEM_INIT(s) (sem_init((s), 0, 0) == 0)
#define SEM_WAIT(s) while (sem_wait(s) != 0)
#define SEM_POST(s) sem_post(s)
#endif

#if defined(__i386__) || defined(__x86_64__)
#define RELAX() __builtin_ia32_pause()
#else
#define RELAX() ((void)0)
#endif

#define SPINS 4000
#define HEAD 32
#define STEP(n) (((n) + 31) & ~(size_t)31)

enum { JOB, WRAP, STOP };

typedef struct {
    uint32_t kind, bytes;
    void (*fn)(void *data, size_t n);
} Head;

/* a side asleep, for the other to wake; the time it waited */
typedef struct {
    atomic_int asleep;
    pipe_sem sem;
    uint64_t waited;
} Sleeper;

static uint8_t *ring;
static size_t room;
static atomic_uint sent, run; /* the bytes sent and run */
static atomic_int on;
static GS_THREAD_OWN int here; /* the runner's thread */
static Sleeper runner, sender;
static size_t put;            /* where the sender writes next */
static uint32_t want;         /* the run count the sender waits for */
static uint32_t marks[4];     /* the frames' ends, as sent counts */
static unsigned nmarks;

static void sleep_until(Sleeper *s, int (*until)(void))
{
    int spins = 0;
    uint64_t t0;

    if (until()) {
        return;
    }
    if (s == &sender) {
        prof_in(PROF_SYNC);
    }
    t0 = host_clock_ns();
    while (!until()) {
        if (++spins < SPINS) {
            RELAX();
            continue;
        }
        atomic_store(&s->asleep, 1);
        if (until()) {
            /* if the other side took the flag meanwhile, it posts, and the post is ours to take */
            if (atomic_exchange(&s->asleep, 0) == 0) {
                SEM_WAIT(&s->sem);
            }
            break;
        }
        SEM_WAIT(&s->sem);
        spins = 0;
    }
    s->waited += host_clock_ns() - t0;
    if (s == &sender) {
        prof_out(PROF_SYNC);
    }
}

static void wake(Sleeper *s)
{
    if (atomic_exchange(&s->asleep, 0)) {
        SEM_POST(&s->sem);
    }
}

static int has_jobs(void)
{
    return atomic_load(&sent) != atomic_load(&run);
}

/* the run count reached want */
static int caught_up(void)
{
    return (int32_t)(atomic_load(&run) - want) >= 0;
}

static void runner_main(void)
{
    size_t at = 0;

    here = 1;
    prof_in(PROF_BUILD); /* (the frame profiler's: the jobs are the build's, the time asleep no part's) */
    for (;;) {
        const Head *h;
        size_t step;
        int stop = 0;

        if (!has_jobs()) {
            prof_out(PROF_BUILD);
            sleep_until(&runner, has_jobs);
            prof_in(PROF_BUILD);
        }
        h = (const Head *)(ring + at);
        if (h->kind == WRAP) {
            step = room - at;
        } else {
            step = HEAD + STEP(h->bytes);
            if (h->kind == STOP) {
                stop = 1;
            } else {
                h->fn(ring + at + HEAD, h->bytes);
            }
        }
        at = (at + step) % room;
        atomic_fetch_add(&run, (uint32_t)step);
        wake(&sender);
        if (stop) {
            here = 0;
            return;
        }
    }
}

/* n bytes of room at put, the ring's start if they don't fit before its end */
static uint8_t *take(size_t n, uint32_t kind)
{
    Head *h;

    if (put + n > room) {
        want = atomic_load(&sent) + (uint32_t)(room - put) + (uint32_t)n - (uint32_t)room;
        sleep_until(&sender, caught_up);
        h = (Head *)(ring + put);
        h->kind = WRAP;
        atomic_fetch_add(&sent, (uint32_t)(room - put));
        wake(&runner);
        put = 0;
    }
    want = atomic_load(&sent) + (uint32_t)n - (uint32_t)room;
    sleep_until(&sender, caught_up);
    h = (Head *)(ring + put);
    h->kind = kind;
    return (uint8_t *)h;
}

static void sent_add(size_t n)
{
    put = (put + n) % room;
    atomic_fetch_add(&sent, (uint32_t)n);
    wake(&runner);
}

void gs_pipe_post_two(void (*fn)(void *data, size_t n), const void *head, size_t hn, const void *data, size_t n)
{
    size_t step = HEAD + STEP(hn + n);
    Head *h;

    if (step > room / 16) {
        host_fatal("gs pipe: a job of %u bytes", (unsigned)(hn + n));
    }
    h = (Head *)take(step, JOB);
    h->bytes = (uint32_t)(hn + n);
    h->fn = fn;
    if (hn > 0) {
        memcpy((uint8_t *)h + HEAD, head, hn);
    }
    if (n > 0) {
        memcpy((uint8_t *)h + HEAD + hn, data, n);
    }
    sent_add(step);
}

void gs_pipe_post(void (*fn)(void *data, size_t n), const void *data, size_t n)
{
    gs_pipe_post_two(fn, data, n, NULL, 0);
}

typedef struct {
    void (*fn)(void *arg);
    void *arg;
} Call;

static void call_job(void *data, size_t n)
{
    const Call *c = data;

    (void)n;
    c->fn(c->arg);
}

void gs_pipe_drain(void)
{
    if (!gs_pipe_away()) {
        return;
    }
    want = atomic_load(&sent);
    sleep_until(&sender, caught_up);
}

void gs_pipe_call(void (*fn)(void *arg), void *arg)
{
    Call c;

    c.fn = fn;
    c.arg = arg;
    gs_pipe_post(call_job, &c, sizeof c);
    gs_pipe_drain();
}

void gs_pipe_frame(int ahead)
{
    if (!gs_pipe_away()) {
        return;
    }
    if (ahead > 3) {
        ahead = 3;
    }
    marks[nmarks++ % 4] = atomic_load(&sent);
    if (nmarks > (unsigned)ahead) {
        want = marks[(nmarks - 1 - (unsigned)ahead) % 4];
        sleep_until(&sender, caught_up);
    }
}

int gs_pipe_away(void)
{
    return atomic_load_explicit(&on, memory_order_relaxed) && !here;
}

int gs_pipe_here(void)
{
    return here;
}

void gs_pipe_waits(uint64_t *sender_ns, uint64_t *runner_ns)
{
    *sender_ns = sender.waited;
    *runner_ns = runner.waited;
}

#ifdef _WIN32
static DWORD WINAPI thread_main(LPVOID p)
{
    (void)p;
    runner_main();
    return 0;
}

static int own_thread(void (*fn)(void))
{
    HANDLE h = CreateThread(NULL, 1 << 20, thread_main, NULL, 0, NULL);

    (void)fn;
    if (h == NULL) {
        return 0;
    }
    CloseHandle(h);
    return 1;
}
#else
static void *thread_main(void *p)
{
    (void)p;
    runner_main();
    return NULL;
}

static int own_thread(void (*fn)(void))
{
    pthread_t t;
    pthread_attr_t a;
    int ok;

    (void)fn;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 1 << 20);
    ok = pthread_create(&t, &a, thread_main, NULL) == 0;
    pthread_attr_destroy(&a);
    if (ok) {
        pthread_detach(t);
    }
    return ok;
}
#endif

int gs_pipe_start(int (*spawn)(void (*fn)(void)), size_t bytes)
{
    if (atomic_load(&on)) {
        return 1;
    }
    room = bytes != 0 ? bytes & ~(size_t)31 : 4 << 20;
    if (ring == NULL) {
        ring = malloc(room);
        if (ring == NULL || !SEM_INIT(&runner.sem) || !SEM_INIT(&sender.sem)) {
            host_log("gs pipe: no room for its ring of %u KB", (unsigned)(room >> 10));
            free(ring);
            ring = NULL;
            return 0;
        }
    }
    put = 0;
    atomic_store(&sent, 0);
    atomic_store(&run, 0);
    nmarks = 0;
    atomic_store(&on, 1);
    if (!(spawn != NULL ? spawn(runner_main) : own_thread(runner_main))) {
        atomic_store(&on, 0);
        host_log("gs pipe: no thread for it");
        return 0;
    }
    return 1;
}

void gs_pipe_stop(void)
{
    if (!gs_pipe_away()) {
        return;
    }
    ((Head *)take(HEAD, STOP))->bytes = 0;
    sent_add(HEAD);
    gs_pipe_drain();
    atomic_store(&on, 0);
    host_log("gs pipe: over %u frames the game's thread waited %.1f ms a frame, the GS side's %.1f ms", nmarks,
             nmarks ? sender.waited / 1e6 / nmarks : 0.0, nmarks ? runner.waited / 1e6 / nmarks : 0.0);
}
