/* CRI ADXPD: the expander. It turns ADX's 4-bit blocks into 16-bit samples, a channel or two at a time, with the
   prediction's coefficients, each channel's last two samples and the key the data is scrambled with. */
#include "cri_adxt.h"
#include "stddef.h"
#include "string.h"

#define ADXPD_MAX_OBJ 16

#define ADXPD_DEF_COF 500     /* the prediction's cutoff frequency, until the header gives one */
#define ADXPD_DEF_SFREQ 44100 /* and the sampling rate it's for */

Sint32 adxpd_internal_error = 0;
ADXPD_OBJ adxpd_obj[ADXPD_MAX_OBJ] = {0};

void ADXPD_Init(void)
{
    memset(adxpd_obj, 0, sizeof(adxpd_obj));
}

void ADXPD_Finish(void)
{
    memset(adxpd_obj, 0, sizeof(adxpd_obj));
}

ADXPD ADXPD_Create(void)
{
    ADXPD xpd;
    Sint32 i;

    for (i = 0; i < ADXPD_MAX_OBJ; i++) {
        if (adxpd_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXPD_MAX_OBJ) {
        return NULL;
    }
    xpd = &adxpd_obj[i];
    memset(xpd, 0, sizeof(ADXPD_OBJ));
    xpd->used = 1;
    xpd->id = i;
    xpd->mode = 0;
    xpd->stat = ADXPD_STAT_STOP;
    ADX_GetCoefficient(ADXPD_DEF_COF, ADXPD_DEF_SFREQ, &xpd->k0, &xpd->k1);
    memset(xpd->dly, 0, sizeof(xpd->dly));
    return xpd;
}

void ADXPD_SetCoef(ADXPD xpd, Sint32 sfreq, Sint32 cof)
{
    ADX_GetCoefficient(cof, sfreq, &xpd->k0, &xpd->k1);
}

/* dly1 and dly2 have the last sample and the one before it, a channel each */
void ADXPD_SetDly(ADXPD xpd, Sint16 *dly1, Sint16 *dly2)
{
    xpd->dly[0][0] = dly1[0];
    xpd->dly[0][1] = dly2[0];
    xpd->dly[1][0] = dly1[1];
    xpd->dly[1][1] = dly2[1];
}

void ADXPD_GetDly(ADXPD xpd, Sint16 *dly1, Sint16 *dly2)
{
    dly1[0] = xpd->dly[0][0];
    dly2[0] = xpd->dly[0][1];
    dly1[1] = xpd->dly[1][0];
    dly2[1] = xpd->dly[1][1];
}

void ADXPD_SetExtPrm(ADXPD xpd, Sint16 k0, Sint16 km, Sint16 ka)
{
    xpd->ext_k0 = k0;
    xpd->ext_km = km;
    xpd->ext_ka = ka;
}

void ADXPD_GetExtPrm(ADXPD xpd, Sint16 *k0, Sint16 *km, Sint16 *ka)
{
    *k0 = xpd->ext_k0;
    *km = xpd->ext_km;
    *ka = xpd->ext_ka;
}

void ADXPD_Destroy(ADXPD xpd)
{
    if (xpd != NULL) {
        xpd->used = 0;
        memset(xpd, 0, sizeof(ADXPD_OBJ));
    }
}

void ADXPD_SetMode(ADXPD xpd, Sint32 mode)
{
    xpd->mode = mode;
}

Sint32 ADXPD_GetStat(ADXPD xpd)
{
    return xpd->stat;
}

/* Each takes the data while the expander is stopped, and says whether it did. */
Sint32 ADXPD_EntryMono(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r)
{
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->ibuf = ibuf;
        xpd->nblk = nblk;
        xpd->nch = 1;
        xpd->obuf[0] = obuf_l;
        xpd->obuf[1] = obuf_r;
        return 1;
    }
    return 0;
}

Sint32 ADXPD_EntrySte(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r)
{
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->ibuf = ibuf;
        xpd->nblk = nblk;
        xpd->nch = 2;
        xpd->obuf[0] = obuf_l;
        xpd->obuf[1] = obuf_r;
        return 1;
    }
    return 0;
}

/* Pro Logic II's data is mono: ADXB encodes it into both channels afterwards */
Sint32 ADXPD_EntryPl2(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r)
{
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->ibuf = ibuf;
        xpd->nblk = nblk;
        xpd->nch = 1;
        xpd->obuf[0] = obuf_l;
        xpd->obuf[1] = obuf_r;
        return 1;
    }
    return 0;
}

void ADXPD_Start(ADXPD xpd)
{
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->ndecblk = 0;
        xpd->stat = ADXPD_STAT_START;
    }
}

void ADXPD_Stop(ADXPD xpd)
{
    xpd->stat = ADXPD_STAT_STOP;
    memset(xpd->dly, 0, sizeof(xpd->dly));
}

void ADXPD_Reset(ADXPD xpd)
{
    if (xpd->stat == ADXPD_STAT_END) {
        xpd->stat = ADXPD_STAT_STOP;
    }
}

Sint32 ADXPD_GetNumBlk(ADXPD xpd)
{
    return xpd->ndecblk;
}

void adxpd_error(void)
{
    adxpd_internal_error = 1;
}

/* Expands all the blocks entered at once. Stereo's blocks alternate between the channels, so they come in pairs. */
void ADXPD_ExecHndl(ADXPD xpd)
{
    if (xpd->stat == ADXPD_STAT_START) {
        xpd->stat = ADXPD_STAT_EXEC;
    }
    if (xpd->stat != ADXPD_STAT_EXEC) {
        return;
    }
    if (xpd->nch == 1) {
        xpd->ndecblk = ADX_DecodeMono4(xpd->ibuf, xpd->nblk, xpd->obuf[0], xpd->dly[0], xpd->k0, xpd->k1,
                                       &xpd->ext_k0, xpd->ext_km, xpd->ext_ka);
    } else {
        xpd->ndecblk = ADX_DecodeSte4(xpd->ibuf, xpd->nblk, xpd->obuf[0], xpd->dly[0], xpd->obuf[1], xpd->dly[1],
                                      xpd->k0, xpd->k1, &xpd->ext_k0, xpd->ext_km, xpd->ext_ka);
        if (xpd->ndecblk % 2 == 1) {
            adxpd_error();
        }
    }
    xpd->stat = ADXPD_STAT_END;
}

void ADXPD_ExecServer(void)
{
    Sint32 i;

    for (i = 0; i < ADXPD_MAX_OBJ; i++) {
        if (adxpd_obj[i].used == 1) {
            ADXPD_ExecHndl(&adxpd_obj[i]);
        }
    }
}
