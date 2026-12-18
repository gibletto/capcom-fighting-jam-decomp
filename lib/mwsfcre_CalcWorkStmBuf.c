/* CRI MWSFD's mwsfcre: creating a player handle and its SFD handle, in memory taken from the handle's work area or
   from the user's allocator, and destroying them. */
#include "cri_mwsfd.h"
#include "stddef.h"
#include "string.h"

#define MWSFCRE_ALIGN64(p) ((Sint8 *)(((Uint32)(p) + 63) & ~63))

/* CRI's check: the message if cond doesn't hold */
#define MWSFCRE_ASSERT(cond, msg) \
    do {                          \
        if (!(cond)) {            \
            MWSFSVM_Error(msg);   \
        }                         \
    } while (0)

#define MWSFCRE_ADX_BSIZE 0x5DCC /* the ADX decoder's input ring, */
#define MWSFCRE_ADX_BUFSIZE 0x5F0C /* with its extra bytes and the alignment */
#define MWSFCRE_ADX_WKSIZE 0x81C0
#define MWSFCRE_CTRL_WKSIZE 0x4000 /* SFD's handle */
#define MWSFCRE_CTRL_WKSIZE2 0x700
#define MWSFCRE_MAX_FNAME 0x100
#define MWSFCRE_RBF_XSIZE 0x800 /* the file stream's ring's extra bytes */
#define MWSFCRE_PUD_BSIZE 0x800 /* the pictures' user data: */
#define MWSFCRE_PUD_SIZE 0x40 /* each picture's */
#define MWSFCRE_AINF_BSIZE 0x20000 /* the additional information's joint */
#define MWSFCRE_MAX_PIXELS (720 * 576)

static void mwsfcre_CalcWorkStmBuf(MwsfdCrePrm *cprm, Sint32 *sjb, Sint32 *sib, Sint32 *vib, Sint32 *aib,
                                   Sint32 *adxibuf, Sint32 *adxwk);
static void mwsfcre_CalcFrmRes(MwsfdCrePrm *cprm, Sint32 *max_width, Sint32 *max_height, Sint32 *width,
                               Sint32 *height);
static void mwsfcre_CalcWorkFrmBuf(MwsfdCrePrm *cprm, Sint32 *rfb, Sint32 *tab);
static Sint32 mwsfcre_ConvBufFmtFromMwsfd(MwsfdBufFmt buffmt);
static Sint32 mwsfcre_CalcWorkCtrl(MwsfdCrePrm *cprm, Sint32 *wksize, Sint32 *wksize2);
static Sint32 mwsfcre_GetMaxFname(void);
static Sint32 mwsfcre_MallocRfb(MWPLY mwply, MwsfdCrePrm *cprm, Sint8 **rfb);
static Sint32 mwsfcre_MallocTab(MWPLY mwply, MwsfdCrePrm *cprm, Sint8 **tab);
static SFD mwsfcre_CreateSfd(MWPLY mwply, MwsfdCrePrm *cprm);
static void mwsfcre_SetupInnerPicUsrBuf(MWPLY mwply, Sint8 *buf, Sint32 bsize, Sint32 size);
static void mwsfcre_AttachPicUsrBuf(MWPLY mwply);
static SJ mwsfcre_CreateSj(MWPLY mwply);
static Sint32 mwsfcre_IsOkUsrMalloc(MwsfdCrePrm *cprm);
static void mwsfcre_InitMemMng(MWPLY mwply, MwsfdCrePrm *cprm);
static Sint32 mwsfcre_IsOkCprm(MwsfdCrePrm *cprm);
static Sint32 mwsfcre_MallocCompoWork(MWPLY mwply);
static Sint32 mwsfcre_DecideFtypeByHdrInf(SFD_CREINF *creinf);
static Sint32 mwsfdcre_IsPlayableByHdrInf(MwsfdHdrInf *hdrinf);
static void *mwsfcre_OrgMalloc(MWPLY mwply, Uint32 size);
static void *mwsfcre_UsrMalloc(Uint32 size);
static void mwsfcre_OrgFree(MWPLY mwply, void *ptr);
static void mwsfcre_UsrFree(void *ptr);
static void mwsfcre_AllFree(MWPLY mwply);
static void mwsfcre_IncMallocCnt(MWPLY mwply);
static void mwsfcre_DecMallocCnt(MWPLY mwply);
static Sint32 mwsfcre_GetMallocCnt(MWPLY mwply);

/* the transfers of each file type */
static const SFTRN_FN *const mwsfd_mps_trsetup[SFTRN_NUM] = {
    SFD_tr_in_mem, SFD_tr_sd_mps, SFD_tr_vd_mpv, SFD_tr_ad_adxt, NULL, NULL, SFD_tr_vo_manu, SFD_tr_ao_auto_p,
    SFD_tr_uo,
};
static const SFTRN_FN *const mwsfd_mpv_trsetup[SFTRN_NUM] = {
    SFD_tr_in_mem, NULL, SFD_tr_vd_mpv, NULL, NULL, NULL, SFD_tr_vo_manu, NULL, NULL,
};
static const SFTRN_FN *const mwsfd_vonlysfd_trsetup[SFTRN_NUM] = {
    SFD_tr_in_mem, SFD_tr_sd_mps, SFD_tr_vd_mpv, NULL, NULL, NULL, SFD_tr_vo_manu, NULL, SFD_tr_uo,
};

MwsfdIf mwsfd_if = {
    NULL,
    NULL,
    NULL,
    mwSfdVsync,
    mwSfdExecSvrHndl,
    mwSfdDestroy,
    mwSfdStartFname,
    mwSfdStop,
    mwSfdGetStat,
    mwSfdGetTime,
    mwSfdPause,
    mwSfdSetOutVol,
    mwSfdGetOutVol,
    mwSfdSetOutPan,
    mwSfdGetOutPan,
    mwSfdStartSj,
    mwSfdStartMem,
};

/* SFD_Create's parameters for each file type */
static SFD_CREPRM mwsfd_sfdmps_crepara = {
    (Sint32 *)mwsfd_mps_trsetup, NULL, { 0x10000, 0x50800, 0x12000 }, 0x800, 3, 720, 576, SFD_BUFFMT_ARGB8888,
    NULL, 0,
};
static SFD_CREPRM mwsfd_sfdmpv_crepara = {
    (Sint32 *)mwsfd_mpv_trsetup, NULL, { 0x10000, 0x50800, 0x12000 }, 0x800, 3, 720, 576, SFD_BUFFMT_ARGB8888,
    NULL, 0,
};
static SFD_CREPRM mwsfd_vonlysfd_crepara = {
    (Sint32 *)mwsfd_vonlysfd_trsetup, NULL, { 0x10000, 0x50800, 0x12000 }, 0x800, 3, 720, 576,
    SFD_BUFFMT_ARGB8888, NULL, 0,
};
static SFD_MPVPARA mwsfd_mpvpara = { 192, 240, 352, 480, NULL, 352, 480, 4, NULL };
static SFD_ADXTPARA mwsfd_adxtpara = { MWSFCRE_ADX_BSIZE, 0x120, NULL, 2, 48000, MWSFCRE_ADX_WKSIZE, NULL };
static Sint32 mwsfd_packsize = 0x800;

/* the handle being created: its file stream's ring, and the sizes of its parts */
static Sint8 *mwsfd_sisjadr;
static Sint32 sjb; /* the file stream's ring */
static Sint32 sib; /* SFD's system, video and audio rings */
static Sint32 vib;
static Sint32 aib;
static Sint32 rfb; /* the reference frames */
static Sint32 tab; /* the frames */
static Sint32 adxwk; /* the ADX decoder's handle */
static Sint32 adxibuf; /* and its input ring */

static void mwsfcre_CalcWorkStmBuf(MwsfdCrePrm *cprm, Sint32 *sjb, Sint32 *sib, Sint32 *vib, Sint32 *aib,
                                   Sint32 *adxibuf, Sint32 *adxwk)
{
    Sint32 nstm;
    Sint32 ftype;
    Sint32 bps;

    nstm = cprm->max_stm;
    bps = cprm->max_bps;
    ftype = cprm->ftype;
    if (nstm <= 0) {
        nstm = 1;
    }
    if (ftype == MWSFD_FTYPE_MPV) {
        *sjb = bps / 16384 * nstm * 2048;
        *sib = 0;
        *vib = 0;
        *aib = 0;
        *adxibuf = 0;
        *adxwk = 0;
    } else if (ftype == MWSFD_FTYPE_VONLYSFD) {
        *sjb = bps / 16384 * nstm * 2048;
        *sib = 0;
        *vib = bps / 16384 * 1024 + 0x800;
        *aib = 0;
        *adxibuf = 0;
        *adxwk = 0;
    } else {
        *sjb = bps / 16384 * nstm * 2048;
        *sib = 0;
        *vib = bps / 16384 * 1024 + 0x800;
        *aib = MWSFCRE_ADX_BSIZE;
        *adxibuf = MWSFCRE_ADX_BUFSIZE;
        *adxwk = MWSFCRE_ADX_WKSIZE;
    }
}

/* the largest pictures, and the frames' chroma planes */
static void mwsfcre_CalcFrmRes(MwsfdCrePrm *cprm, Sint32 *max_width, Sint32 *max_height, Sint32 *width,
                               Sint32 *height)
{
    Sint32 w;
    Sint32 h;

    w = cprm->max_width;
    h = cprm->max_height;
    *width = (w / 2 + 31) / 32 * 32;
    *height = h / 2;
    *max_width = w;
    *max_height = h;
}

static void mwsfcre_CalcWorkFrmBuf(MwsfdCrePrm *cprm, Sint32 *rfb, Sint32 *tab)
{
    Sint32 max_width;
    Sint32 max_height;
    Sint32 width;
    Sint32 height;
    Sint32 nfrm;
    Sint32 buffmt;
    Sint32 mbw;
    Sint32 mbh;
    Sint32 size;

    nfrm = cprm->nfrm_pool_wk;
    mwsfcre_CalcFrmRes(cprm, &max_width, &max_height, &width, &height);
    buffmt = mwsfcre_ConvBufFmtFromMwsfd(cprm->buffmt);
    *rfb = max_width * max_height * 9 / 2 + 0x86910;
    mbw = max_width / 16;
    mbh = max_height / 16;
    if (buffmt == SFD_BUFFMT_ARGB8888) {
        size = nfrm * (mbw * mbh * 1024 + 64);
    } else {
        size = nfrm * (mbw * mbh * 384 + 64);
    }
    *tab = size;
}

static Sint32 mwsfcre_ConvBufFmtFromMwsfd(MwsfdBufFmt buffmt)
{
    Sint32 ret;

    switch (buffmt) {
    case MWSFD_BUFFMT_MB_YCC420:
        ret = SFD_BUFFMT_YCC420;
        break;
    case MWSFD_BUFFMT_DEFAULT:
        ret = SFD_BUFFMT_ARGB8888;
        break;
    case MWSFD_BUFFMT_MB_ARGB8888:
        ret = SFD_BUFFMT_ARGB8888;
        break;
    case MWSFD_BUFFMT_PLN_YCC420:
        ret = SFD_BUFFMT_FRMREF;
        break;
    default:
        MWSFSVM_Error("E206011: MwsfdCrePrm: illigal buffmt.");
        ret = SFD_BUFFMT_FRMREF;
        break;
    }
    return ret;
}

static Sint32 mwsfcre_CalcWorkCtrl(MwsfdCrePrm *cprm, Sint32 *wksize, Sint32 *wksize2)
{
    *wksize = MWSFCRE_CTRL_WKSIZE;
    MWSFCRE_ASSERT(*wksize >= (Sint32)sizeof(SFD_OBJ) + 32, "E301091: Internal Error: sfd_hnctrl_work is short.");
    *wksize2 = MWSFCRE_CTRL_WKSIZE2;
    return *wksize + *wksize2;
}

static Sint32 mwsfcre_GetMaxFname(void)
{
    return MWSFCRE_MAX_FNAME;
}

/* the work a handle needs from SFD */
Sint32 mwPlyCalcWorkSfd(MwsfdCrePrm *cprm)
{
    Sint32 sjb;
    Sint32 sib;
    Sint32 vib;
    Sint32 aib;
    Sint32 adxibuf;
    Sint32 adxwk;
    Sint32 rfb;
    Sint32 tab;
    Sint32 ctrl;
    Sint32 ctrl2;
    Sint32 ctrlsize;
    Sint32 fname;
    Sint32 stm;
    Sint32 frm;
    Sint32 wksize;

    mwsfcre_CalcWorkStmBuf(cprm, &sjb, &sib, &vib, &aib, &adxibuf, &adxwk);
    mwsfcre_CalcWorkFrmBuf(cprm, &rfb, &tab);
    ctrlsize = mwsfcre_CalcWorkCtrl(cprm, &ctrl, &ctrl2);
    fname = mwsfcre_GetMaxFname();
    stm = sjb + adxibuf; /* the stream joint and ADX's input */
    frm = rfb + 64;      /* the reference frames, the frame pool and ADX's work */
    frm += tab + adxwk;
    wksize = sib + vib + aib + 64;
    wksize += ctrlsize;
    wksize += stm;
    wksize += frm;
    wksize += fname;
    wksize += MWSFCRE_PUD_BSIZE;
    return wksize;
}

/* and from SFX */
Sint32 mwPlyCalcWorkCompo(MwsfdCrePrm *cprm)
{
    Sint32 wksize;

    wksize = MWSFSFX_CalcHnWorkSiz(cprm->max_width, cprm->max_height);
    if (MWSFTAG_IsUseAinfSj(cprm) == 1) {
        wksize += MWSFCRE_AINF_BSIZE;
    }
    return wksize;
}

Sint32 mwPlyCalcWorkCprmSfd(MwsfdCrePrm *cprm)
{
    if (cprm == NULL) {
        MWSFSVM_Error("E1122613 mwPlyCalcWorkCprmSfd: cprm is NULL.");
        return 0;
    }
    return mwPlyCalcWorkSfd(cprm) + mwPlyCalcWorkCompo(cprm);
}

/* gives SFD the joint the handle reads */
void MWSFCRE_SetSupplySj(MWPLY mwply)
{
    SFBUF_SUPSJ sup;
    SJ sj;
    SFD sfd;

    sj = mwply->sj;
    sfd = mwply->sfd;
    if (sj == NULL) {
        return;
    }
    if (sj == mwply->sjmem) {
        sup.type = SFBUF_SUPSJ_MEM;
        sup.sj = sj;
        sup.buf = mwply->mem_buf;
        sup.bsize = mwply->mem_bsize;
        sup.xsize = 0;
        sup.unused = 0;
    } else if (sj == mwply->sjrbf) {
        sup.type = SFBUF_SUPSJ_RBF;
        sup.sj = sj;
        sup.buf = mwply->rbf_buf;
        sup.bsize = mwply->rbf_bsize;
        sup.xsize = mwply->rbf_xsize;
        sup.unused = 0;
    } else {
        sup.type = mwply->usr_type;
        sup.sj = sj;
        sup.buf = mwply->usr_buf;
        sup.bsize = mwply->usr_bsize;
        sup.xsize = mwply->usr_xsize;
        sup.unused = 0;
    }
    if (SFD_SetSupplySj(sfd, &sup) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_SETSUPPLYSJ);
        MWSFSVM_Error("E20010703B MWSFCRE_SetSupplySj: ");
    }
}

/* the two reference frames */
static Sint32 mwsfcre_MallocRfb(MWPLY mwply, MwsfdCrePrm *cprm, Sint8 **rfb)
{
    Sint32 size[2];
    Sint32 ret;

    ret = 0;
    size[0] = cprm->max_width * cprm->max_height * 9 / 2 + 0x2840;
    size[1] = 0x840D0;
    rfb[0] = MWSFD_Malloc(mwply, size[0]);
    rfb[1] = MWSFD_Malloc(mwply, size[1]);
    if (rfb[0] == NULL || rfb[1] == NULL) {
        ret = -1;
    }
    return ret;
}

/* the frames */
static Sint32 mwsfcre_MallocTab(MWPLY mwply, MwsfdCrePrm *cprm, Sint8 **tab)
{
    Sint32 width;
    Sint32 height;
    Sint32 nfrm;
    Sint32 size;
    Sint32 ret;
    Sint32 i;
    Sint32 buffmt;
    Sint32 mbw;
    Sint32 mbh;

    ret = 0;
    width = cprm->max_width;
    height = cprm->max_height;
    nfrm = cprm->nfrm_pool_wk;
    buffmt = mwsfcre_ConvBufFmtFromMwsfd(cprm->buffmt);
    mbw = width / 16;
    mbh = height / 16;
    if (buffmt == SFD_BUFFMT_ARGB8888) {
        size = mbw * mbh * 1024 + 64;
    } else {
        size = mbw * mbh * 384 + 64;
    }
    for (i = 0; i < nfrm; i++) {
        tab[i] = MWSFD_Malloc(mwply, size);
        if (tab[i] == NULL) {
            ret = -1;
        }
    }
    return ret;
}

static SFD mwsfcre_CreateSfd(MWPLY mwply, MwsfdCrePrm *cprm)
{
    SFD_CREPRM sfdcprm;
    Sint8 *rfbadr[2];
    Sint8 *tabadr[SFMPVF_FRM_NUM];
    Sint32 ctrl;
    Sint32 ctrl2;
    Sint32 max_width;
    Sint32 max_height;
    Sint32 width;
    Sint32 height;
    Sint8 *buf;
    Sint8 *pudbuf;
    Sint32 nfrm;
    Sint32 cprm_width;
    Sint32 cprm_height;
    Sint8 *ctrlbuf;
    Sint32 fname_size;
    Char8 *fname;
    Sint32 ftype;
    Sint8 *sjbuf;
    Sint32 rfbret;
    Sint32 tabret;
    Sint8 *adxibufadr;
    Sint8 *adxwkadr;
    Sint8 *ctrlbuf2;
    SFD sfd;
    Sint32 buffmt;

    ftype = cprm->ftype;
    nfrm = cprm->nfrm_pool_wk;
    cprm_width = cprm->max_width;
    cprm_height = cprm->max_height;
    mwsfcre_CalcWorkStmBuf(cprm, &sjb, &sib, &vib, &aib, &adxibuf, &adxwk);
    mwsfcre_CalcWorkFrmBuf(cprm, &rfb, &tab);
    mwsfcre_CalcWorkCtrl(cprm, &ctrl, &ctrl2);
    fname_size = mwsfcre_GetMaxFname();
    buf = MWSFD_Malloc(mwply, sib + vib + aib + 64);
    sjbuf = MWSFD_Malloc(mwply, sjb + 64);
    rfbret = mwsfcre_MallocRfb(mwply, cprm, rfbadr);
    tabret = mwsfcre_MallocTab(mwply, cprm, tabadr);
    adxibufadr = MWSFD_Malloc(mwply, adxibuf);
    adxwkadr = MWSFD_Malloc(mwply, adxwk);
    pudbuf = MWSFD_Malloc(mwply, MWSFCRE_PUD_BSIZE);
    ctrlbuf = MWSFD_Malloc(mwply, ctrl);
    ctrlbuf2 = MWSFD_Malloc(mwply, ctrl2);
    fname = MWSFD_Malloc(mwply, fname_size);
    if (buf == NULL || sjbuf == NULL || rfbret != 0 || tabret != 0 || adxibufadr == NULL || adxwkadr == NULL ||
        pudbuf == NULL || ctrlbuf == NULL || fname == NULL || ctrlbuf2 == NULL) {
        MWSFSVM_Error("E2053002: not enough work");
        mwsfcre_AllFree(mwply);
        return NULL;
    }
    mwsfd_sisjadr = MWSFCRE_ALIGN64(sjbuf);
    mwsfcre_CalcFrmRes(cprm, &max_width, &max_height, &width, &height);
    mwsfd_mpvpara.width = width;
    mwsfd_mpvpara.height = height;
    mwsfd_mpvpara.max_width = max_width;
    mwsfd_mpvpara.max_height = max_height;
    mwsfd_mpvpara.rfb = NULL;
    mwsfd_mpvpara.rfb_width = max_width;
    mwsfd_mpvpara.rfb_height = max_height;
    mwsfd_mpvpara.nfrm = nfrm;
    mwsfd_mpvpara.frm = NULL;
    mwsfd_adxtpara.buf = adxibufadr;
    mwsfd_adxtpara.work = adxwkadr;
    switch (ftype) {
    case MWSFD_FTYPE_SFD:
        sfdcprm = mwsfd_sfdmps_crepara;
        mwply->rbf_buf = mwsfd_sisjadr;
        mwply->rbf_bsize = sjb - MWSFCRE_RBF_XSIZE;
        mwply->rbf_xsize = MWSFCRE_RBF_XSIZE;
        break;
    case MWSFD_FTYPE_MPV:
        sfdcprm = mwsfd_sfdmpv_crepara;
        mwply->rbf_buf = mwsfd_sisjadr;
        mwply->rbf_bsize = sjb - MWSFCRE_RBF_XSIZE;
        mwply->rbf_xsize = MWSFCRE_RBF_XSIZE;
        break;
    case MWSFD_FTYPE_VONLYSFD:
        sfdcprm = mwsfd_vonlysfd_crepara;
        mwply->rbf_buf = mwsfd_sisjadr;
        mwply->rbf_bsize = sjb - MWSFCRE_RBF_XSIZE;
        mwply->rbf_xsize = MWSFCRE_RBF_XSIZE;
        break;
    }
    sfdcprm.rdunit = mwsfd_packsize;
    if (sib != 0) {
        sib -= sib % mwsfd_packsize;
    }
    buffmt = mwsfcre_ConvBufFmtFromMwsfd(cprm->buffmt);
    sfdcprm.buf = buf;
    sfdcprm.bsize[0] = sib;
    sfdcprm.bsize[1] = vib;
    sfdcprm.bsize[2] = aib;
    sfdcprm.nfrm = nfrm;
    sfdcprm.max_width = cprm_width;
    sfdcprm.max_height = cprm_height;
    sfdcprm.buffmt = buffmt;
    sfdcprm.work = ctrlbuf;
    sfdcprm.wksize = ctrl;
    SFD_SetMpvParaTbl(&mwsfd_mpvpara, rfbadr, tabadr);
    if (ftype == MWSFD_FTYPE_SFD) {
        SFD_SetAdxtPara(&mwsfd_adxtpara);
    }
    SFD_SetSceMpeg(1);
    sfd = SFD_Create(&sfdcprm, 0);
    if (sfd == NULL) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_CREATE);
        MWSFSVM_Error("E20010703C mwPlyCreateSofdec: create error");
        return NULL;
    }
    if (SFD_SetErrFn(sfd, MWSFLIB_SfdErrFunc, mwply) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_SETERRFN);
        MWSFSVM_Error("E20010703D mwPlyCreateSofdec: set errcb");
        return NULL;
    }
    mwply->fname = fname;
    mwply->fname_size = fname_size;
    mwsfcre_SetupInnerPicUsrBuf(mwply, pudbuf, MWSFCRE_PUD_BSIZE, MWSFCRE_PUD_SIZE);
    return sfd;
}

/* the first size bytes keep the last picture's user data; the rest is the default buffer */
static void mwsfcre_SetupInnerPicUsrBuf(MWPLY mwply, Sint8 *buf, Sint32 bsize, Sint32 size)
{
    MWSFD_PICUSRBUF *inner;

    inner = &mwply->picusr_inner;
    mwply->pud_buf = buf;
    mwply->pud_bsize = size;
    mwply->pud = NULL;
    mwply->pud_len = 0;
    inner->buf = buf + size;
    inner->bsize = bsize - size;
    inner->size = size;
    mwply->picusr = inner;
}

static void mwsfcre_AttachPicUsrBuf(MWPLY mwply)
{
    MWSFD_PICUSRBUF *picusr;
    Sint8 *buf;
    Sint32 nbuf;
    Sint32 size;

    picusr = mwply->picusr;
    if (picusr == NULL) {
        MWSFSVM_Error("E02120501: Internal Error: mwsfcre_AttachPicUsrBuf().");
        return;
    }
    buf = picusr->buf;
    size = picusr->size;
    nbuf = mwply->cprm.nfrm_pool_wk + 4;
    if (picusr->bsize < nbuf * size) {
        MWSFSVM_Error("E02120502: mwsfcre_AttachPicUsrBuf(): usrdatbuf is short.");
        return;
    }
    if (MWSFD_GetUsePicUsr() == 1) {
        SFD_SetPicUsrBuf(mwply->sfd, buf, nbuf, size);
        return;
    }
}

/* the user's buffer for the pictures' user data: a unit of size bytes for each frame, and four more; NULL for
   the default */
void mwPlyAttachPicUsrBuf(MWPLY mwply, Sint8 *buf, Sint32 bsize, Sint32 size)
{
    MWSFD_PICUSRBUF *inner;
    MWSFD_PICUSRBUF *usr;

    inner = &mwply->picusr_inner;
    usr = &mwply->picusr_usr;
    if (buf == NULL) {
        usr->buf = NULL;
        usr->bsize = 0;
        usr->size = 0;
        mwply->picusr = inner;
    } else {
        if (bsize < (mwply->cprm.nfrm_pool_wk + 4) * size) {
            MWSFSVM_Error("E02120503: mwPlyAttachPicUsrBuf(): bufsize is short.");
            return;
        }
        usr->buf = buf;
        usr->bsize = bsize;
        usr->size = size;
        mwply->picusr = usr;
    }
    mwsfcre_AttachPicUsrBuf(mwply);
}

void MWSFCRE_DestroySfd(SFD sfd)
{
    if (SFD_Destroy(sfd) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_DESTROY);
        MWSFSVM_Error("E20010703E MWSFCRE_DestroySfd: ");
    }
}

void MWSFCRE_SetCondSfd(MWPLY mwply, MwsfdCrePrm *cprm, Sint32 disp_cycle, Sint32 disp_latency)
{
    SFD sfd;
    Float64 time;
    Sint32 lead;

    sfd = mwply->sfd;
    SFD_SetCond(sfd, SFD_COND_RESET_SUPPLY, 0);
    SFD_SetCond(sfd, 1, 1);
    SFD_SetCond(sfd, SFD_COND_MPV_RECOVER, 0);
    SFD_SetCond(sfd, SFD_COND_PREP_NFRM, 4);
    time = (Float64)(disp_cycle * disp_latency * 1000) + 0.5;
    lead = (Sint32)time;
    if ((Float64)lead > time) {
        lead--;
    }
    SFD_SetCond(sfd, SFD_COND_DRAW_LEAD, lead);
    SFD_SetCond(sfd, SFD_COND_GETFRM_LEAD, lead);
    SFD_SetCond(sfd, SFD_COND_LATE_TIME, lead);
    SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_AUDIO);
    SFD_SetCond(sfd, SFD_COND_STAGNANT_TIME, 0);
    SFD_SetCond(sfd, SFD_COND_TIMESYNC, 0);
    SFD_SetCond(sfd, SFD_COND_Y16, 0);
    SFD_SetMpvCond(sfd, 5, 0);
}

/* puts a handle back as created, for the next play */
Sint32 MWSFCRE_ResetSfdHn(MWPLY mwply)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (SFD_Stop(sfd) != 0) {
        MWSFSVM_Error("E0203261: MWSFCRE_ResetSfdHn: SFD_Stop() failed.");
        return -1;
    }
    if (SFD_SetErrFn(sfd, MWSFLIB_SfdErrFunc, mwply) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_SETERRFN);
        MWSFSVM_Error("E0203262: MWSFCRE_ResetSfdHn: SFD_SetErrFn() failed.");
        return -1;
    }
    mwsfcre_AttachPicUsrBuf(mwply);
    return 0;
}

static SJ mwsfcre_CreateSj(MWPLY mwply)
{
    return SJRBF_Create(mwply->rbf_buf, mwply->rbf_bsize, mwply->rbf_xsize);
}

MWPLY mwPlyCreateSofdec(MwsfdCrePrm *cprm)
{
    MWSFD_LIBWORK *lw;
    MwsfdInitPrm *iprm;
    MWPLY mwply;
    SFD sfd;
    SFX sfx;
    Sint32 i;
    Sint32 sjb;
    Sint32 sib;
    Sint32 vib;
    Sint32 aib;
    Sint32 adxibuf;
    Sint32 adxwk;

    if (cprm == NULL) {
        MWSFSVM_Error("E1122612 mwPlyCreateSofdec : cprm is NULL.");
        return NULL;
    }
    if (mwsfcre_IsOkCprm(cprm) != 1) {
        return NULL;
    }
    lw = MWSFLIB_GetLibWorkPtr();
    iprm = &lw->iprm;
    mwply = &lw->hn[0];
    for (i = 0; i < MWSFD_HN_NUM; i++) {
        mwply = &lw->hn[i];
        if (mwply->used == 0) {
            break;
        }
    }
    if (i == MWSFD_HN_NUM) {
        MWSFLIB_SetErrCode(MWSFD_ERR_NOHN);
        MWSFSVM_Error("W2000 mwPlyCreateSofdec:can't create handle");
        return NULL;
    }
    if (mwsfcre_IsOkUsrMalloc(cprm) == -1) {
        MWSFSVM_Error("E2053006 mwPlyCreateSofdec: Didn't set malloc/free func.");
        return NULL;
    }
    if (mwply != NULL) {
        memset(mwply, 0, sizeof(MWPLY_OBJ));
    }
    mwsfcre_InitMemMng(mwply, cprm);
    mwply->cprm = *cprm;
    sfd = mwsfcre_CreateSfd(mwply, cprm);
    mwply->sfd = sfd;
    if (sfd == NULL) {
        MWSFSVM_Error("E2012 mwPlyCreate:can't create SFD");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwsfcre_AttachPicUsrBuf(mwply);
    mwsfcre_CalcWorkStmBuf(cprm, &sjb, &sib, &vib, &aib, &adxibuf, &adxwk);
    MWSFCRE_SetCondSfd(mwply, cprm, iprm->disp_cycle, iprm->disp_latency);
    mwply->sjrbf = mwsfcre_CreateSj(mwply);
    if (mwply->sjrbf == NULL) {
        MWSFSVM_Error("E2013 mwPlyCreate:can't create SJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwply->sjmem = SJMEM_Create(NULL, 0);
    if (mwply->sjmem == NULL) {
        MWSFSVM_Error("E2020 mwPlyCreate:can't create SJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwply->vtbl = &mwsfd_if;
    mwply->stmbuf_size = sjb;
    mwply->unused1 = 1;
    mwply->playing = 0;
    mwply->stat = MWSFD_STAT_STOP;
    mwply->compo_mode = cprm->compo_mode;
    if (SFD_GetTrHn(sfd, SFTRN_AD, (void **)&mwply->adxt) != 0) {
        mwply->adxt = NULL;
    }
    mwply->unused2 = 1;
    mwply->concat = 0;
    mwply->lsc_term = 0;
    mwply->pause = 0;
    mwply->unused3 = 0;
    mwply->reqsvrbdr = 0;
    MWSFSVR_SetHnMwplySvrFlg(mwply, 0);
    MWSFSVR_SetHnSfdSvrFlg(mwply, 0);
    mwply->frmsync = 1;
    mwply->nskip_disp = 0;
    mwply->stm = MWSTM_Create(mwply->sjrbf);
    if (mwply->stm == NULL) {
        mwSfdDestroy(mwply);
        return NULL;
    }
    MWSFPLY_SetFlowLimit(mwply);
    mwply->lsc = LSC_Create(mwply->sjrbf);
    mwply->entry_cnt = 0;
    LSC_SetStmHndl(mwply->lsc, mwply->stm);
    if (mwsfcre_MallocCompoWork(mwply) == -1) {
        mwSfdDestroy(mwply);
        return NULL;
    }
    sfx = MWSFSFX_Create(mwply->compo_work, mwply->compo_wksize, cprm->max_width, cprm->max_height);
    if (sfx == NULL) {
        MWSFSVM_Error("E201185: can't create SfxHn");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwply->sfx = sfx;
    MWSFSFX_SetCompoMode(mwply, mwply->cprm.compo_mode);
    mwply->ainf_sj = MWSFTAG_CreateAinfSj(mwply);
    if (MWSFTAG_SetAinfSj(mwply) != 0) {
        MWSFSVM_Error("E201212 mwPlyCreate: can't set AddInfSJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    MWSFTAG_InitTagInf(mwply);
    mwply->used = 1;
    return mwply;
}

/* without a work area, the user's allocator must be set */
static Sint32 mwsfcre_IsOkUsrMalloc(MwsfdCrePrm *cprm)
{
    MWSFD_LIBWORK *lw;
    Sint32 ret;

    lw = MWSFLIB_GetLibWorkPtr();
    ret = 0;
    if (cprm->work == NULL) {
        if (lw->mallocfn == NULL) {
            ret = -1;
        } else {
            ret = 0;
        }
        if (lw->freefn == NULL) {
            ret = -1;
        }
    }
    return ret;
}

static void mwsfcre_InitMemMng(MWPLY mwply, MwsfdCrePrm *cprm)
{
    MWSFD_MEMMNG *memmng;
    Sint32 i;

    memmng = &mwply->memmng;
    memmng->work = cprm->work;
    memmng->wksize = cprm->wksize;
    memmng->ptr = cprm->work;
    memmng->used = 0;
    mwply->nmem = 0;
    for (i = MWSFD_MEM_NUM - 1; i >= 0; i--) {
        mwply->mem[i] = NULL;
    }
}

static Sint32 mwsfcre_IsOkCprm(MwsfdCrePrm *cprm)
{
    Sint32 ret;

    ret = 1;
    if (cprm->ftype == MWSFD_FTYPE_MPV) {
        MWSFSVM_Error("E3012100: M1V Decode is not support yet.");
        ret = 0;
    }
    if (cprm->buffmt > MWSFD_BUFFMT_MB_ARGB8888) {
        MWSFSVM_Error("E3012101: Buffer format is invalid.");
        ret = 0;
    }
    return ret;
}

/* SFX's work, and the additional information joint's buffer */
static Sint32 mwsfcre_MallocCompoWork(MWPLY mwply)
{
    MwsfdCrePrm *cprm;
    Sint32 wksize;
    Sint8 *work;
    Sint8 *buf;

    cprm = &mwply->cprm;
    wksize = MWSFSFX_CalcHnWorkSiz(cprm->max_width, cprm->max_height);
    work = MWSFD_Malloc(mwply, wksize);
    if (work == NULL) {
        MWSFSVM_Error("E2053003: not enough work: sfx_wk");
        mwsfcre_AllFree(mwply);
        return -1;
    }
    mwply->compo_work = work;
    mwply->compo_wksize = wksize;
    if (MWSFTAG_IsUseAinfSj(cprm) == 1) {
        buf = MWSFD_Malloc(mwply, MWSFCRE_AINF_BSIZE);
        if (buf == NULL) {
            MWSFSVM_Error("E2053004: not enough work: ainfsj_buf");
            mwsfcre_AllFree(mwply);
            return -1;
        }
        mwply->ainf_buf = buf;
        mwply->ainf_bsize = MWSFCRE_AINF_BSIZE;
    } else {
        mwply->ainf_buf = NULL;
        mwply->ainf_bsize = 0;
    }
    return 0;
}

void mwSfdDestroy(MWPLY mwply)
{
    if (mwply == NULL) {
        return;
    }
    mwSfdStopDec(mwply);
    mwply->used = 0;
    MWSFTAG_DestroyAinfSj(mwply);
    if (mwply->sfx != NULL) {
        MWSFSFX_Destroy(mwply->sfx);
    }
    if (mwply->lsc != NULL) {
        LSC_Destroy(mwply->lsc);
    }
    if (mwply->stm != NULL) {
        MWSTM_Destroy(mwply->stm);
    }
    if (mwply->sjrbf != NULL) {
        mwply->sjrbf->vtbl->Destroy(mwply->sjrbf);
    }
    if (mwply->sjmem != NULL) {
        mwply->sjmem->vtbl->Destroy(mwply->sjmem);
    }
    if (mwply->sfd != NULL) {
        MWSFCRE_DestroySfd(mwply->sfd);
    }
    MWSST_Destroy(&mwply->sst);
    mwsfcre_AllFree(mwply);
    if (mwsfcre_GetMallocCnt(mwply) != 0) {
        MWSFSVM_Error("E2053005: forgot free.");
    }
    memset(mwply, 0, sizeof(MWPLY_OBJ));
    mwply->used = 0;
    mwply->vtbl = &mwsfd_if;
}

/* what a stream's start says about it */
void mwPlyGetHdrInf(Uint8 *buf, Sint32 bsize, MwsfdHdrInf *hdrinf)
{
    MwsfdHdrInf inf;
    SFD_CREINF creinf;

    if (buf == NULL || hdrinf == NULL) {
        MWSFSVM_Error("E204161: mwPlyGetHdrInf(): NULL pointer");
        return;
    }
    if (bsize <= 0) {
        MWSFSVM_Error("E204162: mwPlyGetHdrInf(): bufsize error");
        return;
    }
    memset(&inf, 0, sizeof(inf));
    SFD_AnalyCreInf(buf, bsize, &creinf);
    if (creinf.sfd == 0 || creinf.playable == 0) {
        *hdrinf = inf;
        hdrinf->playable = 0;
        return;
    }
    inf.ftype = mwsfcre_DecideFtypeByHdrInf(&creinf);
    inf.width = creinf.width;
    inf.height = creinf.height;
    inf.fps = creinf.picrate;
    inf.sfreq = creinf.sfreq;
    inf.nch = creinf.nch;
    MWSFFRM_AnalyTotalFrmNum(buf, bsize, &inf);
    inf.playable = mwsfdcre_IsPlayableByHdrInf(&inf);
    *hdrinf = inf;
}

static Sint32 mwsfcre_DecideFtypeByHdrInf(SFD_CREINF *creinf)
{
    Sint32 ftype;

    ftype = MWSFD_FTYPE_NONE;
    if (creinf->trsd == NULL) {
        if (creinf->trvd != NULL && creinf->trad == NULL) {
            ftype = MWSFD_FTYPE_MPV;
        }
    } else if (creinf->trad == NULL) {
        ftype = MWSFD_FTYPE_VONLYSFD;
    } else {
        ftype = MWSFD_FTYPE_SFD;
    }
    return ftype;
}

static Sint32 mwsfdcre_IsPlayableByHdrInf(MwsfdHdrInf *hdrinf)
{
    Sint32 ret;

    if (hdrinf->ftype == MWSFD_FTYPE_NONE) {
        return 0;
    }
    if (hdrinf->width * hdrinf->height > MWSFCRE_MAX_PIXELS) {
        return 0;
    }
    if (hdrinf->ftype == MWSFD_FTYPE_MPV) {
        return 0;
    }
    if (hdrinf->ftype == MWSFD_FTYPE_SFD) {
        switch (hdrinf->sfreq) {
        case 0:
        case 6000:
        case 12000:
        case 24000:
        case 48000:
            break;
        default:
            return 0;
        }
    }
    return 1;
}

/* the user's allocator, for the handles created without a work area */
void mwPlySetMallocFn(MWSFD_MALLOCFN mallocfn, MWSFD_FREEFN freefn, void *obj)
{
    MWSFD_LIBWORK *lw;

    lw = MWSFLIB_GetLibWorkPtr();
    lw->mallocfn = mallocfn;
    lw->freefn = freefn;
    lw->mallocobj = obj;
}

/* a block of the handle's memory, which mwSfdDestroy frees */
void *MWSFD_Malloc(MWPLY mwply, Sint32 size)
{
    void *ptr;

    if (mwply->nmem >= MWSFD_MEM_NUM) {
        MWSFSVM_Error("E2053001 MWSFD_Malloc: cnt over.");
        return NULL;
    }
    if (size < 0) {
        return NULL;
    }
    if (mwply->memmng.work != NULL) {
        ptr = mwsfcre_OrgMalloc(mwply, size);
    } else {
        ptr = mwsfcre_UsrMalloc(size);
    }
    if (ptr != NULL) {
        mwply->mem[mwply->nmem] = ptr;
        mwsfcre_IncMallocCnt(mwply);
    }
    return ptr;
}

/* from the work area, which is never given back */
static void *mwsfcre_OrgMalloc(MWPLY mwply, Uint32 size)
{
    MWSFD_MEMMNG *memmng;
    Uint32 used;
    Char8 *ptr;

    memmng = &mwply->memmng;
    used = memmng->used + size;
    ptr = NULL;
    if (used <= memmng->wksize) {
        ptr = memmng->ptr;
        memmng->used = used;
        memmng->ptr = ptr + size;
    }
    return ptr;
}

static void *mwsfcre_UsrMalloc(Uint32 size)
{
    MWSFD_LIBWORK *lw;

    lw = MWSFLIB_GetLibWorkPtr();
    return lw->mallocfn(lw->mallocobj, size);
}

void MWSFD_Free(MWPLY mwply, void *ptr)
{
    if (mwply->memmng.work != NULL) {
        mwsfcre_OrgFree(mwply, ptr);
    } else {
        mwsfcre_UsrFree(ptr);
    }
    mwsfcre_DecMallocCnt(mwply);
}

static void mwsfcre_OrgFree(MWPLY mwply, void *ptr)
{
}

static void mwsfcre_UsrFree(void *ptr)
{
    MWSFD_LIBWORK *lw;

    lw = MWSFLIB_GetLibWorkPtr();
    lw->freefn(lw->mallocobj, ptr);
}

static void mwsfcre_AllFree(MWPLY mwply)
{
    Sint32 i;

    for (i = MWSFD_MEM_NUM - 1; i >= 0; i--) {
        if (mwply->mem[i] != NULL) {
            MWSFD_Free(mwply, mwply->mem[i]);
            mwply->mem[i] = NULL;
        }
    }
}

static void mwsfcre_IncMallocCnt(MWPLY mwply)
{
    mwply->nmem++;
}

static void mwsfcre_DecMallocCnt(MWPLY mwply)
{
    mwply->nmem--;
}

static Sint32 mwsfcre_GetMallocCnt(MWPLY mwply)
{
    return mwply->nmem;
}
