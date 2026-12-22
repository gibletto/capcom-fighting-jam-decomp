/* mister_hold.c  The disc's game data read into memory while the game starts and plays (files.c's disc_hold), by a
   thread of low priority on the second CPU: the select and versus screens' loads are then copies, where reading a
   fighter from a CHD on the game's thread took up to 120 ms a file. Only with memory to spare. */
#define _GNU_SOURCE /* pthread_setname_np, gettid's syscall */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "host.h"
#include "mister_hold.h"
#include "mister_sched.h"

/* left for the game, its driver and netplay's saves (KB) */
#define SPARE_KB (160u << 10)

static unsigned free_kb(void)
{
    FILE *f = fopen("/proc/meminfo", "r");
    char line[128];
    unsigned kb = 0;

    if (f == NULL) {
        return 0;
    }
    while (fgets(line, sizeof line, f) != NULL && sscanf(line, "MemAvailable: %u kB", &kb) != 1) {
    }
    fclose(f);
    return kb;
}

static void *reader(void *arg)
{
    uint64_t t = host_clock_ns();
    uint32_t steps;

    (void)arg;
    mister_on_cpu(1);
    setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
    steps = disc_hold_run();
    host_log("disc: %u KB of the game's data in memory after %.1f s", steps * 128, (host_clock_ns() - t) / 1e9);
    return NULL;
}

void mister_hold_start(void)
{
    const char *s = getenv("CFJ_HOLD"); /* (a test's: 0 for none) */
    unsigned kb = free_kb();
    uint32_t size;
    pthread_t t;
    int h;

    if ((s != NULL && atoi(s) == 0) || (h = disc_open("AFS_DATA.AFS")) < 0) {
        return;
    }
    size = disc_size(h) >> 10;
    disc_close(h);
    if (kb < size + SPARE_KB) {
        host_log("disc: %u KB of memory free, the game's data (%u KB) not kept there", kb, size);
        return;
    }
    if (disc_hold("AFS_DATA.AFS") && pthread_create(&t, NULL, reader, NULL) == 0) {
        pthread_setname_np(t, "cfj-disc");
        pthread_detach(t);
    }
}
