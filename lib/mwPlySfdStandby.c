/* CRI MWSFD: a player's SFD handle started and stopped, and fed from a file, memory or a joint */
#include "cri_adxf.h"
#include "cri_mwsfd.h"
#include "stddef.h"
#include "string.h"

#define MWSFPLY_FLOWLIMIT_RATE 0.8 /* the share of its ring the stream may fill */

static void mw_sfd_start_ex(MWPLY mwply);
static void mwsfd_InitForStart(MWPLY mwply);

Sint32 mwPlySfdStandby(MWPLY mwply)
{
    if (SFD_Standby(mwply->sfd) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_STANDBY);
        MWSFSVM_Error("E20010703F mwPlySfdStandby: ");
        return MWSFD_ERR_SFD_STANDBY;
    }
    return 0;
}

Sint32 mwPlySfdStart(MWPLY mwply)
{
    if (SFD_Start(mwply->sfd) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_START);
        MWSFSVM_Error("E20010703G mwPlySfdStart: ");
        return MWSFD_ERR_SFD_START;
    }
    return 0;
}

/* the input's free space: its first piece, its length and the second's */
void mwPlySfdGetWritePtr(MWPLY mwply, Sint8 **buf, Sint32 *len, Sint32 *len2)
{
    SFBUF_RINGCK rck;

    SFD_GetWritePtr(mwply->sfd, &rck);
    *buf = rck.ck[0].data;
    *len = rck.ck[0].len;
    *len2 = rck.unused2[0];
}

void mwPlySfdAddWritePtr(MWPLY mwply, Sint32 nbyte, Sint32 unused)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (nbyte >= 0) {
        SFD_AddWritePtr(sfd, nbyte, unused);
    }
}

Sint32 mwPlyIsPause(MWPLY mwply)
{
    Sint32 stat;
    Sint32 pause;

    stat = SFD_GetPaStat(mwply->sfd);
    if (stat == 0) {
        pause = 0;
    } else if (stat == 1) {
        pause = 1;
    } else {
        MWSFSVM_Error("E10821A : Invalid value of SFD_GetPaStat : %d", stat);
        pause = 0;
    }
    return pause;
}

void mwPlyTermSupply(MWPLY mwply)
{
    SFD_TermSupply(mwply->sfd);
}

/* readies the handle to play from its input again: a fresh SFD handle, then standing by, paused */
static void mw_sfd_start_ex(MWPLY mwply)
{
    MWSST_OBJ *sst;

    MWSFLIB_GetLibWorkPtr();
    if (mwply->sfd != NULL) {
        if (MWSFCRE_ResetSfdHn(mwply) != 0) {
            MWSFSVM_Error("E0203263: mw_sfd_start_ex: RESET failed.");
            return;
        }
        MWSST_Reset(mwply);
        MWSFFRM_ClearColAdj(mwply);
        MWSFTAG_ResetAinfSj(mwply);
        if (MWSFTAG_SetAinfSj(mwply) != 0) {
            MWSFSVM_Error("E201213 mw_sfd_start_ex: can't set AddInfSJ");
            return;
        }
        MWSFTAG_InitTagInf(mwply);
    }
    sst = &mwply->sst;
    mwsfd_InitForStart(mwply);
    mwPlySfdStandby(mwply);
    mwSfdPause(mwply, mwply->pause);
    MWSST_Pause(sst, 1);
    MWSST_StartSj(sst);
    mwply->nskip_disp = 0;
    mwply->lsc_term = 0;
    mwply->stat = MWSFD_STAT_PREP;
}

static void mwsfd_InitForStart(MWPLY mwply)
{
    mwply->getfrm_cnt = 0;
    mwply->relfrm_cnt = 0;
}

void mwSfdStartFname(MWPLY mwply, Char8 *fname)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122601: mwPlyStartFname: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915C: mwPlyStartFname: fname is NULL.");
        return;
    }
    mwSfdStartFnameSub(mwply, fname, 0, -1);
}

void mwSfdStartFnameSub(MWPLY mwply, Char8 *fname, Sint32 seek, Sint32 pos)
{
    mwply->sj = mwply->sjrbf;
    mwSfdStopDec(mwply);
    mw_sfd_start_ex(mwply);
    MWSFPLY_ReqStartFname(mwply, fname);
    MWSFSEE_StartFnameSub1(mwply, seek, pos);
    MWSFSEE_StartFnameSub2(mwply, seek, pos);
}

void mwSfdStartMem(MWPLY mwply, Sint8 *buf, Sint32 len)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122610 mwSfdStartMem: handle is invalid.");
        return;
    }
    mwSfdStopDec(mwply);
    mwply->sjmem->vtbl->Destroy(mwply->sjmem);
    mwply->sjmem = SJMEM_Create(buf, len);
    mwply->sj = mwply->sjmem;
    mwply->mem_buf = buf;
    mwply->mem_bsize = len;
    mw_sfd_start_ex(mwply);
    MWSFCRE_SetSupplySj(mwply);
}

void mwSfdStartSj(MWPLY mwply, SJ sj)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122609 mwSfdStartSj: handle is invalid.");
        return;
    }
    mwSfdStopDec(mwply);
    mwply->sj = sj;
    mwply->usr_type = MWSFD_SUPSJ_USR;
    mwply->usr_buf = NULL;
    mwply->usr_bsize = 0;
    mwply->usr_xsize = 0;
    mw_sfd_start_ex(mwply);
    MWSFCRE_SetSupplySj(mwply);
}

/* stops the decoding and the stream, once the decoder's server is out of the handle */
void mwSfdStopDec(MWPLY mwply)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (sfd != NULL) {
        mwlSfdSleepDecSvr(mwply);
        mwply->stat = MWSFD_STAT_STOP;
        if (SFD_Stop(sfd) != 0) {
            MWSFLIB_SetErrCode(MWSFD_ERR_SFD_STOP);
            MWSFSVM_Error("E2003 mwSfdStop:can't stop SFD");
        }
        MWSST_Stop(&mwply->sst);
        mwply->sst.stat = 0;
        if (mwply->stm != NULL) {
            MWSTM_ReqStop(mwply->stm);
        }
    }
}

void mwSfdStop(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122602 mwSfdStop: handle is invalid.");
        return;
    }
    mwSfdStopDec(mwply);
    mwPlyLinkStm(mwply, 0);
    mwply->entry_cnt = 0;
    LSC_Stop(mwply->lsc);
}

void mwSfdPause(MWPLY mwply, Sint32 sw)
{
    SFD sfd;
    Sint32 audio;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122604 mwSfdPause; handle is invalid.");
        return;
    }
    sfd = mwply->sfd;
    if (mwply->pause == 0 && sw == 0) {
        return;
    }
    if (MWSFD_GetPauseBdr() == 1 && mwply->cprm.ftype == MWSFD_FTYPE_SFD) {
        if (SFD_GetCond(sfd, SFD_COND_AUDIO, &audio) == 0) {
            if (audio == 1) {
                mwlSfdSleepDecSvr(mwply);
            }
        } else {
            mwlSfdSleepDecSvr(mwply);
        }
    }
    if (SFD_Pause(sfd, sw) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_PAUSE);
        MWSFSVM_Error("E2007 mwSfdPause; can't pause (%s)", sw == 1 ? "ON" : "OFF");
    }
    MWSST_Pause(&mwply->sst, sw);
    mwply->pause = sw;
}

void mwPlyStartAfs(MWPLY mwply, Sint32 patid, Sint32 fid)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122638: mwPlyStartAfs: handle is invalid.");
        return;
    }
    MWPLY_VTBL(mwply)->StartSj(mwply, mwPlyGetInputSj(mwply));
    MWSFPLY_ReqStartAfs(mwply, patid, fid);
    mwply->reqstart = 1;
}

void MWSFPLY_SetFlowLimit(MWPLY mwply)
{
    Sint32 bsize;

    bsize = mwply->rbf_bsize;
    MWSFD_SetFlowLimit(mwply, bsize * MWSFPLY_FLOWLIMIT_RATE, bsize);
}

/* the input ends once the stream has read its file */
void mwPlyChkSupply(MWPLY mwply)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (mwply->stm != NULL && MWSTM_GetStat(mwply->stm) == ADXSTM_STAT_READEND) {
        SFD_TermSupply(sfd);
    }
}

void MWSFPLY_RecordFname(MWPLY mwply, Char8 *fname)
{
    Sint32 len;

    len = strlen(fname);
    if (mwply->fname_size < len) {
        MWSFSVM_Error("E211121: filename is longer.");
        strncpy(mwply->fname, fname, mwply->fname_size);
    } else {
        strcpy(mwply->fname, fname);
    }
}

void MWSFPLY_ReqStartFname(MWPLY mwply, Char8 *fname)
{
    MWSFPLY_RecordFname(mwply, fname);
    mwply->reqstart = 1;
    mwply->nsct = ADXSTM_NSCT_ALL;
    mwply->ofst = 0;
    mwply->dir = NULL;
}

void MWSFPLY_ReqStartAfs(MWPLY mwply, Sint32 patid, Sint32 fid)
{
    void *dir;
    Sint32 ofst;
    Sint32 nsct;

    if (ADXF_GetFnameRangeEx(patid, fid, mwply->fname, &dir, &ofst, &nsct) == 0) {
        mwply->dir = dir;
        mwply->ofst = ofst;
        mwply->nsct = nsct;
        mwply->reqstart = 1;
    } else {
        MWSFSVM_Error("E211151: ADXF_GetFnameRangeEx() faild.");
    }
}
