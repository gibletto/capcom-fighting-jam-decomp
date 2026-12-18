/* CRI ADXT: starting a talk on a file in an AFS partition, a file by name, or data in memory. */
#include "cri_adxf.h"
#include "cri_adxt.h"
#include "cri_sj.h"
#include "stddef.h"
#include "string.h"

#define ADXT_ERRNUM_LEN 16          /* the partition and file numbers, as text */
#define ADXT_NSCT_ALL 0xFFFFF       /* the whole file */
#define ADXT_MEM_LEN_ALL 0x40000000 /* data in memory up to its end code */

/* an ACX file's 32-bit numbers are big-endian */
#define ADXT_GET_BE32(x) (((((x) >> 24) & 0xFF) | ((x) << 24)) | ((((x) << 8) & 0xFF0000) | (((x) >> 8) & 0xFF00)))

void ADXT_StartAfs(ADXT adxt, Sint32 ptid, Sint32 flid)
{
    Char8 num[ADXT_ERRNUM_LEN];
    void *dir;
    Sint32 ofst;
    Sint32 nsct;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080811 ADXT_StartAfs: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    if (ADXF_GetFnameRangeEx(ptid, flid, adxt->fnbuf, &dir, &ofst, &nsct) != 0) {
        return;
    }
    if (adxt->stm == NULL) {
        ADXERR_ItoA2(ptid, flid, num, ADXT_ERRNUM_LEN);
        ADXERR_CallErrFunc2("E8101202 ADXT_StartAfs: can't open ", num);
        adxt->ercode = -1;
        adxt->stat = ADXT_STAT_ERROR;
        return;
    }
    adxt->fname = adxt->fnbuf;
    adxt->dir = dir;
    adxt->ofst = ofst;
    adxt->nsct = nsct;
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->stmstart = 1;
    adxt->pmode = ADXT_PMODE_AFS;
    ADXT_SetLnkSw(adxt, 0);
}

void ADXT_StartFname(ADXT adxt, Char8 *fname)
{
    if (adxt == NULL || fname == NULL) {
        ADXERR_CallErrFunc1("E02080807 ADXT_StartFname: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    strcpy(adxt->fnbuf, fname);
    adxt->fname = adxt->fnbuf;
    adxt->dir = NULL;
    adxt->ofst = 0;
    adxt->nsct = ADXT_NSCT_ALL;
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->pmode = ADXT_PMODE_FNAME;
    adxt->stmstart = 1;
    ADXT_SetLnkSw(adxt, 0);
}

void ADXT_StartMem(ADXT adxt, void *adxdat)
{
    ADXT_StartMem2(adxt, adxdat, ADXT_MEM_LEN_ALL);
}

void ADXT_StartMem2(ADXT adxt, void *adxdat, Sint32 datlen)
{
    SJ sj;

    if (adxt == NULL || adxdat == NULL || datlen < 0) {
        ADXERR_CallErrFunc1("E02080809 ADXT_StartMem2: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    ADXCRS_Lock();
    sj = SJMEM_Create(adxdat, datlen);
    if (sj == NULL) {
        ADXCRS_Unlock();
        ADXERR_CallErrFunc1("E8101207: can't create sj (ADXT_StartMem)\n");
        return;
    }
    adxt_start_sj(adxt, sj);
    adxt->pmode = ADXT_PMODE_MEM;
    ADXT_SetLnkSw(adxt, 0);
    ADXCRS_Unlock();
}

/* plays file no of an ACX file in memory */
void ADXT_StartMemIdx(ADXT adxt, ADXT_ACX *acx, Sint32 no)
{
    SJ sj;

    if (adxt == NULL || acx == NULL || no < 0) {
        ADXERR_CallErrFunc1("E02080810 ADXT_StartMemIdx: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    if (no >= ADXT_GET_BE32(acx->nfile) || no < 0) {
        return;
    }
    ADXCRS_Lock();
    sj = SJMEM_Create((Sint8 *)acx + ADXT_GET_BE32((acx->file + no)->ofst), ADXT_MEM_LEN_ALL);
    if (sj == NULL) {
        ADXCRS_Unlock();
        ADXERR_CallErrFunc1("E8101207: can't create sj (ADXT_StartMemIdx)");
        return;
    }
    adxt_start_sj(adxt, sj);
    adxt->pmode = ADXT_PMODE_MEM;
    ADXT_SetLnkSw(adxt, 0);
    ADXCRS_Unlock();
}
