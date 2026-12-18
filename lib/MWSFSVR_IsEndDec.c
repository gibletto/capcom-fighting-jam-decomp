/* CRI MWSFSVR: the players' servers. The vsync server keeps SFD's time; the decode server runs each handle's
   SFD and moves the handle through its states. */
#include "cri_adxm.h"
#include "cri_mwsfd.h"
#include "stddef.h"

#define MWSFSVR_FORCEBDR_MAX 10 /* vsyncs to wait for a handle to leave its server */

Sint32 mwg_field_no = 0; /* the vsyncs so far */
volatile Sint32 mwg_vcnt = 0;
MWPLY mwsfd_hn_last = NULL; /* the handle the server ran last */

static void mwsfsvr_ExecForceSvrBdr(MWPLY mwply);
static void mwlSfdExecDecSvrPrep(MWPLY mwply);
static void mwsfsvr_StartPlayback(MWPLY mwply);
static void mwsfsvr_SyncStartSst(MWPLY mwply);
static void mwsfsvr_StartSfd(MWPLY mwply);
static Sint32 mwsfsvr_StartStream(MWPLY mwply);
static void mwlSfdExecDecSvrPlaying(MWPLY mwply);
static Sint32 mwSfdExecDecSvrHndl(MWPLY mwply);
static void mwsfd_CheckFsErr(MWPLY mwply);
static void mwsfsvr_ExecCbFnDecSvrTop(void);
static void mwsfsvr_ExecCbFnDecSvrEnd(void);

Sint32 MWSFSVR_IsEndDec(void)
{
    return SFD_GetSvrStat() != SFD_SVRSTAT_EXEC;
}

void MWSFSVR_CheckForceSvrBdr(MWPLY mwply)
{
    if (mwply->mwplysvr == 1) {
        mwsfsvr_ExecForceSvrBdr(mwply);
    }
}

/* waits until the handle has left its server */
static void mwsfsvr_ExecForceSvrBdr(MWPLY mwply)
{
    Sint32 i;

    for (i = 0; i < MWSFSVR_FORCEBDR_MAX; i++) {
        MWSFD_SetReqSvrBdrHn(mwply, 1);
        ADXM_WaitVsync();
        MWSFD_SetReqSvrBdrHn(mwply, 0);
        if (mwply->mwplysvr == 0) {
            break;
        }
    }
}

static void mwlSfdExecDecSvrPrep(MWPLY mwply)
{
    SFD sfd;
    Sint32 lock;
    Sint32 stat;

    sfd = mwply->sfd;
    if (mwply->reqstart == 1) {
        lock = MWSFSVM_LockThrd();
        if (mwsfsvr_StartStream(mwply) == 1) {
            mwply->reqstart = 0;
        }
        MWSFSVM_UnlockThrd(lock);
    }
    mwsfsvr_StartPlayback(mwply);
    stat = SFD_GetHnStat(sfd);
    if (stat == SFD_STAT_PLAYING || stat == SFD_STAT_PLAYEND) {
        mwply->stat = MWSFD_STAT_PLAYING;
    }
}

static void mwsfsvr_StartPlayback(MWPLY mwply)
{
    if (mwply->sst.used == 1) {
        mwsfsvr_SyncStartSst(mwply);
    } else {
        mwsfsvr_StartSfd(mwply);
    }
}

/* starts with the seamless player once it is ready too */
static void mwsfsvr_SyncStartSst(MWPLY mwply)
{
    MWSST_OBJ *sst;
    Sint32 stat;
    Sint32 sststat;

    sst = &mwply->sst;
    stat = SFD_GetHnStat(mwply->sfd);
    sststat = MWSST_GetStat(sst);
    if (stat == SFD_STAT_STANDBY) {
        if (sststat == MWSST_STAT_PLAYING || sst->sj->vtbl->GetNumData(sst->sj, SJ_LIN_DATA) == 0) {
            mwPlySfdStart(mwply);
            if (mwply->pause == 0) {
                mwSfdPause(mwply, 0);
            }
            if (mwply->concat == 1 && SFD_SetConcatPlay(mwply->sfd) != 0) {
                MWSFSVM_Error("E99072103 mwPlyStartXX: can't link stream");
            }
            if (mwply->pause == 0) {
                MWSST_Pause(sst, 0);
            }
        }
    }
}

static void mwsfsvr_StartSfd(MWPLY mwply)
{
    if (SFD_GetHnStat(mwply->sfd) == SFD_STAT_STANDBY) {
        mwPlySfdStart(mwply);
        if (mwply->pause == 0) {
            mwSfdPause(mwply, 0);
        }
        if (mwply->concat == 1 && SFD_SetConcatPlay(mwply->sfd) != 0) {
            MWSFSVM_Error("E99072103 mwPlyStartXX: can't link stream");
        }
    }
}

/* starts reading the requested file: 1 when it has started, -1 when it can't yet or failed */
static Sint32 mwsfsvr_StartStream(MWPLY mwply)
{
    if (MWSTM_GetStat(mwply->stm) == ADXSTM_STAT_READING) {
        return -1;
    }
    if (mwply->sj != NULL) {
        mwply->sj->vtbl->Reset(mwply->sj);
    }
    MWSTM_SetFileRange(mwply->stm, mwply->fname, mwply->dir, mwply->ofst, mwply->nsct);
    if (MWSTM_ReqStart(mwply->stm) == -1) {
        mwply->stat = MWSFD_STAT_ERROR;
        MWSFLIB_SetErrCode(MWSFD_ERR_REQSTART);
        MWSFSVM_Error("E211141 MWSTM_ReqStart: can't start '%s'", mwply->fname);
        mwply->reqstart = 0;
        return -1;
    }
    MWSFCRE_SetSupplySj(mwply);
    return 1;
}

static void mwlSfdExecDecSvrPlaying(MWPLY mwply)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (mwply->lsc_term == 1 && LSC_GetNumStm(mwply->lsc) == 0) {
        if (SFD_TermSupply(sfd) != 0) {
            MWSFSVM_Error("E99072102 mwlSfdExecDecSvrPlaying: can't term");
        }
        mwply->lsc_term = 0;
    }
    if (SFD_GetHnStat(sfd) == SFD_STAT_PLAYEND) {
        mwply->stat = MWSFD_STAT_PLAYEND;
    }
}

static Sint32 mwSfdExecDecSvrHndl(MWPLY mwply)
{
    switch (mwply->stat) {
    case MWSFD_STAT_STOP:
        break;
    case MWSFD_STAT_PREP:
        mwlSfdExecDecSvrPrep(mwply);
        break;
    case MWSFD_STAT_PLAYING:
        mwlSfdExecDecSvrPlaying(mwply);
        break;
    case MWSFD_STAT_PLAYEND:
        break;
    case MWSFD_STAT_ERROR:
        break;
    }
    mwsfd_CheckFsErr(mwply);
    MWSFSEE_ChkSupply(mwply);
    return 0;
}

static void mwsfd_CheckFsErr(MWPLY mwply)
{
    if (mwply->stm != NULL && MWSTM_IsFsStatErr(mwply->stm)) {
        mwply->stat = MWSFD_STAT_ERROR;
    }
    if (mwply->lsc != NULL && MWSFLSC_IsFsStatErr(mwply->lsc) == 1) {
        mwply->stat = MWSFD_STAT_ERROR;
    }
}

Sint32 MWSFSVR_VsyncThrdProc(void *obj)
{
    Sint32 ret;

    ret = 0;
    if (ADXM_IsSetupThrd() == 1) {
        ret = MWSFSVR_TimeServer(obj);
    }
    return ret;
}

Sint32 MWSFSVR_MainThrdProc(void *obj)
{
    Sint32 ret;

    ret = 0;
    if (ADXM_IsSetupThrd() == 1) {
        if (MWSFSVR_GetDecSvrFromIprm() == MWSFD_DEC_SVR_MAIN) {
            ret = MWSFSVR_DecodeServer(obj);
        }
    } else {
        MWSFSVR_TimeServer(obj);
        ret = MWSFSVR_DecodeServer(obj);
    }
    return ret;
}

Sint32 MWSFSVR_IdleThrdProc(void *obj)
{
    Sint32 ret;

    ret = 0;
    if (ADXM_IsSetupThrd() == 1) {
        if (MWSFSVR_GetDecSvrFromIprm() != MWSFD_DEC_SVR_MAIN) {
            ret = MWSFSVR_DecodeServer(obj);
        }
    }
    return ret;
}

Sint32 MWSFSVR_GetDecSvrFromIprm(void)
{
    return MWSFLIB_GetLibWorkPtr()->iprm.dec_svr;
}

Sint32 MWSFSVR_TimeServer(void *obj)
{
    Sint32 lock;

    lock = MWSFSVM_LockSync();
    mwSfdVsync();
    MWSFSVM_UnlockSync(lock);
    return 0;
}

void mwSfdVsync()
{
    MWSFD_LIBWORK *lib;
    Sint32 init;

    mwg_field_no++;
    mwg_vcnt++;
    init = mwsfd_init_flag;
    if (init != 1) {
        return;
    }
    lib = MWSFLIB_GetLibWorkPtr();
    if (MWSFSVM_TestAndSet(&lib->vsyncflg) == 0) {
        return;
    }
    if (mwsfd_init_flag == init) {
        SFD_VbIn();
    }
    lib->vsyncflg = 0;
}

void MWSFD_SetCbDecSvr(SVM_SVRFN topfn, void *topobj, SVM_SVRFN endfn, void *endobj)
{
    MWSFD_LIBWORK *lib;

    lib = MWSFLIB_GetLibWorkPtr();
    lib->decsvr_topfn = topfn;
    lib->decsvr_topobj = topobj;
    lib->decsvr_endfn = endfn;
    lib->decsvr_endobj = endobj;
}

static void mwsfsvr_ExecCbFnDecSvrTop(void)
{
    MWSFD_LIBWORK *lib;
    SVM_SVRFN fn;
    void *obj;

    lib = MWSFLIB_GetLibWorkPtr();
    fn = lib->decsvr_topfn;
    obj = lib->decsvr_topobj;
    if (fn != NULL) {
        fn(obj);
    }
}

static void mwsfsvr_ExecCbFnDecSvrEnd(void)
{
    MWSFD_LIBWORK *lib;
    SVM_SVRFN fn;
    void *obj;

    lib = MWSFLIB_GetLibWorkPtr();
    fn = lib->decsvr_endfn;
    obj = lib->decsvr_endobj;
    if (fn != NULL) {
        fn(obj);
    }
}

/* runs each handle's server: 1 while there is more to do */
Sint32 MWSFSVR_DecodeServer(void *obj)
{
    MWSFD_LIBWORK *lib;
    MWPLY mwply;
    Sint32 i;
    Sint32 ret;

    ret = 0;
    if (mwsfd_init_flag != 1) {
        return ret;
    }
    lib = MWSFLIB_GetLibWorkPtr();
    if (MWSFSVM_TestAndSet(&lib->svrflg) == 0) {
        return ret;
    }
    mwsfsvr_ExecCbFnDecSvrTop();
    for (i = 0; i < MWSFD_HN_NUM; i++) {
        mwply = &lib->hn[i];
        if (mwply != NULL) {
            mwSfdExecSvrHndl(mwply);
        }
    }
    MWSFSVR_SetMwsfdSvrFlg(0);
    ret = SFD_IsSvrWait() != 1;
    mwsfsvr_ExecCbFnDecSvrEnd();
    return ret;
}

Sint32 mwSfdExecSvrHndl(MWPLY mwply)
{
    if (mwsfd_init_flag != 1) {
        return 0;
    }
    if (mwply == NULL) {
        MWSFSVM_Error("E1071901 mwPlyExecSvrHndl: NULL handle.");
        return 0;
    }
    if (mwply->used != 1) {
        return 0;
    }
    if (MWSFSVR_GetHnMwplySvrFlg(mwply) == 1) {
        return 0;
    }
    if (MWSFD_GetReqSvrBdrLib() == 1) {
        return 0;
    }
    return mwsfd_ExecSvrHndl(mwply);
}

Sint32 mwsfd_ExecSvrHndl(MWPLY mwply)
{
    SFD sfd;

    sfd = mwply->sfd;
    MWSFSVR_SetHnMwplySvrFlg(mwply, 1);
    if (mwply->used != 1) {
        MWSFSVR_SetHnMwplySvrFlg(mwply, 0);
        return 0;
    }
    mwsfd_hn_last = mwply;
    MWSFSVR_SetHnSfdSvrFlg(mwply, 1);
    SFD_ExecOne(sfd);
    MWSFSVR_SetHnSfdSvrFlg(mwply, 0);
    if (mwply->stat == MWSFD_STAT_STOP) {
        mwply->playing = 0;
    } else {
        mwply->playing = 1;
        mwSfdExecDecSvrHndl(mwply);
    }
    MWSFSVR_SetHnMwplySvrFlg(mwply, 0);
    return SFD_IsHnSvrWait(sfd) != 1;
}

Sint32 mwPlyExecVsyncServer(void)
{
    mwSfdVsync();
    return 0;
}

Sint32 mwPlyExecDecServer(void)
{
    return MWSFSVR_DecodeServer(NULL);
}

void MWSFSVR_SetMwsfdSvrFlg(Sint32 flg)
{
    MWSFLIB_GetLibWorkPtr()->svrflg = flg;
}

Sint32 MWSFSVR_GetMwsfdSvrFlg(void)
{
    return MWSFLIB_GetLibWorkPtr()->svrflg;
}

void MWSFSVR_SetHnMwplySvrFlg(MWPLY mwply, Sint32 flg)
{
    mwply->mwplysvr = flg;
}

Sint32 MWSFSVR_GetHnMwplySvrFlg(MWPLY mwply)
{
    return mwply->mwplysvr;
}

void MWSFSVR_SetHnSfdSvrFlg(MWPLY mwply, Sint32 flg)
{
    mwply->sfdsvr = flg;
}

Sint32 MWSFSVR_GetHnSfdSvrFlg(MWPLY mwply)
{
    return mwply->sfdsvr;
}

/* the handle is outside its server */
Sint32 MWSFSVR_IsSvrBdrHndl(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011101: MWSFSVR_IsSvrBdrHndl: handle is invalid.");
        return 0;
    }
    return MWSFSVR_GetHnMwplySvrFlg(mwply) != 1;
}

void MWSFD_SetReqSvrBdrHn(MWPLY mwply, Sint32 flg)
{
    MWSFD_LIBWORK *lib;

    lib = MWSFLIB_GetLibWorkPtr();
    mwply->reqsvrbdr = flg;
    lib->reqsvrbdr = flg;
}

Sint32 MWSFD_GetReqSvrBdrHn(MWPLY mwply)
{
    return mwply->reqsvrbdr;
}

Sint32 MWSFD_GetReqSvrBdrLib(void)
{
    return MWSFLIB_GetLibWorkPtr()->reqsvrbdr;
}

Sint32 mwPlyIsSvrBdr(void)
{
    return MWSFSVR_GetMwsfdSvrFlg() != 1;
}

/* waits for the decode server to pass its border, then for the handle to leave its server */
void mwlSfdSleepDecSvr(MWPLY mwply)
{
    mwPlySaveRsc();
    MWSFD_SetReqSvrBdrHn(mwply, 1);
    MWSFSVM_GotoIdleBorder();
    MWSFD_SetReqSvrBdrHn(mwply, 0);
    mwPlyRestoreRsc();
    MWSFSVR_CheckForceSvrBdr(mwply);
}
