/* CRI ADXT's link to PL2ENC: a stereo talk's mono data encoded for Dolby Pro Logic II, placed where
   ADXT_SetOutPos says. The decoder reaches the encoder through the pl2 hooks, which attaching fills in. */
#include "cri_adxm.h"
#include "cri_adxt.h"
#include "cri_pl2enc.h"
#include "stddef.h"

void PL2LINK_DetachDolbyProLogicII(ADXT adxt);
void PL2LINK_Reset(ADXB adxb);
void PL2LINK_Encode(ADXB adxb, Sint16 smpl, Sint16 *l, Sint16 *r);
void PL2LINK_SetSfreq(ADXB adxb, Sint32 sfreq);
void PL2LINK_CallErrFunc(void *obj, Char8 *msg);

void ADXT_AttachDolbyProLogicII(ADXT adxt, void *work, Sint32 wksize)
{
    ADXB adxb;
    PL2ENC pl2;

    if (adxt->maxnch < 2) {
        ADXERR_CallErrFunc1("E2003091101 : ADXT handle must be created for stereo output.");
        return;
    }
    ADXT_Stop(adxt);
    ADXT_DetachDolbyProLogicII(adxt);
    PL2ENC_SetCbErr(PL2LINK_CallErrFunc, NULL);
    PL2ENC_Init(NULL);
    adxb = adxt->sjd->adxb;
    ADXM_Lock();
    pl2 = PL2ENC_Create(work, wksize);
    if (pl2 == NULL) {
        ADXERR_CallErrFunc1("E2003091002 : Fail to attach Dolby Pro Logic II.");
        return;
    }
    PL2ENC_SetPos(pl2, adxb->pl2_x, adxb->pl2_y);
    adxb->pl2 = pl2;
    pl2detachfunc = PL2LINK_DetachDolbyProLogicII;
    pl2encodefunc = PL2LINK_Encode;
    pl2resetfunc = PL2LINK_Reset;
    pl2setsfreqfunc = PL2LINK_SetSfreq;
    ADXM_Unlock();
}

void ADXT_DetachDolbyProLogicII(ADXT adxt)
{
    if (pl2detachfunc != NULL) {
        pl2detachfunc(adxt);
    }
}

/* x from -127 (left) to 127 (right), y from -127 (front) to 127 (back) */
void ADXT_SetOutPos(ADXT adxt, Sint32 x, Sint32 y)
{
    ADXB adxb;
    PL2ENC pl2;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E2003091605 : NULL pointer is specified.");
        return;
    }
    adxb = adxt->sjd->adxb;
    pl2 = adxb->pl2;
    if (adxt->maxnch < 2 || pl2 == NULL) {
        ADXERR_CallErrFunc1("E2003091606 : ADXT handle must be created for 3D sound.");
        return;
    }
    PL2ENC_SetPos(pl2, x, y);
    adxb->pl2_x = x;
    adxb->pl2_y = y;
}

void PL2LINK_DetachDolbyProLogicII(ADXT adxt)
{
    ADXB adxb;
    PL2ENC pl2;

    adxb = adxt->sjd->adxb;
    pl2 = adxb->pl2;
    if (pl2 != NULL) {
        ADXT_Stop(adxt);
        ADXM_Lock();
        PL2ENC_Destroy(pl2);
        adxb->pl2 = NULL;
        PL2ENC_Finish(NULL);
        ADXM_Unlock();
    }
}

void PL2LINK_Reset(ADXB adxb)
{
    PL2ENC_Reset(adxb->pl2);
}

void PL2LINK_Encode(ADXB adxb, Sint16 smpl, Sint16 *l, Sint16 *r)
{
    PL2ENC_Encode(adxb->pl2, smpl, l, r);
}

void PL2LINK_SetPos(ADXB adxb, Sint32 x, Sint32 y)
{
    PL2ENC_SetPos(adxb->pl2, x, y);
}

void PL2LINK_SetSfreq(ADXB adxb, Sint32 sfreq)
{
    PL2ENC_SetFrequency(adxb->pl2, sfreq);
}

void PL2LINK_CallErrFunc(void *obj, Char8 *msg)
{
    ADXERR_CallErrFunc1(msg);
}
