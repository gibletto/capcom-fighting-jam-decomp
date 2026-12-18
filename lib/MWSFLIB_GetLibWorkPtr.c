/* CRI MWSFD's library: its setup and closing, its settings and its errors */
#include "cri_mwsfd.h"
#include "stddef.h"
#include "stdio.h"
#include "string.h"

#define MWSFLIB_SFD_VER "1.868" /* the SFD this library was built against */
#define MWSFLIB_ERR_NUM 16 /* the errors kept */

Sint32 mwsfd_init_cnt = 0; /* mwPlyInitSfdFx's calls, less mwPlyFinishSfdFx's */
Sint32 mwsfd_init_flag = 0;
MWSFD_LIBWORK mwsfd_libwork = {0};
MWPLY mwsfd_err_mwsfdhn = NULL; /* the handle of the last SFD error, */
SFD mwsfd_err_sfdhn = NULL;     /* and its SFD handle */

const Char8 mwsfd_ver_str[] = "\nMWSFD/PS2EE Ver.2.91 Build:Sep 18 2003 14:05:06\n\0Append: GCC2096 SCE2810\n";

/* the transfers a player can use */
static const SFTRN_ENTRY mwsfd_trentry = {
    {SFD_tr_in_mem, SFD_tr_sd_mps, SFD_tr_vd_mpv, SFD_tr_vo_manu, SFD_tr_ad_adxt, SFD_tr_ao_auto_p, SFD_tr_uo},
};

static const SFD_INIPRM mwsfd_initsfdpara = {&mwsfd_trentry, 59940};

const Sint32 mwsfd_siz_mwplyhn = sizeof(MWPLY_OBJ);

static const Char8 *volatile cri_verstr_ptr;
static Sint32 mwg_sfd_errcode[MWSFLIB_ERR_NUM]; /* SFD's errors, the last ones overwritten */
static Sint32 mwg_sfd_errcnt;
static Char8 mwg_sfd_errstr[144];

static void mwsflib_LscErrFunc(void *obj, Char8 *msg);
static void mwsflib_SetSvrFunc(MwsfdInitPrm *iprm);
static void mwsflib_InitLibWork(MwsfdInitPrm *iprm);
static void mwsflib_SetDefCond(MwsfdInitPrm *iprm);

MWSFD_LIBWORK *MWSFLIB_GetLibWorkPtr(void)
{
    return &mwsfd_libwork;
}

static void mwsflib_LscErrFunc(void *obj, Char8 *msg)
{
    MWSFSVM_Error(msg);
}

void mwPlyInitSfdFx(MwsfdInitPrm *iprm)
{
    if (iprm == NULL) {
        MWSFSVM_Error("E1122611 mwPlyInitSfdFx: iprm is NULL.");
        return;
    }
    cri_verstr_ptr = mwsfd_ver_str;
    MWSFSVM_Init();
    iprm->disp_latency -= 2;
    if (iprm->disp_latency < 0) {
        iprm->disp_latency = 0;
    }
    if (mwsfd_init_cnt == 0) {
        ADXT_Init();
        SJRBF_Init();
        SJMEM_Init();
        SJUNI_Init();
        if (MWSTM_InitStatic() != 0) {
            MWSFLIB_SetErrCode(MWSFD_ERR_MWSTM_INIT);
            MWSFSVM_Error("E2005 mwPlyInitSfdFx: can't init GSC");
        }
        mwsflib_InitLibWork(iprm);
        mwg_vcnt = 0;
        if (mwPlySfdInit(iprm->vhz * 1000.0f + 0.5) != 0) {
            MWSFSVM_Error("ERR20010421A : mwPlyInitSfdFx");
        }
        mwsfd_init_flag = 1;
        mwsflib_SetDefCond(iprm);
        LSC_Init();
        LSC_EntryErrFunc(mwsflib_LscErrFunc, NULL);
        MWSFSFX_Init();
        mwsflib_SetSvrFunc(iprm);
    }
    mwsfd_init_cnt++;
}

static void mwsflib_SetSvrFunc(MwsfdInitPrm *iprm)
{
    MWSFSVM_EntryIdVfunc(SVM_SVTYPE_VSYNC, MWSFSVR_VsyncThrdProc, NULL);
    MWSFSVM_EntryMainFunc(MWSFSVR_MainThrdProc, NULL);
    MWSFSVM_EntryIdleFunc(MWSFSVR_IdleThrdProc, NULL);
}

static void mwsflib_InitLibWork(MwsfdInitPrm *iprm)
{
    MWSFD_LIBWORK *lib;
    MwsfdInitPrm *dst;

    lib = MWSFLIB_GetLibWorkPtr();
    memset(lib, 0, sizeof(MWSFD_LIBWORK));
    MWSFSVR_SetMwsfdSvrFlg(0);
    lib->vsyncflg = 0;
    dst = &lib->iprm;
    if (iprm != NULL) {
        dst->vhz = iprm->vhz;
        dst->disp_cycle = iprm->disp_cycle;
        dst->disp_latency = iprm->disp_latency;
        dst->dec_svr = iprm->dec_svr;
    } else {
        dst->vhz = 59.94f;
        dst->disp_cycle = 1;
        dst->disp_latency = 1;
        dst->dec_svr = MWSFD_DEC_SVR_IDLE;
    }
    lib->usepicusr = 1;
    lib->pausebdr = 1;
}

void MWSFD_SetUsePicUsr(Sint32 sw)
{
    MWSFLIB_GetLibWorkPtr()->usepicusr = sw;
}

Sint32 MWSFD_GetUsePicUsr(void)
{
    return MWSFLIB_GetLibWorkPtr()->usepicusr;
}

void MWSFD_SetPauseBdr(Sint32 sw)
{
    MWSFLIB_GetLibWorkPtr()->pausebdr = sw;
}

Sint32 MWSFD_GetPauseBdr(void)
{
    return MWSFLIB_GetLibWorkPtr()->pausebdr;
}

static void mwsflib_SetDefCond(MwsfdInitPrm *iprm)
{
    MWSFD_SetCond(NULL, SFD_COND_ADXT_SVRFREQ, iprm->vhz);
    MWSFD_SetCond(NULL, SFD_COND_EMPTYB_DEC, 1);
}

void mwPlyResetSfdFx(MwsfdInitPrm *iprm)
{
    if (mwsfd_init_cnt != 0) {
        mwsfd_init_cnt = 0;
        mwPlyInitSfdFx(iprm);
    }
}

void mwPlyFinishSfdFx(void)
{
    MWSFD_LIBWORK *lib;
    MWPLY mwply;
    Sint32 i;

    lib = MWSFLIB_GetLibWorkPtr();
    mwsfd_init_cnt--;
    if (mwsfd_init_cnt != 0) {
        return;
    }
    for (i = 0; i < MWSFD_HN_NUM; i++) {
        mwply = &lib->hn[i];
        if (mwply->used == 1) {
            mwSfdDestroy(mwply);
        }
    }
    MWSFSVM_DeleteVfunc();
    MWSFSVM_DeleteMainFunc();
    MWSFSVM_DeleteIdleFunc();
    MWSFSFX_Finish();
    LSC_Finish();
    mwPlySfdFinish();
    ADXT_Finish();
    MWSTM_FinishStatic();
    SJUNI_Finish();
    SJMEM_Finish();
    SJRBF_Finish();
    MWSFSVM_Finish();
}

Sint32 MWSFLIB_SetErrCode(Sint32 code)
{
    MWSFLIB_GetLibWorkPtr()->errcode = code;
    return code;
}

Sint32 MWSFD_GetErrCode(void)
{
    return MWSFLIB_GetLibWorkPtr()->errcode;
}

/* sets SFD up, its decoders at vhz thousandths of a hertz */
Sint32 mwPlySfdInit(Sint32 vhz)
{
    SFD_INIPRM iprm;

    iprm = mwsfd_initsfdpara;
    iprm.vhz = vhz;
    if (SFD_IsVersionCompatible(MWSFLIB_SFD_VER, sizeof(SFD_OBJ)) != 1) {
        MWSFSVM_Error("E011081 mwPlySfdInit: Not compatible SFD Version.");
        return -1;
    }
    if (SFD_Init(&iprm) != 0) {
        return MWSFLIB_SetErrCode(MWSFD_ERR_SFD_INIT);
    }
    if (SFD_SetErrFn(NULL, MWSFLIB_SfdErrFunc, NULL) != 0) {
        return MWSFLIB_SetErrCode(MWSFD_ERR_SFD_SETERRFN);
    }
    return 0;
}

Sint32 mwPlySfdFinish(void)
{
    SFD_Finish();
    return 0;
}


/* the data errors SFD reports, and the room left for SCE's message after "DEC ERROR(%08X): " */
#define MWSFLIB_ERR_DATA1 (-2)
#define MWSFLIB_ERR_DATA2 (-3)
#define MWSFLIB_ERRMSG_LEN 105

/* SFD's errors, kept and reported */
void MWSFLIB_SfdErrFunc(void *obj, Sint32 ecode)
{
    SFD sfd;
    Char8 *msg;

    msg = NULL;
    if (obj != NULL) {
        sfd = mwPlyGetSfdHn(obj);
        mwsfd_err_mwsfdhn = obj;
        mwsfd_err_sfdhn = sfd;
        __asm__("" : : "r"(obj)); /* keeps obj live here, as the arcade's argument copy did */
    } else {
        mwsfd_err_mwsfdhn = NULL;
        sfd = NULL;
        mwsfd_err_sfdhn = NULL;
    }
    if (ecode != 0) {
        mwg_sfd_errcode[mwg_sfd_errcnt] = ecode;
        if (mwg_sfd_errcnt < MWSFLIB_ERR_NUM - 1) {
            mwg_sfd_errcnt++;
        }
    }
    switch ((Uint32)ecode) {
    case MWSFLIB_ERR_DATA2:
    case MWSFLIB_ERR_DATA1:
        sprintf(mwg_sfd_errstr, "DATA ERROR(%08X)", ecode);
        break;
    case SFD_ERR_MPV_SCE:
        sprintf(mwg_sfd_errstr, "DEC ERROR(%08X): ", ecode);
        if (sfd != NULL) {
            msg = SFD_GetSceErrMessage(sfd);
        }
        if (msg != NULL) {
            strncat(mwg_sfd_errstr, msg, MWSFLIB_ERRMSG_LEN);
        }
        break;
    case SFD_ERR_MPV_SIZE:
    case SFD_ERR_MPV_FRMSIZ:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): width, height of cprm is short.", ecode);
        break;
    case SFD_ERR_MPV_VIBUF:
        sprintf(mwg_sfd_errstr,
                "SFD ERROR(%08X): Picture data size is large. Please increase MAXBPS of creation parameter.",
                ecode);
        break;
    default:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X)", ecode);
        break;
    }
    MWSFSVM_Error(mwg_sfd_errstr);
}

MWPLY MWSFD_GetErrMwplyHn(void)
{
    return mwsfd_err_mwsfdhn;
}

void MWSFLIB_SetSeekFlg(Sint32 flg)
{
    MWSFLIB_GetLibWorkPtr()->seekflg = flg;
}

Sint32 MWSFLIB_GetSeekFlg(void)
{
    return MWSFLIB_GetLibWorkPtr()->seekflg;
}
