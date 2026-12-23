/* snd_req.c  The game's sound requests a frame at a time. The driver's voices and the streams are outside the
   state: a load leaves them playing what was heard. Each frame's requests are kept as last run (the last 64
   frames); a run of a frame matches its requests against them. One the earlier run made too is dropped (it played
   then); a new one is carried out late; one the earlier run made and this one doesn't is stopped, if it started
   something. Settings (volumes, mono) and the wave data's sends don't come here: run again they change nothing. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "adx_play.h"
#include "cse_drv.h"
#include "host.h"
#include "snd_req.h"

#define FRAMES 64
#define PER_FRAME 48

typedef struct {
    uint8_t kind, matched;
    uint16_t n;
    uint32_t undo;
    uint8_t data[SND_REQ_DATA];
} REQ;

static struct {
    unsigned v;
    int used, n;
    REQ req[PER_FRAME];
} frames[FRAMES];
static REQ run[PER_FRAME]; /* the frame now running's, in order */
static int run_n, full_said;
static FILE *log_file;
static int log_set;

static void log_frame(unsigned v, const REQ *r, int n)
{
    int i, k;

    if (!log_set) {
        const char *e = getenv("CFJ_SND_LOG");

        log_set = 1;
        if (e != NULL && *e != 0 && (log_file = fopen(e, "wb")) == NULL) {
            host_log("CFJ_SND_LOG %s: can't write it", e);
        }
    }
    if (log_file == NULL) {
        return;
    }
    for (i = 0; i < n; i++) {
        fprintf(log_file, "%u %d ", v, r[i].kind);
        for (k = 0; k < r[i].n; k++) {
            fprintf(log_file, "%02X", r[i].data[k]);
        }
        fputc('\n', log_file);
    }
}

int snd_req(int kind, const void *data, unsigned n)
{
    unsigned v = host_vsyncs;
    int i;

    if (n > SND_REQ_DATA) {
        n = SND_REQ_DATA;
    }
    if (frames[v % FRAMES].used && frames[v % FRAMES].v == v) {
        REQ *e = frames[v % FRAMES].req;

        for (i = 0; i < frames[v % FRAMES].n; i++) {
            if (!e[i].matched && e[i].kind == kind && e[i].n == n && memcmp(e[i].data, data, n) == 0) {
                e[i].matched = 1;
                if (run_n < PER_FRAME) {
                    run[run_n++] = e[i];
                }
                return 0;
            }
        }
    }
    if (run_n == PER_FRAME) {
        if (!full_said) {
            full_said = 1;
            host_log("sound: more than %d requests in frame %u, the rest not kept", PER_FRAME, v);
        }
        return 1;
    }
    memset(&run[run_n], 0, sizeof run[run_n]);
    run[run_n].kind = (uint8_t)kind;
    run[run_n].n = (uint16_t)n;
    memcpy(run[run_n].data, data, n);
    run_n++;
    return 1;
}

void snd_req_started(uint32_t undo)
{
    if (run_n > 0) {
        run[run_n - 1].undo = undo;
    }
}

void snd_req_frame(unsigned v)
{
    int i;

    if (frames[v % FRAMES].used && frames[v % FRAMES].v == v) {
        REQ *e = frames[v % FRAMES].req;

        for (i = 0; i < frames[v % FRAMES].n; i++) {
            if (!e[i].matched && e[i].undo != 0) {
                if (e[i].kind == SND_REQ_CSE) {
                    cse_drv_stop_started(e[i].undo);
                } else {
                    adx_play_stop_started(e[i].undo);
                }
            }
        }
    } else if (frames[v % FRAMES].used) {
        log_frame(frames[v % FRAMES].v, frames[v % FRAMES].req, frames[v % FRAMES].n);
    }
    for (i = 0; i < run_n; i++) {
        run[i].matched = 0;
    }
    memcpy(frames[v % FRAMES].req, run, (size_t)run_n * sizeof run[0]);
    frames[v % FRAMES].n = run_n;
    frames[v % FRAMES].v = v;
    frames[v % FRAMES].used = 1;
    run_n = 0;
}

void snd_req_reset(void)
{
    int i;

    for (i = 0; i < FRAMES; i++) {
        frames[i].used = 0;
    }
    run_n = 0;
}

void snd_req_end(void)
{
    unsigned lo = ~0u;
    int i, k;

    for (i = 0; i < FRAMES; i++) {
        if (frames[i].used && frames[i].v < lo) {
            lo = frames[i].v;
        }
    }
    for (k = 0; k < FRAMES && lo != ~0u; k++) {
        i = (int)((lo + (unsigned)k) % FRAMES);
        if (frames[i].used && frames[i].v == lo + (unsigned)k) {
            log_frame(frames[i].v, frames[i].req, frames[i].n);
            frames[i].used = 0;
        }
    }
    if (log_file != NULL) {
        fclose(log_file);
        log_file = NULL;
    }
}
