/* CRI SVM: the server manager, which runs CRI's servers and keeps them out of each other's critical sections. */
#ifndef CRI_SVM_H
#define CRI_SVM_H

#include "cri_xpt.h"

/* the kinds of server, by when they run */
#define SVM_SVTYPE_VINT 0
#define SVM_SVTYPE_USRVSYNC 1
#define SVM_SVTYPE_VSYNC 2
#define SVM_SVTYPE_UHIGH 3
#define SVM_SVTYPE_FS 4
#define SVM_SVTYPE_MAIN 5
#define SVM_SVTYPE_MWIDLE 6
#define SVM_SVTYPE_USRIDLE 7
#define SVM_SVTYPE_MAX 8

#define SVM_SVR_MAX 6 /* the server functions each kind can have */

typedef Sint32 (*SVM_SVRFN)(void *obj);
typedef void (*SVM_CBFN)(void *obj);
typedef void (*SVM_ERRFN)(void *obj, Char8 *msg);
typedef Sint32 (*SVM_TASFN)(volatile Sint32 *flag);

void SVM_Init(void);
void SVM_Finish(void);
void SVM_Lock(void);
void SVM_Unlock(void);
void SVM_LockVar(void);
void SVM_UnlockVar(void);
void SVM_LockSync(void);
void SVM_UnlockSync(void);
void SVM_LockRsc(void);
void SVM_UnlockRsc(void);
void SVM_LockThrd(void);
void SVM_UnlockThrd(void);
void SVM_LockEtc(void);
void SVM_UnlockEtc(void);
Sint32 SVM_GetLockType(void);
void SVM_CallErr(const Char8 *fmt, ...);
void SVM_CallErr1(const Char8 *msg);
void SVM_CallErr2(const Char8 *msg1, const Char8 *msg2);
void SVM_ItoA(long val, Char8 *str, long len);
void SVM_ItoA2(long val1, long val2, Char8 *str, long len);
Sint32 SVM_SetCbSvr(Sint32 svtype, SVM_SVRFN func, void *obj);
void SVM_DelCbSvr(Sint32 svtype, Sint32 id);
void SVM_SetCbSvrId(Sint32 svtype, Sint32 id, SVM_SVRFN func, void *obj);
void SVM_SetCbBdr(Sint32 svtype, SVM_CBFN func, void *obj);
void SVM_GotoSvrBorder(Sint32 svtype);
void SVM_SetCbErr(SVM_ERRFN func, void *obj);
void SVM_SetCbLock(SVM_CBFN func, void *obj);
void SVM_SetCbUnlock(SVM_CBFN func, void *obj);
Sint32 SVM_ExecSvrFunc(Sint32 svtype);
Sint32 SVM_ExecSvrFuncId(Sint32 svtype, Sint32 id);
Sint32 SVM_ExecSvrVint(void);
Sint32 SVM_ExecSvrUsrVsync(void);
Sint32 SVM_ExecSvrVsync(void);
Sint32 SVM_ExecSvrUhigh(void);
Sint32 SVM_ExecSvrFs(void);
Sint32 SVM_ExecSvrMain(void);
Sint32 SVM_ExecSvrMwIdle(void);
Sint32 SVM_ExecSvrUsrIdle(void);
Sint32 SVM_GetExecCount(Sint32 svtype);
Sint32 SVM_TestAndSet(volatile Sint32 *flag);
Sint32 SVM_SetCbTestAndSet(SVM_TASFN func);
Sint32 SVM_DelCbTestAndSet(void);

#endif
