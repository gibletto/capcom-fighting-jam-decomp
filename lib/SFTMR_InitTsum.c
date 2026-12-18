/* CRI SFD's sums of times, which the decoders keep of how long each step took. */
#include "cri_sfd.h"

void SFTMR_InitTsum(SFTMR_TSUM *tsum)
{
    tsum->sum = 0;
    tsum->min = 0x7FFFFFFFFFFFFFFF;
    tsum->max = 0;
    tsum->count = 0;
}

void SFTMR_AddTsum(SFTMR_TSUM *tsum, Sint64 time)
{
    tsum->sum += time;
    tsum->min = (time < tsum->min) ? time : tsum->min;
    tsum->max = (time > tsum->max) ? time : tsum->max;
    tsum->count++;
}
