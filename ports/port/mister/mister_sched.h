/* mister_sched.h  The MiSTer's threads placed (mister_sched.c) */
#ifndef MISTER_SCHED_H
#define MISTER_SCHED_H

/* the calling thread made SCHED_FIFO at priority (the environment's NAME instead when set: a test's; 0 for none),
   the threads it starts later ordinary ones; the priority set, or 0 (what: the thread's name for the log) */
int mister_fifo(const char *name, int priority, const char *what);
/* the calling thread kept on CPU cpu (its threads started later too); 1 when done */
int mister_on_cpu(int cpu);

#endif
