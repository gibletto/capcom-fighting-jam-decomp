/* SFTST: the audio-synced timer, and its debug log */
#include "cri_sfd.h"
#include "stdio.h"
#include "string.h"
#include "stddef.h"

#define SFTST_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SFTST_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SFTST_FLOOR(x) ((Float64)(Sint32)(x) > (x) ? (Sint32)(x) - 1 : (Sint32)(x))

/* the debug log: its buffer, where it writes and where it starts again when full; and the last timer calculated */
Sint32 sftst_debout_siz = 0;
Char8 *sftst_debout_buf = NULL;
SFTST_OBJ *sftst_last = NULL;
Char8 *sftst_debout_write = NULL;
Char8 *sftst_debout_round = NULL;

static void sftst_ResetHist(SFTST_OBJ *tst);
static Sint32 sftst_UpdateMovAve(SFTST_OBJ *tst, Sint32 diff);
static void sftst_ModifyHist(SFTST_OBJ *tst, Sint32 diff);
static Sint32 sftst_CalcMovAve(SFTST_OBJ *tst);
static void sftst_DebInit(void);
static void sftst_DebWrite(SFTST_OBJ *tst);

void SFTST_Create(SFTST_OBJ *tst)
{
    memset(tst, 0, sizeof(SFTST_OBJ));
    tst->tstflg = 1;
    tst->pastat = 0;
    tst->adjmode = 0;
    tst->adjflg = 1;
    tst->movave_range = 10;
    sftst_ResetHist(tst);
    tst->mt.time = 0;
    tst->mt.tunit = 1;
    tst->ht.time = 0;
    tst->ht.tunit = 1;
    tst->ot.time = 0;
    tst->ot.tunit = 1;
    tst->tolerance.time = 16683;
    tst->tolerance.tunit = 1000000;
    tst->excess.time = 200000;
    tst->excess.tunit = 1000000;
    tst->adjstart.time = 0;
    tst->adjstart.tunit = 1000000;
    tst->adjpoff.time = 0;
    tst->adjpoff.tunit = 1000000;
    tst->base_ht = -1;
    tst->base_ot = 0;
    tst->mt_max = 0;
    tst->adj_limit = 0;
    tst->adj_front = 0;
    tst->adj_rear = 0;
    tst->resethist = 0;
    tst->excesserr = 0;
    tst->movave_1st = 0;
    tst->movave_2nd = 0;
    tst->diff_l_max = 0;
    tst->diff_l_min = 0;
    tst->diff_a_max = 0;
    tst->diff_a_min = 0;
    sftst_DebInit();
}

/* forget the differences */
static void sftst_ResetHist(SFTST_OBJ *tst)
{
    memset(tst->hist, 0, sizeof(tst->hist));
    tst->hist_idx = 0;
    tst->resethist++;
}

void SFTST_SetTstFlg(SFTST_OBJ *tst, Sint32 flg)
{
    tst->tstflg = flg;
}

void SFTST_SetTolerance(SFTST_OBJ *tst, SFTST_TIME *t)
{
    tst->tolerance = *t;
}

void SFTST_SetExcessErr(SFTST_OBJ *tst, SFTST_TIME *t)
{
    tst->excess = *t;
}

void SFTST_SetAdjStart(SFTST_OBJ *tst, SFTST_TIME *t)
{
    tst->adjstart = *t;
}

void SFTST_SetAdjPoff(SFTST_OBJ *tst, SFTST_TIME *t)
{
    tst->adjpoff = *t;
}

void SFTST_SetMovaveRange(SFTST_OBJ *tst, Sint32 range)
{
    if (range > 0) {
        tst->movave_range = range;
    }
}

void SFTST_Pause(SFTST_OBJ *tst, Sint32 sw)
{
    tst->pastat = sw;
}

void SFTST_SetAdjFlg(SFTST_OBJ *tst, Sint32 flg)
{
    tst->adjflg = flg;
}

/* the out time moves by a frame of t, until it is adjusted */
void SFTST_GoNextFrame(SFTST_OBJ *tst, SFTST_TIME *t)
{
    if (tst->adjflg == 0) {
        tst->ot.time += tst->ot.tunit * t->time / t->tunit;
    }
}

/* ot: the time to show for the master time mt, given the help time ht */
void SFTST_Calc(SFTST_OBJ *tst, SFTST_TIME *mt, SFTST_TIME *ht, SFTST_TIME *ot)
{
    Sint64 et;
    Sint64 otime;
    Sint64 tol;
    Sint64 mov;
    Sint64 ex;
    Sint64 n;
    Sint64 adj;
    Sint64 lead;
    Sint32 diff;

    if (ht->tunit == 1 || tst->tstflg == 0) {
        *ot = *mt;
        return;
    }
    mt->time = SFTST_MAX(tst->mt_max, mt->time);
    if (tst->pastat == 1) {
        tst->adjmode = 0;
    } else if (tst->adjmode == 0) {
        if (mt->time > tst->mt_max) {
            /* the master time moves again: the out time starts from it, a lead ahead */
            tst->adjmode = 1;
            if (tst->base_ht == -1) {
                lead = mt->tunit * tst->adjstart.time / tst->adjstart.tunit;
            } else {
                lead = mt->tunit * tst->adjpoff.time / tst->adjpoff.tunit;
            }
            tst->base_ht = ht->time;
            tst->base_ot = mt->time + lead;
            sftst_ResetHist(tst);
        } else if (tst->adjflg == 0) {
            tst->adjmode = 1;
        }
    }
    tst->mt_max = SFTST_MAX(tst->mt_max, mt->time);
    /* the out time the help time gives */
    if (tst->base_ht != -1) {
        et = tst->base_ot + mt->tunit * (ht->time - tst->base_ht) / ht->tunit;
    } else {
        et = 0;
    }
    if (tst->adjmode == 0) {
        /* it may not pass the master time */
        if (et > tst->mt_max) {
            if (tst->adjflg != 0) {
                tst->base_ht = ht->time;
                tst->base_ot = tst->mt_max;
            } else {
                tst->base_ht = ht->time;
                tst->base_ot = tst->ot.time;
            }
            tst->adj_limit++;
        }
    } else if (tst->adjflg == 1) {
        /* a difference over excess starts again; an average over tolerance steps the out time */
        ex = mt->tunit * tst->excess.time / tst->excess.tunit;
        if ((mt->time - et >= 0 ? mt->time - et : et - mt->time) > ex) {
            tst->base_ht = ht->time;
            tst->base_ot = mt->time;
            sftst_ResetHist(tst);
            tst->excesserr++;
        } else {
            mov = sftst_UpdateMovAve(tst, mt->time - et);
            tol = mt->tunit * tst->tolerance.time / tst->tolerance.tunit;
            if ((mov >= 0 ? mov : -mov) > tol) {
                if (mov > tol) {
                    n = mov * 2 / tol - 1;
                    tst->adj_front += n;
                } else {
                    n = mov * 2 / tol + 1;
                    tst->adj_rear -= n;
                }
                adj = n * tol / 2;
                tst->base_ht = ht->time;
                tst->base_ot = et + adj;
                sftst_ModifyHist(tst, adj);
            }
        }
    }
    if (tst->base_ht != -1) {
        otime = tst->base_ot + mt->tunit * (ht->time - tst->base_ht) / ht->tunit;
    } else {
        otime = 0;
    }
    ot->time = otime;
    ot->tunit = mt->tunit;
    if (otime < tst->ot.time) {
        ot->time = tst->ot.time;
        ot->tunit = tst->ot.tunit;
    }
    tst->mt = *mt;
    tst->ht = *ht;
    tst->ot = *ot;
    diff = mt->time - ot->time;
    if (tst->adjmode == 0) {
        tst->diff_l_max = SFTST_MAX(tst->diff_l_max, diff);
        tst->diff_l_min = SFTST_MIN(tst->diff_l_min, diff);
    } else {
        tst->diff_a_max = SFTST_MAX(tst->diff_a_max, diff);
        tst->diff_a_min = SFTST_MIN(tst->diff_a_min, diff);
    }
    sftst_last = tst;
    sftst_DebWrite(tst);
}

/* add a difference; returns the new average */
static Sint32 sftst_UpdateMovAve(SFTST_OBJ *tst, Sint32 diff)
{
    Sint32 mov;

    tst->hist[tst->hist_idx++ % tst->movave_range] = diff;
    mov = sftst_CalcMovAve(tst);
    tst->movave_1st = mov;
    tst->movave_2nd = mov;
    return mov;
}

/* the out time stepped by diff: the differences move with it */
static void sftst_ModifyHist(SFTST_OBJ *tst, Sint32 diff)
{
    Sint32 i;

    for (i = 0; i < tst->movave_range; i++) {
        tst->hist[i] -= diff;
    }
    tst->movave_2nd = sftst_CalcMovAve(tst);
}

static Sint32 sftst_CalcMovAve(SFTST_OBJ *tst)
{
    Sint32 i;
    Sint32 sum;

    sum = 0;
    for (i = 0; i < tst->movave_range; i++) {
        sum += tst->hist[i];
    }
    return sum / tst->movave_range;
}

/* the debug log goes to buf, of siz bytes */
void SFDEB_InitTst(Char8 *buf, Sint32 siz)
{
    sftst_debout_buf = buf;
    sftst_debout_siz = siz;
}

/* start the log with its columns' names */
static void sftst_DebInit(void)
{
    Char8 str[] = "tst, help_time_sec, help_time_msec, help_time_64, help_time, mt_max, master_time, out_time,  mt_ot, "
                  "mtmax_ot,  diff_l_max, diff_l_min, diff_a_max, tst->diff_a_min, pastat, adjmode, resethist, "
                  "excesserr, adj_limit, adj_front, adj_rear,  movave_1st, movave_2nd,  adxt_stat \n\n";

    if (sftst_debout_buf != NULL) {
        memset(sftst_debout_buf, 0, sftst_debout_siz);
        sftst_debout_write = sftst_debout_buf;
        strcpy(sftst_debout_write, str);
        sftst_debout_write += strlen(str);
        sftst_debout_round = sftst_debout_write;
    }
}

/* log a line of tst's state, going back to the log's start before its last 1 KB */
static void sftst_DebWrite(SFTST_OBJ *tst)
{
    Char8 str[256];
    Sint32 len;

    if (sftst_debout_buf == NULL) {
        return;
    }
    len = sprintf(str,
                  "%08X, %d, %d, %08X%08X, %d, %d, %d, %d,   %d, %d,   %d, %d, %d, %d,   %d, %d,   %d, %d, %d, %d, %d,"
                  "   %d, %d,   %d \n",
                  tst, (Sint32)(tst->ht.time / tst->ht.tunit),
                  SFTST_FLOOR((Float64)tst->ht.time / (Float64)tst->ht.tunit * 1000.0 + 0.5), (Sint32)(tst->ht.time >> 32), (Sint32)tst->ht.time,
                  (Sint32)(tst->ht.time & 0x7FFFFFFF), (Sint32)tst->mt_max, (Sint32)tst->mt.time,
                  (Sint32)tst->ot.time, (Sint32)(tst->mt.time - tst->ot.time), (Sint32)(tst->mt_max - tst->ot.time),
                  tst->diff_l_max, tst->diff_l_min, tst->diff_a_max, tst->diff_a_min, tst->pastat, tst->adjmode,
                  tst->resethist, tst->excesserr, tst->adj_limit, tst->adj_front, tst->adj_rear, tst->movave_1st,
                  tst->movave_2nd, sfadxt_stat);
    strcpy(sftst_debout_write, str);
    sftst_debout_write += len;
    if (sftst_debout_write >= sftst_debout_buf + sftst_debout_siz - 1024) {
        sftst_debout_write = sftst_debout_round;
    }
}
