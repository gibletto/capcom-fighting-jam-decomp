/* CRI ADXB's AHX bridge: an AHX decoder attached to an ADXB (as adxb->ahx) is reached through these hooks, which it
   fills in itself. */
#include "cri_adxt.h"
#include "stddef.h"

#define AHX_BLKSMPL 96 /* an AHX frame's samples */

void (*ahxsetsjifunc)(void *ahx, SJ sj) = NULL;
void (*ahxsetdecsmplfunc)(void *ahx, Sint32 nsmpl) = NULL;
void (*ahxtermsupplyfunc)(void *ahx) = NULL;
void (*ahxexecfunc)(ADXB adxb) = NULL;

void ADXB_SetAhxInSj(ADXB adxb, SJ sj)
{
    if (adxb->ahx != NULL) {
        ahxsetsjifunc(adxb->ahx, sj);
    }
}

void ADXB_SetAhxDecSmpl(ADXB adxb, Sint32 nsmpl)
{
    if (adxb->ahx != NULL) {
        ahxsetdecsmplfunc(adxb->ahx, nsmpl);
    }
    adxb->ahx_decsmpl = nsmpl;
    adxb->ahx_decfrm = nsmpl / AHX_BLKSMPL;
}

void ADXB_ExecOneAhx(ADXB adxb)
{
    ahxexecfunc(adxb);
}

void ADXB_AhxTermSupply(ADXB adxb)
{
    if (adxb->ahx != NULL) {
        ahxtermsupplyfunc(adxb->ahx);
    }
}
