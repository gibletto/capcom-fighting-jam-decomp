/* CRI ADXB's AC-3 bridge: an AC-3 decoder attached to an ADXB (as adxb->ac3) is reached through these hooks, which
   it fills in itself. */
#include "cri_adxt.h"
#include "stddef.h"

#define AC3_BLKSMPL 1536 /* an AC-3 frame's samples */
#define AC3_SFREQ 48000

void (*ac3setsjifunc)(void *ac3, SJ sj) = NULL;
void (*ac3termsupplyfunc)(void *ac3) = NULL;
void (*ac3execfunc)(ADXB adxb) = NULL;

void ADXB_SetAc3InSj(ADXB adxb, SJ sj)
{
    if (adxb->ac3 != NULL) {
        ac3setsjifunc(adxb->ac3, sj);
    }
}

void ADXB_SetAc3DecSmpl(ADXB adxb, Sint32 nsmpl)
{
    adxb->ac3_decsmpl = nsmpl;
    adxb->ac3_decfrm = nsmpl / AC3_BLKSMPL;
}

void ADXB_Ac3TermSupply(ADXB adxb)
{
    if (adxb->ac3 != NULL) {
        ac3termsupplyfunc(adxb->ac3);
    }
}

void ADXB_ExecOneAc3(ADXB adxb)
{
    if (adxb->ac3 != NULL) {
        ac3execfunc(adxb);
    }
}

/* AC-3 has no header for ADXB: the decoder says the rest. Gives 1 when one is attached. */
Sint32 ADXB_DecodeHeaderAc3(ADXB adxb, Uint8 *buf, Sint32 bsize)
{
    if (adxb->ac3 == NULL) {
        return 0;
    }
    adxb->ndecsmpl = 0;
    adxb->hdrdec = 1;
    adxb->nch = 1;
    adxb->nbits = 16;
    adxb->nsmpl = 0x7FFFFFFF; /* as long as the data lasts */
    adxb->blklen = 0x7F; /* the most a header can say */
    adxb->format = ADXB_FMT_AC3;
    adxb->blksmpl = AC3_BLKSMPL;
    adxb->ent.nch = 1;
    adxb->ent.blklen = 0x7F;
    adxb->ent.blksmpl = AC3_BLKSMPL;
    adxb->ent.pcmbuf = adxb->pcmbuf;
    adxb->ent.pcmbsize = adxb->pcmbsize;
    adxb->ent.pcmbdist = adxb->pcmbdist;
    adxb->wpos = 0;
    adxb->cof = 0;
    adxb->nloop = 0;
    adxb->lptype = 0;
    adxb->lpinsnsmpl = 0;
    adxb->lpspos = 0;
    adxb->lpsofst = 0;
    adxb->lpepos = 0;
    adxb->lpeofst = 0;
    adxb->sfreq = AC3_SFREQ;
    return 1;
}

/* AC-3's sync word, 0x0B77, either way round, at the start or 16 bytes in */
Sint32 ADXB_CheckAc3(Uint8 *buf)
{
    if (buf[0] == 0x0B && buf[1] == 0x77) {
        return 1;
    }
    if (buf[0] == 0x77 && buf[1] == 0x0B) {
        return 1;
    }
    if (buf[16] == 0x0B && buf[17] == 0x77) {
        return 1;
    }
    if (buf[16] == 0x77 && buf[17] == 0x0B) {
        return 1;
    }
    return 0;
}
