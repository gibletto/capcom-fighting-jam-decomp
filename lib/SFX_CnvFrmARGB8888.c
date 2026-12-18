/* CRI SFX: the frame conversions, from a decoded frame to ARGB8888, YUV422, Y84C44, RGB888 and Z, and the tables
   they go through */
#include "cri_sfx.h"
#include "stddef.h"

static void sfxcnv_CnvFrmARGB8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl);
static void sfxcnv_CallYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl);
static Sint32 sfxcnv_IsCnvUpHalf(SFX sfx);
static void sfxcnv_CnvAlpFul2Ycc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvAlphFulYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmYcc420mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvYcc420mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl);
static void sfxcnv_CnvAlphFulYcc420mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmArgb8888mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvAlphFulArgb8888mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmYcc420mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmArgb8888mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvYcc420mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl);
static void sfxcnv_CnvAlphFulYcc420mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmYUV422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmYcc420plnToYuv422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvYcc420plnToYuv422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl);
static void sfxcnv_CallYcc420plnToYuv422(SFX sfx, SFX_FRMINF *frm, CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl);
static void sfxcnv_CnvFrmYcc420plnToY84C44(SFX sfx, SFX_FRMINF *frm, Uint8 *ybuf, Uint8 *cbuf);
static void sfxcnv_CnvOpeqYcc420plnToY84C44(SFX sfx, SFX_FRMINF *frm, Uint8 *ybuf, Uint8 *cbuf);
static void sfxcnv_CnvFrmZcmn(SFX sfx, SFX_FRMINF *frm, Uint32 zbit, void *buf);
static void sfxcnv_CnvFrmYcc420plnToZ(SFX sfx, SFX_FRMINF *frm, Uint32 zbit, void *buf);
static void sfxcnv_CnvFrmArgb8888mbToZ(SFX sfx, SFX_FRMINF *frm, Uint32 zbit, void *buf);
static CFT_ZBIT sfxcnv_CnvZbitToCft(Uint32 zbit);
static void sfxcnv_MakeTable(SFX sfx, SFX_FRMINF *frm, Uint32 ptn);
static Sint32 sfxcnv_IsNeedUpdateTbl(SFX sfx, Uint32 ptn);
static void sfxcnv_MakeZ16Tbl(SFX sfx, SFX_FRMINF *frm);
static void sfxcnv_MakeZ32Tbl(SFX sfx, SFX_FRMINF *frm);
static void sfxcnv_MakeAlpFull(SFX sfx, SFX_FRMINF *frm);
static void sfxcnv_MakeAlpLumiTbl(SFX sfx, SFX_FRMINF *frm);
static void sfxcnv_MakeAlp3Tbl(SFX sfx, SFX_FRMINF *frm);
static void sfxcnv_MakeColAdjTbl(SFX sfx, SFX_FRMINF *frm);
static void sfxcnv_MakeYuv422ColAdjTbl(SFX sfx, SFX_FRMINF *frm);
static void sfxcnv_CnvFrmRGB888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvFrmYcc420plnToRgb888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
static void sfxcnv_CnvYcc420plnToRgb888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl);
static void sfxcnv_CallYcc420plnToRgb888(SFX sfx, SFX_FRMINF *frm, CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl);

void SFX_CnvFrmARGB8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    sfxcnv_CnvFrmARGB8888(sfx, frm, buf);
}

/* the frame's two fields, each a half-height picture, side by side */
void SFX_CnvFrmARGB8888FromDivField(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    Sint32 wid;
    Sint32 hei;
    Sint32 height;
    Sint32 half;

    height = frm->height;
    SFX_GetOutBufSize(sfx, &wid, &hei);
    SFX_SetOutBufSize(sfx, wid * 2, height);
    half = height / 2;
    frm->height = frm->height / 2;
    SFX_SetMaxRowToYccPln(frm, half);
    sfxcnv_CnvFrmARGB8888(sfx, frm, buf);
    SFX_SetOutBufSize(sfx, wid * 2, height);
    SFX_SetMaxRowToYccPln(frm, height);
    SFX_ShiftYccPtrByLine(frm, half);
    sfxcnv_CnvFrmARGB8888(sfx, frm, buf + wid);
}

static void sfxcnv_CnvFrmARGB8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    Uint32 type;

    type = frm->type;
    if (sfx->compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    switch (type) {
    case SFX_FRMFMT_YCC420PLN:
        sfxcnv_CnvFrmYcc420plnToArgb8888(sfx, frm, buf);
        break;
    case SFX_FRMFMT_YCC420MB:
        sfxcnv_CnvFrmYcc420mbToArgb8888(sfx, frm, buf);
        break;
    case SFX_FRMFMT_ARGB8888MB:
        sfxcnv_CnvFrmArgb8888mbToArgb8888(sfx, frm, buf);
        break;
    default:
        SFXLIB_Error(sfx, frm, "E201181: SFX_CnvFrmArgb8888 : frmfmt is not support.");
        break;
    }
}

static void sfxcnv_CnvFrmYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
        if (SFX_GetColAdj(sfx) != 1) {
            sfxcnv_CnvYcc420plnToArgb8888(sfx, frm, buf, 0);
        } else {
            sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
            sfxcnv_CnvYcc420plnToArgb8888(sfx, frm, buf, 1);
        }
        break;
    case SFX_COMPO_Z:
        sfxcnv_CnvYcc420plnToArgb8888(sfx, frm, buf, 0);
        break;
    case SFX_COMPO_ALPHFULL2:
        sfxcnv_CnvAlpFul2Ycc420plnToArgb8888(sfx, frm, buf);
        break;
    case SFX_COMPO_ALPHFULL:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPHFULL);
        sfxcnv_CnvAlphFulYcc420plnToArgb8888(sfx, frm, buf);
        break;
    case SFX_COMPO_ALPHLUMI:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPHLUMI);
        sfxcnv_CnvYcc420plnToArgb8888(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPH3:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPH3);
        sfxcnv_CnvYcc420plnToArgb8888(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_COLADJ:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
        sfxcnv_CnvYcc420plnToArgb8888(sfx, frm, buf, 1);
        break;
    default:
        SFXLIB_Error(sfx, frm, "E201182: CnvToArgb8888 : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl)
{
    CFT_YCC420PLN src;
    CFT_PIX dst;
    SFX_BUFINF *y;
    SFX_BUFINF *cb;
    SFX_BUFINF *cr;
    void *tbl;

    y = &frm->y;
    cb = &frm->cb;
    cr = &frm->cr;
    dst.buf = buf;
    src.y = y->ptr;
    src.cb = cb->ptr;
    src.cr = cr->ptr;
    src.y_pitch = y->pitch;
    src.cb_pitch = cb->pitch;
    src.cr_pitch = cr->pitch;
    dst.width = frm->width;
    if (sfxcnv_IsCnvUpHalf(sfx) == 1) {
        dst.height = frm->height / 2;
    } else {
        dst.height = frm->height;
    }
    if (sfx->obuf_wid != 0) {
        dst.pitch = sfx->obuf_wid;
    } else {
        dst.pitch = y->pitch * 4;
    }
    tbl = NULL;
    if (usetbl == 1) {
        tbl = sfx->cnvtbl[0];
    }
    sfxcnv_CallYcc420plnToArgb8888(sfx, frm, &src, &dst, tbl);
}

static void sfxcnv_CallYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl)
{
    if (frm->dtl.chroma_pos_x == 1) {
        if (tbl != NULL) {
            CFT_Ycc420plnToArgb8888UserTable(src, dst, tbl);
        } else {
            CFT_Ycc420plnToArgb8888(src, dst);
        }
    } else {
        if (tbl != NULL) {
            CFT_Ycc420plnToArgb8888UserTable(src, dst, tbl);
        } else {
            CFT_Ycc420plnToArgb8888(src, dst);
        }
    }
}

/* 1 if the picture is only the frame's upper half, its alpha or Z being the lower */
static Sint32 sfxcnv_IsCnvUpHalf(SFX sfx)
{
    switch (sfx->compo) {
    case SFX_COMPO_COLADJ:
        return 0;
    case SFX_COMPO_OPAQ:
    case SFX_COMPO_ALPHLUMI:
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPHFULL2:
        return 0;
    case SFX_COMPO_ALPHFULL:
    case SFX_COMPO_Z:
        return 1;
    default:
        SFXLIB_Error(NULL, NULL, "E201312: sfxcnv_IsCnvUpHalf : compo is invalid.");
        return 0;
    }
}

static void sfxcnv_CnvAlpFul2Ycc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    CFT_YCC420PLN src;
    CFT_PIX dst;
    SFX_BUFINF *y;
    SFX_BUFINF *cb;
    SFX_BUFINF *cr;

    y = &frm->y;
    cb = &frm->cb;
    cr = &frm->cr;
    src.y = y->ptr;
    src.cb = cb->ptr;
    src.cr = cr->ptr;
    src.y_pitch = y->pitch;
    src.cb_pitch = cb->pitch;
    src.cr_pitch = cr->pitch;
    dst.buf = buf;
    dst.width = frm->width;
    dst.height = frm->height;
    if (sfx->obuf_wid == 0) {
        dst.pitch = y->pitch * 4;
    } else {
        dst.pitch = sfx->obuf_wid;
    }
    CFT_Argb420ToArgb8(y->ptr, buf, y->pitch, y->nrow);
}

/* the picture from the upper half, then its alpha from the lower half's luminance */
static void sfxcnv_CnvAlphFulYcc420plnToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    CFT_YCC420PLN src;
    CFT_PIX dst;
    SFX_BUFINF *y;
    SFX_BUFINF *cb;
    SFX_BUFINF *cr;
    Sint32 ofst;

    sfxcnv_CnvYcc420plnToArgb8888(sfx, frm, buf, 0);
    y = &frm->y;
    cb = &frm->cb;
    cr = &frm->cr;
    ofst = y->pitch * y->nrow / 2;
    src.y = y->ptr + ofst;
    src.cb = cb->ptr + ofst / 2;
    src.cr = cr->ptr + ofst / 2;
    src.y_pitch = y->pitch;
    src.cb_pitch = cb->pitch;
    src.cr_pitch = cr->pitch;
    dst.buf = buf;
    dst.width = frm->width;
    dst.height = frm->height / 2;
    if (sfx->obuf_wid == 0) {
        dst.pitch = y->pitch * 4;
    } else {
        dst.pitch = sfx->obuf_wid;
    }
    if (SFX_GetCcirFx() == 1) {
        CFT_Ycc420plnToA256UserTable(&src, &dst, sfx->cnvtbl[0]);
    } else {
        CFT_Ycc420plnToA256V(&src, &dst);
    }
}

void SFX_CnvFrmClipARGB8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 x, Sint32 y, Sint32 width, Sint32 height)
{
    frm->width = width;
    frm->height = height;
    SFX_ShiftYccPtrByPix(frm, x, y);
    SFX_GetCompoMode(sfx);
    sfxcnv_CnvFrmARGB8888(sfx, frm, buf);
}

static void sfxcnv_CnvFrmYcc420mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
        if (SFX_GetColAdj(sfx) != 1) {
            sfxcnv_CnvYcc420mbToArgb8888(sfx, frm, buf, 0);
        } else {
            sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
            sfxcnv_CnvYcc420mbToArgb8888(sfx, frm, buf, 1);
        }
        break;
    case SFX_COMPO_COLADJ:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
        sfxcnv_CnvYcc420mbToArgb8888(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPHLUMI:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPHLUMI);
        sfxcnv_CnvYcc420mbToArgb8888(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPH3:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPH3);
        sfxcnv_CnvYcc420mbToArgb8888(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPHFULL:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPHFULL);
        sfxcnv_CnvAlphFulYcc420mbToArgb8888(sfx, frm, buf);
        break;
    case SFX_COMPO_ALPHFULL2:
    case SFX_COMPO_Z:
    default:
        SFXLIB_Error(sfx, frm, "E201182: CnvToArgb8888 : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvYcc420mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl)
{
    CFT_YCC420MB src;
    CFT_PIX dst;
    SFX_BUFINF *y;

    y = &frm->y;
    dst.buf = buf;
    src.ptr = y->ptr;
    src.width = frm->width;
    src.height = frm->height;
    dst.width = frm->width;
    if (sfxcnv_IsCnvUpHalf(sfx) == 1) {
        dst.height = frm->height / 2;
    } else {
        dst.height = frm->height;
    }
    if (sfx->obuf_wid != 0) {
        dst.pitch = sfx->obuf_wid;
    } else {
        dst.pitch = y->pitch * 4;
    }
    if (usetbl == 1) {
        CFT_Ycc420mbToArgb8888UserTable(&src, &dst, sfx->cnvtbl[0]);
    } else {
        CFT_Ycc420mbToArgb8888(&src, &dst);
    }
}

/* the picture from the upper half, then the alpha from the whole */
static void sfxcnv_CnvAlphFulYcc420mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    CFT_YCC420MB src;
    CFT_PIX dst;
    SFX_BUFINF *y;

    y = &frm->y;
    src.ptr = y->ptr;
    src.width = frm->width;
    src.height = frm->height;
    dst.buf = buf;
    dst.width = frm->width;
    dst.height = frm->height / 2;
    if (sfx->obuf_wid == 0) {
        dst.pitch = y->pitch * 4;
    } else {
        dst.pitch = sfx->obuf_wid;
    }
    CFT_Ycc420mbToArgb8888(&src, &dst);
    src.ptr = y->ptr;
    src.width = frm->width;
    src.height = frm->height;
    dst.buf = buf;
    dst.width = frm->width;
    dst.height = frm->height;
    if (sfx->obuf_wid == 0) {
        dst.pitch = y->pitch * 4;
    } else {
        dst.pitch = sfx->obuf_wid;
    }
    CFT_Ycc420mbToA256UserTable(&src, &dst, sfx->cnvtbl[0]);
}

static void sfxcnv_CnvFrmArgb8888mbToArgb8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
        break;
    case SFX_COMPO_ALPHFULL:
        sfxcnv_CnvAlphFulArgb8888mbToArgb8888mb(sfx, frm, buf);
        break;
    case SFX_COMPO_ALPHLUMI:
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPHFULL2:
    case SFX_COMPO_Z:
    case SFX_COMPO_COLADJ:
    default:
        SFXLIB_Error(sfx, frm, "E201182: CnvToArgb8888 : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvAlphFulArgb8888mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    CFT_ARGB8888MB src;
    CFT_PIX dst;

    src.ptr = frm->y.ptr;
    src.width = frm->width;
    src.height = frm->height;
    dst.buf = buf;
    dst.width = frm->width;
    dst.height = frm->height;
    CFT_Argb8888mbToA256V(&src, &dst);
}

void SFX_CnvFrmARGB8888Mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    Uint32 type;

    type = frm->type;
    if (sfx->compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    switch (type) {
    case SFX_FRMFMT_YCC420MB:
        sfxcnv_CnvFrmYcc420mbToArgb8888mb(sfx, frm, buf);
        break;
    case SFX_FRMFMT_ARGB8888MB:
        sfxcnv_CnvFrmArgb8888mbToArgb8888mb(sfx, frm, buf);
        break;
    case SFX_FRMFMT_YCC420PLN:
    default:
        SFXLIB_Error(sfx, frm, "E212172: SFX_CnvFrmMbARGB8888 : frmfmt is not support.");
        break;
    }
}

static void sfxcnv_CnvFrmYcc420mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
        if (SFX_GetColAdj(sfx) != 1) {
            sfxcnv_CnvYcc420mbToArgb8888mb(sfx, frm, buf, 0);
        } else {
            sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
            sfxcnv_CnvYcc420mbToArgb8888mb(sfx, frm, buf, 1);
        }
        break;
    case SFX_COMPO_COLADJ:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
        sfxcnv_CnvYcc420mbToArgb8888mb(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPHLUMI:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPHLUMI);
        sfxcnv_CnvYcc420mbToArgb8888mb(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPH3:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPH3);
        sfxcnv_CnvYcc420mbToArgb8888mb(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPHFULL:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_ALPHFULL);
        sfxcnv_CnvAlphFulYcc420mbToArgb8888mb(sfx, frm, buf);
        break;
    case SFX_COMPO_ALPHFULL2:
    case SFX_COMPO_Z:
    default:
        SFXLIB_Error(sfx, frm, "E212173: sfxcnv_CnvFrmYcc420mbToArgb8888mb() : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvFrmArgb8888mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
        break;
    case SFX_COMPO_ALPHFULL:
        sfxcnv_CnvAlphFulArgb8888mbToArgb8888mb(sfx, frm, buf);
        break;
    case SFX_COMPO_ALPHLUMI:
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPHFULL2:
    case SFX_COMPO_Z:
    case SFX_COMPO_COLADJ:
    default:
        SFXLIB_Error(sfx, frm, "E212182: CnvToArgb8888mb : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvYcc420mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl)
{
    CFT_YCC420MB src;
    CFT_PIX dst;
    SFX_BUFINF *y;

    y = &frm->y;
    dst.buf = buf;
    src.ptr = y->ptr;
    src.width = frm->width;
    src.height = frm->height;
    dst.width = frm->width;
    if (sfxcnv_IsCnvUpHalf(sfx) == 1) {
        dst.height = frm->height / 2;
    } else {
        dst.height = frm->height;
    }
    if (sfx->obuf_wid != 0) {
        dst.pitch = sfx->obuf_wid;
    } else {
        dst.pitch = y->pitch * 4;
    }
    if (usetbl == 1) {
        CFT_Ycc420mbToArgb8888mbUserTable(&src, &dst, sfx->cnvtbl[0]);
    } else {
        CFT_Ycc420mbToArgb8888mb(&src, &dst);
    }
}

static void sfxcnv_CnvAlphFulYcc420mbToArgb8888mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    CFT_YCC420MB src;
    CFT_PIX dst;
    SFX_BUFINF *y;

    y = &frm->y;
    src.ptr = y->ptr;
    src.width = frm->width;
    src.height = frm->height;
    dst.buf = buf;
    dst.width = frm->width;
    dst.height = frm->height / 2;
    CFT_Ycc420mbToArgb8888mb(&src, &dst);
    src.ptr = y->ptr;
    src.width = frm->width;
    src.height = frm->height;
    dst.buf = buf;
    dst.width = frm->width;
    dst.height = frm->height;
    CFT_Ycc420mbToA256mbUserTable(&src, &dst, sfx->cnvtbl[0]);
}

void SFX_CnvFrmYUV422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    sfxcnv_CnvFrmYUV422(sfx, frm, buf);
}

/* the frame's first field; the frame is left at its second */
void SFX_CnvFrmYUV420FromDivField(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    Sint32 wid;
    Sint32 hei;
    Sint32 height;
    Sint32 half;

    height = frm->height;
    SFX_GetOutBufSize(sfx, &wid, &hei);
    half = height / 2;
    frm->height = frm->height / 2;
    SFX_SetMaxRowToYccPln(frm, half);
    sfxcnv_CnvFrmYUV422(sfx, frm, buf);
    SFX_SetMaxRowToYccPln(frm, height);
    SFX_ShiftYccPtrByLine(frm, half);
}

void SFX_CnvFrmClipYUV422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 x, Sint32 y, Sint32 width, Sint32 height)
{
    frm->width = width;
    frm->height = height;
    SFX_ShiftYccPtrByPix(frm, x, y);
    SFX_GetCompoMode(sfx);
    sfxcnv_CnvFrmYUV422(sfx, frm, buf);
}

static void sfxcnv_CnvFrmYUV422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    Uint32 type;

    type = frm->type;
    if (sfx->compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    switch (type) {
    case SFX_FRMFMT_YCC420PLN:
        sfxcnv_CnvFrmYcc420plnToYuv422(sfx, frm, buf);
        break;
    case SFX_FRMFMT_YCC420MB:
    case SFX_FRMFMT_ARGB8888MB:
    default:
        SFXLIB_Error(sfx, frm, "E201183: SFX_CnvFrmYUV422 : frmfmt is not support.");
        break;
    }
}

static void sfxcnv_CnvFrmYcc420plnToYuv422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
        if (SFX_GetColAdj(sfx) != 1) {
            sfxcnv_CnvYcc420plnToYuv422(sfx, frm, buf, 0);
        } else {
            sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_YUV422COLADJ);
            sfxcnv_CnvYcc420plnToYuv422(sfx, frm, buf, 1);
        }
        break;
    case SFX_COMPO_Z:
        sfxcnv_CnvYcc420plnToYuv422(sfx, frm, buf, 0);
        break;
    case SFX_COMPO_COLADJ:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
        sfxcnv_CnvYcc420plnToYuv422(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPHFULL:
    case SFX_COMPO_ALPHLUMI:
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPHFULL2:
    default:
        SFXLIB_Error(sfx, frm, "E201182: CnvToYuv422 : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvYcc420plnToYuv422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl)
{
    CFT_YCC420PLN src;
    CFT_PIX dst;
    SFX_BUFINF *y;
    SFX_BUFINF *cb;
    SFX_BUFINF *cr;
    void *tbl;

    y = &frm->y;
    cb = &frm->cb;
    cr = &frm->cr;
    dst.buf = buf;
    src.y = y->ptr;
    src.cb = cb->ptr;
    src.cr = cr->ptr;
    src.y_pitch = y->pitch;
    src.cb_pitch = cb->pitch;
    src.cr_pitch = cr->pitch;
    dst.width = frm->width;
    if (sfxcnv_IsCnvUpHalf(sfx) == 1) {
        dst.height = frm->height / 2;
    } else {
        dst.height = frm->height;
    }
    if (sfx->obuf_wid != 0) {
        dst.pitch = sfx->obuf_wid;
    } else {
        dst.pitch = y->pitch;
    }
    if (sfx->obuf_hei != 0) {
        dst.nrow = sfx->obuf_hei;
    } else {
        dst.nrow = y->nrow;
    }
    tbl = NULL;
    if (usetbl == 1) {
        tbl = sfx->cnvtbl[0];
    }
    sfxcnv_CallYcc420plnToYuv422(sfx, frm, &src, &dst, tbl);
}

static void sfxcnv_CallYcc420plnToYuv422(SFX sfx, SFX_FRMINF *frm, CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl)
{
    if (frm->dtl.chroma_pos_x == 1) {
        if (tbl != NULL) {
            CFT_Ycc420plnToYcc422pix2UserTable(src, dst, tbl);
        } else {
            CFT_Ycc420plnToYcc422pix2(src, dst);
        }
    } else {
        if (tbl != NULL) {
            CFT_Ycc420plnToYcc422pix2UserTable(src, dst, tbl);
        } else {
            CFT_Ycc420plnToYcc422pix2(src, dst);
        }
    }
}

void SFX_CnvFrmY84C44(SFX sfx, SFX_FRMINF *frm, Uint8 *ybuf, Uint8 *cbuf)
{
    Uint32 type;

    type = frm->type;
    if (sfx->compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    switch (type) {
    case SFX_FRMFMT_YCC420PLN:
        sfxcnv_CnvFrmYcc420plnToY84C44(sfx, frm, ybuf, cbuf);
        break;
    case SFX_FRMFMT_YCC420MB:
    case SFX_FRMFMT_ARGB8888MB:
    default:
        SFXLIB_Error(sfx, frm, "E201193: SFX_CnvFrmY84C44 : frmfmt is not support.");
        break;
    }
}

static void sfxcnv_CnvFrmYcc420plnToY84C44(SFX sfx, SFX_FRMINF *frm, Uint8 *ybuf, Uint8 *cbuf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
    case SFX_COMPO_Z:
        sfxcnv_CnvOpeqYcc420plnToY84C44(sfx, frm, ybuf, cbuf);
        break;
    case SFX_COMPO_ALPHFULL:
    case SFX_COMPO_ALPHLUMI:
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPHFULL2:
    case SFX_COMPO_COLADJ:
    default:
        SFXLIB_Error(sfx, frm, "E201192: CnvToY84C44 : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvOpeqYcc420plnToY84C44(SFX sfx, SFX_FRMINF *frm, Uint8 *ybuf, Uint8 *cbuf)
{
    CFT_YCC420PLN src;
    SFX_BUFINF *y;
    SFX_BUFINF *cb;
    SFX_BUFINF *cr;
    Sint32 pitch;
    Sint32 nrow;

    y = &frm->y;
    cb = &frm->cb;
    cr = &frm->cr;
    src.y = y->ptr;
    src.cb = cb->ptr;
    src.cr = cr->ptr;
    src.y_pitch = y->pitch;
    src.cb_pitch = cb->pitch;
    src.cr_pitch = cr->pitch;
    if (sfx->obuf_wid == 0) {
        pitch = y->pitch;
    } else {
        pitch = sfx->obuf_wid;
    }
    if (sfx->obuf_hei == 0) {
        nrow = y->nrow;
    } else {
        nrow = sfx->obuf_hei;
    }
    if (sfxcnv_IsCnvUpHalf(sfx) == 1) {
        nrow /= 2;
    }
    CFT_Ycc420plnToY84C44(&src, ybuf, cbuf, pitch, nrow);
}

void SFX_CnvFrmZ16(SFX sfx, SFX_FRMINF *frm, void *buf)
{
    sfxcnv_CnvFrmZcmn(sfx, frm, 16, buf);
}

void SFX_CnvFrmZ24(SFX sfx, SFX_FRMINF *frm, void *buf)
{
    sfxcnv_CnvFrmZcmn(sfx, frm, 24, buf);
}

void SFX_CnvFrmZ32(SFX sfx, SFX_FRMINF *frm, void *buf)
{
    sfxcnv_CnvFrmZcmn(sfx, frm, 32, buf);
}

static void sfxcnv_CnvFrmZcmn(SFX sfx, SFX_FRMINF *frm, Uint32 zbit, void *buf)
{
    if (sfx->compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    if (SFXZ_IsSetZclip(sfx->sfxz) != 1) {
        SFXLIB_Error(sfx, frm, "E201315: sfxcnv_CnvFrmZcmn : zclip is not set.");
    } else {
        switch ((Uint32)frm->type) {
        case SFX_FRMFMT_YCC420PLN:
            sfxcnv_CnvFrmYcc420plnToZ(sfx, frm, zbit, buf);
            break;
        case SFX_FRMFMT_ARGB8888MB:
            sfxcnv_CnvFrmArgb8888mbToZ(sfx, frm, zbit, buf);
            break;
        case SFX_FRMFMT_YCC420MB:
        default:
            SFXLIB_Error(sfx, frm, "E201191: SFX_CnvFrmZcmn : frmfmt is not support.");
            break;
        }
    }
}

/* the Z is the lower half's luminance */
static void sfxcnv_CnvFrmYcc420plnToZ(SFX sfx, SFX_FRMINF *frm, Uint32 zbit, void *buf)
{
    CFT_YCC420PLN src;
    CFT_ZBUF dst;
    SFX_BUFINF *y;
    SFX_BUFINF *cb;
    SFX_BUFINF *cr;
    Sint32 ofst;
    Sint32 pitch;
    Sint32 nrow;

    src.opt = NULL;
    y = &frm->y;
    cb = &frm->cb;
    cr = &frm->cr;
    ofst = y->pitch * y->nrow / 2;
    src.y = y->ptr + ofst;
    src.cb = cb->ptr + ofst / 2;
    src.cr = cr->ptr + ofst / 2;
    src.y_pitch = y->pitch;
    src.cb_pitch = cb->pitch;
    src.cr_pitch = cr->pitch;
    if (sfx->obuf_wid == 0) {
        pitch = y->pitch;
    } else {
        pitch = sfx->obuf_wid;
    }
    if (sfx->obuf_hei == 0) {
        nrow = y->nrow / 2;
    } else {
        nrow = sfx->obuf_hei;
    }
    dst.zbit = sfxcnv_CnvZbitToCft(zbit);
    dst.buf = buf;
    dst.pitch = pitch;
    dst.nrow = nrow;
    dst.width = y->pitch;
    dst.height = y->nrow / 2;
    switch (zbit) {
    case 16:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_Z16);
        CFT_Ycc420plnToZ16(&src, &dst, sfx->cnvtbl[0]);
        break;
    case 32:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_Z32);
        CFT_Ycc420plnToZ32(&src, &dst, sfx->cnvtbl[0]);
        break;
    }
}

static void sfxcnv_CnvFrmArgb8888mbToZ(SFX sfx, SFX_FRMINF *frm, Uint32 zbit, void *buf)
{
    CFT_ARGB8888MB src;
    CFT_ZBUF dst;
    SFX_BUFINF *y;
    Sint32 pitch;
    Sint32 nrow;

    y = &frm->y;
    src.ptr = y->ptr;
    src.width = y->pitch;
    src.height = y->nrow;
    src.pitch = 64;
    if (sfx->obuf_wid == 0) {
        pitch = y->pitch;
    } else {
        pitch = sfx->obuf_wid;
    }
    if (sfx->obuf_hei == 0) {
        nrow = y->nrow / 2;
    } else {
        nrow = sfx->obuf_hei;
    }
    dst.zbit = sfxcnv_CnvZbitToCft(zbit);
    dst.buf = buf;
    dst.pitch = pitch;
    dst.nrow = nrow;
    dst.width = y->pitch;
    dst.height = y->nrow / 2;
    switch (zbit) {
    case 16:
        break;
    case 32:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_Z32);
        CFT_Argb8888mbToZ32(&src, &dst, sfx->cnvtbl[0]);
        break;
    }
}

static CFT_ZBIT sfxcnv_CnvZbitToCft(Uint32 zbit)
{
    CFT_ZBIT cft;

    switch (zbit) {
    case 16:
        cft = CFT_ZBIT_16;
        break;
    case 24:
        cft = CFT_ZBIT_24;
        break;
    case 32:
        cft = CFT_ZBIT_32;
        break;
    case 0:
    default:
        SFXLIB_Error(NULL, NULL, "E201313: sfxcnv_CnvZbitToCft : zbit is invalid.");
        cft = CFT_ZBIT_NONE;
        break;
    }
    return cft;
}

/* makes the handle's table for a pattern, unless it holds it already */
static void sfxcnv_MakeTable(SFX sfx, SFX_FRMINF *frm, Uint32 ptn)
{
    if (sfxcnv_IsNeedUpdateTbl(sfx, ptn) == 1) {
        sfx->tblptn = ptn;
        switch (ptn) {
        case SFX_TBLPTN_Z16:
            sfxcnv_MakeZ16Tbl(sfx, frm);
            break;
        case SFX_TBLPTN_Z32:
            sfxcnv_MakeZ32Tbl(sfx, frm);
            break;
        case SFX_TBLPTN_ALPHLUMI:
            sfxcnv_MakeAlpLumiTbl(sfx, frm);
            break;
        case SFX_TBLPTN_ALPH3:
            sfxcnv_MakeAlp3Tbl(sfx, frm);
            break;
        case SFX_TBLPTN_COLADJ:
            sfxcnv_MakeColAdjTbl(sfx, frm);
            break;
        case SFX_TBLPTN_YUV422COLADJ:
            sfxcnv_MakeYuv422ColAdjTbl(sfx, frm);
            break;
        case SFX_TBLPTN_ALPHFULL:
            sfxcnv_MakeAlpFull(sfx, frm);
            break;
        case SFX_TBLPTN_NONE:
        case SFX_TBLPTN_Z24:
        case SFX_TBLPTN_USER:
        default:
            SFXLIB_Error(sfx, frm, "E201311: sfxcnv_MakeTable : compo is not support.");
            break;
        }
    }
}

/* the Z tables change with each frame, the luminance alpha's when its parameters do; the others never */
static Sint32 sfxcnv_IsNeedUpdateTbl(SFX sfx, Uint32 ptn)
{
    Sint32 upd;

    upd = 1;
    if (sfx->tblptn == SFX_TBLPTN_USER) {
        return 0;
    }
    if (sfx->tblptn == ptn) {
        switch (ptn) {
        case SFX_TBLPTN_NONE:
            break;
        case SFX_TBLPTN_ALPHFULL:
            upd = 0;
            break;
        case SFX_TBLPTN_ALPHLUMI:
            if (SFXA_IsNeedUpdateLumiTbl(sfx->sfxa) != 1) {
                upd = 0;
            }
            break;
        case SFX_TBLPTN_ALPH3:
            upd = 0;
            break;
        case SFX_TBLPTN_Z16:
        case SFX_TBLPTN_Z24:
        case SFX_TBLPTN_Z32:
            break;
        case SFX_TBLPTN_COLADJ:
        case SFX_TBLPTN_YUV422COLADJ:
            upd = 0;
            break;
        case SFX_TBLPTN_USER:
        default:
            break;
        }
    }
    return upd;
}

static void sfxcnv_MakeZ16Tbl(SFX sfx, SFX_FRMINF *frm)
{
    SFXZ_MakeCnvZ16Tbl(sfx->sfxz, frm->nfrm, sfx->cnvtbl[0]);
}

static void sfxcnv_MakeZ32Tbl(SFX sfx, SFX_FRMINF *frm)
{
    SFXZ_MakeCnvZ32Tbl(sfx->sfxz, frm->nfrm, sfx->cnvtbl[0]);
}

static void sfxcnv_MakeAlpFull(SFX sfx, SFX_FRMINF *frm)
{
    SFXCNV_MakeCcirFromY(sfx->cnvtbl[0]);
}

/* the alpha for each luminance: CCIR 601's 16 to 235 stretched over 0 to 128 */
void SFXCNV_MakeCcirFromY(Uint8 *tbl)
{
    Sint32 i;

    for (i = 0; i < 16; i++) {
        tbl[i] = 0;
    }
    for (i = 16; i < 236; i++) {
        tbl[i] = (Uint32)((i - 16) * 0.582f);
    }
    for (i = 236; i < 256; i++) {
        tbl[i] = 0x80;
    }
}

static void sfxcnv_MakeAlpLumiTbl(SFX sfx, SFX_FRMINF *frm)
{
    SFXA_MakeAlpLumiTbl(sfx->sfxa, frm->nfrm, sfx->cnvtbl[0]);
}

static void sfxcnv_MakeAlp3Tbl(SFX sfx, SFX_FRMINF *frm)
{
    SFXA_MakeAlp3Tbl(sfx->sfxa, frm->nfrm, sfx->cnvtbl[0]);
}

static void sfxcnv_MakeColAdjTbl(SFX sfx, SFX_FRMINF *frm)
{
    CFT_MakeArgb8888ColAdjTbl(sfx->cnvtbl[0]);
}

static void sfxcnv_MakeYuv422ColAdjTbl(SFX sfx, SFX_FRMINF *frm)
{
    CFT_MakeYcc422ColAdjTbl(sfx->cnvtbl[0]);
}

void SFX_MakeTblZ16(SFX sfx, SFX_FRMINF *frm)
{
    if (SFXZ_IsSetZclip(sfx->sfxz) != 1) {
        SFXLIB_Error(sfx, frm, "E202282: SFX_MakeTblZ16 : zclip is not set.");
        return;
    }
    sfxcnv_MakeZ16Tbl(sfx, frm);
}

void SFX_MakeTblZ32(SFX sfx, SFX_FRMINF *frm)
{
    if (SFXZ_IsSetZclip(sfx->sfxz) != 1) {
        SFXLIB_Error(sfx, frm, "E202281: SFX_MakeTblZ32 : zclip is not set.");
        return;
    }
    sfxcnv_MakeZ32Tbl(sfx, frm);
}

void SFX_CnvFrmRGB888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    sfxcnv_CnvFrmRGB888(sfx, frm, buf);
}

void SFX_CnvFrmRGB888FromDivField(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    Sint32 wid;
    Sint32 hei;
    Sint32 height;
    Sint32 half;

    height = frm->height;
    SFX_GetOutBufSize(sfx, &wid, &hei);
    SFX_SetOutBufSize(sfx, wid * 2, height);
    half = height / 2;
    frm->height = frm->height / 2;
    SFX_SetMaxRowToYccPln(frm, half);
    sfxcnv_CnvFrmRGB888(sfx, frm, buf);
    SFX_SetOutBufSize(sfx, wid * 2, height);
    SFX_SetMaxRowToYccPln(frm, height);
    SFX_ShiftYccPtrByLine(frm, half);
    sfxcnv_CnvFrmRGB888(sfx, frm, buf + wid);
}

static void sfxcnv_CnvFrmRGB888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    Uint32 type;

    type = frm->type;
    if (sfx->compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    switch (type) {
    case SFX_FRMFMT_YCC420PLN:
        sfxcnv_CnvFrmYcc420plnToRgb888(sfx, frm, buf);
        break;
    case SFX_FRMFMT_YCC420MB:
    case SFX_FRMFMT_ARGB8888MB:
    default:
        SFXLIB_Error(sfx, frm, "E301281: SFX_CnvFrmRgb888 : frmfmt is not support.");
        break;
    }
}

static void sfxcnv_CnvFrmYcc420plnToRgb888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf)
{
    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
        if (SFX_GetColAdj(sfx) != 1) {
            sfxcnv_CnvYcc420plnToRgb888(sfx, frm, buf, 0);
        } else {
            sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
            sfxcnv_CnvYcc420plnToRgb888(sfx, frm, buf, 1);
        }
        break;
    case SFX_COMPO_COLADJ:
        sfxcnv_MakeTable(sfx, frm, SFX_TBLPTN_COLADJ);
        sfxcnv_CnvYcc420plnToRgb888(sfx, frm, buf, 1);
        break;
    case SFX_COMPO_ALPHFULL:
    case SFX_COMPO_ALPHLUMI:
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPHFULL2:
    case SFX_COMPO_Z:
    default:
        SFXLIB_Error(sfx, frm, "E301282: CnvToRgb888 : compo is not support.");
        break;
    }
}

static void sfxcnv_CnvYcc420plnToRgb888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 usetbl)
{
    CFT_YCC420PLN src;
    CFT_PIX dst;
    SFX_BUFINF *y;
    SFX_BUFINF *cb;
    SFX_BUFINF *cr;
    void *tbl;

    y = &frm->y;
    cb = &frm->cb;
    cr = &frm->cr;
    dst.buf = buf;
    src.y = y->ptr;
    src.cb = cb->ptr;
    src.cr = cr->ptr;
    src.y_pitch = y->pitch;
    src.cb_pitch = cb->pitch;
    src.cr_pitch = cr->pitch;
    dst.width = frm->width;
    if (sfxcnv_IsCnvUpHalf(sfx) == 1) {
        dst.height = frm->height / 2;
    } else {
        dst.height = frm->height;
    }
    if (sfx->obuf_wid != 0) {
        dst.pitch = sfx->obuf_wid;
    } else {
        dst.pitch = y->pitch * 3;
    }
    tbl = NULL;
    if (usetbl == 1) {
        tbl = sfx->cnvtbl[0];
    }
    sfxcnv_CallYcc420plnToRgb888(sfx, frm, &src, &dst, tbl);
}

static void sfxcnv_CallYcc420plnToRgb888(SFX sfx, SFX_FRMINF *frm, CFT_YCC420PLN *src, CFT_PIX *dst, void *tbl)
{
}
