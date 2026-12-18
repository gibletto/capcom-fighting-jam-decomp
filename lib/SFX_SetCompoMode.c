/* CRI SFX: a handle's settings, and moving a frame's planes */
#include "cri_sfx.h"
#include "cri_sj.h"
#include "stddef.h"

static void sfxset_ShiftBufInfByLine(SFX_BUFINF *inf, Sint32 line);
static void sfxset_ShiftBufInfByPix(SFX_BUFINF *inf, Sint32 line, Sint32 pix);

void SFX_SetCompoMode(SFX sfx, Sint32 mode)
{
    sfx->compo = mode;
}

Sint32 SFX_GetCompoMode(SFX sfx)
{
    return sfx->compo;
}

void SFX_SetOutBufSize(SFX sfx, Sint32 wid, Sint32 hei)
{
    sfx->obuf_wid = wid;
    sfx->obuf_hei = hei;
}

void SFX_GetOutBufSize(SFX sfx, Sint32 *wid, Sint32 *hei)
{
    *wid = sfx->obuf_wid;
    *hei = sfx->obuf_hei;
}

void SFX_SetUnitWidth(SFX sfx, Sint32 wid)
{
    sfx->unit_wid = wid;
}

void SFX_SetCnvTable(SFX sfx, Sint32 no, void *tbl)
{
    SFXSET_SetTblPtn(sfx, 100);
    sfx->cnvtbl[no] = tbl;
}

void *SFX_GetCnvTable(SFX sfx, Sint32 no)
{
    return sfx->cnvtbl[no];
}

void SFXSET_SetTblPtn(SFX sfx, Sint32 ptn)
{
    sfx->tblptn = ptn;
}

Sint32 SFXSET_GetTblPtn(SFX sfx)
{
    return sfx->tblptn;
}

/* the Z's tags are the SFXZ ones in the stream's */
void SFX_SetTagInf(SFX sfx, Sint8 *buf, Sint32 len)
{
    SFX_TAGINF *inf;
    SFXZ sfxz;
    SJCK ck;
    SJCK zck;

    inf = &sfx->taginf;
    inf->buf = buf;
    inf->len = len;
    sfxz = sfx->sfxz;
    ck.data = buf;
    ck.len = len;
    if (SJ_SearchTag(&ck, "SFXZ", "SFXINFE", &zck) == NULL) {
        SFXZ_SetTagInf(sfxz, NULL, 0);
    } else {
        SFXZ_SetTagInf(sfxz, zck.data, zck.len);
    }
    inf->set = 1;
}

void SFX_GetTagInf(SFX sfx, Sint8 **buf, Sint32 *len)
{
    SFX_TAGINF *inf;

    inf = &sfx->taginf;
    if (inf->set != 1) {
        *buf = NULL;
        *len = 0;
    } else {
        *buf = inf->buf;
        *len = inf->len;
    }
}

void SFX_SetOutZscale(SFX sfx, Sint32 scale)
{
    sfx->zscale = scale;
}

Sint32 SFX_GetOutZscale(SFX sfx)
{
    return sfx->zscale;
}

void SFX_SetOutZoffset(SFX sfx, Sint32 ofst)
{
    sfx->zoffset = ofst;
}

Sint32 SFX_GetOutZoffset(SFX sfx)
{
    return sfx->zoffset;
}

void SFX_SetZclip(SFX sfx, Float32 znear, Float32 zfar)
{
    SFXZ_SetZclip(sfx->sfxz, znear, zfar);
}

void SFX_GetZclip(SFX sfx, Float32 *znear, Float32 *zfar)
{
    SFXZ_GetZclip(sfx->sfxz, znear, zfar);
}

void SFX_GetZfrmRange(SFX sfx, SFX_FRMINF *frm, Sint32 *zmin, Sint32 *zmax)
{
    SFXZ_GetZfrmRange(sfx->sfxz, frm->nfrm, zmin, zmax);
}

void SFX_SetALumiPrm(SFX sfx, Sint32 lumi1, Sint32 lumi2, Sint32 lumi3)
{
    SFXA_SetLumiPrm(sfx->sfxa, lumi1, lumi2, lumi3);
}

void SFX_GetALumiPrm(SFX sfx, Sint32 *lumi1, Sint32 *lumi2, Sint32 *lumi3)
{
    SFXA_GetLumiPrm(sfx->sfxa, lumi1, lumi2, lumi3);
}

void SFX_SetColAdj(SFX sfx, Sint32 sw)
{
    sfx->coladj = sw;
}

Sint32 SFX_GetColAdj(SFX sfx)
{
    return sfx->coladj;
}

void SFX_SetSplitField(SFX sfx, Sint32 sw)
{
    sfx->splitfield = sw;
}

Sint32 SFX_GetSplitField(SFX sfx)
{
    return sfx->splitfield;
}

void SFX_SetProgOut(SFX sfx, Sint32 sw)
{
    sfx->progout = sw;
}

Sint32 SFX_GetProgOut(SFX sfx)
{
    return sfx->progout;
}

/* the planes start line lines down, an even count: the chroma's half as many */
void SFX_ShiftYccPtrByLine(SFX_FRMINF *frm, Sint32 line)
{
    line = line / 2 * 2;
    sfxset_ShiftBufInfByLine(&frm->y, line);
    sfxset_ShiftBufInfByLine(&frm->cb, line >> 1);
    sfxset_ShiftBufInfByLine(&frm->cr, line >> 1);
}

static void sfxset_ShiftBufInfByLine(SFX_BUFINF *inf, Sint32 line)
{
    inf->ptr += line * inf->pitch;
    inf->nrow -= line;
}

/* the planes have nrow rows left, an even count */
void SFX_SetMaxRowToYccPln(SFX_FRMINF *frm, Sint32 nrow)
{
    nrow = nrow / 2 * 2;
    frm->y.nrow = nrow;
    frm->cb.nrow = nrow >> 1;
    frm->cr.nrow = nrow >> 1;
}

/* the planes start pix pixels right and line lines down, even counts */
void SFX_ShiftYccPtrByPix(SFX_FRMINF *frm, Sint32 pix, Sint32 line)
{
    line = line / 2 * 2;
    pix = pix / 2 * 2;
    sfxset_ShiftBufInfByPix(&frm->y, line, pix);
    sfxset_ShiftBufInfByPix(&frm->cb, line >> 1, pix >> 1);
    sfxset_ShiftBufInfByPix(&frm->cr, line >> 1, pix >> 1);
}

static void sfxset_ShiftBufInfByPix(SFX_BUFINF *inf, Sint32 line, Sint32 pix)
{
    inf->ptr = inf->ptr + line * inf->pitch + pix;
    inf->nrow -= line;
}

void SFX_SetMaxAlpha(SFX sfx, Sint32 alpha)
{
    CFT_SetMaxAlpha(alpha);
    SFXSET_SetTblPtn(sfx, 0);
}

Sint32 SFX_GetMaxAlpha(SFX sfx)
{
    return CFT_GetMaxAlpha();
}
