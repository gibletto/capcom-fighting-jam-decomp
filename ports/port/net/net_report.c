/*
 * net_report.c  Notes each round of a netplay session as the game decides it, and a finished match as one line of whole
 * numbers (the server's PROTOCOL.md lists them). A frame played on a guess can be taken back, so a frame is only read
 * once it's too old for that: both sides then read the same frames, and write the same line.
 */

#include <stdio.h>
#include <string.h>

#include "net_report.h"

enum { KEPT = 32, SURE = 20, ROUNDS = 9, WAITING = 4, FORMAT = 1 };     /* SURE: past the longest prediction window, 16 */

typedef struct {
    int who[2], winner, end, finish, time, life[2], combo[2];
} ROUND;

static HOST_FIGHT kept[KEPT];
static unsigned next;           /* the next frame to read */
static HOST_FIGHT last;         /* the frame read before it */
static ROUND rounds[ROUNDS];
static int nrounds;             /* -1: this match wasn't seen from its first round */
static unsigned frames;         /* the match's, while its rounds were played */
static int combo[2], finish[2]; /* this round's so far */
static char done[WAITING][REPORT_TEXT];
static int ndone;

void net_report_begin(void) {
    memset(&last, 0, sizeof last);
    next = frames = 0;
    ndone = 0;
    nrounds = -1;
}

static int within(int v, int most) {
    return v < 0 ? 0 : v > most ? most : v;
}

/* the life left: 0 only once beaten, as a fighter can win on less than 1% */
static int percent(const HOST_FIGHTER* p) {
    int n = p->vital_max > 0 ? p->vital * 100 / p->vital_max : 0;
    return p->vital < 0 ? 0 : n < 1 ? 1 : within(n, 100);
}

static void put(char* to, int* at, int v) {
    if (*at < REPORT_TEXT - 12) {
        *at += snprintf(to + *at, (size_t)(REPORT_TEXT - *at), *at > 0 ? " %d" : "%d", v);
    }
}

/* the match's line: won is the sides that won it, a bit each */
static void finished(const HOST_FIGHT* f, int won) {
    char* to = done[ndone];
    int at = 0, i, k;
    if (ndone == WAITING) {
        return;
    }
    put(to, &at, FORMAT);
    put(to, &at, won == 1 ? 0 : won == 2 ? 1 : 2);
    put(to, &at, (int)(frames / 60) > 0 ? within((int)(frames / 60), 7200) : 1);
    put(to, &at, f->rounds_each != 0);
    for (i = 0; i < 2; i++) {
        const HOST_FIGHTER* p = &f->pl[i];
        put(to, &at, p->team_n);
        for (k = 0; k < p->team_n; k++) {
            put(to, &at, p->team[k]);
        }
    }
    put(to, &at, nrounds);
    for (i = 0; i < nrounds; i++) {
        const ROUND* r = &rounds[i];
        const int v[] = { r->who[0], r->who[1], r->winner, r->end, r->finish, r->time, r->life[0], r->life[1], r->combo[0], r->combo[1] };
        for (k = 0; k < (int)(sizeof v / sizeof v[0]); k++) {
            put(to, &at, v[k]);
        }
    }
    ndone++;
    host_log("netplay: a finished match: %s", to);
}

/* a frame nothing can take back */
static void sure(const HOST_FIGHT* f) {
    int people = f->versus && !f->pl[0].cpu && !f->pl[1].cpu, i;
    if (people && f->round_no == 0 && !f->decided && (last.decided || !last.versus || nrounds < 0)) {
        nrounds = 0, frames = 0;
    }
    if (!f->decided && (last.decided || !last.versus || f->round_no != last.round_no)) {
        combo[0] = combo[1] = 0, finish[0] = finish[1] = 0;
    }
    for (i = 0; i < 2; i++) {
        combo[i] = f->pl[i].combo > combo[i] ? f->pl[i].combo : combo[i];
        finish[i] = f->pl[i].finish >= 0 ? f->pl[i].finish : finish[i];
    }
    frames += people && !f->decided;
    if (people && f->decided && !last.decided && nrounds >= 0) {
        if (f->round_no != nrounds || nrounds == ROUNDS) {
            nrounds = -1;
        } else {
            ROUND* r = &rounds[nrounds++];
            r->winner = f->winner == 0 || f->winner == 1 ? f->winner : 2;
            for (i = 0; i < 2; i++) {
                r->who[i] = f->pl[i].order;
                r->life[i] = percent(&f->pl[i]);
                r->combo[i] = within(combo[i], 255);
            }
            r->end = within(f->end, 3);
            r->finish = r->end == 0 && r->winner < 2 ? within(finish[r->winner], 5) : 0;
            r->time = within(f->round_time, 99);
            if (f->won != 0) {
                finished(f, f->won);
                nrounds = -1;
            }
        }
    }
    last = *f;
}

void net_report_frame(unsigned frame, const HOST_FIGHT* f) {
    kept[frame % KEPT] = *f;
    for (; frame >= SURE && next <= frame - SURE; next++) {
        sure(&kept[next % KEPT]);
    }
}

int net_report_take(char text[REPORT_TEXT]) {
    if (ndone == 0) {
        return 0;
    }
    memcpy(text, done[0], REPORT_TEXT);
    memmove(done[0], done[1], (size_t)(--ndone) * sizeof done[0]);
    return 1;
}
