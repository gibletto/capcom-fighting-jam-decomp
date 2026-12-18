/* CRI SFX: the library and its conversion handles */
#include "cri_sfx.h"
#include "string.h"
#include "stddef.h"

const Char8 sfx_ver_str[] = "\nCRI SFX/PS2EE Ver.1.32 Build:Sep 18 2003 14:05:04\n";

Sint32 sfx_init_cnt = 0;
Sint32 sfxcnv_forcesplit = 0;
SFX_WORK sfx_libwork = {0};

/* keeps the version string in the program */
static const Char8 *volatile sfx_dummy;

const Char8 *sfx_GetVersionStr(void);
static void sfx_InitLibWork(void);
static SFX sfx_SearchFreeHn(void);
static void sfx_InitHn(SFX sfx, Sint8 *work, Sint32 wksize);
static Sint32 sfx_IsEnoughHnWorkSize(Sint32 wksize, Sint32 width, Sint32 height);

void SFX_Init(void)
{
    if (sfx_init_cnt <= 0) {
        sfx_dummy = sfx_GetVersionStr();
        sfx_InitLibWork();
        SFXSUD_Init();
        SFXZ_Init();
        SFXA_Init();
        sfxcnv_forcesplit = 0;
        sfx_init_cnt++;
    }
}

const Char8 *sfx_GetVersionStr(void)
{
    return sfx_ver_str;
}

static void sfx_InitLibWork(void)
{
    memset(&sfx_libwork, 0, sizeof(SFX_WORK));
    sfx_libwork.nhn = SFX_HN_NUM;
    SFX_SetCcirFx(1);
    CFT_Init();
    CFT_InitYcc420plnToArgb8888();
}

void SFX_Finish(void)
{
    if (sfx_init_cnt > 0) {
        SFXZ_Finish();
        SFXA_Finish();
        SFXSUD_Finish();
        CFT_Finish();
        sfx_init_cnt--;
    }
}

void SFX_SetErrFn(SFX_ERRFN func, void *obj)
{
    SFX_ERRINF *err;

    err = &sfx_libwork.err;
    err->func = func;
    err->obj = obj;
}

SFX SFX_Create(Sint8 *work, Sint32 wksize, Sint32 width, Sint32 height)
{
    SFX sfx;
    SFXZ sfxz;
    SFXA sfxa;

    sfx = sfx_SearchFreeHn();
    if (sfx == NULL) {
        return NULL;
    }
    if (sfx_IsEnoughHnWorkSize(wksize, width, height) != 1) {
        SFXLIB_Error(NULL, NULL, "E201194: sfx_InitHn: work size is short.");
        return NULL;
    }
    sfx_InitHn(sfx, work, wksize);
    sfxz = SFXZ_Create();
    if (sfxz == NULL) {
        SFXLIB_Error(NULL, NULL, "E201281: SfxZHn: can't create.");
        SFX_Destroy(sfx);
        return NULL;
    }
    sfx->sfxz = sfxz;
    sfxa = SFXA_Create();
    if (sfxa == NULL) {
        SFXLIB_Error(NULL, NULL, "E202011: SfxAHn: can't create.");
        SFX_Destroy(sfx);
        return NULL;
    }
    sfx->sfxa = sfxa;
    sfx_libwork.ncre++;
    return sfx;
}

static SFX sfx_SearchFreeHn(void)
{
    Sint32 nhn;
    SFX sfx;
    Sint32 i;
    SFX hn;

    nhn = sfx_libwork.nhn;
    hn = sfx_libwork.hn;
    for (i = 0; i < nhn; i++) {
        sfx = &hn[i];
        if (sfx->used == 0) {
            return sfx;
        }
    }
    return NULL;
}

/* the tables go in the work, from its first 32-byte boundary */
static void sfx_InitHn(SFX sfx, Sint8 *work, Sint32 wksize)
{
    Sint8 *tbl;

    memset(sfx, 0, sizeof(SFX_OBJ));
    sfx->compo = SFX_COMPO_AUTO;
    sfx->obuf_wid = 0;
    sfx->obuf_hei = 0;
    sfx->zscale = 1;
    sfx->zoffset = 0;
    sfx->tblptn = SFX_TBLPTN_NONE;
    tbl = (Sint8 *)(((Sint32)work + 31) & ~31);
    sfx->cnvtbl[0] = tbl;
    sfx->cnvtbl[1] = tbl + SFX_TBL_SIZE;
    sfx->cnvtbl[2] = tbl + SFX_TBL_SIZE * 2;
    sfx->cnvtbl[3] = tbl + SFX_TBL_SIZE * 3;
    sfx->work = work;
    sfx->wksize = wksize;
    sfx->splitfield = -1;
    sfx->used = 1;
}

static Sint32 sfx_IsEnoughHnWorkSize(Sint32 wksize, Sint32 width, Sint32 height)
{
    return wksize >= SFX_HN_WKSIZE;
}

void SFX_Destroy(SFX sfx)
{
    SFXA sfxa;

    if (sfx == NULL) {
        return;
    }
    sfxa = sfx->sfxa;
    sfx->used = 0;
    SFXZ_Destroy(sfx->sfxz);
    SFXA_Destroy(sfxa);
    sfx_libwork.ncre--;
}

/* count the error and tell of it */
void SFXLIB_Error(SFX sfx, SFX_FRMINF *frm, Char8 *msg)
{
    SFX_ERRINF *err;
    SFX_ERRFN func;
    void *obj;

    err = &sfx_libwork.err;
    err->cnt++;
    func = err->func;
    obj = err->obj;
    if (func != NULL) {
        func(obj, msg);
    }
}

void SFX_SetCcirFx(Sint32 fx)
{
    sfx_libwork.ccirfx = fx;
}

Sint32 SFX_GetCcirFx(void)
{
    return sfx_libwork.ccirfx;
}

void SFX_SetForceSplitField(Sint32 sw)
{
    sfxcnv_forcesplit = sw;
}

Sint32 SFX_GetForceSplitField(void)
{
    return sfxcnv_forcesplit;
}
