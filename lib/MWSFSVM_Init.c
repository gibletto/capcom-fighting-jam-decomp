/* CRI MWSFSVM: the player's servers, locks and errors, through SVM */
#include "cri_adxm.h"
#include "cri_mwsfd.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"

/* the ids SVM gave the servers */
static Sint32 mwg_vbin_fid;
static Sint32 mwg_vsync_fid;
static Sint32 mwg_idle_fid;
static Sint32 mwg_main_fid;

void MWSFSVM_Init(void)
{
    SVM_Init();
    mwg_vbin_fid = 0;
    mwg_vsync_fid = 0;
    mwg_idle_fid = 0;
    mwg_main_fid = 0;
}

void MWSFSVM_Finish(void)
{
    SVM_Finish();
}

void MWSFSVM_EntryVint(SVM_SVRFN func, void *obj)
{
    mwg_vbin_fid = SVM_SetCbSvr(SVM_SVTYPE_VINT, func, obj);
}

void MWSFSVM_DeleteVint(void)
{
    SVM_DelCbSvr(SVM_SVTYPE_VINT, mwg_vbin_fid);
}

void MWSFSVM_EntryVfunc(SVM_SVRFN func, void *obj)
{
    mwg_vsync_fid = SVM_SetCbSvr(SVM_SVTYPE_VSYNC, func, obj);
}

void MWSFSVM_EntryIdVfunc(Sint32 id, SVM_SVRFN func, void *obj)
{
    SVM_SetCbSvrId(SVM_SVTYPE_VSYNC, id, func, obj);
    mwg_vsync_fid = id;
}

void MWSFSVM_DeleteVfunc(void)
{
    SVM_DelCbSvr(SVM_SVTYPE_VSYNC, mwg_vsync_fid);
}

void MWSFSVM_EntryIdleFunc(SVM_SVRFN func, void *obj)
{
    mwg_idle_fid = SVM_SetCbSvr(SVM_SVTYPE_MWIDLE, func, obj);
}

void MWSFSVM_DeleteIdleFunc(void)
{
    SVM_DelCbSvr(SVM_SVTYPE_MWIDLE, mwg_idle_fid);
}

void MWSFSVM_EntryMainFunc(SVM_SVRFN func, void *obj)
{
    mwg_main_fid = SVM_SetCbSvr(SVM_SVTYPE_MAIN, func, obj);
}

void MWSFSVM_DeleteMainFunc(void)
{
    SVM_DelCbSvr(SVM_SVTYPE_MAIN, mwg_main_fid);
}

Sint32 MWSFSVM_LockVar(void)
{
    SVM_LockVar();
    return 1;
}

void MWSFSVM_UnlockVar(Sint32 lock)
{
    SVM_UnlockVar();
}

Sint32 MWSFSVM_LockSync(void)
{
    SVM_LockSync();
    return 1;
}

void MWSFSVM_UnlockSync(Sint32 lock)
{
    SVM_UnlockSync();
}

Sint32 MWSFSVM_LockRsc(void)
{
    SVM_LockRsc();
    return 1;
}

void MWSFSVM_UnlockRsc(Sint32 lock)
{
    SVM_UnlockRsc();
}

Sint32 MWSFSVM_LockThrd(void)
{
    SVM_LockThrd();
    return 1;
}

void MWSFSVM_UnlockThrd(Sint32 lock)
{
    SVM_UnlockThrd();
}

Sint32 MWSFSVM_TestAndSet(Sint32 *flag)
{
    return SVM_TestAndSet(flag);
}

void MWSFSVM_Error(const Char8 *fmt, ...)
{
    static Char8 errstr[256];
    va_list ap;

    memset(errstr, 0, sizeof(errstr));
    va_start(ap, fmt);
    vsprintf(errstr, fmt, ap);
    va_end(ap);
    mwl_callErrCb(errstr);
}

void MWSFSVM_GotoIdleBorder(void)
{
    SVM_GotoSvrBorder(SVM_SVTYPE_MWIDLE);
}

void mwPlyEntryErrFn(SVM_ERRFN func, void *obj)
{
    ADXM_SetCbErr(func, obj);
}

void mwl_callErrCb(const Char8 *msg)
{
    SVM_CallErr1(msg);
}
