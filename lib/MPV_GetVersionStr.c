/* CRI MPV's library and handles: MPV_Init lays the handles and the decoder's tables out in the work area the
   program gives, and each handle takes the library's conditions when it is made. */
#include "cri_mpv.h"
#include "cri_uty.h"
#include "stddef.h"

/* MPVLIB_ConvIix and MPVLIB_ConvOix set this bit of an address when their flag is on */
#define MPVLIB_IX_BIT 0x2000000

/* the last word of mpvlib_cond_dfl, which mpvlib_ChkFatal checks to see the table is whole */
#define MPVLIB_GUARD 0x5A5A5A5A

/* the library's conditions, and its handles and the decoder's tables in the work area */
typedef struct {
    Sint32 cond[MPV_COND_NUM];
    Sint32 iix;
    Sint32 oix;
    Sint32 unused;
    Sint8 *decwork;
    Sint8 *ixa;
    Sint32 nobj;
    MPV obj;
} MPVLIB_WORK;

Sint32 mpvlib_use_lc = 0;
Uint8 *mpv_clip_0_255_base = NULL;
Sint32 mpvlib_iix = 0;
Sint32 mpvlib_oix = 0;
Uint8 mpv_clip_0_255_tbl[0x180 + 0x100 + 0x180] = {0}; /* 0 below 0, 255 above 255 */

const Char8 MPVLIB_version_str[] = "\nCRI MPV/PS2EE Ver.1.868 Build:Sep 18 2003 14:04:55\n\0Append: GCC2096 SCE2810\n";
static const Sint32 mpvlib_cond_dfl[MPV_COND_NUM + 1] = {
    0, 1, 1, 0, 0, 0, 2, 0x7FFFFFFF, (Sint32)MPV_MbCbFn, 0, 0, 0, 0, 0, 0, 0, MPVLIB_GUARD,
};
const Sint32 mpvlib_siz_mpvwork = sizeof(MPVLIB_WORK);
const Sint32 mpvlib_siz_mpvobj = offsetof(MPV_OBJ, unused11); /* without the padding */
const Sint32 mpvlib_siz_mpvobj_mbpos = 0xCA8;
const Sint32 mpvlib_siz_mpvixa = MPV_SIZ_IXA;

static const Char8 *volatile cri_verstr_ptr;
static MPVLIB_WORK mpvlib_libwork;
static MPV mpvlib_mpvobj; /* the handle last checked */

static Sint32 mpvlib_ChkFatal(void);
static void mpvlib_ChkCacheMode(void);
static void mpvlib_InitClip(Uint8 *tbl);
static void mpvlib_InitClip0255(void);
static void mpvlib_InitObjTbl(void);
static void mpvlib_InitObj(MPV mpv);
static void mpvlib_InitUseLib(Sint8 *ixa);
static void mpvlib_InitWork(Sint32 nobj, void *work);
static void mpvlib_InitPicAtr(MPV_PICATR *picatr);
static MPV mpvlib_SearchFreeHn(void);
static MPV mpvlib_InitHn(MPV mpv);
static void mpvlib_AllocLc(void *adr, Sint32 size);
static void mpvlib_FreeLc(void *adr, Sint32 size);
static void mpvlib_SetCondAll(Sint32 id, Sint32 val);

const Char8 *MPV_GetVersionStr(void)
{
    return MPVLIB_version_str;
}

Sint32 MPV_Init(Sint32 nobj, void *work)
{
    Sint32 ecode;
    Sint8 *ixa;

    cri_verstr_ptr = MPVLIB_version_str;
    ecode = mpvlib_ChkFatal();
    if (ecode != 0) {
        if (ecode == MPV_ERR_INIT) {
            return ecode;
        }
        while (1) {
        }
    }
    mpvlib_ChkCacheMode();
    work = MPVLIB_ConvOix(work);
    mpvlib_InitWork(nobj, work);
    ixa = mpvlib_libwork.ixa;
    MPVERR_Init();
    MPVHDEC_Init();
    mpvlib_InitClip(ixa + 0x17E0);
    mpvlib_InitObjTbl();
    mpvlib_InitUseLib(ixa);
    MPVM2V_Init();
    return 0;
}

/* a library built for the other byte order stops here for good, in a call to address -1 */
static Sint32 mpvlib_ChkFatal(void)
{
    static const Sint32 test_wrok = 0x01020304;

    if (mpvlib_cond_dfl[MPV_COND_NUM] != MPVLIB_GUARD) {
        return MPVERR_SetCode(NULL, MPV_ERR_BROKEN);
    }
    if (*(Uint8 *)&test_wrok != 4) {
        while (1) {
            ((void (*)(void))-1)();
        }
    }
    return 0;
}

static void mpvlib_ChkCacheMode(void)
{
}

void *MPVLIB_ConvIix(void *adr)
{
    if (mpvlib_libwork.iix != 0) {
        adr = (void *)((Uint32)adr | MPVLIB_IX_BIT);
    }
    return adr;
}

void *MPVLIB_ConvOix(void *adr)
{
    if (mpvlib_libwork.oix != 0) {
        adr = (void *)((Uint32)adr | MPVLIB_IX_BIT);
    }
    return adr;
}

static void mpvlib_InitClip(Uint8 *tbl)
{
    mpvlib_InitClip0255();
    if (tbl != NULL) {
        UTY_MemcpyDword(tbl, mpv_clip_0_255_tbl, sizeof(mpv_clip_0_255_tbl) / 4);
        mpv_clip_0_255_base = tbl + 0x180;
    }
}

static void mpvlib_InitClip0255(void)
{
    Uint8 *p;
    Sint32 i;

    p = mpv_clip_0_255_tbl;
    for (i = 0; i < 0x180; i++) {
        *p++ = 0;
    }
    for (i = 0; i < 0x100; i++) {
        *p++ = i;
    }
    for (i = 0; i < 0x180; i++) {
        *p++ = 0xFF;
    }
    mpv_clip_0_255_base = mpv_clip_0_255_tbl + 0x180;
}

static void mpvlib_InitObjTbl(void)
{
    Sint32 nobj;
    MPV mpv;
    Sint32 i;

    nobj = mpvlib_libwork.nobj;
    mpv = mpvlib_libwork.obj;
    for (i = 0; i < nobj; i++, mpv++) {
        mpv->stat = MPV_STAT_FREE;
    }
}

static void mpvlib_InitObj(MPV mpv)
{
    Sint8 *ixa;

    ixa = mpvlib_libwork.ixa;
    mpv->ixtbl1 = ixa + 0x1120;
    mpv->ixtbl0 = ixa + 0x1100;
    mpv->ixtbl2 = ixa + 0x1160;
    mpv->clip = mpv_clip_0_255_base;
    mpv->clip2 = mpv_clip_0_255_base;
}

static void mpvlib_InitUseLib(Sint8 *ixa)
{
}

/* lays the work area out: nobj handles on a 64-byte boundary, then the decoder's work and its tables */
static void mpvlib_InitWork(Sint32 nobj, void *work)
{
    MPV obj;
    Sint8 *decwork;
    Sint8 *ixa;

    obj = (MPV)(((Uint32)work + 63) & ~63);
    UTY_MemsetDword(obj, 0, nobj * (sizeof(MPV_OBJ) / 4) + (MPV_SIZ_DECWORK + MPV_SIZ_IXA) / 4);
    decwork = (Sint8 *)(obj + nobj);
    ixa = decwork + MPV_SIZ_DECWORK;
    mpvlib_AllocLc(ixa, MPV_SIZ_IXA);
    UTY_MemcpyDword(mpvlib_libwork.cond, mpvlib_cond_dfl, MPV_COND_NUM);
    mpvlib_libwork.decwork = decwork;
    mpvlib_libwork.ixa = ixa;
    mpvlib_libwork.nobj = nobj;
    mpvlib_libwork.obj = obj;
}

static void mpvlib_InitPicAtr(MPV_PICATR *picatr)
{
    picatr->width = 0;
    picatr->height = 0;
    picatr->mb_width = 0;
    picatr->mb_height = 0;
    picatr->frame_rate_code = 0;
    picatr->temporal_reference = 0;
    picatr->picture_coding_type = 0;
    picatr->drop_frame_flag = 0;
    picatr->time_code_hours = 0;
    picatr->time_code_minutes = 0;
    picatr->time_code_seconds = 0;
    picatr->time_code_pictures = 0;
    picatr->gop_count = 0;
    picatr->seq_count = 0;
    picatr->picture_structure = 3;
    picatr->chroma_format = 1;
    picatr->progressive_frame = -1;
    picatr->top_field_first = -1;
    picatr->repeat_first_field = -1;
    picatr->unused1 = 1;
    picatr->unused2 = 1;
    picatr->progressive_sequence = 0;
    picatr->field_count = 0;
}

void MPV_Finish(void)
{
    MPVM2V_Finish();
    mpvlib_FreeLc(mpvlib_libwork.ixa, MPV_SIZ_IXA);
}

MPV MPV_Create(void)
{
    MPV mpv;

    mpv = mpvlib_SearchFreeHn();
    if (mpv == NULL) {
        return NULL;
    }
    mpvlib_AllocLc(mpv, mpvlib_siz_mpvobj);
    mpv = mpvlib_InitHn(mpv);
    mpv->m2v = MPVM2V_Create(mpv);
    return mpv;
}

static MPV mpvlib_SearchFreeHn(void)
{
    Sint32 nobj;
    MPV mpv;
    Sint32 i;

    nobj = mpvlib_libwork.nobj;
    mpv = mpvlib_libwork.obj;
    for (i = 0; i < nobj; i++, mpv++) {
        if (mpv->stat == MPV_STAT_FREE) {
            return mpv;
        }
    }
    return NULL;
}

static MPV mpvlib_InitHn(MPV mpv)
{
    Sint32 i;

    mpvlib_InitObj(mpv);
    mpv->unused6 = 0;
    UTY_MemcpyDword(mpv->cond, mpvlib_libwork.cond, MPV_COND_NUM);
    MPVERR_InitErrInf(&mpv->errinf);
    mpvlib_InitPicAtr(&mpv->picatr);
    mpv->err_flag = 0;
    mpv->err_count = 0;
    mpv->cond7 = mpv->cond[7];
    mpv->codec = 0;
    mpv->stc_code[0] = 0;
    mpv->stc_code[1] = 0;
    mpv->stc_code[2] = 0;
    mpv->idct_prec = 0;
    for (i = 0; i < MPV_LEVEL_NUM; i++) {
        MPV_SetUsrSj(mpv, i, NULL, NULL, NULL);
    }
    MPV_SetPicUsrBuf(mpv, NULL, 0);
    mpv->stat = MPV_STAT_USED;
    return mpv;
}

void MPV_GetDctCnt(MPV mpv, Sint32 *cnt1, Sint32 *cnt2)
{
    MPV_DCTCNT *cnt = &mpv->cnt;

    *cnt1 = cnt->dct_cnt1;
    *cnt2 = cnt->dct_cnt2;
}

Sint32 MPV_Destroy(MPV mpv)
{
    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_DESTROY);
    }
    MPVM2V_Destroy(mpv);
    mpvlib_FreeLc(mpv, mpvlib_siz_mpvobj);
    mpv->stat = MPV_STAT_FREE;
    return 0;
}

/* the hooks for locking the work in the cache, which do nothing on this machine */
static void mpvlib_AllocLc(void *adr, Sint32 size)
{
}

static void mpvlib_FreeLc(void *adr, Sint32 size)
{
}

void MPV_MbCbFn(void)
{
}

Sint32 MPV_SetCond(MPV mpv, Sint32 id, Sint32 val)
{
    Sint32 *cond;

    if (id == MPV_COND_MBCBFN && val == 0) {
        val = (Sint32)MPV_MbCbFn;
    }
    if (mpv == NULL) {
        mpvlib_SetCondAll(id, val);
        cond = mpvlib_libwork.cond;
    } else {
        if (MPVLIB_CheckHn(mpv) != 0) {
            return MPVERR_SetCode(NULL, MPV_ERR_SETCOND);
        }
        cond = mpv->cond;
    }
    cond[id] = val;
    return 0;
}

static void mpvlib_SetCondAll(Sint32 id, Sint32 val)
{
    Sint32 nobj;
    MPV mpv;
    Sint32 i;

    nobj = mpvlib_libwork.nobj;
    mpv = mpvlib_libwork.obj;
    for (i = 0; i < nobj; i++, mpv++) {
        if (mpv->stat == MPV_STAT_USED) {
            mpv->cond[id] = val;
        }
    }
}

Sint32 MPVLIB_CheckHn(MPV mpv)
{
    mpvlib_mpvobj = mpv;
    if (mpv == NULL) {
        return -1;
    }
    if (mpv->stat != MPV_STAT_USED) {
        return -1;
    }
    return 0;
}
