/*
 * mister_frames.c  A test's frame record (CFJ_FRAMES=FILE, the device gate's): a row a frame kept in memory and
 * written at the end, so the record costs the game's thread no writes while it runs. A row is the frame from the
 * end of the one before to the end of its present:
 *
 *   vsync     the game's vsyncs at the end (one frame of the game a row while it plays; the same while paused)
 *   frame_us  the whole row's time, end to end
 *   game_us   host_frame and the sound's frame
 *   shown_us  the picture drawn, presented and swapped
 *   cpu_us    the game's thread's CPU time over the row (the rest of frame_us: waits, and time off the CPU)
 *   ivcsw     the times the game's thread was put off its CPU while it could run (involuntary switches)
 *   vcsw      the times it waited of its own accord (the swap, a lock)
 *   minflt    page faults without a read, majflt with one
 *   pads      the wrapper's pad turns over the row (- without its count)
 *   logs      the log's lines written in the row (each one a write to the card)
 *   up, up_kb the driver's texture uploads over the row and their KB (its counts as it made them: the driver's thread
 *             runs behind the game's), - where it doesn't count them
 *   swaps     the program's swaps so far: the same as the row before where the picture was left up, else the number
 *             of the driver's frame that shows the row's picture (its frame log's row, PND_FRAMELOG)
 *   drv       the frames the driver had finished at the row's end (pnd_gl_get_stats), - where it doesn't say
 */

#define _GNU_SOURCE /* RUSAGE_THREAD */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "gpu_gl1.h"
#include "host.h"
#include "mister_frames.h"

typedef struct {
    uint32_t vsync, frame_us, game_us, shown_us, cpu_us, pads, up_kb, swaps, drv;
    uint16_t ivcsw, vcsw, minflt, majflt, logs, up;
} Row;

static Row *rows;
static size_t rows_used, rows_room;
static const char *path;
static uint64_t last_end, last_cpu;
static struct rusage last_ru;
static uint32_t last_pads, last_logs;
static int counted; /* the driver counts its uploads (and its frames) */
static uint64_t last_up, last_up_bytes;

static uint64_t thread_cpu_ns(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}

static uint16_t step16(long now, long before)
{
    return (uint16_t)(now - before > 0xFFFF ? 0xFFFF : now - before);
}

void mister_frames_open(uint64_t now, uint32_t pads)
{
    const char *s = getenv("CFJ_FRAMES"), *m = getenv("CFJ_FRAMES_MAX");

    if (s == NULL || *s == 0) {
        return;
    }
    rows_room = m != NULL && atoi(m) > 0 ? (size_t)atoi(m) : 108000; /* (30 minutes at 60, 3.5 MB) */
    rows = malloc(rows_room * sizeof *rows);
    if (rows == NULL) {
        host_log("frames: no room for %u rows", (unsigned)rows_room);
        return;
    }
    path = s;
    last_end = now;
    last_cpu = thread_cpu_ns();
    getrusage(RUSAGE_THREAD, &last_ru);
    last_pads = pads;
    last_logs = host_log_lines;
    counted = gpu_gl1_driver_uploads(&last_up, &last_up_bytes);
}

void mister_frames_row(uint64_t start, uint64_t game_end, uint64_t end, uint32_t pads, uint32_t swaps)
{
    struct rusage ru;
    uint64_t cpu, up = 0, up_bytes = 0;
    Row *r;

    if (rows == NULL || rows_used == rows_room) {
        return;
    }
    cpu = thread_cpu_ns();
    getrusage(RUSAGE_THREAD, &ru);
    r = &rows[rows_used++];
    r->vsync = host_vsyncs;
    r->frame_us = (uint32_t)((end - last_end) / 1000);
    r->game_us = (uint32_t)((game_end - start) / 1000);
    r->shown_us = (uint32_t)((end - game_end) / 1000);
    r->cpu_us = (uint32_t)((cpu - last_cpu) / 1000);
    r->ivcsw = step16(ru.ru_nivcsw, last_ru.ru_nivcsw);
    r->vcsw = step16(ru.ru_nvcsw, last_ru.ru_nvcsw);
    r->minflt = step16(ru.ru_minflt, last_ru.ru_minflt);
    r->majflt = step16(ru.ru_majflt, last_ru.ru_majflt);
    r->pads = pads == MISTER_FRAMES_NO_PADS ? MISTER_FRAMES_NO_PADS : pads - last_pads;
    r->logs = step16((long)host_log_lines, (long)last_logs);
    r->swaps = swaps;
    if (!counted || !gpu_gl1_driver_frames(&r->drv)) {
        r->drv = 0;
    }
    if (counted && gpu_gl1_driver_uploads(&up, &up_bytes)) {
        r->up = step16((long)(up - last_up), 0);
        r->up_kb = (uint32_t)((up_bytes - last_up_bytes) >> 10);
        last_up = up;
        last_up_bytes = up_bytes;
    }
    last_end = end;
    last_cpu = cpu;
    last_ru = ru;
    last_pads = pads;
    last_logs = host_log_lines;
}

void mister_frames_close(void)
{
    FILE *f;
    size_t i;

    if (rows == NULL) {
        return;
    }
    f = fopen(path, "w");
    if (f == NULL) {
        host_log("frames: can't write %s", path);
    } else {
        fprintf(f, "vsync,frame_us,game_us,shown_us,cpu_us,ivcsw,vcsw,minflt,majflt,pads,logs,up,up_kb,swaps,drv\n");
        for (i = 0; i < rows_used; i++) {
            const Row *r = &rows[i];

            fprintf(f, "%u,%u,%u,%u,%u,%u,%u,%u,%u,", r->vsync, r->frame_us, r->game_us, r->shown_us, r->cpu_us,
                    r->ivcsw, r->vcsw, r->minflt, r->majflt);
            if (r->pads == MISTER_FRAMES_NO_PADS) {
                fprintf(f, "-,%u,", r->logs);
            } else {
                fprintf(f, "%u,%u,", r->pads, r->logs);
            }
            if (counted) {
                fprintf(f, "%u,%u,%u,%u\n", r->up, r->up_kb, r->swaps, r->drv);
            } else {
                fprintf(f, "-,-,%u,-\n", r->swaps);
            }
        }
        fclose(f);
        host_log("frames: %u rows in %s%s", (unsigned)rows_used, path, rows_used == rows_room ? " (full)" : "");
    }
    free(rows);
    rows = NULL;
}
