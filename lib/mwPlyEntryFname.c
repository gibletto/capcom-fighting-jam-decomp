/* CRI MWSFD: seamless play, the files queued in the stream loader (LSC) played as one */
#include "cri_adxf.h"
#include "cri_mwsfd.h"
#include "stddef.h"

void mwPlyEntryFname(MWPLY mwply, Char8 *fname)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122633: mwPlyEntryFname: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915B: mwPlyEntryFname: fname is NULL.");
        return;
    }
    if (LSC_EntryFname(mwply->lsc, fname) < 0) {
        mwply->stat = MWSFD_STAT_ERROR;
        MWSFSVM_Error("E204021: mwPlyEntryFname: Can't entry file'%s'", fname);
        return;
    }
    mwply->entry_cnt++;
}

void mwPlyStartSeamless(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122634: mwPlyStartSeamless: handle is invalid.");
        return;
    }
    mwPlyLinkStm(mwply, 1);
    mwSfdStartSj(mwply, mwply->sjrbf);
    MWSFPLY_SetFlowLimit(mwply);
    LSC_Start(mwply->lsc);
    if (mwply->sj != NULL) {
        mwply->sj->vtbl->Reset(mwply->sj);
    }
    MWSFCRE_SetSupplySj(mwply);
}

void mwPlySetSeamlessLp(MWPLY mwply, Sint32 flg)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122641: mwPlySetLpFlg: handle is invalid.");
        return;
    }
    LSC_SetLpFlg(mwply->lsc, flg);
}

void mwPlyStartFnameLp(MWPLY mwply, Char8 *fname)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122630: mwPlyStartFnameLp: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915A: mwPlyStartFnameLp: fname is NULL.");
        return;
    }
    LSC_Stop(mwply->lsc);
    mwPlyEntryFname(mwply, fname);
    mwPlySetSeamlessLp(mwply, 1);
    mwPlyStartSeamless(mwply);
}

void mwPlyReleaseLp(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122631: mwPlyReleaseLp: handle is invalid.");
        return;
    }
    mwPlySetSeamlessLp(mwply, 0);
    mwPlyReleaseSeamless(mwply);
}

void mwPlyReleaseSeamless(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122635: mwPlyReleaseSeamless: handle is invalid.");
        return;
    }
    mwPlyLinkStm(mwply, 0);
}

Sint32 mwPlyGetNumSlFiles(MWPLY mwply)
{
    return LSC_GetNumStm(mwply->lsc);
}

void mwPlyEntryAfs(MWPLY mwply, Sint32 patid, Sint32 fid)
{
    LSC lsc;
    void *dir;
    Sint32 ofst;
    Sint32 nsct;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122636: mwPlyEntryAfs: handle is invalid.");
        return;
    }
    lsc = mwply->lsc;
    if (ADXF_GetFnameRangeEx(patid, fid, mwply->fname, &dir, &ofst, &nsct) == 0) {
        LSC_EntryFileRange(lsc, ADXF_GetFnameFromPt(patid), dir, ofst, nsct);
    } else {
        MWSFSVM_Error("E008311 mwPlyEntryAfs: can't entry pid=%d fid=%d", patid, fid);
    }
}

void mwPlyStartAfsLp(MWPLY mwply, Sint32 patid, Sint32 fid)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122632: mwPlyStartAfsLp: handle is invalid.");
        return;
    }
    LSC_Stop(mwply->lsc);
    mwPlyEntryAfs(mwply, patid, fid);
    mwPlySetSeamlessLp(mwply, 1);
    mwPlyStartSeamless(mwply);
}

/* the name of the stm_no'th file queued */
Char8 *mwPlyGetSlFname(MWPLY mwply, Sint32 stm_no)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122637: mwPlyGetSlFname: handle is invalid.");
        return NULL;
    }
    if (stm_no >= mwPlyGetNumSlFiles(mwply)) {
        return NULL;
    }
    if (stm_no < 0) {
        MWSFSVM_Error("E10821B : Invalid value of stm_no : %d", stm_no);
        return NULL;
    }
    return MWSFLSC_GetStmFname(mwply, MWSFLSC_GetStmId(mwply, stm_no));
}

Sint32 MWSFLSC_GetStat(MWPLY mwply)
{
    return LSC_GetStat(mwply->lsc);
}

Sint32 MWSFLSC_GetStmId(MWPLY mwply, Sint32 no)
{
    return LSC_GetStmId(mwply->lsc, no);
}

Char8 *MWSFLSC_GetStmFname(MWPLY mwply, Sint32 id)
{
    return LSC_GetStmFname(mwply->lsc, id);
}

Sint32 MWSFLSC_GetStmStat(MWPLY mwply, Sint32 id)
{
    return LSC_GetStmStat(mwply->lsc, id);
}

Sint32 MWSFLSC_GetStmRdSct(MWPLY mwply, Sint32 id)
{
    return LSC_GetStmRdSct(mwply->lsc, id);
}

Sint32 MWSFLSC_IsFsStatErr(LSC lsc)
{
    return LSC_GetStat(lsc) == LSC_STAT_ERR;
}

void MWSFLSC_SetFlowLimit(MWPLY mwply, Sint32 min)
{
    if (mwply->lsc != NULL) {
        LSC_SetFlowLimit(mwply->lsc, min);
    }
}

void MWSFLSC_GetFlowLimit(MWPLY mwply, Sint32 *min)
{
    *min = LSC_GetFlowLimit(mwply->lsc);
}

/* sw 1: SFD reads the queued files as one stream; at 0 the stream ends with the last file read */
void mwPlyLinkStm(MWPLY mwply, Sint32 sw)
{
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122642: mwPlyLinkStm: handle is invalid.");
        return;
    }
    sfd = mwply->sfd;
    if (mwply->concat == 1 && sw == 0) {
        mwply->lsc_term = 1;
    }
    if (mwply->concat == 0 && sw == 1) {
        if (SFD_SetConcatPlay(sfd) != 0) {
            MWSFSVM_Error("E99072101 mwPlyLinkStm: can't link stream");
        }
    }
    mwply->concat = sw;
}
