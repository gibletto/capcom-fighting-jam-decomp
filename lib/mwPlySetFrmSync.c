/* CRI MWSFD: the frames a player gives out, converted from SFD's, with their user data and colour adjustment */
#include "cri_mwsfd.h"
#include "cri_mpv.h"
#include "cri_sfh.h"
#include "cri_sud.h"
#include "stddef.h"
#include "string.h"

#define MWSFFRM_HDR_SIZE 0x800 /* a Sofdec header's sector */
#define MWSFFRM_PUD_TAG 4      /* the bytes before a picture's user data */
#define MWSFFRM_COLTYPE_ADJ 3   /* the video footer's colour type that asks for the adjustment */

static void mwsffrm_CheckAinf(MWPLY mwply, MwsfdFrmInf *frm);
static void mwsffrm_CheckColAdjByFrm(MWPLY mwply);
static void mwsffrm_SetPicUsrInf(MWPLY mwply, SFD_FRMINF *frminf, MwsfdFrmInf *frm);
static Sint32 mwsffrm_CalcFrmCnt(Sint32 time, Sint32 fps, Sint32 tunit);
static Sint32 mwsffrm_DecideFrmType(MWPLY mwply, SFD_FRMINF *frminf);
static void mwsffrm_SaveFrmDetail(MWPLY mwply, SFD_FRMINF *frminf);
static void mwsffrm_CheckColAdj(MWPLY mwply);
static void mwsffrm_SfhColAdj(MWPLY mwply, SFH sfh);
static void mwsffrm_SavePicUsrDat(MWPLY mwply, SFD_FRMINF *frminf);
static Sint32 mwsffrm_AnalyTotalFrm(SFH sfh);

void mwPlySetFrmSync(MWPLY mwply, Sint32 sw)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122629: mwPlySetFrmSync: handle is invalid.");
        return;
    }
    mwply->frmsync = sw;
}

Sint32 mwPlyGetFrmSync(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2010801: mwPlyGetFrmSync: handle is invalid.");
        return 0;
    }
    return MWSFD_GetFrmSync(mwply);
}

Sint32 MWSFD_GetFrmSync(MWPLY mwply)
{
    return mwply->frmsync;
}

/* the next frame to show: without frame sync, frames the decoder has overtaken are dropped */
void mwPlyGetCurFrm(MWPLY mwply, MwsfdFrmInf *frm)
{
    SFD_FRMINF *frminf;
    SFD sfd;
    Sint32 i;
    Sint32 nfrm;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122614: mwPlyGetCurFrm: handle is invalid.");
        frm->bufadr = NULL;
        return;
    }
    sfd = mwPlyGetSfdHn(mwply);
    SFD_GetFrm(sfd, &frminf);
    if (frminf == NULL) {
        frm->bufadr = NULL;
        return;
    }
    if (mwply->frmsync == 0) {
        nfrm = mwply->cprm.nfrm_pool_wk;
        for (i = 0; i < nfrm; i++) {
            if (mwPlyIsNextFrmReady(mwply) == 1) {
                SFD_RelFrm(sfd, frminf);
                mwply->nskip_disp++;
                SFD_GetFrm(sfd, &frminf);
            } else {
                break;
            }
        }
    }
    if (frminf == NULL) {
        frm->bufadr = NULL;
        return;
    }
    mwsffrm_CheckColAdj(mwply);
    mwply->getfrm_cnt++;
    mwply->frminf = frminf;
    mwsffrm_SaveFrmDetail(mwply, frminf);
    mwl_convFrmInfFromSFD(mwply, frminf, frm);
    mwsffrm_SavePicUsrDat(mwply, frminf);
    mwsffrm_CheckAinf(mwply, frm);
    mwsffrm_CheckColAdjByFrm(mwply);
    frm->frmtype = mwsffrm_DecideFrmType(mwply, frminf);
}

/* a new file of a concatenated stream brings its own audio information */
static void mwsffrm_CheckAinf(MWPLY mwply, MwsfdFrmInf *frm)
{
    if (mwply->ainf_cnt < frm->concat_cnt) {
        MWSFTAG_UpdateTagInf(mwply);
    }
    mwply->ainf_cnt = frm->concat_cnt;
}

/* the colour adjustment the picture's user data asks for */
static void mwsffrm_CheckColAdjByFrm(MWPLY mwply)
{
    if (MWSFD_IsEnablePicUsr(mwply) == 1) {
        if (MWSFSFX_IsFrmCcs(mwply) == 1) {
            MWSFD_SetColAdj(mwply, 1);
        } else {
            MWSFD_SetColAdj(mwply, 0);
        }
    }
}

void mwl_convFrmInfFromSFD(MWPLY mwply, SFD_FRMINF *frminf, MwsfdFrmInf *frm)
{
    SFD sfd;
    Uint8 *bufadr;
    Sint32 buffmt;
    Sint32 width;
    Sint32 height;
    Sint32 x_mb;
    Sint32 y_mb;
    Sint32 ptype;
    Sint32 fps;
    Sint32 fno;
    Sint32 time;
    Sint32 tunit;
    Sint32 concat_cnt;
    Sint32 fno_per_file;
    Sint32 time_per_file;
    Sint32 errcnt;
    Sint32 rcvcnt;

    sfd = mwply->sfd;
    bufadr = (Uint8 *)frminf->buf;
    buffmt = mwl_convBufFmtFromSFD(frminf->buffmt);
    width = frminf->width;
    height = frminf->height;
    x_mb = frminf->mb_width;
    y_mb = frminf->mb_height;
    ptype = mwl_convPtypeFromSFD(frminf->ptype);
    concat_cnt = frminf->ncon;
    errcnt = frminf->nerr;
    rcvcnt = frminf->nrcvr;
    tunit = frminf->tunit;
    time = frminf->tctime_tot;
    time_per_file = frminf->tctime;
    if (SFD_GetFps(sfd, &fps) != 0) {
        MWSFSVM_Error("E201301: MWSFD: GetFps failed.");
    }
    fno = mwsffrm_CalcFrmCnt(time, fps, tunit);
    fno_per_file = mwsffrm_CalcFrmCnt(time_per_file, fps, tunit);
    frm->bufadr = bufadr;
    frm->buffmt = buffmt;
    frm->width = width;
    frm->height = height;
    frm->x_mb = x_mb;
    frm->y_mb = y_mb;
    frm->ptype = ptype;
    frm->fps = fps;
    frm->fno = fno;
    frm->time = time;
    frm->tunit = tunit;
    frm->concat_cnt = concat_cnt;
    frm->fno_per_file = fno_per_file;
    frm->time_per_file = time_per_file;
    frm->errcnt = errcnt;
    frm->rcvcnt = rcvcnt;
    mwsffrm_SetPicUsrInf(mwply, frminf, frm);
}

/* the picture's user data, past its tag, unless the handle keeps none */
static void mwsffrm_SetPicUsrInf(MWPLY mwply, SFD_FRMINF *frminf, MwsfdFrmInf *frm)
{
    MWSFD_PICUSRBUF *inner;
    MWSFD_PICUSRBUF *picusr;
    Sint8 *adr;
    Sint32 len;

    inner = &mwply->picusr_inner;
    picusr = mwply->picusr;
    adr = frminf->pud->adr;
    len = frminf->pud->len;
    if (MWSFD_GetUsePicUsr() != 1 || picusr == inner) {
        frm->usrdatptr = NULL;
        frm->usrdatsize = 0;
        return;
    }
    if (adr != NULL && len > MWSFFRM_PUD_TAG) {
        adr += MWSFFRM_PUD_TAG;
        len -= MWSFFRM_PUD_TAG;
    }
    frm->usrdatptr = adr;
    frm->usrdatsize = len;
}

/* the frame number at time: tunit time units a second, fps frames in 1000 seconds */
static Sint32 mwsffrm_CalcFrmCnt(Sint32 time, Sint32 fps, Sint32 tunit)
{
    Sint64 time64;
    Sint64 fps64;
    Sint64 tunit64;

    time64 = time;
    fps64 = fps;
    tunit64 = tunit;
    return time64 * fps64 / (tunit64 * 1000);
}

MwsfdBufFmt mwl_convBufFmtFromSFD(Uint32 buffmt)
{
    MwsfdBufFmt ret;

    switch (buffmt) {
    case SFD_BUFFMT_YCC420:
        ret = MWSFD_BUFFMT_MB_YCC420;
        break;
    case SFD_BUFFMT_ARGB8888:
        ret = MWSFD_BUFFMT_MB_ARGB8888;
        break;
    case SFD_BUFFMT_FRMREF:
        ret = MWSFD_BUFFMT_PLN_YCC420;
        break;
    default:
        ret = MWSFD_BUFFMT_PLN_YCC420;
        break;
    }
    return ret;
}

Sint32 mwl_convPtypeFromSFD(Uint32 ptype)
{
    Sint32 ret;

    switch (ptype) {
    case MPV_PTYPE_I:
        ret = MWSFD_PTYPE_I;
        break;
    case MPV_PTYPE_P:
        ret = MWSFD_PTYPE_P;
        break;
    case MPV_PTYPE_B:
        ret = MWSFD_PTYPE_B;
        break;
    case MPV_PTYPE_D:
        ret = MWSFD_PTYPE_D;
        break;
    default:
        MWSFSVM_Error("mwl_convPtypeFromSFD : Invalid Ptype");
        ret = MWSFD_PTYPE_I;
        break;
    }
    return ret;
}

/* a frame, or two fields to show apart */
static Sint32 mwsffrm_DecideFrmType(MWPLY mwply, SFD_FRMINF *frminf)
{
    Sint32 type;

    type = MWSFD_FRMTYPE_FRAME;
    switch (frminf->picture_structure) {
    case MPV_PSTRUCT_TOP:
    case MPV_PSTRUCT_BOTTOM:
        type = MWSFD_FRMTYPE_FIELD;
        break;
    case MPV_PSTRUCT_FRAME:
        if (frminf->progressive_frame == 0) {
            type = MWSFD_FRMTYPE_FIELD;
        }
        break;
    case 0:
    default:
        MWSFSVM_Error("E301271: mwsffrm_DecideFrmType() : Invalid Pstruct");
        break;
    }
    if (MWSFD_GetUsePicUsr() == 1) {
        if (MWSFD_IsFrmDivField(mwply) == 1) {
            type = MWSFD_FRMTYPE_FIELD;
        }
    }
    return type;
}

/* keeps the frame's picture attributes for the conversion (MWSFSFX) */
static void mwsffrm_SaveFrmDetail(MWPLY mwply, SFD_FRMINF *frminf)
{
    MWSFD_FRMDETAIL *detail;

    detail = &mwply->frmdetail;
    detail->picture_structure = frminf->picture_structure;
    detail->chroma_format = frminf->chroma_format;
    detail->progressive_frame = frminf->progressive_frame;
    detail->top_field_first = frminf->top_field_first;
    detail->repeat_first_field = frminf->repeat_first_field;
    detail->chromapos[0] = frminf->unused2[0];
    detail->chromapos[1] = frminf->unused2[1];
    detail->unused = 0;
}

/* once a stream: whether its Sofdec header asks for the colour adjustment */
static void mwsffrm_CheckColAdj(MWPLY mwply)
{
    MWSFD_COLADJ *coladj;
    Uint8 *hdr;
    Sint32 size;
    SFH sfh;

    coladj = &mwply->coladj;
    if (coladj->chk == 1) {
        return;
    }
    coladj->chk = 1;
    coladj->on = 0;
    if (SFD_GetSofdecHeader(mwply->sfd, &hdr, &size) != 0) {
        return;
    }
    if ((Uint32)size < MWSFFRM_HDR_SIZE) {
        return;
    }
    if (hdr == NULL) {
        return;
    }
    sfh = SFH_Create(hdr, size);
    if (sfh != NULL) {
        mwsffrm_SfhColAdj(mwply, sfh);
        SFH_Destroy(sfh);
    }
}

static void mwsffrm_SfhColAdj(MWPLY mwply, SFH sfh)
{
    MWSFD_COLADJ *coladj;
    Sint32 flg;
    Sint32 exist;
    Sint32 coltype;

    coladj = &mwply->coladj;
    if (SFH_IsSfdHeader(sfh, &flg) == 0 || flg == 0) {
        return;
    }
    if (SFH_IsExistStmId(sfh, SFH_STMID_VID, &exist) == 0 || exist == 0) {
        return;
    }
    if (SFH_AnlyFtrColType(sfh, SFH_STMID_VID, &coltype) == 0) {
        return;
    }
    if (coltype == MWSFFRM_COLTYPE_ADJ) {
        coladj->on = 1;
        MWSFSFX_SetColAdj(mwply, 1);
    } else {
        MWSFSFX_SetColAdj(mwply, 0);
    }
}

Sint32 MWSFD_IsUseColAdj(MWPLY mwply)
{
    MWSFD_COLADJ *coladj;
    Sint32 chk;
    Sint32 on;
    Sint32 ret;

    coladj = &mwply->coladj;
    chk = coladj->chk;
    on = coladj->on;
    ret = 0;
    if (chk == 1) {
        ret = (on == chk);
    }
    return ret;
}

void MWSFFRM_ClearColAdj(MWPLY mwply)
{
    MWSFD_COLADJ *coladj;

    coladj = &mwply->coladj;
    coladj->chk = 0;
    coladj->on = 0;
    MWSFSFX_SetColAdj(mwply, 0);
}

/* the user data SUD finds in the picture's, copied into the handle's buffer for SFX */
static void mwsffrm_SavePicUsrDat(MWPLY mwply, SFD_FRMINF *frminf)
{
    Sint8 *adr;
    Sint32 len;
    Sint8 *dat;
    Sint32 size;

    adr = frminf->pud->adr;
    len = frminf->pud->len;
    if (MWSFD_GetUsePicUsr() != 1) {
        return;
    }
    if (mwply->pud_buf == NULL) {
        return;
    }
    if (adr != NULL && len > MWSFFRM_PUD_TAG) {
        SUD_SearchSudDat(adr + MWSFFRM_PUD_TAG, len - MWSFFRM_PUD_TAG, &dat, &size);
    } else {
        dat = NULL;
        size = 0;
    }
    if (dat != NULL && size > 0) {
        if (size > mwply->pud_bsize) {
            size = mwply->pud_bsize;
        }
        memset(mwply->pud_buf, 0, mwply->pud_bsize);
        memcpy(mwply->pud_buf, dat, size);
        mwply->pud = mwply->pud_buf;
        mwply->pud_len = size;
    } else {
        mwply->pud = NULL;
        mwply->pud_len = 0;
    }
    MWSFSFX_SetPicUsrDat(mwply, mwply->pud, mwply->pud_len);
}

void MWSFD_GetPicUsrDat(MWPLY mwply, Sint8 **pud, Sint32 *len)
{
    *pud = mwply->pud;
    *len = mwply->pud_len;
}

Sint32 MWSFD_IsEnablePicUsr(MWPLY mwply)
{
    return mwply->pud != NULL;
}

void mwPlyCalcYccPlane(Uint8 *bufadr, Sint32 width, Sint32 height, MwsfdYccPlane *ycc)
{
    SFD_YCCPLANE plane;

    SFD_CalcYccPlane((Sint8 *)bufadr, width, height, &plane);
    mwl_convYccPlaneFromSFD(&plane, ycc);
}

void mwl_convFrmInfToSFD(MwsfdFrmInf *frm, SFD_FRMINF *frminf)
{
    Uint8 *bufadr;
    Sint32 buffmt;
    Sint32 width;
    Sint32 height;
    Sint32 x_mb;
    Sint32 y_mb;
    Sint32 ptype;
    Sint32 concat_cnt;
    Sint32 time;
    Sint32 tunit;
    Sint32 errcnt;
    Sint32 rcvcnt;

    bufadr = frm->bufadr;
    buffmt = mwl_convBufFmtToSFD(frm->buffmt);
    width = frm->width;
    height = frm->height;
    x_mb = frm->x_mb;
    y_mb = frm->y_mb;
    ptype = mwl_convPtypeToSFD(frm->ptype);
    time = frm->time;
    tunit = frm->tunit;
    errcnt = frm->errcnt;
    rcvcnt = frm->rcvcnt;
    concat_cnt = frm->concat_cnt;
    frminf->buf = (Sint8 *)bufadr;
    frminf->buffmt = buffmt;
    frminf->width = width;
    frminf->height = height;
    frminf->mb_width = x_mb;
    frminf->mb_height = y_mb;
    frminf->ptype = ptype;
    frminf->time = time;
    frminf->tunit = tunit;
    frminf->nerr = errcnt;
    frminf->nrcvr = rcvcnt;
    frminf->ncon = concat_cnt;
}

Sint32 mwl_convBufFmtToSFD(MwsfdBufFmt buffmt)
{
    Sint32 ret;

    switch (buffmt) {
    case MWSFD_BUFFMT_MB_YCC420:
        ret = SFD_BUFFMT_YCC420;
        break;
    case MWSFD_BUFFMT_MB_ARGB8888:
        ret = SFD_BUFFMT_ARGB8888;
        break;
    case MWSFD_BUFFMT_PLN_YCC420:
        ret = SFD_BUFFMT_FRMREF;
        break;
    default:
        ret = SFD_BUFFMT_FRMREF;
        break;
    }
    return ret;
}

Sint32 mwl_convPtypeToSFD(Uint32 ptype)
{
    Sint32 ret;

    switch (ptype) {
    case MWSFD_PTYPE_I:
        ret = MPV_PTYPE_I;
        break;
    case MWSFD_PTYPE_P:
        ret = MPV_PTYPE_P;
        break;
    case MWSFD_PTYPE_B:
        ret = MPV_PTYPE_B;
        break;
    case MWSFD_PTYPE_D:
        ret = MPV_PTYPE_D;
        break;
    default:
        MWSFSVM_Error("mwl_convPtypeToSFD : Invalid Ptype");
        ret = MPV_PTYPE_I;
        break;
    }
    return ret;
}

void mwl_convYccPlaneFromSFD(SFD_YCCPLANE *plane, MwsfdYccPlane *ycc)
{
    ycc->y_ptr = plane->y;
    ycc->cb_ptr = plane->cb;
    ycc->cr_ptr = plane->cr;
    ycc->y_width = plane->ywidth;
    ycc->cb_width = plane->cwidth;
    ycc->cr_width = plane->cwidth;
}

/* the frame mwPlyGetCurFrm gave, back to SFD */
void mwPlyRelCurFrm(MWPLY mwply)
{
    Sint32 getfrm_cnt;
    Sint32 relfrm_cnt;
    SFD_FRMINF *frminf;
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122615: mwPlyRelCurFrm: handle is invalid.");
        return;
    }
    getfrm_cnt = mwply->getfrm_cnt;
    relfrm_cnt = mwply->relfrm_cnt;
    frminf = mwply->frminf;
    sfd = mwPlyGetSfdHn(mwply);
    if (relfrm_cnt < getfrm_cnt) {
        SFD_RelFrm(sfd, frminf);
        mwply->relfrm_cnt++;
        mwply->getfrm_cnt = mwply->relfrm_cnt;
    }
}

Sint32 mwPlyIsNextFrmReady(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122618: mwPlyIsNextFrmReady: handle is invalid.");
        return 0;
    }
    return SFD_IsNextFrmReady(mwPlyGetSfdHn(mwply));
}

/* the frames given out: one more while the last is still out */
Sint32 MWSFD_GetLastFrmCnt(MWPLY mwply)
{
    Sint32 getfrm_cnt;
    Sint32 relfrm_cnt;
    Sint32 ret;

    getfrm_cnt = mwply->getfrm_cnt;
    relfrm_cnt = mwply->relfrm_cnt;
    if (relfrm_cnt < getfrm_cnt) {
        ret = relfrm_cnt + 1;
    } else if (getfrm_cnt == relfrm_cnt) {
        ret = relfrm_cnt;
    } else {
        ret = 0;
    }
    return ret;
}

Sint32 mwPlyGetNumSkipDisp(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E202231: mwPlyGetNumSkipDisp: handle is invalid.");
        return 0;
    }
    return mwply->nskip_disp;
}

/* the stream's frames, from its Sofdec header; -1 if it doesn't say */
Sint32 mwPlyGetTotalFrmNum(MWPLY mwply)
{
    Uint8 *hdr;
    Sint32 size;
    Sint32 flg;
    SFH sfh;
    Sint32 nfrm;

    if (SFD_GetSofdecHeader(mwply->sfd, &hdr, &size) != 0) {
        return -1;
    }
    if ((Uint32)size < MWSFFRM_HDR_SIZE || hdr == NULL) {
        return -1;
    }
    sfh = SFH_Create(hdr, size);
    if (sfh == NULL) {
        return -1;
    }
    if (SFH_IsSfdHeader(sfh, &flg) == 0 || flg == 0) {
        SFH_Destroy(sfh);
        return -1;
    }
    nfrm = mwsffrm_AnalyTotalFrm(sfh);
    SFH_Destroy(sfh);
    return nfrm;
}

static Sint32 mwsffrm_AnalyTotalFrm(SFH sfh)
{
    Sint32 nfrm;

    if (SFH_AnlyMaxFrmNum(sfh, &nfrm) == 0) {
        return -1;
    }
    return nfrm;
}

/* the total frames into hdrinf, from the Sofdec header in the second or third sector of buf */
void MWSFFRM_AnalyTotalFrmNum(Uint8 *buf, Sint32 size, MwsfdHdrInf *hdrinf)
{
    Sint32 i;
    Sint32 ofst;
    Sint32 flg;
    SFH sfh;

    hdrinf->frmnum = -1;
    if ((Uint32)size < MWSFFRM_HDR_SIZE) {
        return;
    }
    if (buf == NULL) {
        return;
    }
    i = 2;
    while (1) {
        if (i >= 4) {
            return;
        }
        ofst = (i - 1) * MWSFFRM_HDR_SIZE;
        i++;
        sfh = SFH_Create(buf + ofst, size - ofst);
        if (sfh == NULL) {
            continue;
        }
        if (SFH_IsSfdHeader(sfh, &flg) == 0 || flg == 0) {
            SFH_Destroy(sfh);
            continue;
        }
        hdrinf->frmnum = mwsffrm_AnalyTotalFrm(sfh);
        SFH_Destroy(sfh);
        return;
    }
}
