/* work_pool.h  A job run on several threads at once: the caller and helper threads each run it with their number,
   and the caller waits for all of them. The helpers spin a little after a job, for the next one, then sleep. */
#ifndef WORK_POOL_H
#define WORK_POOL_H

/* starts helper threads so that jobs run on n threads (the caller's among them; at most WORK_MAX); n <= 0 takes
   the machine's cores, up to 16. On Windows each thread, the caller's too, is kept to a core of its own. Returns
   how many threads a job runs on (1 if no helpers could start) */
#ifdef PSP
#define WORK_MAX 1 /* (one core) */
#else
#define WORK_MAX 32
#endif
int work_start(int n);

/* runs fn(arg, id, n) on every thread, the caller as id 0, and returns when all are done */
void work_run(void (*fn)(void *arg, int id, int n), void *arg);

/* the number of threads a job runs on (1 before work_start) */
int work_threads(void);

#endif
