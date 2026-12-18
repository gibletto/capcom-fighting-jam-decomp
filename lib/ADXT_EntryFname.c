/* CRI ADXT: seamless play, LSC's queue of files played one after another. */
#include "cri_adxf.h"
#include "cri_adxt.h"
#include "cri_lsc.h"
#include "stddef.h"

#define ADXT_ERRNUM_LEN 16 /* the partition and file numbers, as text */

void ADXT_EntryFname(ADXT adxt, Char8 *fname)
{
    LSC lsc = adxt->lsc;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080848 ADXT_EntryFname: parameter error");
        return;
    }
    if (LSC_EntryFname(lsc, fname) < 0) {
        ADXERR_CallErrFunc2("E0010601:Can't entry file ", fname);
    }
}

void ADXT_EntryAfs(ADXT adxt, Sint32 ptid, Sint32 flid)
{
    LSC lsc = adxt->lsc;
    Char8 num[ADXT_ERRNUM_LEN];
    void *dir;
    Sint32 ofst;
    Sint32 nsct;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080855 ADXT_EntryAfs: parameter error");
        return;
    }
    if (ADXF_GetFnameRangeEx(ptid, flid, adxt->fnbuf, &dir, &ofst, &nsct) == 0) {
        LSC_EntryFileRange(lsc, ADXF_GetFnameFromPt(ptid), dir, ofst, nsct);
    } else {
        ADXERR_ItoA2(ptid, flid, num, ADXT_ERRNUM_LEN);
        ADXERR_CallErrFunc2("E0071301 ADXT_EntryAfs: can't entry ", num);
    }
}

void ADXT_StartSeamless(ADXT adxt)
{
    LSC lsc = adxt->lsc;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080850 ADXT_StartSeamless: parameter error");
        return;
    }
    ADXT_StopWithoutLsc(adxt);
    ADXCRS_Lock();
    adxt_start_sj(adxt, adxt->sjf);
    adxt->sji->vtbl->Reset(adxt->sji);
    adxt->pmode = ADXT_PMODE_SLFILE;
    LSC_SetFlowLimit(lsc, adxt->minsct * ADXT_SCT_LEN);
    ADXCRS_Unlock();
    LSC_Start(lsc);
    ADXT_SetLnkSw(adxt, 1);
}

void ADXT_SetSeamlessLp(ADXT adxt, Sint32 flg)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080851 ADXT_SetSeamlessLp: parameter error");
        return;
    }
    LSC_SetLpFlg(adxt->lsc, flg);
}

/* plays fname over and over */
void ADXT_StartFnameLp(ADXT adxt, Char8 *fname)
{
    LSC lsc;

    if (adxt == NULL || fname == NULL) {
        ADXERR_CallErrFunc1("E02080852 ADXT_StartFnameLp: parameter error");
        return;
    }
    lsc = adxt->lsc;
    LSC_Stop(lsc);
    ADXT_EntryFname(adxt, fname);
    LSC_SetLpFlg(lsc, 1);
    ADXT_StartSeamless(adxt);
}

void ADXT_ReleaseSeamless(ADXT adxt)
{
}

Sint32 ADXT_GetNumFiles(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080854 ADXT_GetNumFiles: parameter error");
        return -1;
    }
    return LSC_GetNumStm(adxt->lsc);
}

/* empties the queue, while the talk is stopped */
void ADXT_ResetEntry(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080849 ADXT_ResetEntry: parameter error");
        return;
    }
    if (adxt->stat != ADXT_STAT_STOP) {
        return;
    }
    LSC_ResetEntry(adxt->lsc);
}
