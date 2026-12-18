/* CRI MWSFSFX: a handle's frame converter. A frame given out is described to SFX, which converts it to the format
   the game draws. MWSFTAG reads the additional information's tags (CRITAGS) from SFD's user stream 2 and gives SFX
   the ones it needs (SFXINFS). */
#include "cri_mpv.h"
#include "cri_mwsfd.h"
#include "stddef.h"
#include "string.h"

#define MWSFTAG_USR_CH 2 /* the user stream the tags come in */
#define MWSFTAG_USRBUF_MIN 0x20000 /* mwPlyAttachAddInfBuf's smallest buffer */

static void mwsfsfx_SfxErrCbFn(void *obj, Char8 *msg);
static void mwsfsfx_CnvFrmInfToSfx(MWPLY mwply, MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm);
static void MWSFSFX_SetOutBufSize(MWPLY mwply, Sint32 width, Sint32 height, Sint32 unitw);
static void mwsftag_GetAinfFromSj(MWPLY mwply);
static void mwsftag_GetSFXinfFromAinf(MWPLY mwply);

void MWSFSFX_Init(void)
{
    SFX_Init();
    SFX_SetErrFn(mwsfsfx_SfxErrCbFn, NULL);
}

static void mwsfsfx_SfxErrCbFn(void *obj, Char8 *msg)
{
    MWSFSVM_Error(msg);
}

void MWSFSFX_Finish(void)
{
    SFX_Finish();
}

/* the same for any frame size */
Sint32 MWSFSFX_CalcHnWorkSiz(Sint32 width, Sint32 height)
{
    return SFX_HN_WKSIZE;
}

SFX MWSFSFX_Create(Sint8 *work, Sint32 wksize, Sint32 width, Sint32 height)
{
    return SFX_Create(work, wksize, width, height);
}

void MWSFSFX_Destroy(SFX sfx)
{
    SFX_Destroy(sfx);
}

SFX MWSFSFX_GetSfxHn(MWPLY mwply)
{
    return mwply->sfx;
}

void MWSFSFX_SetSfxHn(MWPLY mwply, SFX sfx)
{
    mwply->sfx = sfx;
}

void MWSFD_CnvFrmInfToSfx(MWPLY mwply, MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm)
{
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, sfxfrm);
}

static Sint32 mwsfsfx_CnvFrmFmtTypeToSfx(MwsfdBufFmt buffmt);
static void mwsfsfx_SetYcc420plnInfToSfx(MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm);
static void mwsfsfx_SetNfrm(MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm);
static void mwsfsfx_SetSfxBufInf(SFX_BUFINF *bufinf, void *ptr, Sint32 pitch, Sint32 nrow);
static void mwsfsfx_SetSfxInfTag(MWPLY mwply, MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm);
static void mwsfsfx_SetFrmDetail(MWPLY mwply, SFX_FRMINF *sfxfrm);
static Sint32 mwsfsfx_CnvPictureStructure(MWPLY mwply);
static SfxCformat mwsfsfx_CnvSfxChromaFormat(MWPLY mwply);
static Sint32 mwsfsfx_CnvSfxChromaPos(MwsfdChromaPos pos);

static void mwsfsfx_CnvFrmInfToSfx(MWPLY mwply, MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm)
{
    sfxfrm->type = mwsfsfx_CnvFrmFmtTypeToSfx(frm->buffmt);
    mwsfsfx_SetYcc420plnInfToSfx(frm, sfxfrm);
    mwsfsfx_SetNfrm(frm, sfxfrm);
    mwsfsfx_SetSfxInfTag(mwply, frm, sfxfrm);
    mwsfsfx_SetFrmDetail(mwply, sfxfrm);
}

static Sint32 mwsfsfx_CnvFrmFmtTypeToSfx(MwsfdBufFmt buffmt)
{
    Sint32 type;

    switch (buffmt) {
    case MWSFD_BUFFMT_MB_YCC420:
        type = SFX_FRMFMT_YCC420MB;
        break;
    case MWSFD_BUFFMT_MB_ARGB8888:
        type = SFX_FRMFMT_ARGB8888MB;
        break;
    case MWSFD_BUFFMT_PLN_YCC420:
        type = SFX_FRMFMT_YCC420PLN;
        break;
    default:
        MWSFSVM_Error("E201184 : MwsfdBufFmt value is invalid.");
        type = SFX_FRMFMT_YCC420PLN;
        break;
    }
    return type;
}

/* the planes, found in the frame's buffer for a planar frame */
static void mwsfsfx_SetYcc420plnInfToSfx(MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm)
{
    MwsfdYccPlane ycc;
    Sint32 width;
    Sint32 height;

    height = frm->height;
    width = frm->width;
    sfxfrm->width = width;
    sfxfrm->height = height;
    if (frm->buffmt != MWSFD_BUFFMT_PLN_YCC420) {
        mwsfsfx_SetSfxBufInf(&sfxfrm->y, frm->bufadr, width, height);
        return;
    }
    mwPlyCalcYccPlane(frm->bufadr, width, height, &ycc);
    mwsfsfx_SetSfxBufInf(&sfxfrm->y, ycc.y_ptr, ycc.y_width, height);
    mwsfsfx_SetSfxBufInf(&sfxfrm->cb, ycc.cb_ptr, ycc.cb_width, height);
    mwsfsfx_SetSfxBufInf(&sfxfrm->cr, ycc.cr_ptr, ycc.cr_width, height);
}

static void mwsfsfx_SetNfrm(MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm)
{
    sfxfrm->nfrm = frm->fno_per_file;
}

static void mwsfsfx_SetSfxBufInf(SFX_BUFINF *bufinf, void *ptr, Sint32 pitch, Sint32 nrow)
{
    bufinf->ptr = ptr;
    bufinf->pitch = pitch;
    bufinf->nrow = nrow;
}

static void mwsfsfx_SetSfxInfTag(MWPLY mwply, MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm)
{
    Sint8 *tag;
    Sint32 taglen;

    SFX_GetTagInf(mwply->sfx, &tag, &taglen);
    sfxfrm->tag = tag;
    sfxfrm->taglen = taglen;
    sfxfrm->unused2[0] = 0;
    sfxfrm->unused2[1] = 0;
}

static void mwsfsfx_SetFrmDetail(MWPLY mwply, SFX_FRMINF *sfxfrm)
{
    SFX_FRMDTL *dtl;
    MWSFD_FRMDETAIL *detail;

    dtl = &sfxfrm->dtl;
    dtl->pstruct = mwsfsfx_CnvPictureStructure(mwply);
    detail = &mwply->frmdetail;
    dtl->chroma_fmt = mwsfsfx_CnvSfxChromaFormat(mwply);
    dtl->progressive_frame = detail->progressive_frame;
    dtl->top_field_first = detail->top_field_first;
    dtl->repeat_first_field = detail->repeat_first_field;
    dtl->chroma_pos_x = mwsfsfx_CnvSfxChromaPos(detail->chromapos[0]);
    dtl->chroma_pos_y = mwsfsfx_CnvSfxChromaPos(detail->chromapos[1]);
}

static Sint32 mwsfsfx_CnvPictureStructure(MWPLY mwply)
{
    Sint32 pstruct;

    pstruct = SFX_PSTRUCT_FRAME;
    switch (mwply->frmdetail.picture_structure) {
    case MPV_PSTRUCT_TOP:
        pstruct = SFX_PSTRUCT_TOP;
        break;
    case MPV_PSTRUCT_BOTTOM:
        pstruct = SFX_PSTRUCT_BOTTOM;
        break;
    case MPV_PSTRUCT_FRAME:
        pstruct = SFX_PSTRUCT_FRAME;
        break;
    default:
        MWSFSVM_Error("E301272 : picture_structure is invalid.");
        break;
    }
    return pstruct;
}

static SfxCformat mwsfsfx_CnvSfxChromaFormat(MWPLY mwply)
{
    SfxCformat cformat;

    cformat = SFX_CFMT_420;
    switch (mwply->frmdetail.chroma_format) {
    case 1:
        cformat = SFX_CFMT_420;
        break;
    case 2:
        cformat = SFX_CFMT_422;
        break;
    case 3:
        cformat = SFX_CFMT_444;
        break;
    default:
        MWSFSVM_Error("E301273 : chroma_format is invalid.");
        break;
    }
    return cformat;
}

static Sint32 mwsfsfx_CnvSfxChromaPos(MwsfdChromaPos pos)
{
    Sint32 sfxpos;

    sfxpos = 1;
    switch (pos) {
    case MWSFD_CHROMAPOS_0:
        sfxpos = 0;
        break;
    case MWSFD_CHROMAPOS_1:
        sfxpos = 1;
        break;
    default:
        MWSFSVM_Error("E301274 : chromapos is invalid.");
        break;
    }
    return sfxpos;
}

void MWSFD_SetSfxCnvTbl(MWPLY mwply, Sint32 no, void *tbl)
{
    SFX_SetCnvTable(mwply->sfx, no, tbl);
}

void *MWSFD_GetSfxCnvTbl(MWPLY mwply, Sint32 no)
{
    return SFX_GetCnvTable(mwply->sfx, no);
}

void mwPlyFxCnvFrmARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E201195: mwPlyFxCnvFrmARGB8888: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E201196: mwPlyFxCnvFrmARGB8888: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmARGB8888(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E201197: mwPlyFxCnvFrmYUV422: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E201198: mwPlyFxCnvFrmYUV422: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmYUV422(sfx, &sfxfrm, out);
}

/* the luma at yout, and the chroma at cout */
void mwPlyFxCnvFrmY84C44(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *yout, Uint8 *cout)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E201199: mwPlyFxCnvFrmYUV422: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E2011910: mwPlyFxCnvFrmYUV422: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmY84C44(sfx, &sfxfrm, yout, cout);
}

void mwPlyFxCnvFrmMbARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E212176: mwPlyFxCnvFrmMbARGB8888: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E212177: mwPlyFxCnvFrmMbARGB8888: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmARGB8888Mb(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmRGB888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E301284: mwPlyFxCnvFrmRGB888: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E301285: mwPlyFxCnvFrmRGB888: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmRGB888(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmZ16(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011911: mwPlyFxCnvFrmZ16: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E2011912: mwPlyFxCnvFrmZ16: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmZ16(sfx, &sfxfrm, out);
}

void mwPlyFxCnvFrmZ32(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011913: mwPlyFxCnvFrmZ32: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E2011914: mwPlyFxCnvFrmZ32: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmZ32(sfx, &sfxfrm, out);
}

/* the modes that read the frames' Z need the additional information's joint, made at the handle's creation */
void mwPlyFxSetCompoMode(MWPLY mwply, Sint32 mode)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E201214: mwPlyFxSetCompoMode: handle is invalid.");
        return;
    }
    if (mwply->ainf_sj == NULL) {
        if (mode == MWSFD_COMPO_Z) {
            MWSFSVM_Error("E204011: mwPlyFxSetCompoMode: COMPO_Z needs setting in MWPLY Creation.");
            return;
        }
        if (mode == MWSFD_COMPO_AUTO) {
            MWSFSVM_Error("E204012: mwPlyFxSetCompoMode: COMPO_AUTO needs setting in MWPLY Creation.");
            return;
        }
    }
    MWSFSFX_SetCompoMode(mwply, mode);
}

void MWSFSFX_SetCompoMode(MWPLY mwply, Sint32 mode)
{
    SFX_SetCompoMode(MWSFSFX_GetSfxHn(mwply), mode);
}

Sint32 mwPlyFxGetCompoMode(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011915: mwPlyFxGetCompoMode: handle is invalid.");
        return 0;
    }
    return SFX_GetCompoMode(MWSFSFX_GetSfxHn(mwply));
}

void MWSFSFX_SetColAdj(MWPLY mwply, Sint32 sw)
{
    SFX_SetColAdj(mwply->sfx, sw);
}

void MWSFD_SetColAdj(MWPLY mwply, Sint32 sw)
{
    MWSFSFX_SetColAdj(mwply, sw);
}

Sint32 MWSFD_GetColAdj(MWPLY mwply)
{
    return SFX_GetColAdj(mwply->sfx);
}

void mwPlyFxSetOutBufPitchHeight(MWPLY mwply, Sint32 pitch, Sint32 height)
{
    MWSFSFX_SetOutBufSize(mwply, pitch, height, 0);
}

void mwPlyFxGetOutBufPitchHeight(MWPLY mwply, Sint32 *pitch, Sint32 *height)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E307092: mwPlyFxGetOutBufPitchHeight: handle is invalid.");
        return;
    }
    SFX_GetOutBufSize(MWSFSFX_GetSfxHn(mwply), pitch, height);
}

void mwPlyFxSetOutBufSize(MWPLY mwply, Sint32 width, Sint32 height)
{
    MWSFSFX_SetOutBufSize(mwply, width, height, 0);
}

void mwPlyFxGetOutBufSize(MWPLY mwply, Sint32 *width, Sint32 *height)
{
    mwPlyFxGetOutBufPitchHeight(mwply, width, height);
}

static void MWSFSFX_SetOutBufSize(MWPLY mwply, Sint32 width, Sint32 height, Sint32 unitw)
{
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E306091: MWSFSFX_SetOutBufSize: handle is invalid.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    SFX_SetOutBufSize(sfx, width, height);
    SFX_SetUnitWidth(sfx, unitw);
}

void mwPlyFxSetOutZscale(MWPLY mwply, Sint32 scale)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011918: mwPlyFxSetOutZscale: handle is invalid.");
        return;
    }
    SFX_SetOutZscale(MWSFSFX_GetSfxHn(mwply), scale);
}

Sint32 mwPlyFxGetOutZscale(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011919: mwPlyFxGetOutZscale: handle is invalid.");
        return 0;
    }
    return SFX_GetOutZscale(MWSFSFX_GetSfxHn(mwply));
}

void mwPlyFxSetOutZoffset(MWPLY mwply, Sint32 ofst)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011920: mwPlyFxSetOutZoffset: handle is invalid.");
        return;
    }
    SFX_SetOutZoffset(MWSFSFX_GetSfxHn(mwply), ofst);
}

Sint32 mwPlyFxGetOutZoffset(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2011921: mwPlyFxGetOutZoffset: handle is invalid.");
        return 0;
    }
    return SFX_GetOutZoffset(MWSFSFX_GetSfxHn(mwply));
}

static Sint32 mwsftag_IsPlayM1V(MWPLY mwply)
{
    return mwply->cprm.ftype == MWSFD_FTYPE_MPV;
}

Sint32 MWSFTAG_IsUseAinfSj(MwsfdCrePrm *cprm)
{
    Sint32 use;

    switch (cprm->compo_mode) {
    case MWSFD_COMPO_AUTO:
    case MWSFD_COMPO_Z:
        use = 1;
        break;
    default:
        use = 0;
        break;
    }
    return use;
}

/* the joint, in its buffer in the handle's work; with none the handle is destroyed */
SJ MWSFTAG_CreateAinfSj(MWPLY mwply)
{
    SJ sj;

    if (MWSFTAG_IsUseAinfSj(&mwply->cprm) == 0) {
        return NULL;
    }
    sj = SJRBF_Create(mwply->ainf_buf, mwply->ainf_bsize, 0);
    if (sj == NULL) {
        MWSFSVM_Error("E201211 mwPlyCreate: can't create AddInfSJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    return sj;
}

void MWSFTAG_DestroyAinfSj(MWPLY mwply)
{
    SJ sj;

    sj = mwply->ainf_sj;
    if (sj != NULL) {
        sj->vtbl->Destroy(sj);
    }
}

/* SFD sends user stream 2 to the joint; a video stream has none */
Sint32 MWSFTAG_SetAinfSj(MWPLY mwply)
{
    SJ sj;

    if (mwsftag_IsPlayM1V(mwply) == 1) {
        return 0;
    }
    sj = mwply->ainf_sj;
    if (sj == NULL) {
        return 0;
    }
    if (SFD_SetUsrSj(mwply->sfd, MWSFTAG_USR_CH, sj, NULL) != 0) {
        return -1;
    }
    return 0;
}

void MWSFTAG_InitTagInf(MWPLY mwply)
{
    MWSFD_AINF *ainf;

    ainf = &mwply->ainf;
    ainf->set = 0;
    ainf->buf = NULL;
    ainf->len = 0;
    mwply->ainf_cnt = -1;
}

void MWSFTAG_ResetAinfSj(MWPLY mwply)
{
    SJ sj;

    sj = mwply->ainf_sj;
    if (sj != NULL) {
        sj->vtbl->Reset(sj);
    }
}

/* reads the tags once for each file */
void MWSFTAG_SetTagInf(MWPLY mwply)
{
    MWSFD_AINF *ainf;

    ainf = &mwply->ainf;
    if (mwply->ainf_sj == NULL) {
        return;
    }
    if (ainf->set == 1) {
        return;
    }
    mwsftag_GetAinfFromSj(mwply);
    mwsftag_GetSFXinfFromAinf(mwply);
}

void MWSFTAG_UpdateTagInf(MWPLY mwply)
{
    if (mwply->ainf_sj == NULL) {
        return;
    }
    mwsftag_GetAinfFromSj(mwply);
    mwsftag_GetSFXinfFromAinf(mwply);
}

/* the tags are copied to the user's buffer and the joint emptied, or used in place and the stream cut off */
static void mwsftag_GetAinfFromSj(MWPLY mwply)
{
    MWSFD_AINF *ainf;
    MWSFD_AINFBUF *usr;
    SJ sj;
    SJCK ck;
    SJCK tags;
    SJCK all;
    Sint32 nbyte;

    ainf = &mwply->ainf;
    sj = mwply->ainf_sj;
    nbyte = sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
    if (nbyte == 0) {
        ainf->buf = NULL;
        ainf->len = 0;
        ainf->set = 1;
        return;
    }
    ck.data = mwply->ainf_buf;
    ck.len = nbyte;
    if (SJ_SearchTag(&ck, "CRITAGS", "CRITAGE", &tags) == NULL) {
        ainf->buf = NULL;
        ainf->len = 0;
        ainf->set = 1;
        return;
    }
    usr = &mwply->ainf_usr;
    if (usr->buf != NULL) {
        memcpy(usr->buf, tags.data, tags.len);
        ainf->buf = usr->buf;
        ainf->len = tags.len;
        ainf->set = 1;
        sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &all);
        sj->vtbl->PutChunk(sj, SJ_LIN_FREE, &all);
        sj->vtbl->Reset(sj);
    } else {
        ainf->buf = tags.data;
        ainf->len = tags.len;
        ainf->set = 1;
        MWSFTAG_ClearUsrSj(mwply);
    }
}

void mwPlyAttachAddInfBuf(MWPLY mwply, Sint8 *buf, Sint32 bsize)
{
    MWSFD_AINFBUF *usr;

    usr = &mwply->ainf_usr;
    if (bsize < MWSFTAG_USRBUF_MIN) {
        MWSFSVM_Error("W2121001 : mwPlyAttachAddInfBuf(): bufsize is short.");
    }
    usr->buf = buf;
    usr->bsize = bsize;
}

/* SFX's tags, within the additional information's */
static void mwsftag_GetSFXinfFromAinf(MWPLY mwply)
{
    MWSFD_AINF *ainf;
    SFX sfx;
    SJCK ck;
    SJCK tags;

    ainf = &mwply->ainf;
    sfx = mwply->sfx;
    if (ainf->buf == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
        return;
    }
    ck.data = ainf->buf;
    ck.len = ainf->len;
    if (SJ_SearchTag(&ck, "SFXINFS", "SFXINFE", &tags) == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
        return;
    }
    SFX_SetTagInf(sfx, tags.data, tags.len);
}

Sint32 MWSFTAG_ClearUsrSj(MWPLY mwply)
{
    if (mwsftag_IsPlayM1V(mwply) == 1) {
        return 0;
    }
    if (mwply->ainf_sj == NULL) {
        return 0;
    }
    if (SFD_SetUsrSj(mwply->sfd, MWSFTAG_USR_CH, NULL, NULL) != 0) {
        return -1;
    }
    return 0;
}

void mwPlyFxSetZclip(MWPLY mwply, Float32 znear, Float32 zfar)
{
    SFX_SetZclip(mwply->sfx, znear, zfar);
}

void mwPlyFxGetZclip(MWPLY mwply, Float32 *znear, Float32 *zfar)
{
    SFX_GetZclip(mwply->sfx, znear, zfar);
}

void MWSFD_GetAinfAll(MWPLY mwply, Sint8 **buf, Sint32 *len)
{
    MWSFD_AINF *ainf;

    ainf = &mwply->ainf;
    *buf = ainf->buf;
    *len = ainf->len;
}

void MWSFD_GetAinfFx(MWPLY mwply, Sint8 **buf, Sint32 *len)
{
    Sint8 *tag;
    Sint32 taglen;

    SFX_GetTagInf(mwply->sfx, &tag, &taglen);
    *buf = tag;
    *len = taglen;
}

void MWSFD_GetZfrmRange(MWPLY mwply, MwsfdFrmInf *frm, Sint32 *zmin, Sint32 *zmax)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_GetZfrmRange(sfx, &sfxfrm, zmin, zmax);
}

void mwPlyFxSetLumiPrm(MWPLY mwply, Sint32 lumi1, Sint32 lumi2, MwsfdLumiSw sw)
{
    SFX_SetALumiPrm(MWSFSFX_GetSfxHn(mwply), lumi1, lumi2, sw == MWSFD_LUMISW_ON);
}

void mwPlyFxGetLumiPrm(MWPLY mwply, Sint32 *lumi1, Sint32 *lumi2, MwsfdLumiSw *sw)
{
    Sint32 l1;
    Sint32 l3;
    Sint32 l2;

    SFX_GetALumiPrm(MWSFSFX_GetSfxHn(mwply), &l1, &l2, &l3);
    *lumi1 = l1;
    if (l3 == 1) {
        *sw = MWSFD_LUMISW_ON;
    } else {
        *sw = MWSFD_LUMISW_OFF;
    }
    *lumi2 = l2;
}

void MWSFD_MakeTblZ16(MWPLY mwply, MwsfdFrmInf *frm)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E202283: MWSFD_MakeTblZ16: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E202284: MWSFD_MakeTblZ16: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_MakeTblZ16(sfx, &sfxfrm);
}

void MWSFD_MakeTblZ32(MWPLY mwply, MwsfdFrmInf *frm)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E202285: MWSFD_MakeTblZ32: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E202286: MWSFD_MakeTblZ32: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_MakeTblZ32(sfx, &sfxfrm);
}

void MWSFSFX_SetPicUsrDat(MWPLY mwply, Sint8 *pud, Sint32 len)
{
    SFX_SetPicUsrDat(mwply->sfx, pud, len);
}

Sint32 MWSFSFX_IsFrmCcs(MWPLY mwply)
{
    return SFX_GetTypeCcs(mwply->sfx);
}

Sint32 MWSFD_IsFrmDivField(MWPLY mwply)
{
    return SFX_GetTypeDivField(mwply->sfx);
}

Sint32 MWSFD_IsFrmCcs(MWPLY mwply)
{
    return MWSFSFX_IsFrmCcs(mwply);
}

Sint32 MWSFD_IsFrmInterlace(MWPLY mwply)
{
    return SFX_GetTypeInterlace(mwply->sfx);
}

void MWSFD_SetSplitField(MWPLY mwply, Sint32 sw)
{
    SFX_SetSplitField(mwply->sfx, sw);
}

Sint32 MWSFD_GetSplitField(MWPLY mwply)
{
    return SFX_GetSplitField(mwply->sfx);
}

void MWSFD_SetProgOut(MWPLY mwply, Sint32 sw)
{
    SFX_SetProgOut(mwply->sfx, sw);
}

Sint32 MWSFD_GetProgOut(MWPLY mwply)
{
    return SFX_GetProgOut(mwply->sfx);
}

void MWSFD_SetCcirFx(Sint32 fx)
{
    SFX_SetCcirFx(fx);
}

Sint32 MWSFD_GetCcirFx(void)
{
    return SFX_GetCcirFx();
}

/* the frame's upper half */
void MWSFD_CnvFrmUpHalfARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    MWSFD_CnvFrmClipARGB8888(mwply, frm, out, 0, 0, frm->width, frm->height / 2);
}

/* and its lower half */
void MWSFD_CnvFrmLowHalfARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    MWSFD_CnvFrmClipARGB8888(mwply, frm, out, 0, frm->height / 2, frm->width, frm->height / 2);
}

void MWSFD_CnvFrmClipARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out, Sint32 x, Sint32 y, Sint32 width, Sint32 height)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E306165: MWSFD_CnvFrmClipARGB8888: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E306166: MWSFD_CnvFrmClipARGB8888: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmClipARGB8888(sfx, &sfxfrm, out, x, y, width, height);
}

void MWSFD_CnvFrmUpHalfYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    MWSFD_CnvFrmClipYUV422(mwply, frm, out, 0, 0, frm->width, frm->height / 2);
}

void MWSFD_CnvFrmLowHalfYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out)
{
    MWSFD_CnvFrmClipYUV422(mwply, frm, out, 0, frm->height / 2, frm->width, frm->height / 2);
}

void MWSFD_CnvFrmClipYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out, Sint32 x, Sint32 y, Sint32 width, Sint32 height)
{
    SFX_FRMINF sfxfrm;
    SFX sfx;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E306167: MWSFD_CnvFrmClipYUV422: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E306168: MWSFD_CnvFrmClipYUV422: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &sfxfrm);
    SFX_CnvFrmClipYUV422(sfx, &sfxfrm, out, x, y, width, height);
}

void MWSFD_SetMaxAlpha(MWPLY mwply, Sint32 alpha)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E304162: MWSFD_GetMaxAlpha: handle is invalid.");
        return;
    }
    SFX_SetMaxAlpha(MWSFSFX_GetSfxHn(mwply), alpha);
}

Sint32 MWSFD_GetMaxAlpha(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E304161: MWSFD_GetMaxAlpha: handle is invalid.");
        return 0;
    }
    return SFX_GetMaxAlpha(MWSFSFX_GetSfxHn(mwply));
}
