/* CRI ADX's middleware manager. */
#ifndef CRI_ADXM_H
#define CRI_ADXM_H

#include "cri_svm.h"
#include "cri_xpt.h"

/* the threads' priorities, for ADXM_SetupThrd */
typedef struct {
    Sint32 prio_lock; /* while a server holds the lock */
    Sint32 prio_safe;
    Sint32 prio_vsync;
    Sint32 prio_fs;
    Sint32 prio_main;
    Sint32 prio_mwidle;
} ADXM_TPRM;

/* and for ADXM_SetupThrdEx, which adds the user's threads, on their own stacks if given */
typedef struct {
    Sint32 prio_lock;
    Sint32 prio_safe;
    Sint32 prio_usrvsync;
    Sint32 prio_vsync;
    Sint32 prio_fs;
    Sint32 prio_main;
    Sint32 prio_mwidle;
    Sint32 prio_usridle;
    void *stack_usrvsync;
    Sint32 stksize_usrvsync;
    void *stack_usridle;
    Sint32 stksize_usridle;
} ADXM_TPRM_EX;

void ADXM_SetupThrd(ADXM_TPRM *tprm);
void ADXM_ShutdownThrd(void);
void ADXM_SetupThrdEx(ADXM_TPRM_EX *tprm);
void ADXM_ShutdownThrdEx(void);
Sint32 ADXM_IsSetupThrd(void);
Sint32 ADXM_ExecSvrUsrVsync(void);
Sint32 ADXM_ExecSvrVsync(void);
Sint32 ADXM_ExecSvrFs(void);
Sint32 ADXM_ExecSvrMain(void);
Sint32 ADXM_ExecSvrMwIdle(void);
Sint32 ADXM_ExecSvrUsrIdle(void);
Sint32 ADXM_ExecSvrAll(void);
void ADXM_SetCbErr(SVM_ERRFN func, void *obj);
void ADXM_Lock(void);
void ADXM_Unlock(void);
Sint32 ADXM_GetLockLevel(void);
Sint32 ADXM_ExecVint(Sint32 mode);
Sint32 ADXM_ExecMain(void);
void ADXM_WaitVsync(void);
void ADXM_SetCbUsrVsync(SVM_SVRFN func, void *obj);
void ADXM_SetCbUsrIdle(SVM_SVRFN func, void *obj);
void ADXM_GotoUsrIdleBdr(void);

#endif
