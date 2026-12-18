/* CRI PL2ENC: Dolby Pro Logic II encoding. A mono sample goes to the front pair by its x and y; what it sends to the
   back is phase-shifted into both sides through a short delay, so that a decoder can steer it to the surrounds. */
#include "cri_pl2enc.h"
#include "cri_svm.h"
#include "stddef.h"
#include "string.h"

/* the back signal's mix into each side: 4096 cos and sin of about 29.4 degrees */
#define PL2ENC_K_A 0xDEF
#define PL2ENC_K_B 0x7D6
#define PL2ENC_ABS(a) ((a) < 0 ? -(a) : (a))
void pl2enc_SetCbErr(PL2ENC_ERRFN func, void *obj);
void pl2enc_call_err(Char8 *msg);
void pl2enc_Init(void *prm);
void pl2enc_Finish(void *prm);
PL2ENC pl2enc_Create(void *work, Sint32 wksize);
void pl2enc_Destroy(PL2ENC pl2);
void pl2enc_Reset(PL2ENC pl2);
void pl2enc_Encode(PL2ENC pl2, Sint16 smpl, Sint16 *l, Sint16 *r);
void pl2enc_Encode32(PL2ENC pl2, Sint16 *smpl, Sint16 *l, Sint16 *r);
void pl2enc_SetPos(PL2ENC pl2, Sint32 x, Sint32 y);
void pl2enc_SetFrequency(PL2ENC pl2, Sint32 sfreq);

volatile Char8 pl2enc_build[] = "\nPL2ENC Ver.1.00 Build:Sep 18 2003 09:59:49\n";
Sint32 pl2enc_init_count = 0;
PL2ENC_ERRFN pl2enc_err_func = NULL;
void *pl2enc_err_obj = NULL;

/* 4096 cos(i pi / 508): a side's gain for a position i steps from it */
const Sint32 pl2enc_gain_tbl[256] = {
    4096, 4096, 4096, 4095, 4095, 4094, 4093, 4092, 4091, 4090, 4088, 4087, 4085, 4083, 4081, 4078,
    4076, 4073, 4071, 4068, 4065, 4062, 4058, 4055, 4051, 4047, 4043, 4039, 4035, 4030, 4026, 4021,
    4016, 4011, 4006, 4000, 3995, 3989, 3983, 3977, 3971, 3965, 3959, 3952, 3945, 3938, 3931, 3924,
    3917, 3909, 3902, 3894, 3886, 3878, 3870, 3861, 3853, 3844, 3835, 3826, 3817, 3808, 3799, 3789,
    3779, 3770, 3760, 3749, 3739, 3729, 3718, 3707, 3697, 3686, 3675, 3663, 3652, 3640, 3629, 3617,
    3605, 3593, 3581, 3568, 3556, 3543, 3530, 3517, 3504, 3491, 3478, 3464, 3451, 3437, 3423, 3409,
    3395, 3381, 3367, 3352, 3337, 3323, 3308, 3293, 3278, 3262, 3247, 3232, 3216, 3200, 3184, 3168,
    3152, 3136, 3120, 3103, 3086, 3070, 3053, 3036, 3019, 3002, 2984, 2967, 2950, 2932, 2914, 2896,
    2878, 2860, 2842, 2824, 2805, 2787, 2768, 2750, 2731, 2712, 2693, 2674, 2654, 2635, 2616, 2596,
    2576, 2557, 2537, 2517, 2497, 2477, 2456, 2436, 2416, 2395, 2375, 2354, 2333, 2312, 2291, 2270,
    2249, 2228, 2207, 2185, 2164, 2142, 2121, 2099, 2077, 2055, 2033, 2011, 1989, 1967, 1945, 1922,
    1900, 1878, 1855, 1832, 1810, 1787, 1764, 1741, 1718, 1695, 1672, 1649, 1626, 1603, 1579, 1556,
    1532, 1509, 1485, 1462, 1438, 1414, 1390, 1366, 1343, 1319, 1295, 1271, 1246, 1222, 1198, 1174,
    1150, 1125, 1101, 1076, 1052, 1027, 1003, 978, 954, 929, 904, 880, 855, 830, 805, 780,
    756, 731, 706, 681, 656, 631, 606, 581, 556, 530, 505, 480, 455, 430, 405, 379,
    354, 329, 304, 278, 253, 228, 203, 177, 152, 127, 101, 76, 51, 25, 0, -1,
};

void PL2ENC_Lock(void)
{
    SVM_Lock();
}

void PL2ENC_Unlock(void)
{
    SVM_Unlock();
}

void PL2ENC_SetCbErr(PL2ENC_ERRFN func, void *obj)
{
    PL2ENC_Lock();
    pl2enc_SetCbErr(func, obj);
    PL2ENC_Unlock();
}

void pl2enc_SetCbErr(PL2ENC_ERRFN func, void *obj)
{
    pl2enc_err_func = func;
    pl2enc_err_obj = obj;
}

void pl2enc_call_err(Char8 *msg)
{
    if (pl2enc_err_func != NULL) {
        pl2enc_err_func(pl2enc_err_obj, msg);
    }
}

void PL2ENC_Init(void *prm)
{
    PL2ENC_Lock();
    pl2enc_Init(prm);
    PL2ENC_Unlock();
}

void pl2enc_Init(void *prm)
{
    /* reads the version, so that it is linked */
    pl2enc_build;
    pl2enc_init_count++;
}

void PL2ENC_Finish(void *prm)
{
    PL2ENC_Lock();
    pl2enc_Finish(prm);
    PL2ENC_Unlock();
}

void pl2enc_Finish(void *prm)
{
    pl2enc_init_count--;
}

PL2ENC PL2ENC_Create(void *work, Sint32 wksize)
{
    PL2ENC pl2;

    PL2ENC_Lock();
    pl2 = pl2enc_Create(work, wksize);
    PL2ENC_Unlock();
    return pl2;
}

/* the handle at the start of work, the delay lines after it */
PL2ENC pl2enc_Create(void *work, Sint32 wksize)
{
    PL2ENC pl2;
    Uint32 adr;

    /* reads the version, so that it is linked */
    pl2enc_build;
    if (work == NULL) {
        pl2enc_call_err("E03090101 : NULL pointer is specified.");
        return NULL;
    }
    if (wksize < PL2ENC_MIN_WKSIZE) {
        pl2enc_call_err("E03090102 : Work size is too short.");
        return NULL;
    }
    adr = (Uint32)work;
    if ((Uint32)work & 3) {
        adr = (Uint32)work - ((Uint32)work & 3) + 4;
    }
    pl2 = (PL2ENC)adr;
    memset(pl2, 0, sizeof(PL2ENC_OBJ));
    adr += sizeof(PL2ENC_OBJ);
    pl2->work = work;
    pl2->wksize = wksize;
    if (adr & 3) {
        adr = adr - (adr & 3) + 4;
    }
    pl2->dly_l = (Sint32 *)adr;
    pl2->dly_r = (Sint32 *)adr + PL2ENC_DLY_LEN;
    pl2enc_Reset(pl2);
    if (adr + PL2ENC_DLY_LEN * 2 * sizeof(Sint32) > (Uint32)work + wksize) {
        pl2enc_call_err("E03091001 : Work size is too short.");
        return NULL;
    }
    return pl2;
}

void PL2ENC_Destroy(PL2ENC pl2)
{
    PL2ENC_Lock();
    pl2enc_Destroy(pl2);
    PL2ENC_Unlock();
}

void pl2enc_Destroy(PL2ENC pl2)
{
    memset(pl2, 0, sizeof(PL2ENC_OBJ));
}

void PL2ENC_Reset(PL2ENC pl2)
{
    PL2ENC_Lock();
    pl2enc_Reset(pl2);
    PL2ENC_Unlock();
}

void pl2enc_Reset(PL2ENC pl2)
{
    Sint32 i;

    for (i = 0; i < PL2ENC_DLY_LEN; i++) {
        pl2->dly_l[i] = 0;
        pl2->dly_r[i] = 0;
    }
    pl2->dlypos = 0;
    pl2->dlylen = 64;
}

void PL2ENC_Encode(PL2ENC pl2, Sint16 smpl, Sint16 *l, Sint16 *r)
{
    PL2ENC_Lock();
    pl2enc_Encode(pl2, smpl, l, r);
    PL2ENC_Unlock();
}

/* One sample to the two outputs: its front gains plus the back signal from dlylen samples ago, clipped; then
   this sample's back signal goes into the delay lines, mixed into each side */
void pl2enc_Encode(PL2ENC pl2, Sint16 smpl, Sint16 *l, Sint16 *r)
{
    Sint32 sl;
    Sint32 sr;
    Sint32 bl;
    Sint32 br;
    Sint32 ol;
    Sint32 or;

    sl = (smpl * pl2enc_gain_tbl[pl2->gain_l]) >> 12;
    sr = (smpl * pl2enc_gain_tbl[pl2->gain_r]) >> 12;
    bl = (sl * pl2enc_gain_tbl[pl2->gain_s]) >> 12;
    br = (sr * pl2enc_gain_tbl[pl2->gain_s]) >> 12;
    ol = ((sl * pl2enc_gain_tbl[pl2->gain_f]) >> 12) + pl2->dly_l[pl2->dlypos];
    or = ((sr * pl2enc_gain_tbl[pl2->gain_f]) >> 12) + pl2->dly_r[pl2->dlypos];
    if (ol > 0x7FFF) {
        ol = 0x7FFF;
    } else if (ol < -0x8000) {
        ol = -0x8000;
    }
    if (or > 0x7FFF) {
        or = 0x7FFF;
    } else if (or < -0x8000) {
        or = -0x8000;
    }
    *l = ol;
    *r = or;
    pl2->dly_l[pl2->dlypos] = (bl * -PL2ENC_K_A + br * -PL2ENC_K_B) >> 12;
    pl2->dly_r[pl2->dlypos] = (br * PL2ENC_K_A + bl * PL2ENC_K_B) >> 12;
    if (++pl2->dlypos >= pl2->dlylen) {
        pl2->dlypos = 0;
    }
}

void PL2ENC_Encode32(PL2ENC pl2, Sint16 *smpl, Sint16 *l, Sint16 *r)
{
    PL2ENC_Lock();
    pl2enc_Encode32(pl2, smpl, l, r);
    PL2ENC_Unlock();
}

void pl2enc_Encode32(PL2ENC pl2, Sint16 *smpl, Sint16 *l, Sint16 *r)
{
    Sint32 i;
    Sint32 sl;
    Sint32 sr;
    Sint32 bl;
    Sint32 br;
    Sint32 ol;
    Sint32 or;
    Sint32 *dly_l;
    Sint32 *dly_r;

    dly_r = pl2->dly_r;
    dly_l = pl2->dly_l;
    for (i = 0; i < 32; i++) {
        sl = (smpl[i] * pl2enc_gain_tbl[pl2->gain_l]) >> 12;
        sr = (smpl[i] * pl2enc_gain_tbl[pl2->gain_r]) >> 12;
        bl = (sl * pl2enc_gain_tbl[pl2->gain_s]) >> 12;
        br = (sr * pl2enc_gain_tbl[pl2->gain_s]) >> 12;
        ol = ((sl * pl2enc_gain_tbl[pl2->gain_f]) >> 12) + *dly_l;
        or = ((sr * pl2enc_gain_tbl[pl2->gain_f]) >> 12) + *dly_r;
        *dly_l++ = (bl * -PL2ENC_K_A + br * -PL2ENC_K_B) >> 12;
        *dly_r++ = (br * PL2ENC_K_A + bl * PL2ENC_K_B) >> 12;
        if (ol > 0x7FFF) {
            ol = 0x7FFF;
        } else if (ol < -0x8000) {
            ol = -0x8000;
        }
        if (or > 0x7FFF) {
            or = 0x7FFF;
        } else if (or < -0x8000) {
            or = -0x8000;
        }
        l[i] = ol;
        r[i] = or;
    }
}

void PL2ENC_SetPos(PL2ENC pl2, Sint32 x, Sint32 y)
{
    PL2ENC_Lock();
    pl2enc_SetPos(pl2, x, y);
    PL2ENC_Unlock();
}

void pl2enc_SetPos(PL2ENC pl2, Sint32 x, Sint32 y)
{
    if (pl2 == NULL) {
        pl2enc_call_err("E03090306 : NULL pointer is specified.");
        return;
    }
    if (x < -PL2ENC_POS_MAX || x > PL2ENC_POS_MAX || y < -PL2ENC_POS_MAX || y > PL2ENC_POS_MAX) {
        pl2enc_call_err("E03090307 : Illegal parameter is specified.");
        return;
    }
    pl2->gain_l = PL2ENC_ABS(x + PL2ENC_POS_MAX);
    pl2->gain_r = PL2ENC_ABS(x - PL2ENC_POS_MAX);
    pl2->gain_f = PL2ENC_ABS(y + PL2ENC_POS_MAX);
    pl2->gain_s = PL2ENC_ABS(y - PL2ENC_POS_MAX);
}

void PL2ENC_SetFrequency(PL2ENC pl2, Sint32 sfreq)
{
    PL2ENC_Lock();
    pl2enc_SetFrequency(pl2, sfreq);
    PL2ENC_Unlock();
}

void pl2enc_SetFrequency(PL2ENC pl2, Sint32 sfreq)
{
    Sint32 len;

    if (pl2 == NULL) {
        pl2enc_call_err("E03091601 : NULL pointer is specified.");
        return;
    }
    if (sfreq <= 0) {
        pl2enc_call_err("E03091602 : Illegal parameter is specified.");
        return;
    }
    len = sfreq / 750;
    if (len > PL2ENC_DLY_LEN) {
        len = PL2ENC_DLY_LEN;
    } else if (len <= 0) {
        len = 1;
    }
    pl2->sfreq = sfreq;
    pl2->dlylen = len;
}
