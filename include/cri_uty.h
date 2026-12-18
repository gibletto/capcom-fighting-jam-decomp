/* CRI UTY: the memory fills, copies and arithmetic CRI's middleware shares. */
#ifndef CRI_UTY_H
#define CRI_UTY_H

#include "cri_xpt.h"

void UTY_MemsetDword(void *dst, Uint32 val, Uint32 nword);
void UTY_MemcpyDword(void *dst, const void *src, Uint32 nword);
void UTY_MemsetByte(void *dst, Sint8 val, Uint32 nbyte);
void UTY_MemcpyByte(void *dst, const void *src, Uint32 nbyte);
Sint32 UTY_MulAbDivC(Sint32 a, Sint32 b, Sint32 c);
Sint32 UTY_MulDiv(Sint32 a, Sint32 b, Sint32 c); /* a * b / c */
Sint32 UTY_MulDivRound(Sint32 a, Sint32 b, Sint32 c); /* rounded */
Sint32 UTY_CmpTime(Sint32 time1, Sint32 tunit1, Sint32 time2, Sint32 tunit2); /* time1 / tunit1 <= time2 / tunit2 */

/* a timer's count: the total, and the 16-bit count it last read */
typedef struct {
    Sint64 total;
    Uint16 last;
} UTYTMR;

/* a sum of times, with the shortest and the longest */
typedef struct {
    Sint64 sum;
    Sint64 min;
    Sint64 max;
    Sint32 count;
} UTY_TSUM;

void UTY_InitTmr(Sint32 ch);
void UTY_FinishTmr(void);
Sint64 UTY_GetTmr(void);
void UTY_SetTmrUnit(Sint64 unit);
Sint64 UTY_GetTmrUnit(void);
Sint64 UTY_TmrToUsec(Sint64 t);
Sint64 UTY_TmrToMsec(Sint64 t);
Sint64 UTY_TmrToSec(Sint64 t);
void UTY_InitTsum(UTY_TSUM *tsum);
void UTY_AddTsum(UTY_TSUM *tsum, Sint64 time);

#endif
