/* mister_sched.c  The MiSTer's threads placed: the game's thread alone on the first CPU at a real-time priority, so
   no ordinary task takes that CPU from it while it runs (the kernel's real-time limit still leaves others 5%); the
   sound's at a lower real-time priority on the second, beside the driver's thread and the wrapper. */
#define _GNU_SOURCE /* sched_setaffinity, SCHED_RESET_ON_FORK */

#include <errno.h>
#include <sched.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "mister_sched.h"

int mister_fifo(const char *name, int priority, const char *what)
{
    const char *s = getenv(name);
    struct sched_param sp;

    if (s != NULL && *s) {
        priority = atoi(s);
    }
    if (priority <= 0) {
        return 0;
    }
    memset(&sp, 0, sizeof sp);
    sp.sched_priority = priority;
    /* (reset on fork: a thread this one starts later runs as an ordinary one) */
    if (sched_setscheduler(0, SCHED_FIFO | SCHED_RESET_ON_FORK, &sp) != 0) {
        host_log("sched: %s not made real-time: %s", what, strerror(errno));
        return 0;
    }
    return priority;
}

int mister_on_cpu(int cpu)
{
    cpu_set_t set;

    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    return sched_setaffinity(0, sizeof set, &set) == 0;
}
