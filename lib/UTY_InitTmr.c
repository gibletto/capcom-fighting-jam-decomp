/* CRI UTY's timer: a 64-bit count from one of the EE's 16-bit timers, and sums of times */
#include "cri_uty.h"

#define UTYTMR_MODE 0x82 /* bus clock / 256, counting */
#define UTYTMR_MODE_MASK 0xC7
#define UTYTMR_FLAGS 0xC00 /* the compare and overflow flags, which a write of 1 clears */

Sint64 utytmr_unit = 0;
volatile Sint32 utytmr_init_cnt = 0;
Uint32 utytmr_t_mode_save = 0;

/* the timers' mode and count registers */
volatile Uint32 *const utytmr_t_mode[4] = {
    (volatile Uint32 *)0x10000010,
    (volatile Uint32 *)0x10000810,
    (volatile Uint32 *)0x10001010,
    (volatile Uint32 *)0x10001810,
};
volatile Uint32 *const utytmr_t_count[4] = {
    (volatile Uint32 *)0x10000000,
    (volatile Uint32 *)0x10000800,
    (volatile Uint32 *)0x10001000,
    (volatile Uint32 *)0x10001800,
};

/* the timer used, -1 for none; its count so far and the count it last read; a copy kept while a read is under way */
static Sint32 utytmr_ch;
static volatile UTYTMR utytmr_tmr;
static volatile UTYTMR utytmr_bak;
static volatile UTYTMR *volatile utytmr_cur;
static volatile Sint32 utytmr_nest;

void UTY_InitTmr(Sint32 ch)
{
    utytmr_init_cnt++;
    if (utytmr_init_cnt >= 2 && utytmr_ch == ch) {
        return;
    }
    utytmr_ch = ch;
    if (ch == -1) {
        utytmr_unit = 1;
        return;
    }
    utytmr_unit = 576000;
    utytmr_t_mode_save = *utytmr_t_mode[ch];
    if ((utytmr_t_mode_save & UTYTMR_MODE_MASK) != UTYTMR_MODE) {
        *utytmr_t_count[ch] = 0;
        *utytmr_t_mode[ch] = UTYTMR_MODE;
    }
    utytmr_tmr.last = *utytmr_t_count[ch];
    utytmr_tmr.total = 0;
    utytmr_bak = utytmr_tmr;
    utytmr_cur = &utytmr_tmr;
    utytmr_nest = 0;
}

/* the last one out gives the timer its mode back */
void UTY_FinishTmr(void)
{
    utytmr_init_cnt--;
    if (utytmr_init_cnt == 0 && utytmr_ch != -1 && (utytmr_t_mode_save & UTYTMR_MODE_MASK) != UTYTMR_MODE) {
        *utytmr_t_mode[utytmr_ch] = utytmr_t_mode_save ^ UTYTMR_FLAGS;
    }
    if (utytmr_init_cnt < 0) {
        utytmr_init_cnt = 0;
    }
}

/* the count, which goes on past the timer's 16 bits. A read that interrupts another doesn't update it. */
Sint64 UTY_GetTmr(void)
{
    Uint32 cnt;
    Sint64 t;

    if (utytmr_init_cnt <= 0 || utytmr_ch == -1) {
        return 0;
    }
    utytmr_nest++;
    if (utytmr_nest == 1) {
        utytmr_bak = utytmr_tmr;
        utytmr_cur = &utytmr_bak;
        cnt = *utytmr_t_count[utytmr_ch] & 0xFFFF;
        if (cnt < utytmr_tmr.last) {
            utytmr_tmr.total += 0x10000;
        }
        utytmr_tmr.last = cnt;
        t = cnt + utytmr_tmr.total;
        utytmr_cur = &utytmr_tmr;
    } else {
        cnt = *utytmr_t_count[utytmr_ch] & 0xFFFF;
        t = cnt + utytmr_cur->total;
        if (cnt < utytmr_cur->last) {
            t += 0x10000;
        }
    }
    utytmr_nest--;
    return t;
}

void UTY_SetTmrUnit(Sint64 unit)
{
    utytmr_unit = unit;
}

Sint64 UTY_GetTmrUnit(void)
{
    return utytmr_unit;
}

Sint64 UTY_TmrToUsec(Sint64 t)
{
    return t * 1000000 / utytmr_unit;
}

Sint64 UTY_TmrToMsec(Sint64 t)
{
    return t * 1000 / utytmr_unit;
}

Sint64 UTY_TmrToSec(Sint64 t)
{
    return t / utytmr_unit;
}

void UTY_InitTsum(UTY_TSUM *tsum)
{
    tsum->sum = 0;
    tsum->min = 0x7FFFFFFFFFFFFFFF;
    tsum->max = 0;
    tsum->count = 0;
}

void UTY_AddTsum(UTY_TSUM *tsum, Sint64 time)
{
    tsum->sum += time;
    tsum->min = (time < tsum->min) ? time : tsum->min;
    tsum->max = (time > tsum->max) ? time : tsum->max;
    tsum->count++;
}
