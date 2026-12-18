/* CRI SFD's video decoder: it decodes the MPEG video in its input ring with MPV into the frames SFD_SetMpvPara
   gave, and keeps each frame's time and user data */
#include "stddef.h"
#include "string.h"
#include "cri_sfd.h"
#include "cri_uty.h"
#include "cri_mem.h"

/* MPV's work: its head, the handles and the decoder's tables, and room to align it */
#define SFMPV_LIBWORK_SIZE (64 + SFD_NHN * sizeof(MPV_OBJ) + MPV_SIZ_DECWORK + MPV_SIZ_IXA)

#define SFMPV_ALIGN64(p) (((Uint32)(p) + 63) & ~63)
/* a 4:2:0 frame's row widths, 64-byte aligned, and its rows of macroblocks */
#define SFMPV_YWIDTH(w) ((((w) + 15) / 16 * 16 + 63) / 64 * 64)
#define SFMPV_CWIDTH(w) ((((w) + 15) / 16 * 8 + 63) / 64 * 64)
#define SFMPV_MBH(h) (((h) + 15) / 16)

#define SFMPV_MIN(a, b) (((a) < (b)) ? (a) : (b))

/* a frame's bytes for mbw by mbh macroblocks: 32-bit pixels or 4:2:0, and 64 to align it */
#define SFMPV_FRMSIZ(fmt, mbw, mbh) ((((fmt) == SFD_BUFFMT_ARGB8888) ? (mbw) * (mbh) * 1024 : (mbw) * (mbh) * 384) + 64)

/* the start codes an access unit may begin with, and the ones a picture's headers begin with */
#define SFMPV_DLM_TOP (MPV_DLM_SEC | MPV_DLM_SHC | MPV_DLM_GSC | MPV_DLM_PSC | MPV_DLM_SSC1)
#define SFMPV_DLM_PIC (MPV_DLM_SEC | MPV_DLM_SHC | MPV_DLM_GSC | MPV_DLM_PSC)

/* the sequence header's bit rate when it varies */
#define SFMPV_BRATE_VBR 0x3FFFF

/* the frame counts that convert pictures to a drop-frame time code */
typedef struct {
    Sint32 nfrm_hour;
    Sint32 nfrm_10min;
    Sint32 nfrm_min0; /* the first minute's of ten, which drops none */
    Sint32 nfrm_min;  /* the others' */
    Sint32 nfrm_sec0; /* their first second's */
    Sint32 fps;
    Sint32 nmin;
    Sint32 ndrop;     /* the frame numbers dropped at a minute's start */
} SFMPV_TCCONV;

static Sint32 SFMPV_Init(void);
static Sint32 sfmpv_ChkFatal(void);
static Sint32 SFMPV_Finish(void);
static Sint32 SFMPV_ExecServer(SFD sfd);
static Sint32 sfmpv_ExecServerSub(SFD sfd);
static void sfmpv_SetCondY16(SFD sfd);
static Sint32 sfmpv_GetTermDst(SFD sfd);
static void sfmpv_ChkPrepFlg(SFD sfd);
static Sint32 sfmpv_IsPrepEnd(SFD sfd);
static Sint32 sfmpv_IsPrepFrmEnough(SFD sfd);
static Sint32 sfmpv_IsVbvEnough(SFD sfd);
static void sfmpv_FixedStartTtu(SFD sfd);
static void sfmpv_ChkTermFlg(SFD sfd);
static void sfmpv_SetTermDst(SFD sfd, Sint32 flg);
static Sint32 sfmpv_DecodeSomePic(SFD sfd);
static Sint32 sfmpv_CalcDistance(SFBUF_RINGCK *rck, Sint8 *adr);
static Sint32 sfmpv_CheckViBufSiz(SFD sfd);
static void sfmpv_PeekChnk(SFD sfd, SJCK *ck);
static void sfmpv_FixedForSeek(SFD sfd);
static Sint32 sfmpv_Concat(SFD sfd, SJ sj);
static Sint32 sfmpv_ConcatSub(SFD sfd);
static Sint32 sfmpv_CalcVideoTotTime(SFD sfd);
static Sint32 sfmpv_CalcAudioTotTime(SFD sfd);
static void sfmpv_DiscardSec(SFD sfd, SJ sj);
static void sfmpv_AddRtotSj(SFD sfd, Sint32 nbyte);
static Sint32 sfmpv_IsTerm(SFD sfd, Sint32 len, Sint32 delim);
static Sint32 sfmpv_GetTermSrc(SFD sfd);
static Sint32 sfmpv_ChkMpvErr(SFD sfd, Uint32 ret, Sint32 nbyte, Sint32 ecode);
static void sfmpv_ReadPtsQue(SFD sfd, MPV_PICATR *picatr, SJCK *ck, Sint32 *pts, Sint32 newgop);
static void sfmpv_InitComplementPts(SFMPV_CPTS *cpts);
static Sint32 sfmpv_ComplementPts(SFTIM_OBJ *tim, SFMPV_CPTS *cpts, MPV_PICATR *picatr, SFPTS_ENT *ent, Sint32 newgop);
static Sint32 sfmpv_Nfrm2Pts(Sint32 n, Sint32 prate);
static void sfmpv_CalcRepeatField(SFD sfd, MPV_PICATR *picatr, Sint32 n);
/* static in CFE; global here for the same reason */
void sfmpv_ReformTc(SFD sfd, MPV_PICATR *picatr, Sint32 pts, Sint32 newgop);
static Sint32 sfmpv_DetectTcErr(SFD sfd, MPV_PICATR *picatr);
static void sfmpv_DoReformTc(SFD sfd, MPV_PICATR *picatr, Sint32 pts, Sint32 newgop);
static void sfmpv_Pts2Tc(Sint32 pts, Sint32 rate, Sint32 drop, Sint32 tref, SFTIM_TCODE *tc);
static void sfmpv_NextTc(SFTIM_TCODE *tc, Sint32 rate, Sint32 drop, SFTIM_TCODE *next);
static void sfmpv_ReadTcode(MPV_PICATR *picatr, SFTIM_TCODE *tc);
static Sint32 sfmpv_FirstPicAtr(SFD sfd, MPV mpv, MPV_PICATR *picatr, SJCK *ck);
static void sfmpv_SetMpvHd(SFD sfd, Sint32 brate, SJCK *ck);
static void sfmpv_SetMvInf(SFD_MVINF *mvinf, Sint32 brate, MPV_PICATR *picatr, Sint32 vbvbsize);
static Sint32 sfmpv_ChkBufSiz(SFD sfd, SFD_MVINF *mvinf);
static Sint32 sfmpv_IsConcatTimeFix(SFD sfd);
static Sint32 sfmpv_IsSkip(SFD sfd, SJCK *ck);
static Sint32 sfmpv_IsDefect(SFD sfd, Sint32 ptype);
static void sfmpv_UpdateDefect(SFD sfd, MPV_PICATR *picatr, Sint32 skip);
static Sint32 sfmpv_IsSeekSkip(SFD sfd);
static Sint32 sfmpv_IsPtypeSkip(SFD sfd, Uint32 ptype);
static Sint32 sfmpv_IsEmptyBpic(SFD sfd, Sint32 ptype, SJCK *ck);
static Sint32 sfmpv_IsLate(SFD sfd, Sint32 ptype);
static void sfmpv_GetDtime(SFD sfd, Sint32 ptype, Sint32 *dtime, Sint32 *dtunit);
static void sfmpv_SetSkipTtu(SFD sfd);
static void sfmpv_SetFrmTime(SFD sfd, SFMPVF_FRM *frm);
static void sfmpv_ChangePicUd(SFD sfd, SFMPVF_FRM *frm, SJ sj);
static void sfmpv_CopyPicUsrInf(SFMPV_PUD *dst, SFMPV_PUD *src);
static void sfmpv_GoDdelim(SFD sfd, SJ sj, Sint32 mask);
static Sint32 SFMPV_Create(SFD sfd);
static Sint32 sfmpv_InitInf(SFD sfd, SFMPV_OBJ *work);
static Sint32 sfmpv_CheckMpvPara(void);
static void sfmpv_InitFrmObj(SFMPVF_FRM *frm, Sint8 **frmbuf, Sint32 nfrm);
static void sfmpv_InitPicAtr(MPV_PICATR *picatr);
static void sfmpv_InitPicUsr(SFMPV_PICUSR *pu);
static void sfmpv_ErrFn(void *obj, Sint32 ecode);
static Sint32 SFMPV_Destroy(SFD sfd);
static Sint32 sfmpv_DestroySub(MPV mpv);
static Sint32 SFMPV_Standby(void);
static Sint32 SFMPV_Start(void);
static Sint32 SFMPV_Stop(void);
static Sint32 SFMPV_Pause(void);
static Sint32 SFMPV_GetWrite(SFD sfd);
static Sint32 SFMPV_AddWrite(SFD sfd);
static Sint32 SFMPV_GetRead(SFD sfd, SFD_FRMINF **frminf);
static Sint32 SFMPV_AddRead(SFD sfd, SFD_FRMINF *frminf);
static Sint32 sfmpv_AddReadSub(SFD sfd, SFD_FRMINF *frminf);
static SFD_VFRM *sfmpv_GetVfrmDataFromFrmInf(SFD sfd, SFD_FRMINF *frminf);
static Sint32 SFMPV_Seek(SFD sfd);
static Sint32 sfmpv_ReprocessShc(SFD sfd, SFMPV_OBJ *work, Sint32 *rep);
static SFSEE_VID *sfmpv_GetHd(SFD sfd);
static Sint32 sfmpv_GetActiveSize(SFD sfd, Sint32 *len, Sint32 *delim);
static Sint32 sfmpv_NeedSafeDlmRefresh(SFBUF_RINGCK *rck, MPV_DLM dlm, Sint8 *adr);
static Sint8 *sfmpv_SearchDelim(SFBUF_RINGCK *rck, Sint32 mask, MPV_DLM *dlm);
static Sint8 *sfmpv_BsearchDelim(SFBUF_RINGCK *rck, Sint32 mask, MPV_DLM *dlm);
static Sint32 sfmpv_DecodeOneUnit(SFD sfd, Sint32 len, Sint32 delim, Sint32 *cont);
static Sint32 sfmpv_DecodeFrm(SFD sfd, SJ sj);
static Sint32 sfmpv_SetFrmPara(SFD sfd, MPV_PICATR *picatr, SFMPV_DECFRM *dfrm, SFMPVF_FRM **frm);
static void sfmpv_SetFrmInf(SFD sfd, SFMPVF_FRM *frm, SFD_FRMINF **frminf);
static void sfmpv_PeekNextPicUd(SJ sj, Sint32 *ptype, Sint8 **adr, Sint32 *len);
static Sint32 sfmpv_DecodePicAtr(SFD sfd, SJCK *ck, SJ sj, Sint32 hdflg);
static void sfmpv_SetHeadTtu(SFD sfd, MPV_PICATR *picatr);
static void sfmpv_SetDecTtu(SFD sfd, MPV_PICATR *picatr);
static Sint32 sfmpv_SkipFrm(SFD sfd, SJ sj);
static Sint32 sfmpv_RingAddRead(SFD sfd, Sint32 nbyte);
static void sfmpv_SetStartTtu(SFD sfd);

const SFTRN_FN SFD_tr_vd_mpv[SFTRN_FN_NUM] = {
    SFMPV_Init, SFMPV_Finish,  SFMPV_ExecServer, SFMPV_Create,   SFMPV_Destroy, SFMPV_Standby, SFMPV_Start,
    SFMPV_Stop, SFMPV_Pause,   SFMPV_GetWrite,   SFMPV_AddWrite, SFMPV_GetRead, SFMPV_AddRead, SFMPV_Seek,
};

/* each frame rate code's frames per second, rounded up */
static const Sint32 sfmpv_fps_round[9] = {0, 24, 24, 25, 30, 30, 50, 60, 60};
/* the drop-frame time code's counts at 29.97 and 59.94 frames per second */
static const SFMPV_TCCONV sfmpv_conv_29_97 = {107891, 17981, 1800, 1798, 28, 30, 10, 2};
static const SFMPV_TCCONV sfmpv_conv_59_94 = {215783, 35963, 3600, 3596, 56, 60, 10, 4};

/* the input bytes discarded ahead of a seek */
Sint32 sfmpv_discard_wsiz = 0;
Sint32 sfmpv_peeknextpicud_err = 0;

static Sint32 sfmpv_work[SFMPV_LIBWORK_SIZE / 4];
static SFD_MPVPARA sfmpv_para; /* SFD_SetMpvPara's, which the next handle takes */
static Sint8 *sfmpv_rfb_adr_tbl[2]; /* and SFD_SetMpvParaTbl's */
static Sint8 *sfmpv_ta_adr_tbl[SFMPVF_FRM_NUM];

void SFD_SetMpvPara(SFD_MPVPARA *para)
{
    sfmpv_para = *para;
    sfmpv_para.rfb = (Sint8 *)SFMPV_ALIGN64(sfmpv_para.rfb);
    sfmpv_para.frm = (Sint8 *)SFMPV_ALIGN64(sfmpv_para.frm);
    memset(sfmpv_rfb_adr_tbl, 0, sizeof(sfmpv_rfb_adr_tbl));
    memset(sfmpv_ta_adr_tbl, 0, sizeof(sfmpv_ta_adr_tbl));
}

/* the parameters with each reference frame and frame at its own address */
void SFD_SetMpvParaTbl(SFD_MPVPARA *para, Sint8 **rfb, Sint8 **frm)
{
    Sint32 i;

    sfmpv_para = *para;
    sfmpv_para.rfb = NULL;
    sfmpv_para.frm = NULL;
    for (i = 0; i < 2; i++) {
        sfmpv_rfb_adr_tbl[i] = (Sint8 *)SFMPV_ALIGN64(rfb[i]);
    }
    for (i = 0; i < SFMPVF_FRM_NUM; i++) {
        if (i < para->nfrm) {
            sfmpv_ta_adr_tbl[i] = (Sint8 *)SFMPV_ALIGN64(frm[i]);
        } else {
            sfmpv_ta_adr_tbl[i] = NULL;
        }
    }
}

/* the planes of the frame memory */
void SFD_MakeRfbInfo(SFD_MPVPARA *para, SFD_YCCPLANE *ycc)
{
    ycc->ywidth = SFMPV_YWIDTH(para->width);
    ycc->cwidth = SFMPV_CWIDTH(para->width);
    ycc->y = para->frm;
    ycc->cb = ycc->y + SFMPV_YWIDTH(para->width) * SFMPV_MBH(para->height) * 16;
    ycc->cr = ycc->cb + SFMPV_CWIDTH(para->width) * SFMPV_MBH(para->height) * 8;
}

/* the planes of a frame of width by height pixels at buf */
void SFD_CalcYccPlane(Sint8 *buf, Sint32 width, Sint32 height, SFD_YCCPLANE *ycc)
{
    ycc->ywidth = SFMPV_YWIDTH(width);
    ycc->cwidth = SFMPV_CWIDTH(width);
    ycc->y = buf;
    ycc->cb = buf + SFMPV_YWIDTH(width) * SFMPV_MBH(height) * 16;
    ycc->cr = ycc->cb + SFMPV_CWIDTH(width) * SFMPV_MBH(height) * 8;
}

/* sets a condition of the handle's decoder, or with sfd NULL, of the library's */
Sint32 SFD_SetMpvCond(SFD sfd, Sint32 id, Sint32 val)
{
    MPV mpv;

    mpv = NULL;
    if (sfd != NULL) {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_SETMPVCOND);
        }
        mpv = ((SFMPV_OBJ *)sfd->trn[SFTRN_VD].work.adr)->mpv;
    }
    if (id == MPV_COND_Y16) {
        val = 0;
    }
    if (MPV_SetCond(mpv, id, val) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_SETCOND);
    }
    return 0;
}

Sint32 SFD_GetNumFrm(SFD sfd, Sint32 *nfrm)
{
    *nfrm = 0;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETNUMFRM);
    }
    *nfrm = SFMPVF_GetNumFrm(sfd);
    return 0;
}

Sint32 SFD_IsNextFrmReady(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_ISNEXTFRMREADY);
        return 0;
    }
    return SFMPVF_IsNextFrmReady(sfd);
}

Sint32 SFD_SetVideoUsrSj(SFD sfd, Sint32 level, SJ sj, MPV_UDFN func, void *obj)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETVIDEOUSRSJ);
    }
    MPV_SetUsrSj(((SFMPV_OBJ *)sfd->trn[SFTRN_VD].work.adr)->mpv, level, sj, func, obj);
    return 0;
}

/* the pictures' user data go to nbuf buffers of size bytes at buf; with any of them 0, nowhere */
Sint32 SFD_SetPicUsrBuf(SFD sfd, Sint8 *buf, Sint32 nbuf, Sint32 size)
{
    SFMPV_PICUSR *pu;
    Sint32 i;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETPICUSRBUF);
    }
    pu = &((SFMPV_OBJ *)sfd->trn[SFTRN_VD].work.adr)->picusr;
    if (buf == NULL || nbuf == 0 || size == 0) {
        sfmpv_InitPicUsr(pu);
        return 0;
    }
    if (nbuf < sfd->cprm.nfrm + 4) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_PICUSRBUF);
    }
    pu->buf = buf;
    pu->pud[0].adr = buf;
    buf += size;
    pu->nbuf = nbuf;
    nbuf -= 2;
    pu->pud[1].adr = buf;
    buf += size;
    pu->size = size;
    pu->pud[0].len = 0;
    pu->pud[1].len = 0;
    for (i = 0; i < SFMPV_MIN(nbuf, SFMPVF_FRM_NUM); i++) {
        pu->pud[i + 2].len = 0;
        pu->pud[i + 2].adr = buf;
        buf += size;
    }
    return 0;
}

static Sint32 SFMPV_Init(void)
{
    Sint32 ecode;

    SFMPVP_Init();
    if (sfmpv_ChkFatal() != 0) {
        while (1) {
        }
    }
    ecode = MPV_Init(SFD_NHN, sfmpv_work);
    if (ecode != 0) {
        return SFLIB_SetErr(NULL, (ecode == MPV_ERR_INIT) ? SFD_ERR_MPV_FATAL : SFD_ERR_MPV_INIT);
    }
    memset(&sfmpv_para, 0, sizeof(sfmpv_para));
    memset(sfmpv_rfb_adr_tbl, 0, sizeof(sfmpv_rfb_adr_tbl));
    memset(sfmpv_ta_adr_tbl, 0, sizeof(sfmpv_ta_adr_tbl));
    sfmpv_discard_wsiz = 0;
    return 0;
}

static Sint32 sfmpv_ChkFatal(void)
{
    return 0;
}

static Sint32 SFMPV_Finish(void)
{
    MPV_Finish();
    return 0;
}

static Sint32 SFMPV_ExecServer(SFD sfd)
{
    return sfmpv_ExecServerSub(sfd);
}

static Sint32 sfmpv_ExecServerSub(SFD sfd)
{
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 0) {
        return 0;
    }
    if (sfmpv_GetTermDst(sfd) == 1) {
        return 0;
    }
    sfmpv_SetCondY16(sfd);
    ret = sfmpv_DecodeSomePic(sfd);
    sfmpv_ChkPrepFlg(sfd);
    sfmpv_ChkTermFlg(sfd);
    return ret;
}

/* the decoder's Y16 condition from the header's color type */
static void sfmpv_SetCondY16(SFD sfd)
{
    Sint32 y16;

    if (SFSET_GetCond(sfd, SFD_COND_Y16) == 0) {
        return;
    }
    switch (SFHDS_GetColType(sfd)) {
    case 0:
        y16 = 1;
        break;
    case 1:
    default:
        y16 = 0;
        break;
    case -1:
        return;
    }
    SFD_SetMpvCond(sfd, MPV_COND_Y16, y16);
}

static Sint32 sfmpv_GetTermDst(SFD sfd)
{
    return SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_VD].obuf[SFTRN_OBUF_V]);
}

static void sfmpv_ChkPrepFlg(SFD sfd)
{
    SFTRN_OBJ *trn;
    Sint32 obuf;
    Sint32 ibuf;

    trn = &sfd->trn[SFTRN_VD];
    obuf = trn->obuf[SFTRN_OBUF_V];
    ibuf = trn->ibuf;
    if (SFBUF_GetPrepFlg(sfd, obuf) == 1) {
        return;
    }
    if (SFBUF_GetPrepFlg(sfd, ibuf) != 1) {
        return;
    }
    if (sfmpv_IsPrepEnd(sfd) == 0) {
        return;
    }
    SFBUF_SetPrepFlg(sfd, obuf, 1);
    sfmpv_FixedStartTtu(sfd);
}

static Sint32 sfmpv_IsPrepEnd(SFD sfd)
{
    if (SFMPVF_IsTermDec(sfd) != 0) {
        return 1;
    }
    if (sfmpv_IsPrepFrmEnough(sfd) != 0 && sfmpv_IsVbvEnough(sfd) != 0) {
        return 1;
    }
    return 0;
}

static Sint32 sfmpv_IsPrepFrmEnough(SFD sfd)
{
    Sint32 n;
    Sint32 nfrm;

    n = sfd->cond[SFD_COND_PREP_NFRM];
    nfrm = sfd->cprm.nfrm;
    if (n == -1) {
        n = nfrm;
    }
    n = SFMPV_MIN(nfrm, n);
    if (SFMPVF_GetNumFrm(sfd) < n) {
        return 0;
    }
    return 1;
}

/* the input holds the first picture's VBV buffer */
static Sint32 sfmpv_IsVbvEnough(SFD sfd)
{
    SFHDS_FHD *fhd;
    SFMPV_OBJ *work;
    MPV mpv;
    Sint32 brate;
    Sint32 bufno;
    Sint32 n;

    fhd = &sfd->fhd;
    work = sfd->trn[SFTRN_VD].work.adr;
    mpv = work->mpv;
    if (sfmpv_GetTermSrc(sfd) == 1) {
        return 1;
    }
    if (fhd->flg != 0 && fhd->vid.fixflg == 0) {
        return 1;
    }
    MPV_GetBitRate(mpv, &brate);
    if (brate == SFMPV_BRATE_VBR) {
        return 1;
    }
    if (SFBUF_GetWTot(sfd, 1) >= work->vbvsiz) {
        return 1;
    }
    bufno = (SFTRN_IsSetup(sfd, SFTRN_SD) == 0);
    n = SFBUF_GetWTot(sfd, bufno);
    if (n < SFBUF_GetRingBufSiz(sfd, bufno)) {
        return 0;
    }
    return 1;
}

static void sfmpv_FixedStartTtu(SFD sfd)
{
    SFTIM_TTU *ttu;

    ttu = &sfd->tim.ttu[5];
    if (ttu->time != 0x7FFFFFFF) {
        ttu->set = 1;
    }
}

static void sfmpv_ChkTermFlg(SFD sfd)
{
    SFD_PLYINF *ply;
    Sint32 n;

    ply = &sfd->plyinf;
    n = SFMPVF_GetNumFrm(sfd);
    if (n == -1 || (SFMPVF_IsTermDec(sfd) != 0 && n == 1 && ply->getfrm != 0)) {
        sfmpv_SetTermDst(sfd, 1);
        if (ply->nvfrm == 0) {
            SFSET_SetCond(sfd, SFD_COND_VIDEO, 0);
        }
    }
}

static void sfmpv_SetTermDst(SFD sfd, Sint32 flg)
{
    SFBUF_SetTermFlg(sfd, sfd->trn[SFTRN_VD].obuf[SFTRN_OBUF_V], flg);
}

static Sint32 sfmpv_DecodeSomePic(SFD sfd)
{
    Sint32 len;
    Sint32 delim;
    Sint32 cont;
    Sint32 ret;

    do {
        ret = sfmpv_GetActiveSize(sfd, &len, &delim);
        if (ret != 0) {
            break;
        }
        ret = sfmpv_DecodeOneUnit(sfd, len, delim, &cont);
        if (ret != 0) {
            break;
        }
    } while (cont != 0);
    return ret;
}

static Sint32 sfmpv_GetActiveSize(SFD sfd, Sint32 *len, Sint32 *delim)
{
    SFBUF_RINGCK rck;
    MPV_DLM dlm;
    Sint8 *adr;
    Sint8 *end;
    MPV_DLM type;
    Sint8 *p;
    Sint8 *last;
    Sint32 bufno;
    Sint32 n;
    Sint32 ecode;

    *len = 0;
    bufno = sfd->trn[SFTRN_VD].ibuf;
    *delim = 0;
    ecode = SFBUF_RingGetRead(sfd, bufno, &rck);
    if (ecode != 0) {
        return ecode;
    }
    if (rck.ck[0].len == 0) {
        return 0;
    }
    p = sfmpv_SearchDelim(&rck, SFMPV_DLM_TOP, &dlm);
    if (p != rck.ck[0].data) {
        if (p != NULL) {
            *len = sfmpv_CalcDistance(&rck, p);
        } else {
            n = rck.ck[0].len + rck.ck[1].len - 3;
            if (n < 0) {
                n = 0;
            }
            *len = n;
        }
        return 0;
    }
    *len = 4;
    *delim = dlm;
    if (dlm & MPV_DLM_SEC) {
        return 0;
    }
    SFBUF_RingGetDlm(sfd, bufno, &adr, &end);
    if (sfmpv_NeedSafeDlmRefresh(&rck, dlm, adr) != 0) {
        adr = NULL;
        if (rck.ck[1].len == 0) {
            last = rck.ck[0].data + rck.ck[0].len;
        } else {
            last = rck.ck[1].data + rck.ck[1].len;
        }
        if (end != last) {
            end = last;
            adr = sfmpv_BsearchDelim(&rck, SFMPV_DLM_PIC, &type);
            SFBUF_RingSetDlm(sfd, bufno, adr, end);
        }
    }
    if (adr == NULL) {
        return sfmpv_CheckViBufSiz(sfd);
    }
    type = MPV_CheckDelim(adr);
    switch (type) {
    case MPV_DLM_SHC:
        p = adr;
        break;
    case MPV_DLM_GSC:
        if (dlm & MPV_DLM_SHC) {
            p = sfmpv_SearchDelim(&rck, MPV_DLM_GSC, &dlm);
            if (p == NULL || p == adr) {
                return sfmpv_CheckViBufSiz(sfd);
            }
        }
        break;
    case MPV_DLM_PSC:
        if (dlm & (MPV_DLM_SHC | MPV_DLM_GSC)) {
            p = sfmpv_SearchDelim(&rck, MPV_DLM_PSC, &dlm);
            if (p == NULL || p == adr) {
                return sfmpv_CheckViBufSiz(sfd);
            }
        }
        break;
    }
    *len = sfmpv_CalcDistance(&rck, adr);
    return 0;
}

/* whether the delimiter the ring remembers (adr) must be searched for again: gone from the data, too near its
   start, or not the first of its kind after the unit's delimiter dlm */
static Sint32 sfmpv_NeedSafeDlmRefresh(SFBUF_RINGCK *rck, MPV_DLM dlm, Sint8 *adr)
{
    Sint8 code[4];
    Sint32 n;
    Sint8 *p;

    if (adr == NULL) {
        return 1;
    }
    if (adr == rck->ck[0].data) {
        return 1;
    }
    if (adr >= rck->ck[0].data && adr < rck->ck[0].data + rck->ck[0].len) {
        n = (adr + 4) - (rck->ck[0].data + rck->ck[0].len);
        if (n > 0) {
            if (n > rck->ck[1].len) {
                return 1;
            }
            memcpy(code, adr, 4 - n);
            memcpy(code + 4 - n, rck->ck[1].data, n);
        } else {
            memcpy(code, adr, 4);
        }
    } else if (adr >= rck->ck[1].data && adr < rck->ck[1].data + rck->ck[1].len) {
        n = (adr + 4) - (rck->ck[1].data + rck->ck[1].len);
        if (n > 0) {
            return 1;
        }
        memcpy(code, adr, 4);
    } else {
        return 1;
    }
    switch (MPV_CheckDelim(code)) {
    case MPV_DLM_SHC:
    case MPV_DLM_SEC:
        break;
    case MPV_DLM_GSC:
        if ((dlm & MPV_DLM_SHC) == 0) {
            break;
        }
        p = sfmpv_SearchDelim(rck, MPV_DLM_GSC, &dlm);
        if (p == NULL || p == adr) {
            return 1;
        }
        break;
    case MPV_DLM_PSC:
        if ((dlm & (MPV_DLM_SHC | MPV_DLM_GSC)) == 0) {
            break;
        }
        p = sfmpv_SearchDelim(rck, MPV_DLM_PSC, &dlm);
        if (p == NULL || p == adr) {
            return 1;
        }
        break;
    default:
        return 1;
    }
    return 0;
}

/* the bytes from the data's start to adr */
static Sint32 sfmpv_CalcDistance(SFBUF_RINGCK *rck, Sint8 *adr)
{
    Sint32 n;

    if (adr >= rck->ck[0].data && adr < rck->ck[0].data + rck->ck[0].len) {
        n = adr - rck->ck[0].data;
    } else if (adr >= rck->ck[1].data && adr < rck->ck[1].data + rck->ck[1].len) {
        n = adr - rck->ck[1].data + rck->ck[0].len;
    } else {
        n = 0;
    }
    return n;
}

/* fails when the input's free space is short of a read unit with no access unit whole in it */
static Sint32 sfmpv_CheckViBufSiz(SFD sfd)
{
    Sint32 bufno;
    Sint32 n;

    bufno = sfd->trn[SFTRN_VD].ibuf;
    n = SFBUF_GetRingBufSiz(sfd, bufno);
    n -= SFBUF_RingGetDataSiz(sfd, bufno);
    if (n < sfd->cprm.rdunit) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_VIBUF);
    }
    return 0;
}

/* the first of mask's start codes in the ring's two chunks, also across their join; *dlm gets its code */
static Sint8 *sfmpv_SearchDelim(SFBUF_RINGCK *rck, Sint32 mask, MPV_DLM *dlm)
{
    Sint8 buf[8];
    Sint8 *p;
    Sint32 n1;
    Sint32 n2;
    Sint32 i;
    Sint32 d;

    *dlm = 0;
    p = MPV_SearchDelim(rck->ck[0].data, rck->ck[0].len, mask);
    if (p != NULL) {
        *dlm = MPV_CheckDelim(p);
        return p;
    }
    if (rck->ck[1].len == 0) {
        return NULL;
    }
    n1 = (rck->ck[0].len < 4) ? rck->ck[0].len : 3;
    n2 = (rck->ck[1].len < 4) ? rck->ck[1].len : 3;
    memcpy(buf, rck->ck[0].data + rck->ck[0].len - n1, n1);
    memcpy(buf + n1, rck->ck[1].data, n2);
    for (i = 0; i < n1 + n2 - 3; i++) {
        d = MPV_CheckDelim(buf + i);
        if (d & mask) {
            *dlm = d;
            return rck->ck[0].data + rck->ck[0].len - n1 + i;
        }
    }
    p = MPV_SearchDelim(rck->ck[1].data, rck->ck[1].len, mask);
    if (p != NULL) {
        *dlm = MPV_CheckDelim(p);
        return p;
    }
    return NULL;
}

/* the same, searching back from the end of the data */
static Sint8 *sfmpv_BsearchDelim(SFBUF_RINGCK *rck, Sint32 mask, MPV_DLM *dlm)
{
    Sint8 buf[8];
    Sint8 *p;
    Sint32 n1;
    Sint32 n2;
    Sint32 i;
    Sint32 d;

    *dlm = 0;
    if (rck->ck[1].len != 0) {
        p = MPV_BsearchDelim(rck->ck[1].data + rck->ck[1].len, rck->ck[1].len, mask);
        if (p != NULL) {
            *dlm = MPV_CheckDelim(p);
            return p;
        }
        n1 = (rck->ck[0].len < 4) ? rck->ck[0].len : 3;
        n2 = (rck->ck[1].len < 4) ? rck->ck[1].len : 3;
        memcpy(buf, rck->ck[0].data + rck->ck[0].len - n1, n1);
        memcpy(buf + n1, rck->ck[1].data, n2);
        for (i = 0; i < n1 + n2 - 3; i++) {
            d = MPV_CheckDelim(buf + i);
            if (d & mask) {
                *dlm = d;
                return rck->ck[0].data + rck->ck[0].len - n1 + i;
            }
        }
    }
    p = MPV_BsearchDelim(rck->ck[0].data + rck->ck[0].len, rck->ck[0].len, mask);
    if (p != NULL) {
        *dlm = MPV_CheckDelim(p);
        return p;
    }
    return NULL;
}

/* decodes what starts at the input's delimiter: the headers, a picture or the end code; *cont is set when
   the next unit may follow at once */
static Sint32 sfmpv_DecodeOneUnit(SFD sfd, Sint32 len, Sint32 delim, Sint32 *cont)
{
    SFD_PLYINF *ply;
    SFTRN_OBJ *trn;
    Sint32 bufno;
    SFMPV_OBJ *work;
    Sint32 ret;
    SJCK ck;
    SJ sj;

    ply = &sfd->plyinf;
    *cont = 0;
    trn = &sfd->trn[SFTRN_VD];
    work = (SFMPV_OBJ *)trn->work.adr;
    bufno = trn->ibuf;
    ply->vempty = 0;
    if (SFMPVP_IsPscEnough(sfd) == 0) {
        if (sfmpv_GetTermSrc(sfd) == 1) {
            SFMPVF_TermDec(sfd);
            return 0;
        }
        ply->vempty = 1;
        return sfmpv_CheckViBufSiz(sfd);
    }
    if (work->hdmask != SFMPV_DLM_PIC) {
        delim &= SFMPV_DLM_PIC;
    }
    ret = SFBUF_RingGetSj(sfd, bufno, &sj);
    if (ret != 0) {
        return 0;
    }
    if (delim & (MPV_DLM_SEC | MPV_DLM_SHC | MPV_DLM_GSC)) {
        SFMPVF_SetGopStat(sfd, 1);
    }
    if (delim == MPV_DLM_SEC) {
        sfmpv_FixedForSeek(sfd);
    }
    if (delim == MPV_DLM_SEC && SFCON_IsEndcodeSkip(sfd) != 0) {
        if (sfmpv_Concat(sfd, sj) == 0) {
            *cont = 1;
        }
    } else if (delim == MPV_DLM_SEC && SFCON_IsVideoEndcodeSkip(sfd) != 0) {
        sfmpv_DiscardSec(sfd, sj);
        *cont = 1;
    } else if (sfmpv_IsTerm(sfd, len, delim) != 0) {
        SFMPVF_TermDec(sfd);
    } else if (len < 5) {
        ply->vempty = 1;
    } else if (delim & (MPV_DLM_SHC | MPV_DLM_GSC | MPV_DLM_PSC)) {
        sfmpv_PeekChnk(sfd, &ck);
        ret = sfmpv_DecodePicAtr(sfd, &ck, sj, (delim & work->hdmask) != 0);
        if (ret != 0) {
            return ret;
        }
        if (delim & work->hdmask) {
            work->hdmask = SFMPV_DLM_PIC;
        }
        *cont = 1;
    } else if (delim & MPV_DLM_SSC1) {
        if (sfmpv_IsConcatTimeFix(sfd) == 0) {
            return 0;
        }
        if (sfmpv_IsSkip(sfd, &ck) != 0) {
            ret = sfmpv_SkipFrm(sfd, sj);
            if (ret == 0) {
                *cont = 1;
            }
        } else {
            ret = sfmpv_DecodeFrm(sfd, sj);
        }
    } else if (delim != MPV_DLM_SEC) {
        sfmpv_GoDdelim(sfd, sj, SFMPV_DLM_PIC);
        *cont = 1;
    }
    return ret;
}

/* the input's first piece of data, or none */
static void sfmpv_PeekChnk(SFD sfd, SJCK *ck)
{
    SFBUF_RINGCK rck;

    if (SFBUF_RingGetRead(sfd, sfd->trn[SFTRN_VD].ibuf, &rck) != 0) {
        ck->data = NULL;
        ck->len = 0;
    } else {
        ck->data = rck.ck[0].data;
        ck->len = rck.ck[0].len;
    }
}

/* at the sequence end: the bytes read up to its end code, and the video's length, are fixed for a seek */
static void sfmpv_FixedForSeek(SFD sfd)
{
    SFTRN_OBJ *trn;
    SFTIM_TTU *ttu;
    Sint32 bufno;

    ttu = &sfd->tim.ttu[2];
    trn = &sfd->trn[SFTRN_VD];
    bufno = trn->ibuf;
    if (trn->rtot < 0) {
        trn->rtot = SFBUF_GetRTot(sfd, bufno) + 4;
    }
    if (ttu->time < 0) {
        *ttu = sfd->tim.ttu[1];
    }
}

/* concatenated play's sequence end: the next file's times follow on, and its end codes are skipped */
static Sint32 sfmpv_Concat(SFD sfd, SJ sj)
{
    Sint32 ret;

    ret = sfmpv_ConcatSub(sfd);
    if (ret == -1) {
        return ret;
    }
    sfmpv_DiscardSec(sfd, sj);
    return 0;
}

static Sint32 sfmpv_ConcatSub(SFD sfd)
{
    SFTIM_OBJ *tim;
    SFMPV_OBJ *work;
    Sint32 time;

    tim = &sfd->tim;
    work = sfd->trn[SFTRN_VD].work.adr;
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        time = sfmpv_CalcVideoTotTime(sfd);
    } else {
        time = sfmpv_CalcAudioTotTime(sfd);
        if (time < 0) {
            return -1;
        }
    }
    if (time > 0) {
        SFCON_UpdateConcatTime(sfd, time);
        work->ncon++;
        if (SFMPVP_IsSceMpegUsed(sfd) != 0) {
            tim->frmcnt = SFMPVP_GetFrameCount(sfd) + 1;
        }
    }
    SFTIM_InitTtu(&tim->ttu[0], 0x7FFFFFFF);
    SFTIM_InitTtu(&tim->ttu[1], -1);
    work->hdmask = MPV_DLM_SEC | MPV_DLM_SHC;
    return 0;
}

/* the video's length: from the start's time to the picture after the last one's time code */
static Sint32 sfmpv_CalcVideoTotTime(SFD sfd)
{
    SFTIM_TTU *ttu;
    SFTIM_TCODE tc;
    Sint32 time;
    Sint32 tunit;

    ttu = &sfd->tim.ttu[0];
    if (sfd->tim.ttu[1].set == 0) {
        return 0;
    }
    tc = sfd->tim.ttu[1].tcode;
    tc.pic++;
    SFTIM_Tc2Time(&tc, &time, &tunit);
    return time - ttu->time;
}

/* the audio's length: its samples so far, past the files played before */
static Sint32 sfmpv_CalcAudioTotTime(SFD sfd)
{
    SFTIM_OBJ *tim;
    Sint32 nsmpl;
    Sint32 sfreq;
    Sint32 time;
    Sint32 tunit;

    if ((const SFTRN_FN *)sfd->cprm.trsetup[SFTRN_AD] != SFD_tr_ad_adxt) {
        nsmpl = 0;
        sfreq = 44100;
    } else if (SFCON_ReadTotSmplQue(sfd, &nsmpl, &sfreq) == 0) {
        return -1;
    }
    tunit = sfd->tim.ttu[0].tunit;
    tim = &sfd->tim;
    tim->unused3 += nsmpl;
    time = UTY_MulDiv(tim->unused3, tunit, sfreq) - tim->con_tot;
    if (time < 0) {
        time = 0;
    }
    return time;
}

/* skips the sequence end codes at the input's read point */
static void sfmpv_DiscardSec(SFD sfd, SJ sj)
{
    SJCK ck;

    for (;;) {
        sj->vtbl->GetChunk(sj, SJ_LIN_DATA, 4, &ck);
        if (ck.len != 4 || MPV_CheckDelim(ck.data) != MPV_DLM_SEC) {
            break;
        }
        sj->vtbl->PutChunk(sj, SJ_LIN_FREE, &ck);
        sfmpv_AddRtotSj(sfd, 4);
    }
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck);
}

static void sfmpv_AddRtotSj(SFD sfd, Sint32 nbyte)
{
    SFBUF_AddRtotSj(sfd, sfd->trn[SFTRN_VD].ibuf, nbyte);
}

/* the decoding ends: at a sequence end, or at the input's end with no picture left in it */
static Sint32 sfmpv_IsTerm(SFD sfd, Sint32 len, Sint32 delim)
{
    if (delim == MPV_DLM_SEC) {
        return 1;
    }
    if (len < 5 && sfmpv_GetTermSrc(sfd) == 1) {
        return 1;
    }
    return 0;
}

/* the input has ended */
static Sint32 sfmpv_GetTermSrc(SFD sfd)
{
    return SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_VD].ibuf);
}

/* MPV's result: its shortages of data are errors only when it read nothing */
static Sint32 sfmpv_ChkMpvErr(SFD sfd, Uint32 ret, Sint32 nbyte, Sint32 ecode)
{
    switch (ret) {
    case 0:
        return 0;
    case -2:
        if (nbyte > 0) {
            return 0;
        }
        return SFLIB_SetErr(sfd, -2);
    case -3:
        if (nbyte > 0) {
            return 0;
        }
        return SFLIB_SetErr(sfd, -3);
    default:
        return SFLIB_SetErr(sfd, ecode);
    }
}

/* decodes the headers up to a picture's and keeps its attributes and user data; at the headers of hdflg, the
   times follow them */
static Sint32 sfmpv_DecodePicAtr(SFD sfd, SJCK *ck, SJ sj, Sint32 hdflg)
{
    SFMPV_OBJ *work;
    SFMPV_PICUSR *pu;
    MPV mpv;
    MPV_PICATR *picatr;
    Sint32 cnt;
    Sint32 ecode;
    Sint32 nbyte;
    Sint32 ret;
    Sint32 pts;

    work = sfd->trn[SFTRN_VD].work.adr;
    mpv = work->mpv;
    picatr = &work->picatr;
    pu = &work->picusr;
    MPV_SetPicUsrBuf(mpv, pu->pud[0].adr, pu->size);
    cnt = SJRBF_GetFlowCnt(sj, SJ_LIN_FREE, 1);
    ecode = MPV_DecodePicAtrSj(mpv, sj);
    nbyte = SJRBF_GetFlowCnt(sj, SJ_LIN_FREE, 1) - cnt;
    ret = sfmpv_ChkMpvErr(sfd, ecode, nbyte, SFD_ERR_MPV_DECPICATR);
    sfmpv_AddRtotSj(sfd, nbyte);
    if (ret != 0) {
        return ret;
    }
    MPV_GetPicUsr(mpv, NULL, &work->picusr.pud[0].len);
    if (MPV_GetPicAtr(mpv, picatr) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_GETPICATR);
    }
    if (work->gop_count != picatr->gop_count) {
        work->gop_count = picatr->gop_count;
        work->newgop = 1;
    } else {
        work->newgop = 0;
    }
    sfmpv_ReadPtsQue(sfd, picatr, ck, &pts, work->newgop);
    if (hdflg == 0) {
        return 0;
    }
    sfmpv_CalcRepeatField(sfd, picatr, work->newgop);
    sfmpv_ReformTc(sfd, picatr, pts, work->newgop);
    sfmpv_SetHeadTtu(sfd, picatr);
    sfmpv_SetDecTtu(sfd, picatr);
    return sfmpv_FirstPicAtr(sfd, mpv, picatr, ck);
}

/* the picture's time stamp, from the one queued for its picture start code, else from the last one; -1 for none */
static void sfmpv_ReadPtsQue(SFD sfd, MPV_PICATR *picatr, SJCK *ck, Sint32 *pts, Sint32 newgop)
{
    SFTRN_OBJ *trn;
    SFMPV_OBJ *work;
    Sint32 bufno;
    Sint8 *psc;
    SFPTS_ENT ent;

    trn = &sfd->trn[SFTRN_VD];
    work = trn->work.adr;
    *pts = -1;
    bufno = trn->ibuf;
    psc = MPV_SearchDelim(ck->data, ck->len, MPV_DLM_PSC);
    if (psc != NULL) {
        SFPTS_ReadPtsQue(sfd, bufno, psc, &ent);
        if (ent.pts >= 0) {
            *pts = sfmpv_ComplementPts(&sfd->tim, &work->cpts, picatr, &ent, newgop);
        }
    }
}

static void sfmpv_InitComplementPts(SFMPV_CPTS *cpts)
{
    SFPTS_ENT *ent;

    ent = &cpts->ent;
    cpts->tref = 0;
    cpts->nfrm = 0;
    cpts->maxref = 0;
    ent->pts = -1;
    ent->adr = NULL;
    ent->len = -1;
}

/* the picture's time from the stream's start: its own time stamp's, or the last one's and the pictures since */
static Sint32 sfmpv_ComplementPts(SFTIM_OBJ *tim, SFMPV_CPTS *cpts, MPV_PICATR *picatr, SFPTS_ENT *ent, Sint32 newgop)
{
    Sint32 prate;
    Sint32 tref;
    Sint32 pts;
    Sint32 n;
    SFPTS_ENT *last;
    Sint32 vpts;
    Sint32 ptype;

    last = &cpts->ent;
    prate = SFTIM_prate[picatr->frame_rate_code];
    tref = picatr->temporal_reference;
    if (tim->vpts < 0) {
        vpts = ent->pts - sfmpv_Nfrm2Pts(tref, prate);
        if (vpts < 0) {
            vpts = 0;
        }
        tim->vpts = vpts;
    }
    pts = ent->pts - tim->vpts;
    if (pts < 0) {
        pts = 0;
    }
    if (memcmp(last, ent, 4) != 0) {
        ptype = picatr->picture_coding_type;
        *last = *ent;
        cpts->tref = tref;
        cpts->nfrm = 0;
        if (ptype == 3) {
            cpts->maxref = 1;
        } else {
            cpts->maxref = 0;
        }
    } else {
        if (newgop != 0) {
            cpts->nfrm += cpts->maxref + 1;
            cpts->tref = 0;
            cpts->maxref = 0;
        }
        n = tref - cpts->tref;
        cpts->maxref = (n < cpts->maxref) ? cpts->maxref : n;
        pts += sfmpv_Nfrm2Pts(cpts->nfrm + n, prate);
        if (pts < 0) {
            pts = 0;
        }
    }
    return pts;
}

/* n pictures' time, in 22500ths of a second, at prate thousandths of a picture a second */
static Sint32 sfmpv_Nfrm2Pts(Sint32 n, Sint32 prate)
{
    return UTY_MulDiv(n, 22500 * 1000, prate);
}

/* the repeated fields' count, which this version does not keep */
static void sfmpv_CalcRepeatField(SFD sfd, MPV_PICATR *picatr, Sint32 n)
{
}

/* the picture's time code is rebuilt from its time stamp, or from the last one's, once it has gone wrong */
void sfmpv_ReformTc(SFD sfd, MPV_PICATR *picatr, Sint32 pts, Sint32 newgop)
{
    Sint32 reform;

    reform = SFSET_GetCond(sfd, SFD_COND_REFORM_TC);
    if (reform == 0) {
        if (pts >= 0 || picatr->gop_count == 0 || (newgop != 0 && sfmpv_DetectTcErr(sfd, picatr) != 0)) {
            SFSET_SetCond(sfd, SFD_COND_REFORM_TC, 1);
            reform = 1;
        }
    }
    if (reform == 1) {
        sfmpv_DoReformTc(sfd, picatr, pts, newgop);
    }
}

/* the group's time code is not past the last one's, or too far past it */
static Sint32 sfmpv_DetectTcErr(SFD sfd, MPV_PICATR *picatr)
{
    SFTIM_TCODE tc;
    Sint32 time;
    Sint32 tunit;
    Sint32 last;
    Sint32 n;

    if (sfd->tim.ttu[1].set == 0) {
        return 0;
    }
    sfmpv_ReadTcode(picatr, &tc);
    SFTIM_Tc2Time(&tc, &time, &tunit);
    SFTIM_Tc2Time(&sfd->tim.ttu[1].tcode, &last, &tunit);
    n = SFSET_GetCond(sfd, SFD_COND_TC_TOLERANCE) * tunit;
    if (time <= last) {
        return 1;
    }
    if (time >= last + n) {
        return 1;
    }
    return 0;
}

/* the picture's time code: from its time stamp at a new group, else following on from the last one */
static void sfmpv_DoReformTc(SFD sfd, MPV_PICATR *picatr, Sint32 pts, Sint32 newgop)
{
    SFTIM_TCODE *last;
    SFTIM_TTU *ttu;
    Sint32 tref;
    Sint32 drop;
    Sint32 rate;
    SFTIM_TCODE tc;

    last = &sfd->tim.ttu[1].tcode;
    ttu = &sfd->tim.ttu[1];
    tref = picatr->temporal_reference;
    drop = picatr->drop_frame_flag;
    rate = picatr->frame_rate_code;
    if (newgop != 0 && pts >= 0) {
        sfmpv_Pts2Tc(pts, rate, drop, tref, &tc);
        picatr->time_code_hours = tc.hour;
        picatr->time_code_minutes = tc.min;
        picatr->time_code_seconds = tc.sec;
        picatr->time_code_pictures = tc.frm;
    } else if (ttu->set == 0) {
        if (sfd->see.seekinf != NULL) {
            return;
        }
        picatr->drop_frame_flag = 0;
        picatr->time_code_hours = 0;
        picatr->time_code_minutes = 0;
        picatr->time_code_seconds = 0;
        picatr->time_code_pictures = 0;
    } else if (newgop != 0) {
        sfmpv_NextTc(last, rate, drop, &tc);
        picatr->time_code_hours = tc.hour;
        picatr->time_code_minutes = tc.min;
        picatr->time_code_seconds = tc.sec;
        picatr->time_code_pictures = tc.frm;
    } else {
        picatr->time_code_hours = last->hour;
        picatr->time_code_minutes = last->min;
        picatr->time_code_seconds = last->sec;
        picatr->time_code_pictures = last->frm;
        picatr->temporal_reference = tref + (last->pic - tref + 959) / 1024 * 1024;
    }
}

/* the time code of the picture at pts, the temporal reference tref's of its group */
static void sfmpv_Pts2Tc(Sint32 pts, Sint32 rate, Sint32 drop, Sint32 tref, SFTIM_TCODE *tc)
{
    Sint32 prate;
    Sint32 fps;
    Sint32 n;
    const SFMPV_TCCONV *conv;
    Sint32 hour;
    Sint32 min10;
    Sint32 min;
    Sint32 sec;
    Sint32 frm;

    prate = SFTIM_prate[rate];
    fps = sfmpv_fps_round[rate];
    n = UTY_MulDivRound(pts, prate, 22500 * 1000) - tref;
    if (n < 0) {
        n = 0;
    }
    if (drop != 0 && (prate == 29970 || prate == 59940)) {
        if (prate == 29970) {
            conv = &sfmpv_conv_29_97;
        } else {
            conv = &sfmpv_conv_59_94;
        }
        hour = n / conv->nfrm_hour;
        n %= conv->nfrm_hour;
        min10 = n / conv->nfrm_10min;
        n %= conv->nfrm_10min;
        if (n < conv->nfrm_min0) {
            min = 0;
            sec = n / conv->fps;
            frm = n % conv->fps;
        } else {
            n -= conv->nfrm_min0;
            min = n / conv->nfrm_min + 1;
            n %= conv->nfrm_min;
            if (n < conv->nfrm_sec0) {
                sec = 0;
                frm = n + conv->ndrop;
            } else {
                n -= conv->nfrm_sec0;
                sec = n / conv->fps + 1;
                frm = n % conv->fps;
            }
        }
        min += conv->nmin * min10;
    } else {
        sec = n / fps;
        frm = n % fps;
        min = sec / 60;
        sec %= 60;
        hour = min / 60;
        min %= 60;
    }
    tc->hour = hour;
    tc->min = min;
    tc->sec = sec;
    tc->frm = frm;
}

/* the time code of the picture after tc's */
static void sfmpv_NextTc(SFTIM_TCODE *tc, Sint32 rate, Sint32 drop, SFTIM_TCODE *next)
{
    Sint32 fps;
    Sint32 frm;
    Sint32 sec;
    Sint32 min;
    Sint32 hour;

    fps = sfmpv_fps_round[rate];
    hour = tc->hour;
    min = tc->min;
    sec = tc->sec;
    frm = tc->frm + tc->pic + 1;
    sec += frm / fps;
    frm %= fps;
    min += sec / 60;
    sec %= 60;
    hour += min / 60;
    min %= 60;
    /* a drop frame time code skips the first two pictures of each minute but every tenth */
    if (drop != 0 && sec == 0 && min % 10 != 0 && (frm == 0 || frm == 1)) {
        frm = 2;
    }
    next->hour = hour;
    next->min = min;
    next->sec = sec;
    next->frm = frm;
}

/* the first picture's time code is the play's start */
static void sfmpv_SetHeadTtu(SFD sfd, MPV_PICATR *picatr)
{
    SFTIM_TTU *ttu;
    SFTIM_TCODE tc;
    Sint32 time;
    Sint32 tunit;

    ttu = &sfd->tim.ttu[0];
    if (ttu->set != 0) {
        return;
    }
    sfmpv_ReadTcode(picatr, &tc);
    tc.pic = 0;
    SFTIM_Tc2Time(&tc, &time, &tunit);
    ttu->tcode = tc;
    ttu->time = time;
    ttu->tunit = tunit;
    ttu->set = 1;
}

static void sfmpv_SetDecTtu(SFD sfd, MPV_PICATR *picatr)
{
    SFTIM_TTU *head;
    SFTIM_TTU *dec;
    SFTIM_TTU *last;
    SFTIM_TCODE tc;
    Sint32 time;
    Sint32 tunit;

    head = &sfd->tim.ttu[0];
    dec = &sfd->tim.ttu[3];
    last = &sfd->tim.ttu[1];
    sfmpv_ReadTcode(picatr, &tc);
    SFTIM_Tc2Time(&tc, &time, &tunit);
    dec->tcode = tc;
    dec->time = time - head->time;
    dec->set = 1;
    dec->tunit = tunit;
    if (dec->time >= last->time) {
        *last = *dec;
    }
}

static void sfmpv_ReadTcode(MPV_PICATR *picatr, SFTIM_TCODE *tc)
{
    tc->prate = picatr->frame_rate_code;
    tc->drop = picatr->drop_frame_flag;
    tc->hour = picatr->time_code_hours;
    tc->min = picatr->time_code_minutes;
    tc->sec = picatr->time_code_seconds;
    tc->frm = picatr->time_code_pictures;
    tc->pic = picatr->temporal_reference;
    tc->fld = 0;
}

/* the movie's information from its first picture, and the frames' memory for its size */
static Sint32 sfmpv_FirstPicAtr(SFD sfd, MPV mpv, MPV_PICATR *picatr, SJCK *ck)
{
    SFD_MVINF *mvinf;
    SFMPV_OBJ *work;
    Sint32 brate;
    Sint32 bsize;
    Sint32 delay;
    Sint32 nbyte;
    Sint32 siz;

    mvinf = &sfd->mvinf;
    work = sfd->trn[SFTRN_VD].work.adr;
    if (mvinf->brate != 0) {
        return 0;
    }
    if (MPV_GetBitRate(mpv, &brate) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_BITRATE);
    }
    MPV_GetVbvBufSiz(mpv, &bsize, &delay, &nbyte);
    if (SFSET_GetCond(sfd, SFD_COND_PREP_VBV) == 0) {
        work->vbvsiz = 0;
    } else {
        siz = SFBUF_GetRingBufSiz(sfd, SFBUF_VSTM);
        if (nbyte == -1) {
            nbyte = bsize;
        }
        work->vbvsiz = SFMPV_MIN(nbyte, siz);
    }
    sfmpv_SetMpvHd(sfd, brate, ck);
    sfmpv_SetMvInf(mvinf, brate, picatr, bsize);
    return sfmpv_ChkBufSiz(sfd, mvinf);
}

/* the sequence header and the stream's start, kept in the seek information to put back on a seek */
static void sfmpv_SetMpvHd(SFD sfd, Sint32 brate, SJCK *ck)
{
    SFSEE_VID *hd;
    SFSEE_SHC *shc;
    SFTIM_OBJ *tim;
    Sint32 len;

    hd = sfmpv_GetHd(sfd);
    if (hd == NULL || hd->flg != 0) {
        return;
    }
    shc = &hd->shc;
    tim = &sfd->tim;
    len = ck->len;
    if (len > SFSEE_SHC_MAX) {
        len = SFSEE_SHC_MAX;
    }
    shc->len = len;
    MEM_Copy(shc->data, ck->data, len);
    if (brate == SFMPV_BRATE_VBR) {
        hd->brate = 0;
        hd->unit = 0;
    } else {
        hd->unit = 1;
        hd->brate = brate * 50;
    }
    hd->ttu = tim->ttu[0];
    hd->flg = 1;
}

/* the movie's information from its first picture */
static void sfmpv_SetMvInf(SFD_MVINF *mvinf, Sint32 brate, MPV_PICATR *picatr, Sint32 vbvbsize)
{
    Sint32 prate;

    prate = picatr->frame_rate_code;
    mvinf->width = picatr->width;
    mvinf->height = picatr->height;
    mvinf->mb_width = picatr->mb_width;
    mvinf->mb_height = picatr->mb_height;
    mvinf->prate = prate;
    mvinf->brate = brate;
    mvinf->vbvbsize = vbvbsize;
}

/* the pictures fit SFD_SetMpvPara's sizes and frames; the frames are set up, in its memory one after another */
static Sint32 sfmpv_ChkBufSiz(SFD sfd, SFD_MVINF *mvinf)
{
    SFMPV_OBJ *work;
    SFD_MPVPARA *para;
    Sint32 fmt;
    Sint32 nfrm;
    Sint32 mbw;
    Sint32 mbh;
    Sint32 fmbw;
    Sint32 fmbh;
    Uint32 siz;
    Sint8 *frm;
    Sint32 i;

    work = sfd->trn[SFTRN_VD].work.adr;
    para = &work->para;
    fmt = sfd->cprm.buffmt;
    nfrm = para->nfrm;
    if (para->max_width * para->max_height < mvinf->width * mvinf->height) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_SIZE);
    }
    mbw = mvinf->width / 16;
    mbh = mvinf->height / 16;
    siz = SFMPV_FRMSIZ(fmt, mbw, mbh);
    fmbw = para->rfb_width / 16;
    fmbh = para->rfb_height / 16;
    if (SFMPV_FRMSIZ(fmt, fmbw, fmbh) < siz) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_FRMSIZ);
    }
    frm = para->frm;
    if (frm != NULL) {
        for (i = 0; i < nfrm; i++) {
            work->frmbuf[i] = frm + i * siz;
        }
    } else {
        /* SFD_SetMpvParaTbl's frames are already in place */
        for (i = 0; i < nfrm; i++) {
        }
    }
    work->nfrm = nfrm;
    sfmpv_InitFrmObj(work->frm, work->frmbuf, nfrm);
    return 0;
}

/* the concatenated files' time so far is known */
static Sint32 sfmpv_IsConcatTimeFix(SFD sfd)
{
    if (sfd->tim.con_tot < 0) {
        return 0;
    }
    return 1;
}

/* the picture is skipped: while reading the header only, before the seek's time, by its type, or as an empty B
   picture, one without its references or one too late */
static Sint32 sfmpv_IsSkip(SFD sfd, SJCK *ck)
{
    SFMPV_OBJ *work;
    MPV_PICATR *picatr;
    Sint32 ptype;
    Sint32 skip;

    work = sfd->trn[SFTRN_VD].work.adr;
    picatr = &work->picatr;
    if (SFSET_GetCond(sfd, SFD_COND_HEADANALY) == 1) {
        return 1;
    }
    if (SFSET_GetCond(sfd, SFD_COND_NOSKIP) == 1) {
        return 0;
    }
    if (work->fldfrm != NULL) {
        return 0;
    }
    ptype = picatr->picture_coding_type;
    if (sfmpv_IsSeekSkip(sfd) != 0) {
        skip = 1;
    } else if (sfmpv_IsPtypeSkip(sfd, ptype) != 0) {
        skip = 1;
    } else if (sfmpv_IsEmptyBpic(sfd, ptype, ck) != 0) {
        skip = 1;
    } else if (sfmpv_IsDefect(sfd, ptype) != 0) {
        skip = 1;
    } else {
        skip = (sfmpv_IsLate(sfd, ptype) != 0);
    }
    sfmpv_UpdateDefect(sfd, picatr, skip);
    return skip;
}

/* the picture lacks its references */
static Sint32 sfmpv_IsDefect(SFD sfd, Sint32 ptype)
{
    SFMPV_OBJ *work;
    Sint32 ret;

    work = sfd->trn[SFTRN_VD].work.adr;
    ret = 0;
    switch (work->defect) {
    case SFMPV_DEFECT_PB:
        if (ptype == 2 || ptype == 3) {
            ret = 1;
        }
        break;
    case SFMPV_DEFECT_B:
        if (ptype == 3) {
            ret = 1;
        }
        break;
    case SFMPV_DEFECT_NONE:
        break;
    }
    return ret;
}

/* the references the next pictures lack: from a new group's link, and the picture skipped or decoded */
static void sfmpv_UpdateDefect(SFD sfd, MPV_PICATR *picatr, Sint32 skip)
{
    SFMPV_OBJ *work;
    MPV mpv;
    Sint32 defect;
    Sint32 closed_gop;
    Sint32 broken_link;

    work = sfd->trn[SFTRN_VD].work.adr;
    mpv = work->mpv;
    defect = work->defect;
    if (work->newgop != 0) {
        MPV_GetLinkFlg(mpv, &closed_gop, &broken_link);
        if (closed_gop == 1) {
            defect = SFMPV_DEFECT_NONE;
        } else {
            if (sfd->tim.ttu[5].set == 0 && SFSET_GetCond(sfd, SFD_COND_OPENGOP_BROKEN) == 1) {
                broken_link = 1;
            }
            if (broken_link == 1) {
                defect = SFMPV_DEFECT_PB;
            }
        }
    }
    if (skip == 1) {
        if (picatr->picture_coding_type == 1 || picatr->picture_coding_type == 2) {
            defect = SFMPV_DEFECT_PB;
        }
    } else if (defect == SFMPV_DEFECT_PB) {
        defect = SFMPV_DEFECT_B;
    } else if (defect == SFMPV_DEFECT_B) {
        defect = SFMPV_DEFECT_NONE;
    }
    work->defect = defect;
}

/* the picture is before the seek's time, until the video has started */
static Sint32 sfmpv_IsSeekSkip(SFD sfd)
{
    SFSEE_POS *pos;
    SFTIM_TTU *start;
    SFTIM_TTU *dec;

    dec = &sfd->tim.ttu[3];
    pos = &sfd->see.pos;
    start = &sfd->tim.ttu[5];
    if (pos->time < 0) {
        return 0;
    }
    if (start->set != 0) {
        return 0;
    }
    return UTY_CmpTime(pos->time, pos->tunit, dec->time, dec->tunit) == 0;
}

/* the picture's type is not decoded */
static Sint32 sfmpv_IsPtypeSkip(SFD sfd, Uint32 ptype)
{
    Sint32 *cond;
    Sint32 dec;

    cond = sfd->cond;
    switch (ptype) {
    case 1:
        dec = cond[SFD_COND_DEC_I];
        break;
    case 2:
        dec = cond[SFD_COND_DEC_P];
        break;
    case 3:
        dec = cond[SFD_COND_DEC_B];
        break;
    default:
        return 1;
    }
    return dec == 0;
}

/* an empty B picture, which is skipped and counted */
static Sint32 sfmpv_IsEmptyBpic(SFD sfd, Sint32 ptype, SJCK *ck)
{
    SFD_MVINF *mvinf;
    SFD_PLYINF *ply;
    Sint32 ret;

    if (ptype != 3) {
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_EMPTYB_DEC) != 0) {
        return 0;
    }
    mvinf = &sfd->mvinf;
    ply = &sfd->plyinf;
    ret = MPV_IsEmptyBpic(ck->data, ck->len, mvinf->mb_width * mvinf->mb_height);
    if (ret != 0) {
        ply->nemptyb++;
    }
    return ret;
}

/* the picture is too late to decode: the time is too close to its own, or the user's routine says so */
static Sint32 sfmpv_IsLate(SFD sfd, Sint32 ptype)
{
    SFTIM_OBJ *tim;
    SFTIM_TTU *start;
    SFTIM_TTU *dec;
    SFMPV_OBJ *work;
    Sint32 time;
    Sint32 tunit;
    Sint32 now;
    Sint32 nunit;
    Sint32 dtime;
    Sint32 dtunit;

    tim = &sfd->tim;
    start = &tim->ttu[5];
    dec = &tim->ttu[3];
    work = sfd->trn[SFTRN_VD].work.adr;
    if (start->set == 0) {
        time = 0;
    } else {
        time = dec->time - start->time + tim->con_tot;
    }
    tunit = dec->tunit;
    if (tim->isskipfn != NULL) {
        return tim->isskipfn(sfd, ptype, time, tunit);
    }
    if (ptype == 1) {
        SFTIM_UpdateItime(tim, time);
    }
    if (ptype == 1 || ptype == 2) {
        time = SFTIM_GetNextItime(tim, time);
    }
    if (SFTIM_GetSpeed(sfd) <= 1000 && work->nlate >= sfd->cond[SFD_COND_NLATE_MAX]) {
        return 0;
    }
    SFTIM_GetTime(sfd, &now, &nunit);
    if (now < 0) {
        return 0;
    }
    sfmpv_GetDtime(sfd, ptype, &dtime, &dtunit);
    if (UTY_CmpTime(now, nunit, time - tunit * dtime / dtunit, tunit) != 0) {
        return 0;
    }
    work->nlate++;
    return 1;
}

/* how close to its time a picture of type ptype is skipped */
static void sfmpv_GetDtime(SFD sfd, Sint32 ptype, Sint32 *dtime, Sint32 *dtunit)
{
    Sint32 *cond;

    cond = sfd->cond;
    *dtunit = cond[SFD_COND_LATE_TUNIT];
    *dtime = cond[SFD_COND_LATE_TIME];
}

/* skips the picture at the input's read point */
static Sint32 sfmpv_SkipFrm(SFD sfd, SJ sj)
{
    SFMPV_OBJ *work;
    MPV mpv;
    MPV_PICATR *picatr;
    Sint32 cnt;
    Sint32 ecode;
    Sint32 nbyte;
    Sint32 ret;

    work = sfd->trn[SFTRN_VD].work.adr;
    mpv = work->mpv;
    picatr = &work->picatr;
    sfmpv_SetSkipTtu(sfd);
    cnt = SJRBF_GetFlowCnt(sj, SJ_LIN_FREE, 1);
    ecode = MPV_SkipFrmSj(mpv, sj);
    nbyte = SJRBF_GetFlowCnt(sj, SJ_LIN_FREE, 1) - cnt;
    ret = sfmpv_ChkMpvErr(sfd, ecode, nbyte, SFD_ERR_MPV_SKIPFRM);
    sfmpv_AddRtotSj(sfd, nbyte);
    if (ret != 0) {
        return ret;
    }
    SFPLY_AddSkipPic(sfd, 1, picatr->picture_coding_type);
    return 0;
}

/* the last picture skipped before the video's start */
static void sfmpv_SetSkipTtu(SFD sfd)
{
    SFTIM_TTU *dec;
    SFTIM_TTU *skip;

    dec = &sfd->tim.ttu[3];
    skip = &sfd->tim.ttu[4];
    if (dec->time < sfd->tim.ttu[5].time) {
        *skip = *dec;
    }
}

static Sint32 sfmpv_DecodeFrm(SFD sfd, SJ sj)
{
    SFMPV_OBJ *work;
    MPV_PICATR *picatr;
    SFD_PLYINF *ply;
    SFD_ERRINF *err;
    MPV mpv;
    SFMPV_DECFRM dfrm;
    SFMPVF_FRM *frm;
    Sint64 t0;
    Sint32 cnt;
    Sint32 ecode;
    Sint32 nbyte;
    Sint32 ret;

    work = (SFMPV_OBJ *)sfd->trn[SFTRN_VD].work.adr;
    picatr = &work->picatr;
    ply = &sfd->plyinf;
    err = &sfd->err;
    mpv = work->mpv;
    if (sfmpv_SetFrmPara(sfd, picatr, &dfrm, &frm) != 0) {
        return 0;
    }
    sfmpv_CopyPicUsrInf(frm->pud, &work->picusr.pud[0]);
    sfmpv_SetStartTtu(sfd);
    t0 = UTY_GetTmr();
    cnt = SJRBF_GetFlowCnt(sj, SJ_LIN_FREE, 1);
    ecode = SFMPVP_DecodeFrmSj(mpv, sj, &dfrm, sfd);
    nbyte = SJRBF_GetFlowCnt(sj, SJ_LIN_FREE, 1) - cnt;
    SFTMR_AddTsum(&sfd->tmrinf.tsum[picatr->picture_coding_type], UTY_GetTmr() - t0);
    err->nerr += dfrm.nerr;
    err->nrcvr += dfrm.nrcvr;
    ret = sfmpv_ChkMpvErr(sfd, ecode, nbyte, SFD_ERR_MPV_DECFRM);
    sfmpv_AddRtotSj(sfd, nbyte);
    if (ret != 0) {
        SFMPVF_FreeFrm(frm);
        return ret;
    }
    if (nbyte > 0) {
        SFMPVF_SetGopStat(sfd, 0);
        sfmpv_SetFrmTime(sfd, frm);
        sfmpv_ChangePicUd(sfd, frm, sj);
        frm->ncon = work->ncon;
        frm->nerr = dfrm.nerr;
        frm->nrcvr = dfrm.nrcvr;
        if (picatr->picture_structure == M2V_PS_FRAME) {
            work->fldfrm = NULL;
        } else if (work->fldfrm == NULL) {
            work->fldfrm = frm;
        } else {
            work->fldfrm = NULL;
        }
        if (work->fldfrm == NULL) {
            if (sfd->cprm.buffmt == SFD_BUFFMT_FRMREF &&
                (picatr->picture_coding_type == 1 || picatr->picture_coding_type == 2)) {
                SFMPVF_RefStbyFrm(frm);
            } else {
                SFMPVF_StbyFrm(frm);
            }
            MPV_GetDctCnt(mpv, &ply->dct_cnt1, &ply->dct_cnt2);
            SFPLY_AddDecPic(sfd, 1, picatr->picture_coding_type);
            work->nlate = 0;
        }
    } else if (work->fldfrm == NULL) {
        SFMPVF_FreeFrm(frm);
    }
    return 0;
}

/* the frame for the picture about to be decoded, a held field's or a new one, and its reference planes: the last two
   I or P pictures' frames, or the two reference buffers taking turns */
static Sint32 sfmpv_SetFrmPara(SFD sfd, MPV_PICATR *picatr, SFMPV_DECFRM *dfrm, SFMPVF_FRM **frm)
{
    SFMPV_OBJ *work;
    SFD_PLYINF *ply;
    Sint32 ywidth;
    Sint32 cwidth;
    Sint32 ysiz;
    Sint32 csiz;
    SFD_YCCPLANE *plane;
    Sint8 *fbuf;
    Sint8 *bbuf;

    work = (SFMPV_OBJ *)sfd->trn[SFTRN_VD].work.adr;
    ply = &sfd->plyinf;
    if (work->fldfrm != NULL) {
        *frm = work->fldfrm;
    } else {
        *frm = SFMPVF_AllocFrm(sfd);
        if (*frm == NULL) {
            ply->nofrm = 1;
            return -1;
        }
    }
    (*frm)->picatr = *picatr;
    if (sfd->cprm.buffmt == SFD_BUFFMT_FRMREF) {
        if ((picatr->picture_coding_type == 1 || picatr->picture_coding_type == 2) && work->fldfrm == NULL) {
            SFMPVF_EndRefFrm(work->reffrm[0]);
            work->reffrm[0] = work->reffrm[1];
            work->reffrm[1] = *frm;
        }
        ywidth = SFMPV_YWIDTH(picatr->width);
        cwidth = SFMPV_CWIDTH(picatr->width);
        ysiz = SFMPV_YWIDTH(picatr->width) * SFMPV_MBH(picatr->height) * 16;
        csiz = SFMPV_CWIDTH(picatr->width) * SFMPV_MBH(picatr->height) * 8;
        fbuf = work->reffrm[0]->buf;
        bbuf = work->reffrm[1]->buf;
        dfrm->fwd.ywidth = ywidth;
        dfrm->fwd.cwidth = cwidth;
        dfrm->fwd.y = fbuf;
        dfrm->fwd.cb = fbuf + ysiz;
        dfrm->fwd.cr = fbuf + ysiz + csiz;
        dfrm->bwd.ywidth = ywidth;
        dfrm->bwd.cwidth = cwidth;
        dfrm->bwd.y = bbuf;
        dfrm->bwd.cb = bbuf + ysiz;
        dfrm->bwd.cr = bbuf + ysiz + csiz;
    } else {
        if (picatr->picture_coding_type == 1 || picatr->picture_coding_type == 2) {
            work->fwd ^= 1;
            work->bwd ^= 1;
        }
        plane = work->rfbplane;
        dfrm->fwd = plane[work->fwd];
        dfrm->bwd = plane[work->bwd];
    }
    dfrm->buf = (*frm)->buf;
    dfrm->picatr = &(*frm)->picatr;
    dfrm->nerr = 0;
    dfrm->nrcvr = 0;
    ply->nofrm = 0;
    return 0;
}

/* the stream's start time, once: the first decoded picture's time code (from its first frame unless that picture
   is skipped) less the head time */
static void sfmpv_SetStartTtu(SFD sfd)
{
    Sint32 time;
    SFTIM_TCODE tc;
    Sint32 tunit;
    SFTIM_TTU *start;
    SFTIM_TTU *head;

    start = &sfd->tim.ttu[5];
    head = &sfd->tim.ttu[0];
    if (start->set != 0) {
        return;
    }
    tc = sfd->tim.ttu[3].tcode;
    if (sfmpv_IsDefect(sfd, 3) == 0 && sfmpv_IsPtypeSkip(sfd, 3) == 0) {
        tc.pic = 0;
    }
    SFTIM_Tc2Time(&tc, &time, &tunit);
    start->tcode = tc;
    start->time = time - head->time;
    start->set = 1;
    start->tunit = tunit;
}

/* the frame's time from the decoded picture's, or from the frame count when SCE's decoder is used */
static void sfmpv_SetFrmTime(SFD sfd, SFMPVF_FRM *frm)
{
    SFTIM_OBJ *tim;
    SFTIM_TTU *dec;
    Sint32 prate;

    tim = &sfd->tim;
    dec = &sfd->tim.ttu[3];
    frm->tunit = dec->tunit;
    frm->time = dec->time - sfd->tim.ttu[5].time + tim->con_tot;
    frm->tctime = dec->time;
    frm->tctime_tot = dec->time + tim->con_tot;
    if (SFMPVP_IsSceMpegUsed(sfd) != 0) {
        prate = SFTIM_prate[frm->picatr.frame_rate_code];
        frm->tctime = UTY_MulDiv(dec->tunit, (SFMPVP_GetFrameCount(sfd) - tim->frmcnt) * 1000, prate);
        frm->tctime_tot = frm->tctime + tim->con_tot;
        frm->time = frm->tctime_tot;
    }
    if (frm->time > tim->dec_time) {
        tim->dec_time = frm->time;
        tim->dec_tunit = frm->tunit;
    }
}

/* the frame's user data: an I or P picture's is kept for later, and it takes the next picture's when that is a B
   picture, else the kept one */
static void sfmpv_ChangePicUd(SFD sfd, SFMPVF_FRM *frm, SJ sj)
{
    SFMPV_OBJ *work;
    Sint32 ptype;
    Sint8 *adr;
    Sint32 len;

    work = sfd->trn[SFTRN_VD].work.adr;
    if (frm->picatr.picture_coding_type == 1 || frm->picatr.picture_coding_type == 2) {
        sfmpv_CopyPicUsrInf(&work->picusr.pud[1], frm->pud);
    }
    sfmpv_PeekNextPicUd(sj, &ptype, &adr, &len);
    if (ptype == 3) {
        memcpy(frm->pud->adr, adr, len);
        frm->pud->len = len;
    } else {
        sfmpv_CopyPicUsrInf(frm->pud, &work->picusr.pud[1]);
    }
}

/* the next picture's type and, for a B picture, its user data, peeked at in the joint's data */
static void sfmpv_PeekNextPicUd(SJ sj, Sint32 *ptype, Sint8 **adr, Sint32 *len)
{
    static const Sint32 ptype_tbl[5] = {0, 1, 2, 3, 4}; /* by MPEG picture coding type */
    SJCK ck;
    Sint8 *pic;
    Sint8 *ud;
    Sint8 *end;
    Sint32 n;

    *ptype = 0;
    *adr = NULL;
    *len = 0;
    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, 0x7FFFFFFF, &ck);
    pic = MPV_SearchDelim(ck.data, ck.len, MPV_DLM_SEC | MPV_DLM_SHC | MPV_DLM_GSC | MPV_DLM_PSC);
    if (pic == NULL) {
        sfmpv_peeknextpicud_err++;
    } else if (MPV_CheckDelim(pic) & MPV_DLM_PSC) {
        if (ck.len < pic - ck.data + 6) {
            sfmpv_peeknextpicud_err++;
        } else {
            *ptype = ptype_tbl[(pic[5] >> 3) & 7];
            if (*ptype == 3) {
                n = ck.data - pic + ck.len;
                ud = MPV_SearchDelim(pic, n, MPV_DLM_UDSC | MPV_DLM_SSC1);
                if (ud != NULL && (MPV_CheckDelim(ud) & MPV_DLM_UDSC)) {
                    end = MPV_SearchDelim(pic, n, MPV_DLM_SSC1);
                    if (end == NULL) {
                        sfmpv_peeknextpicud_err++;
                    } else {
                        *adr = ud;
                        *len = end - ud;
                    }
                }
            }
        }
    }
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck);
}

static void sfmpv_CopyPicUsrInf(SFMPV_PUD *dst, SFMPV_PUD *src)
{
    memcpy(dst->adr, src->adr, src->len);
    dst->len = src->len;
}

/* the input is read up to the next start code of mask, or all but its last 3 bytes when there is none */
static void sfmpv_GoDdelim(SFD sfd, SJ sj, Sint32 mask)
{
    SFBUF_RINGCK rck;
    MPV_DLM dlm;
    Sint8 *p;
    Sint32 n;

    if (SFBUF_RingGetRead(sfd, sfd->trn[SFTRN_VD].ibuf, &rck) != 0) {
        return;
    }
    if (rck.ck[0].len == 0) {
        return;
    }
    p = sfmpv_SearchDelim(&rck, mask, &dlm);
    if (p == NULL) {
        n = rck.ck[0].len + rck.ck[1].len - 3;
        if (n < 0) {
            n = 0;
        }
    } else if (p >= rck.ck[0].data && p < rck.ck[0].data + rck.ck[0].len) {
        n = p - rck.ck[0].data;
    } else if (p >= rck.ck[1].data && p < rck.ck[1].data + rck.ck[1].len) {
        n = p - rck.ck[1].data + rck.ck[0].len;
    } else {
        n = 0;
    }
    sfmpv_RingAddRead(sfd, n);
}

/* takes nbyte off the video decoder's input ring */
static Sint32 sfmpv_RingAddRead(SFD sfd, Sint32 nbyte)
{
    Sint32 ecode;

    ecode = SFBUF_RingAddRead(sfd, sfd->trn[SFTRN_VD].ibuf, nbyte);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

/* the video decoder's work, and its MPV handle */
static Sint32 SFMPV_Create(SFD sfd)
{
    SFMPV_OBJ *work;
    MPV mpv;
    Sint32 ecode;

    work = &sfd->mpv;
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 0) {
        return 0;
    }
    sfd->trn[SFTRN_VD].work.adr = work;
    ecode = sfmpv_InitInf(sfd, work);
    if (ecode != 0) {
        return ecode;
    }
    SFMPVP_Create(sfd);
    mpv = MPV_Create();
    if (mpv == NULL) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_CREATE);
    }
    if (MPV_SetErrFunc(mpv, sfmpv_ErrFn, sfd) != 0) {
        sfmpv_DestroySub(mpv);
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_SETERRFN);
    }
    MPV_SetCond(mpv, MPV_COND_RECOVER, SFSET_GetCond(sfd, SFD_COND_MPV_RECOVER));
    MPV_SetCond(mpv, 2, SFSET_GetCond(sfd, 1));
    MPV_SetCond(mpv, 3, 0);
    MPV_SetCond(mpv, 4, 0);
    MPV_SetCond(mpv, MPV_COND_Y16, 0);
    MPV_SetCond(mpv, 6, sfd->cprm.buffmt);
    MPV_SetCond(mpv, 7, 0x7FFFFFFF);
    MPV_SetCond(mpv, MPV_COND_MBCBFN, 0);
    MPV_SetCond(mpv, 9, 0);
    work->mpv = mpv;
    return 0;
}

/* the work takes SFD_SetMpvPara's frame memory */
static Sint32 sfmpv_InitInf(SFD sfd, SFMPV_OBJ *work)
{
    Sint32 i;

    if (sfmpv_CheckMpvPara() != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_PARA);
    }
    work->para = sfmpv_para;
    memcpy(work->rfb, sfmpv_rfb_adr_tbl, sizeof(work->rfb));
    memcpy(work->frmbuf, sfmpv_ta_adr_tbl, sizeof(work->frmbuf));
    work->defect = SFMPV_DEFECT_NONE;
    work->hdmask = MPV_DLM_SEC | MPV_DLM_SHC;
    work->bwd = 1;
    work->mpv = NULL;
    work->getfrm = NULL;
    work->fwd = 0;
    work->termdec = 0;
    work->gopstat = 0;
    work->reffrm[0] = NULL;
    work->reffrm[1] = NULL;
    work->fldfrm = NULL;
    sfmpv_InitFrmObj(work->frm, work->frmbuf, SFMPVF_FRM_NUM);
    work->nlate = 0;
    work->ncon = 0;
    sfmpv_InitPicAtr(&work->picatr);
    work->gop_count = -1;
    work->newgop = 0;
    work->vbvsiz = 0x7FFFFFFF;
    sfmpv_InitComplementPts(&work->cpts);
    sfmpv_InitPicUsr(&work->picusr);
    for (i = SFMPVF_FRM_NUM - 1; i >= 0; i--) {
        work->frm[i].pud = &work->picusr.pud[i + 2];
    }
    return 0;
}

/* SFD_SetMpvPara's frames are 1 to SFMPVF_FRM_NUM, and all there */
static Sint32 sfmpv_CheckMpvPara(void)
{
    Sint32 i;

    if (sfmpv_para.nfrm < 1 || sfmpv_para.nfrm > SFMPVF_FRM_NUM) {
        return -1;
    }
    if (sfmpv_para.rfb == NULL || sfmpv_para.frm == NULL) {
        for (i = 0; i < 2; i++) {
            if (sfmpv_rfb_adr_tbl[i] == NULL) {
                return -1;
            }
        }
        for (i = 0; i < sfmpv_para.nfrm; i++) {
            if (sfmpv_ta_adr_tbl[i] == NULL) {
                return -1;
            }
        }
    }
    return 0;
}

static void sfmpv_InitFrmObj(SFMPVF_FRM *frm, Sint8 **frmbuf, Sint32 nfrm)
{
    Sint32 i;

    for (i = 0; i < nfrm; i++) {
        frm->stat = SFMPVF_STAT_FREE;
        frm->lock = 0;
        frm->buf = frmbuf[i];
        frm->time = 0;
        frm->tunit = 1;
        frm->nerr = 0;
        frm->nrcvr = 0;
        frm->ncon = 0;
        frm->tctime = 0;
        frm->tctime_tot = 0;
        sfmpv_InitPicAtr(&frm->picatr);
        frm++;
    }
}

/* every attribute unknown */
static void sfmpv_InitPicAtr(MPV_PICATR *picatr)
{
    UTY_MemsetDword(picatr, -1, sizeof(MPV_PICATR) / 4);
}

static void sfmpv_InitPicUsr(SFMPV_PICUSR *pu)
{
    Sint32 i;

    pu->buf = NULL;
    pu->nbuf = 0;
    pu->size = 0;
    pu->pud[0].adr = NULL;
    pu->pud[0].len = 0;
    pu->pud[1].adr = NULL;
    pu->pud[1].len = 0;
    for (i = 0; i < SFMPVF_FRM_NUM; i++) {
        pu->pud[i + 2].adr = NULL;
        pu->pud[i + 2].len = 0;
    }
}

/* the video decoder's errors go to the handle, all but -2 and -3 */
static void sfmpv_ErrFn(void *obj, Sint32 ecode)
{
    switch ((Uint32)ecode) {
    case 0:
    case -2:
    case -3:
        break;
    default:
        SFLIB_SetErr(obj, ecode);
        break;
    }
}

/* the frame memory goes back to SFD_SetMpvPara's statics for the next handle */
static Sint32 SFMPV_Destroy(SFD sfd)
{
    SFMPV_OBJ *work;
    MPV mpv;

    work = sfd->trn[SFTRN_VD].work.adr;
    mpv = work->mpv;
    if (mpv == NULL) {
        return 0;
    }
    sfmpv_para = work->para;
    memcpy(sfmpv_rfb_adr_tbl, work->rfb, sizeof(sfmpv_rfb_adr_tbl));
    memcpy(sfmpv_ta_adr_tbl, work->frmbuf, sizeof(sfmpv_ta_adr_tbl));
    SFMPVP_Destroy(sfd);
    if (sfmpv_DestroySub(mpv) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_DESTROY);
    }
    work->mpv = NULL;
    return 0;
}

static Sint32 sfmpv_DestroySub(MPV mpv)
{
    return MPV_Destroy(mpv);
}

static Sint32 SFMPV_Standby(void)
{
    return 0;
}

static Sint32 SFMPV_Start(void)
{
    return 0;
}

static Sint32 SFMPV_Stop(void)
{
    return 0;
}

static Sint32 SFMPV_Pause(void)
{
    return 0;
}

static Sint32 SFMPV_GetWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_MPV_NORW);
}

static Sint32 SFMPV_AddWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_MPV_NORW);
}

/* the next frame to show, NULL for none; its time is the video's end so far */
static Sint32 SFMPV_GetRead(SFD sfd, SFD_FRMINF **frminf)
{
    SFTIM_OBJ *tim;
    Sint32 last;
    SFMPVF_FRM *frm;

    tim = &sfd->tim;
    if (SFMPVF_GetNumFrm(sfd) == -1) {
        *frminf = NULL;
        return 0;
    }
    frm = SFMPVF_HoldFrm(sfd, &last);
    if (frm == NULL) {
        *frminf = NULL;
        return 0;
    }
    sfmpv_SetFrmInf(sfd, frm, frminf);
    tim->vterm_time = (*frminf)->time;
    tim->vterm_tunit = (*frminf)->tunit;
    return 0;
}

/* the frame's information for the user, in its slot of the frame data; the frame is the one handed out */
static void sfmpv_SetFrmInf(SFD sfd, SFMPVF_FRM *frm, SFD_FRMINF **frminf)
{
    SFMPV_OBJ *work;
    SFD_VFRM *vfrm;
    SFD_FRMINF *inf;
    MPV_PICATR *picatr;

    work = (SFMPV_OBJ *)sfd->trn[SFTRN_VD].work.adr;
    vfrm = SFMPVF_SearchVfrmData(sfd, frm);
    vfrm->set = 1;
    inf = &vfrm->frminf;
    *frminf = inf;
    work->getfrm = frm;
    picatr = &frm->picatr;
    inf->width = picatr->width;
    inf->height = picatr->height;
    inf->mb_width = picatr->mb_width;
    inf->mb_height = picatr->mb_height;
    inf->ptype = picatr->picture_coding_type;
    inf->time = frm->time;
    inf->tunit = frm->tunit;
    inf->buffmt = sfd->cprm.buffmt;
    inf->buf = frm->buf;
    inf->nerr = frm->nerr;
    inf->nrcvr = frm->nrcvr;
    inf->ncon = frm->ncon;
    inf->tctime = frm->tctime;
    inf->tctime_tot = frm->tctime_tot;
    inf->pud = frm->pud;
    inf->picture_structure = picatr->picture_structure;
    inf->chroma_format = picatr->chroma_format;
    inf->progressive_frame = picatr->progressive_frame;
    inf->top_field_first = picatr->top_field_first;
    inf->repeat_first_field = picatr->repeat_first_field;
    inf->unused2[0] = picatr->unused1;
    inf->unused2[1] = picatr->unused2;
}

/* the frame at frminf is released */
static Sint32 SFMPV_AddRead(SFD sfd, SFD_FRMINF *frminf)
{
    SFLIB_CS cs;
    Sint32 ret;

    SFLIB_LockCs(&cs);
    ret = sfmpv_AddReadSub(sfd, frminf);
    SFLIB_UnlockCs(&cs);
    return ret;
}

static Sint32 sfmpv_AddReadSub(SFD sfd, SFD_FRMINF *frminf)
{
    SFMPV_OBJ *work;
    SFD_VFRM *vfrm;
    SFMPVF_FRM *frm;

    work = sfd->trn[SFTRN_VD].work.adr;
    vfrm = sfmpv_GetVfrmDataFromFrmInf(sfd, frminf);
    if (vfrm->set != 1) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_RELFRM);
    }
    frm = SFMPVF_SearchFrmObj(sfd, frminf);
    if (work->getfrm != frm) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_RELFRM_LAST);
    }
    vfrm->set = 0;
    SFMPVF_EndDrawFrm(work->getfrm);
    return 0;
}

/* the video frame whose frame information frminf is */
static SFD_VFRM *sfmpv_GetVfrmDataFromFrmInf(SFD sfd, SFD_FRMINF *frminf)
{
    return (SFD_VFRM *)((Sint8 *)frminf - offsetof(SFD_VFRM, frminf));
}

/* the decoder starts again from the kept sequence header, and drops the pictures that lack their references */
static Sint32 SFMPV_Seek(SFD sfd)
{
    SFMPV_OBJ *work;
    Sint32 rep;
    Sint32 ecode;

    work = sfd->trn[SFTRN_VD].work.adr;
    ecode = sfmpv_ReprocessShc(sfd, work, &rep);
    if (ecode != 0) {
        return ecode;
    }
    work->defect = SFMPV_DEFECT_PB;
    if (rep == 0 || SFSET_GetCond(sfd, SFD_COND_SEEK_GSC) == 0) {
        work->hdmask = MPV_DLM_SEC | MPV_DLM_SHC;
    } else {
        work->hdmask = MPV_DLM_SEC | MPV_DLM_SHC | MPV_DLM_GSC;
    }
    return 0;
}

/* the kept sequence header is decoded again, and the start's time put back; rep is whether there was one */
static Sint32 sfmpv_ReprocessShc(SFD sfd, SFMPV_OBJ *work, Sint32 *rep)
{
    SFSEE_VID *hd;
    SFSEE_SHC *shc;
    SJCK ck;
    Sint32 rbyte;

    *rep = 0;
    hd = sfmpv_GetHd(sfd);
    if (hd == NULL) {
        return 0;
    }
    if (hd->flg == 0) {
        return 0;
    }
    sfd->tim.ttu[0] = hd->ttu;
    shc = &hd->shc;
    ck.data = shc->data;
    ck.len = shc->len;
    if (MPV_DecodePicAtr(work->mpv, &ck, &rbyte) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPV_PICATR);
    }
    *rep = 1;
    return 0;
}

/* the seek information's video header, which only the first of concatenated files fills in */
static SFSEE_VID *sfmpv_GetHd(SFD sfd)
{
    SFSEE_SEEKINF *seekinf;
    SFMPV_OBJ *work;

    seekinf = sfd->see.seekinf;
    work = sfd->trn[SFTRN_VD].work.adr;
    if (seekinf == NULL) {
        return NULL;
    }
    if (work->ncon > 0) {
        return NULL;
    }
    return &seekinf->vid;
}
