/* CRI MPS's library and handles: MPS_Init lays the handles out in the work area the program gives, after the
   library's own error information and count. */
#include "cri_mps.h"
#include "cri_uty.h"
#include "stddef.h"

/* the work area's head; the handles follow it */
typedef struct {
    MPS_ERRINF errinf;
    Sint32 nobj;
    MPS_OBJ obj[1]; /* nobj of them */
} MPSLIB_WORK;

const Char8 MPSLIB_version_str[] = "\nCRI MPS/PS2EE Ver.1.860 Build:Sep 18 2003 14:04:54\n";
MPSLIB_WORK *MPSLIB_libwork = NULL;

static const Char8 *volatile mpslib_version_dummy;
static MPS mpslib_hn_last; /* the handle last checked */

static Sint32 mpslib_InitLibWork(Sint32 nobj, void *work);
static void mpslib_InitErr(MPS_ERRINF *errinf);
static void mpslib_SetErrSub(MPS_ERRINF *errinf, Sint32 ecode);
static void mpslib_SetErrFnSub(MPS_ERRINF *errinf, MPS_ERRFN func, void *obj);
static MPS mpslib_SearchFreeHn(void);
static MPS mpslib_InitHn(MPS mps);
static void mpslib_InitPack(MPS_PACKHD *pack);
static void mpslib_InitSys(MPS_SYSHD *sys);
static void mpslib_InitPket(MPS_PKETHD *pket);

const Char8 *MPS_GetVersionStr(void)
{
    return MPSLIB_version_str;
}

Sint32 MPS_Init(Sint32 nobj, void *work)
{
    Sint32 ret;
    static const Sint32 test_wrok = 0x01020304;

    mpslib_version_dummy = MPS_GetVersionStr();
    /* a library built for the other byte order stops here for good, in a call to address -1 */
    if (*(Uint8 *)&test_wrok != 4) {
        while (1) {
            ((void (*)(void))-1)();
        }
    }
    ret = mpslib_InitLibWork(nobj, work);
    if (ret != 0) {
        return ret;
    }
    MPSDEC_Init();
    MPSGET_Init();
    return 0;
}

static Sint32 mpslib_InitLibWork(Sint32 nobj, void *work)
{
    MPS mps;
    Sint32 i;

    MPSLIB_libwork = work;
    UTY_MemsetDword(work, 0, (offsetof(MPSLIB_WORK, obj) + nobj * sizeof(MPS_OBJ)) / 4);
    mpslib_InitErr(&MPSLIB_libwork->errinf);
    MPSLIB_libwork->nobj = nobj;
    mps = MPSLIB_libwork->obj;
    for (i = 0; i < nobj; i++, mps++) {
        mps->stat = MPS_STAT_FREE;
    }
    return 0;
}

void MPS_Finish(void)
{
    Sint32 nobj;
    MPS objs;
    MPS mps;
    Sint32 i;

    nobj = MPSLIB_libwork->nobj;
    objs = MPSLIB_libwork->obj;
    for (i = 0; i < nobj; i++) {
        mps = &objs[i];
        if (mps->stat != MPS_STAT_FREE) {
            MPS_Destroy(mps);
        }
    }
    MPSDEC_Finish();
    MPSGET_Finish();
}

static void mpslib_InitErr(MPS_ERRINF *errinf)
{
    MPSLIB_InitErrInf(errinf);
}

void MPSLIB_InitErrInf(MPS_ERRINF *errinf)
{
    errinf->func = NULL;
    errinf->obj = NULL;
    errinf->code = 0;
}

Sint32 MPSLIB_SetErr(MPS mps, Sint32 ecode)
{
    if (mps == NULL) {
        mpslib_SetErrSub(&MPSLIB_libwork->errinf, ecode);
    } else {
        mpslib_SetErrSub(&mps->errinf, ecode);
    }
    return ecode;
}

static void mpslib_SetErrSub(MPS_ERRINF *errinf, Sint32 ecode)
{
    errinf->code = ecode;
    if (ecode != 0 && errinf->func != NULL) {
        errinf->func(errinf->obj, ecode);
    }
}

Sint32 MPS_SetErrFn(MPS mps, MPS_ERRFN func, void *obj)
{
    if (mps == NULL) {
        mpslib_SetErrFnSub(&MPSLIB_libwork->errinf, func, obj);
    } else {
        if (MPSLIB_CheckHn(mps) != 0) {
            return MPSLIB_SetErr(NULL, MPS_ERR_SETERRFN);
        }
        mpslib_SetErrFnSub(&mps->errinf, func, obj);
    }
    return 0;
}

static void mpslib_SetErrFnSub(MPS_ERRINF *errinf, MPS_ERRFN func, void *obj)
{
    errinf->func = func;
    errinf->obj = obj;
}

Sint32 MPS_GetErrInf(MPS mps, MPS_ERRINF *errinf)
{
    if (mps == NULL) {
        *errinf = MPSLIB_libwork->errinf;
    } else {
        if (MPSLIB_CheckHn(mps) != 0) {
            return MPSLIB_SetErr(NULL, MPS_ERR_GETERRINF);
        }
        *errinf = mps->errinf;
    }
    return 0;
}

Sint32 MPSLIB_CheckHn(MPS mps)
{
    mpslib_hn_last = mps;
    if (mps == NULL) {
        return -1;
    }
    if (mps->stat == MPS_STAT_FREE) {
        return -1;
    }
    return 0;
}

MPS MPS_Create(void)
{
    MPS mps;

    mps = mpslib_SearchFreeHn();
    if (mps == NULL) {
        return NULL;
    }
    return mpslib_InitHn(mps);
}

static MPS mpslib_SearchFreeHn(void)
{
    Sint32 nobj;
    MPS mps;
    Sint32 i;

    MPS objs;

    nobj = MPSLIB_libwork->nobj;
    objs = MPSLIB_libwork->obj;
    for (i = 0; i < nobj; i++) {
        mps = &objs[i];
        if (mps->stat == MPS_STAT_FREE) {
            return mps;
        }
    }
    return NULL;
}

static MPS mpslib_InitHn(MPS mps)
{
    UTY_MemsetDword(mps, 0, sizeof(MPS_OBJ) / 4);
    mps->stat = MPS_STAT_USED;
    MPSLIB_InitErrInf(&mps->errinf);
    mps->pketlen = 2;
    mpslib_InitPack(&mps->pack);
    mpslib_InitSys(&mps->sys);
    mpslib_InitSys(&mps->sys_by[MPS_SYS_AUDIO]);
    mpslib_InitSys(&mps->sys_by[MPS_SYS_VIDEO]);
    mpslib_InitSys(&mps->sys_by[MPS_SYS_OTHER]);
    mpslib_InitPket(&mps->pket);
    return mps;
}

static void mpslib_InitPack(MPS_PACKHD *pack)
{
    pack->mpeg1 = -1;
    pack->scr = -1;
    pack->mux_rate = -1;
}

static void mpslib_InitSys(MPS_SYSHD *sys)
{
    sys->header_length = -1;
    sys->rate_bound = -1;
    sys->audio_bound = -1;
    sys->video_bound = -1;
    sys->fixed_flag = -1;
    sys->csps_flag = -1;
    sys->system_audio_lock_flag = -1;
    sys->system_video_lock_flag = -1;
}

static void mpslib_InitPket(MPS_PKETHD *pket)
{
    pket->stream_id = -1;
    pket->type = -1;
    pket->ch = -1;
    pket->packet_length = -1;
    pket->std_buffer_size = -1;
    pket->pts = -1;
    pket->dts = -1;
    pket->data_length = -1;
}

Sint32 MPS_Destroy(MPS mps)
{
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, MPS_ERR_DESTROY);
    }
    mps->stat = MPS_STAT_FREE;
    return 0;
}
