/* mister_log.c  The MiSTer's log written on a thread of its own on the second CPU. The card is mounted to write at
   once, so a line written there can hold its writer several ms; the game's thread only copies its lines in, and
   this thread writes them to stderr and the log's file. Any thread may log: a line is copied in under the lock.
   Lines that don't fit while it is behind are counted and said. Everything copied in is written before the program
   ends (atexit). */
#define _GNU_SOURCE /* pthread_setname_np */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "mister_log.h"
#include "mister_sched.h"

#define ROOM (256 * 1024) /* a side of the two: one filled while the other is written */

static char sides[2][ROOM];
static size_t used;    /* in sides[filling] */
static int filling;
static unsigned lost;  /* lines that didn't fit */
static int stopping, started;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t more = PTHREAD_COND_INITIALIZER;
static pthread_t writer_thread;

static void put(const char *line, size_t n)
{
    pthread_mutex_lock(&lock);
    if (used + n <= ROOM) {
        memcpy(sides[filling] + used, line, n);
        used += n;
        pthread_cond_signal(&more);
    } else {
        lost++;
    }
    pthread_mutex_unlock(&lock);
}

static void *writer(void *arg)
{
    (void)arg;
    pthread_setname_np(pthread_self(), "cfj-log");
    mister_on_cpu(1);
    pthread_mutex_lock(&lock);
    for (;;) {
        const char *text;
        size_t n;
        unsigned dropped;
        FILE *f;

        while (used == 0 && !stopping) {
            pthread_cond_wait(&more, &lock);
        }
        if (used == 0) {
            break;
        }
        text = sides[filling];
        n = used;
        dropped = lost;
        filling ^= 1;
        used = 0;
        lost = 0;
        pthread_mutex_unlock(&lock);
        fwrite(text, 1, n, stderr);
        f = host_log_file();
        if (f != NULL) {
            fwrite(text, 1, n, f);
            if (dropped != 0) {
                fprintf(f, "log: %u lines lost, written faster than the card took them\n", dropped);
            }
            fflush(f);
        }
        pthread_mutex_lock(&lock);
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}

void mister_log_start(void)
{
    if (started || pthread_create(&writer_thread, NULL, writer, NULL) != 0) {
        return;
    }
    started = 1;
    host_log_out = put;
    atexit(mister_log_stop);
}

void mister_log_stop(void)
{
    if (!started) {
        return;
    }
    started = 0;
    host_log_out = NULL; /* (lines from here on are written where they're logged) */
    pthread_mutex_lock(&lock);
    stopping = 1;
    pthread_cond_signal(&more);
    pthread_mutex_unlock(&lock);
    pthread_join(writer_thread, NULL);
}
