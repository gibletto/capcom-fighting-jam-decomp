/* work_pool.c  A job run on several threads at once (work_pool.h): Windows threads and semaphores, or POSIX ones */
#include <stdatomic.h>
#include <stdint.h>

#include "work_pool.h"

#ifdef _WIN32
#include <windows.h>
typedef HANDLE work_sem;
#define SEM_INIT(s) ((*(s) = CreateSemaphoreA(NULL, 0, 1 << 30, NULL)) != NULL)
#define SEM_WAIT(s) WaitForSingleObject(*(s), INFINITE)
#define SEM_POST(s) ReleaseSemaphore(*(s), 1, NULL)
#else
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
typedef sem_t work_sem;
#define SEM_INIT(s) (sem_init((s), 0, 0) == 0)
#define SEM_WAIT(s) while (sem_wait(s) != 0)
#define SEM_POST(s) sem_post(s)
#endif

#if defined(__i386__) || defined(__x86_64__)
#define RELAX() __builtin_ia32_pause()
#else
#define RELAX() ((void)0)
#endif

/* a helper's spins for the next job before it sleeps: some tens of microseconds */
#define SPINS 20000

static int threads = 1;
static atomic_uint gen;  /* a job's number: bumped to start one */
static atomic_int left;  /* the helpers still at it */
static atomic_int asleep[WORK_MAX];
static work_sem wake[WORK_MAX];
static void (*job)(void *arg, int id, int n);
static void *job_arg;

static void helper(int id)
{
    unsigned seen = 0;

    for (;;) {
        unsigned g;
        int spins = 0;

        while ((g = atomic_load(&gen)) == seen) {
            if (++spins < SPINS) {
                RELAX();
                continue;
            }
            atomic_store(&asleep[id], 1);
            if (atomic_load(&gen) != seen) {
                /* a job came meanwhile: if its poster took the flag, it posts, and the post is ours to take */
                if (atomic_exchange(&asleep[id], 0) == 0) {
                    SEM_WAIT(&wake[id]);
                }
            } else {
                SEM_WAIT(&wake[id]);
            }
            spins = 0;
        }
        seen = g;
        job(job_arg, id, threads);
        atomic_fetch_sub(&left, 1);
    }
}

#ifdef _WIN32
static DWORD WINAPI helper_main(LPVOID p)
{
    helper((int)(intptr_t)p);
    return 0;
}

/* the cores' processors (a core's two with SMT), in group 0 */
static DWORD_PTR core_mask[64];
static int cores;

static void find_cores(void)
{
    union {
        SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX info;
        char bytes[16384];
    } u;
    DWORD size = sizeof u;
    char *p;

    if (cores > 0 || !GetLogicalProcessorInformationEx(RelationProcessorCore, &u.info, &size)) {
        return;
    }
    for (p = u.bytes; p < u.bytes + size && cores < 64;) {
        SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *k = (SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *)p;

        if (k->Relationship == RelationProcessorCore && k->Processor.GroupMask[0].Group == 0 &&
            k->Processor.GroupMask[0].Mask != 0) {
            core_mask[cores++] = k->Processor.GroupMask[0].Mask;
        }
        p += k->Size;
    }
}

/* the cores, or failing that the processors */
static int processors(void)
{
    SYSTEM_INFO si;

    find_cores();
    if (cores > 0) {
        return cores;
    }
    GetSystemInfo(&si);
    return (int)si.dwNumberOfProcessors;
}

/* thread id kept to a core of its own: two on one core's SMT halves go at half speed each */
static void own_core(HANDLE h, int id)
{
    if (cores > 1) {
        SetThreadAffinityMask(h, core_mask[id % cores]);
    }
}

static int start_thread(int id)
{
    HANDLE h = CreateThread(NULL, 0, helper_main, (LPVOID)(intptr_t)id, 0, NULL);

    if (h == NULL) {
        return 0;
    }
    own_core(h, id);
    CloseHandle(h);
    return 1;
}
#else
static void *helper_main(void *p)
{
    helper((int)(intptr_t)p);
    return NULL;
}

static int processors(void)
{
#ifdef PSP
    return 1; /* (its second CPU, the Media Engine, runs no threads) */
#else
    long n = sysconf(_SC_NPROCESSORS_ONLN);

    return n > 0 ? (int)n : 1;
#endif
}

static void own_core(pthread_t h, int id)
{
    (void)h;
    (void)id;
}

static int start_thread(int id)
{
    pthread_t t;

    if (pthread_create(&t, NULL, helper_main, (void *)(intptr_t)id) != 0) {
        return 0;
    }
    pthread_detach(t);
    return 1;
}
#endif

int work_start(int n)
{
    int i;

    if (threads > 1) {
        return threads;
    }
#ifdef _WIN32
    find_cores();
#endif
    if (n <= 0) {
        n = processors();
        if (n > 16) {
            n = 16;
        }
    }
    if (n > WORK_MAX) {
        n = WORK_MAX;
    }
    for (i = 1; i < n; i++) {
        if (!SEM_INIT(&wake[i]) || !start_thread(i)) {
            break;
        }
    }
    threads = i;
    if (threads > 1) {
#ifdef _WIN32
        own_core(GetCurrentThread(), 0);
#else
        own_core(pthread_self(), 0);
#endif
    }
    return threads;
}

void work_run(void (*fn)(void *arg, int id, int n), void *arg)
{
    int i;

    if (threads <= 1) {
        fn(arg, 0, 1);
        return;
    }
    job = fn;
    job_arg = arg;
    atomic_store(&left, threads - 1);
    atomic_fetch_add(&gen, 1);
    for (i = 1; i < threads; i++) {
        if (atomic_exchange(&asleep[i], 0)) {
            SEM_POST(&wake[i]);
        }
    }
    fn(arg, 0, threads);
    while (atomic_load(&left) > 0) {
        RELAX();
    }
}

int work_threads(void)
{
    return threads;
}
