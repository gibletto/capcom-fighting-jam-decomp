/* CRI ADXM: the threads CRI's servers run on, from the safe thread that keeps a locked server running to the idle ones. */
#include "cri_adxm.h"
#include "cri_adxps2.h"
#include "cri_adxt.h"
#include "cri_svm.h"
#include "eekernel.h"
#include "eeregs.h"
#include "stddef.h"

#define ADXM_STACK_SAFE 0x800
#define ADXM_STACK_USRVSYNC 0x1000
#define ADXM_STACK_VSYNC 0x1000
#define ADXM_STACK_FS 0x1000
#define ADXM_STACK_MWIDLE 0x2000
#define ADXM_STACK_USRIDLE 0x2000
#define ADXM_BORDER_TRY 200000000 /* wakeups before going to a server's border gives up */

/* CRI's code reads some variables and drops the value: a thread's id after creating, resuming or suspending the
   thread, and the build string as the threads are set up */
#define ADXM_READ(var) ((void)(var))

extern volatile Sint32 adxt_vsync_cnt; /* volatile here, as where it is defined */

Char8 *volatile adxps2_build = "\nADXPS2 Ver.2.46 Build:Sep 18 2003 10:00:02\n";
Sint32 adxm_init_level = 0;
Sint32 adxm_init_ex = 0; /* set up by ADXM_SetupThrdEx, with the user's threads */
ADXM_TPRM_EX adxm_save_tprm = {0};
Sint32 adxm_lock_level = 0;
volatile Sint32 adxm_goto_border_flag = 0; /* a server wants the idle thread at its border */
volatile Sint32 adxm_vsyncproc_exec_flag = 0;
volatile Sint32 adxm_usrvsyncproc_exec_flag = 0;
volatile Sint32 adxm_fsproc_exec_flag = 0;
volatile Sint32 adxm_mwidleproc_exec_flag = 0;
volatile Sint32 adxm_usridleproc_exec_flag = 0;
volatile Sint32 adxm_waiting_main_th_flag = 0;
volatile Sint64 adxm_safe_cnt = 0;
volatile Sint64 adxm_usrvsync_cnt = 0;
volatile Sint64 adxm_vsync_cnt = 0;
volatile Sint64 adxm_fs_cnt = 0;
volatile Sint64 adxm_mwidle_cnt = 0;
volatile Sint64 adxm_usridle_cnt = 0;
volatile Sint64 adxm_vint_cnt = 0;
volatile Sint32 adxm_id_safe = 0;
volatile Sint32 adxm_id_usrvsync = 0;
volatile Sint32 adxm_id_vsync = 0;
volatile Sint32 adxm_id_fs = 0;
volatile Sint32 adxm_id_main = 0;
volatile Sint32 adxm_id_mwidle = 0;
volatile Sint32 adxm_id_usridle = 0;
/* a thread runs until its loop flag is set, and sets its exit flag as it ends */
volatile Sint64 adxm_safe_loop = 0;
volatile Sint64 adxm_safe_exit = 0;
volatile Sint64 adxm_usrvsync_loop = 0;
volatile Sint64 adxm_usrvsync_exit = 0;
volatile Sint64 adxm_vsync_loop = 0;
volatile Sint64 adxm_vsync_exit = 0;
volatile Sint64 adxm_fs_loop = 0;
volatile Sint64 adxm_fs_exit = 0;
volatile Sint64 adxm_mwidle_loop = 0;
volatile Sint64 adxm_mwidle_exit = 0;
volatile Sint64 adxm_usridle_loop = 0;
volatile Sint64 adxm_usridle_exit = 0;
volatile Sint32 adxps2_exec_svr = 0;  /* ADXPS2_ExecServer is running */
volatile Sint32 adxps2_exec_vint = 0; /* ADXPS2_ExecVint is running */
Sint32 (*adxm_old_cbf)(Sint32 mode) = NULL;
Uint16 adxm_debug_bgcl = 0; /* the background colour while the file system server runs, 0 to leave it */
Sint8 adxm_stack_safe[ADXM_STACK_SAFE] __attribute__((aligned(16))) = {0};
Sint8 adxm_stack_usrvsync[ADXM_STACK_USRVSYNC] __attribute__((aligned(16))) = {0};
Sint8 adxm_stack_vsync[ADXM_STACK_VSYNC] __attribute__((aligned(16))) = {0};
Sint8 adxm_stack_fs[ADXM_STACK_FS] __attribute__((aligned(16))) = {0};
Sint8 adxm_stack_mwidle[ADXM_STACK_MWIDLE] __attribute__((aligned(16))) = {0};
Sint8 adxm_stack_usridle[ADXM_STACK_USRIDLE] __attribute__((aligned(16))) = {0};
Sint32 adxm_cur_prio = 0; /* the locking thread's priority before it locked */
Sint32 adxm_cur_tid = 0;
Sint32 adxm_main_prio_def = 0;

static void adxm_iWakeupThread(Sint32 tid);
static void adxm_WakeupThread(Sint32 tid);
static void adxm_SleepThread(void);
static Sint32 adxm_ResumeThread(Sint32 tid);
static Sint32 adxm_SuspendThread(Sint32 tid);
static void adxm_SetupSafeThrd(void);
static void adxm_SetupUsrVsyncThrd(void *stack, Sint32 stksize);
static void adxm_SetupVsyncThrd(void);
static void adxm_SetupFsThrd(void);
static void adxm_SetupMwIdleThrd(void);
static void adxm_SetupUsrIdleThrd(void *stack, Sint32 stksize);
static Sint32 adxm_IsSetupThrdEx(void);
static void adxm_ShutdownPreProcedure(void);
static void adxm_ShutdownUsrIdleThrd(void);
static void adxm_ShutdownMwIdleThrd(void);
static void adxm_ShutdownVsyncThrd(void);
static void adxm_ShutdownFsThrd(void);
static void adxm_ShutdownUsrVsyncThrd(void);
static void adxm_ShutdownSafeThrd(void);

/* SVM's lock: the locking thread goes to the lock priority, and the safe thread runs */
void adxm_lock(void *obj)
{
    Sint32 tid;

    if (adxm_lock_level == 0) {
        tid = GetThreadId();
        adxm_cur_prio = ChangeThreadPriority(tid, adxm_save_tprm.prio_lock);
        adxm_cur_tid = tid;
        adxm_ResumeThread(adxm_id_safe);
        ADXM_READ(adxm_id_safe);
    }
    adxm_lock_level++;
}

void adxm_unlock(void *obj)
{
    if (--adxm_lock_level == 0) {
        adxm_SuspendThread(adxm_id_safe);
        ADXM_READ(adxm_id_safe);
        ChangeThreadPriority(GetThreadId(), adxm_cur_prio);
    }
    if (adxm_lock_level < 0) {
        adxm_lock_level = 0;
    }
}

/* runs thread tid at the lock priority until its server reaches its border, then puts it back */
void adxm_goto_svr_border(Sint32 tid, Sint32 prio)
{
    Sint32 i;

    if (tid == 0) {
        goto end;
    }
    adxm_goto_border_flag = 1;
    ChangeThreadPriority(tid, adxm_save_tprm.prio_lock);
    for (i = 0; i < ADXM_BORDER_TRY; i++) {
        adxm_WakeupThread(tid);
        adxm_ResumeThread(tid);
        if (adxm_goto_border_flag == 0) {
            break;
        }
    }
    if (i == ADXM_BORDER_TRY) {
        SVM_CallErr1("1060102: Internal Error: adxm_goto_svr_border");
    }
    ChangeThreadPriority(tid, prio);
    adxm_SuspendThread(tid);
end:
    return;
}

void adxm_goto_mwidle_border(void *obj)
{
    adxm_goto_svr_border(adxm_id_mwidle, adxm_save_tprm.prio_mwidle);
}

void adxm_goto_usridle_border(void *obj)
{
    adxm_goto_svr_border(adxm_id_usridle, adxm_save_tprm.prio_usridle);
}

void adxm_safe_trap(void)
{
    adxm_safe_cnt++;
}

void adxm_safe_proc(void *arg)
{
    while (adxm_safe_loop == 0) {
        adxm_safe_trap();
    }
    adxm_safe_exit = 1;
    ExitDeleteThread();
}

void adxm_usrvsync_proc(void *arg)
{
    while (adxm_usrvsync_loop == 0) {
        adxm_usrvsync_cnt++;
        adxm_usrvsyncproc_exec_flag = 1;
        SVM_ExecSvrUsrVsync();
        adxm_usrvsyncproc_exec_flag = 0;
        adxm_SleepThread();
    }
    adxm_usrvsync_exit = 1;
    ExitDeleteThread();
}

/* the idle threads wait while the V-sync server runs */
void adxm_vsync_proc(void *arg)
{
    while (adxm_vsync_loop == 0) {
        adxm_vsync_cnt++;
        adxm_SuspendThread(adxm_id_mwidle);
        if (adxm_IsSetupThrdEx() == 1) {
            adxm_SuspendThread(adxm_id_usridle);
        }
        ADXPS2_WakeupMainThrd();
        adxm_vsyncproc_exec_flag = 1;
        SVM_ExecSvrVsync();
        adxm_vsyncproc_exec_flag = 0;
        adxm_SleepThread();
    }
    adxm_vsync_exit = 1;
    ExitDeleteThread();
}

void adxm_fs_proc(void *arg)
{
    while (adxm_fs_loop == 0) {
        adxm_fs_cnt++;
        adxm_fsproc_exec_flag = 1;
        if (adxm_debug_bgcl != 0) {
            *GS_BGCOLOR = adxm_debug_bgcl;
        }
        SVM_ExecSvrFs();
        if (adxm_debug_bgcl != 0) {
            *GS_BGCOLOR = 0;
        }
        adxm_fsproc_exec_flag = 0;
        adxm_SleepThread();
    }
    adxm_fs_exit = 1;
    ExitDeleteThread();
}

/* sleeps at a border it is asked to, and once its servers are idle, lets the user's idle thread run */
void adxm_mwidle_proc(void *arg)
{
    Sint32 busy;

    while (adxm_mwidle_loop == 0) {
        adxm_mwidle_cnt++;
        adxm_mwidleproc_exec_flag = 1;
        busy = SVM_ExecSvrMwIdle();
        adxm_mwidleproc_exec_flag = 0;
        if (adxm_goto_border_flag == 1) {
            adxm_goto_border_flag = 0;
            adxm_SleepThread();
        }
        if (busy == 0) {
            if (adxm_IsSetupThrdEx() == 1) {
                if (adxm_ResumeThread(adxm_id_usridle) == adxm_id_usridle) {
                    adxm_WakeupThread(adxm_id_usridle);
                }
            }
            adxm_SleepThread();
        }
    }
    adxm_mwidle_exit = 1;
    ExitDeleteThread();
}

void adxm_usridle_proc(void *arg)
{
    Sint32 busy;

    while (adxm_usridle_loop == 0) {
        adxm_usridle_cnt++;
        adxm_usridleproc_exec_flag = 1;
        busy = SVM_ExecSvrUsrIdle();
        adxm_usridleproc_exec_flag = 0;
        if (adxm_goto_border_flag == 1) {
            adxm_goto_border_flag = 0;
            adxm_SleepThread();
        }
        if (busy == 0) {
            adxm_SleepThread();
        }
    }
    adxm_usridle_exit = 1;
    ExitDeleteThread();
}

/* the kernel's calls, made only on a thread in a state they apply to */
static void adxm_iWakeupThread(Sint32 tid)
{
    struct ThreadParam tp;

    if (tid == 0) {
        return;
    }
    iReferThreadStatus(tid, &tp);
    if (tp.status == THS_WAIT || tp.status == THS_WAITSUSPEND) {
        iWakeupThread(tid);
    }
}

static void adxm_WakeupThread(Sint32 tid)
{
    struct ThreadParam tp;

    if (tid == 0) {
        return;
    }
    ReferThreadStatus(tid, &tp);
    if (tp.status == THS_WAIT || tp.status == THS_WAITSUSPEND) {
        WakeupThread(tid);
    }
}

static void adxm_SleepThread(void)
{
    SleepThread();
}

static Sint32 adxm_ResumeThread(Sint32 tid)
{
    struct ThreadParam tp;
    Sint32 ret = 0;

    if (tid != 0) {
        ReferThreadStatus(tid, &tp);
        if (tp.status == THS_SUSPEND || tp.status == THS_WAITSUSPEND) {
            ret = ResumeThread(tid);
        }
    }
    return ret;
}

static Sint32 adxm_SuspendThread(Sint32 tid)
{
    struct ThreadParam tp;
    Sint32 ret = 0;

    if (tid != 0) {
        ReferThreadStatus(tid, &tp);
        if (tp.status != THS_SUSPEND && tp.status != THS_WAITSUSPEND) {
            ret = SuspendThread(tid);
        }
    }
    return ret;
}

/* each thread starts on its stack at the main thread's priority, then goes to its own */
static void adxm_SetupSafeThrd(void)
{
    struct ThreadParam tp;

    tp.entry = adxm_safe_proc;
    tp.stack = adxm_stack_safe;
    tp.stackSize = sizeof(adxm_stack_safe);
    tp.initPriority = adxm_main_prio_def;
    tp.gpReg = &_gp;
    adxm_id_safe = CreateThread(&tp);
    ADXM_READ(adxm_id_safe);
    StartThread(adxm_id_safe, NULL);
    if (adxm_id_safe != 0) {
        adxm_SuspendThread(adxm_id_safe);
        ADXM_READ(adxm_id_safe);
    }
    ChangeThreadPriority(adxm_id_safe, adxm_save_tprm.prio_safe);
}

static void adxm_SetupUsrVsyncThrd(void *stack, Sint32 stksize)
{
    struct ThreadParam tp;

    tp.entry = adxm_usrvsync_proc;
    if (stack == NULL) {
        tp.stack = adxm_stack_usrvsync;
        tp.stackSize = sizeof(adxm_stack_usrvsync);
    } else {
        tp.stack = stack;
        tp.stackSize = stksize;
        scePrintf("ADXM: UsrVsyncThread Stack pointer = 0x%08x, size = %d\r\n"); /* CRI passes neither value */
    }
    tp.gpReg = &_gp;
    tp.initPriority = adxm_main_prio_def;
    adxm_id_usrvsync = CreateThread(&tp);
    ADXM_READ(adxm_id_usrvsync);
    StartThread(adxm_id_usrvsync, NULL);
    ChangeThreadPriority(adxm_id_usrvsync, adxm_save_tprm.prio_usrvsync);
}

static void adxm_SetupVsyncThrd(void)
{
    struct ThreadParam tp;

    tp.entry = adxm_vsync_proc;
    tp.stack = adxm_stack_vsync;
    tp.stackSize = sizeof(adxm_stack_vsync);
    tp.initPriority = adxm_main_prio_def;
    tp.gpReg = &_gp;
    adxm_id_vsync = CreateThread(&tp);
    ADXM_READ(adxm_id_vsync);
    StartThread(adxm_id_vsync, NULL);
    ChangeThreadPriority(adxm_id_vsync, adxm_save_tprm.prio_vsync);
}

static void adxm_SetupFsThrd(void)
{
    struct ThreadParam tp;

    tp.entry = adxm_fs_proc;
    tp.stack = adxm_stack_fs;
    tp.stackSize = sizeof(adxm_stack_fs);
    tp.initPriority = adxm_main_prio_def;
    tp.gpReg = &_gp;
    adxm_id_fs = CreateThread(&tp);
    ADXM_READ(adxm_id_fs);
    StartThread(adxm_id_fs, NULL);
    ChangeThreadPriority(adxm_id_fs, adxm_save_tprm.prio_fs);
}

static void adxm_SetupMwIdleThrd(void)
{
    struct ThreadParam tp;

    tp.entry = adxm_mwidle_proc;
    tp.stack = adxm_stack_mwidle;
    tp.stackSize = sizeof(adxm_stack_mwidle);
    tp.initPriority = adxm_main_prio_def;
    tp.gpReg = &_gp;
    adxm_id_mwidle = CreateThread(&tp);
    ADXM_READ(adxm_id_mwidle);
    StartThread(adxm_id_mwidle, NULL);
    ChangeThreadPriority(adxm_id_mwidle, adxm_save_tprm.prio_mwidle);
    adxm_SuspendThread(adxm_id_mwidle);
    ADXM_READ(adxm_id_mwidle);
}

static void adxm_SetupUsrIdleThrd(void *stack, Sint32 stksize)
{
    struct ThreadParam tp;

    tp.entry = adxm_usridle_proc;
    if (stack == NULL) {
        tp.stack = adxm_stack_usridle;
        tp.stackSize = sizeof(adxm_stack_usridle);
    } else {
        tp.stack = stack;
        tp.stackSize = stksize;
        scePrintf("ADXM: UsrIdleThread Stack pointer = 0x%08x, size = %d\r\n"); /* CRI passes neither value */
    }
    tp.gpReg = &_gp;
    tp.initPriority = adxm_main_prio_def;
    adxm_id_usridle = CreateThread(&tp);
    ADXM_READ(adxm_id_usridle);
    StartThread(adxm_id_usridle, NULL);
    ChangeThreadPriority(adxm_id_usridle, adxm_save_tprm.prio_usridle);
    adxm_SuspendThread(adxm_id_usridle);
    ADXM_READ(adxm_id_mwidle); /* CRI's slip: the other idle thread's */
}

static Sint32 adxm_IsSetupThrdEx(void)
{
    return adxm_init_ex;
}

Sint32 ADXM_ExecSvrUsrVsync(void)
{
    return SVM_ExecSvrUsrVsync();
}

Sint32 ADXM_ExecSvrVsync(void)
{
    return SVM_ExecSvrVsync();
}

Sint32 ADXM_ExecSvrFs(void)
{
    return SVM_ExecSvrFs();
}

Sint32 ADXM_ExecSvrMain(void)
{
    return SVM_ExecSvrMain();
}

Sint32 ADXM_ExecSvrMwIdle(void)
{
    return SVM_ExecSvrMwIdle();
}

Sint32 ADXM_ExecSvrUsrIdle(void)
{
    return SVM_ExecSvrUsrIdle();
}

Sint32 ADXM_ExecSvrAll(void)
{
    SVM_ExecSvrUsrVsync();
    SVM_ExecSvrVsync();
    SVM_ExecSvrMain();
    SVM_ExecSvrMwIdle();
    SVM_ExecSvrUsrIdle();
    return 0;
}

Sint32 ADXM_IsSetupThrd(void)
{
    return adxm_init_level != 0;
}

void ADXM_SetCbErr(SVM_ERRFN func, void *obj)
{
    SVM_SetCbErr(func, obj);
}

void ADXM_SetupThrd(ADXM_TPRM *tprm)
{
    struct ThreadParam tp;

    ADXM_READ(adxps2_build);
    adxm_waiting_main_th_flag = 0;
    if (adxm_init_level == 0) {
        SVM_Init();
        SVM_SetCbLock(adxm_lock, NULL);
        SVM_SetCbUnlock(adxm_unlock, NULL);
        if (tprm == NULL) {
            adxm_save_tprm.prio_main = 24;
            adxm_save_tprm.prio_lock = 1;
            adxm_save_tprm.prio_safe = 8;
            adxm_save_tprm.prio_vsync = 16;
            adxm_save_tprm.prio_fs = 18;
            adxm_save_tprm.prio_mwidle = 25;
        } else {
            adxm_save_tprm.prio_main = tprm->prio_main;
            adxm_save_tprm.prio_lock = tprm->prio_lock;
            adxm_save_tprm.prio_safe = tprm->prio_safe;
            adxm_save_tprm.prio_vsync = tprm->prio_vsync;
            adxm_save_tprm.prio_fs = tprm->prio_fs;
            adxm_save_tprm.prio_mwidle = tprm->prio_mwidle;
        }
        adxm_id_main = GetThreadId();
        ReferThreadStatus(adxm_id_main, &tp);
        adxm_main_prio_def = tp.currentPriority;
        adxm_SetupSafeThrd();
        adxm_SetupVsyncThrd();
        adxm_SetupFsThrd();
        adxm_SetupMwIdleThrd();
        ChangeThreadPriority(adxm_id_main, adxm_save_tprm.prio_main);
        SVM_SetCbBdr(SVM_SVTYPE_MWIDLE, adxm_goto_mwidle_border, NULL);
    }
    adxm_init_level++;
}

/* tells every thread to end */
static void adxm_ShutdownPreProcedure(void)
{
    adxm_safe_loop = 1;
    adxm_usrvsync_loop = 1;
    adxm_vsync_loop = 1;
    adxm_fs_loop = 1;
    adxm_mwidle_loop = 1;
    adxm_usridle_loop = 1;
}

void ADXM_ShutdownThrd(void)
{
    if (--adxm_init_level != 0) {
        return;
    }
    adxm_ShutdownPreProcedure();
    adxm_ShutdownMwIdleThrd();
    adxm_ShutdownFsThrd();
    adxm_ShutdownVsyncThrd();
    adxm_ShutdownSafeThrd();
    ChangeThreadPriority(adxm_id_main, adxm_main_prio_def);
    SVM_SetCbLock(NULL, NULL);
    SVM_SetCbUnlock(NULL, NULL);
    SVM_Finish();
}

/* wakes the thread at the top priority until it has ended */
static void adxm_ShutdownUsrIdleThrd(void)
{
    while (adxm_usridle_exit == 0) {
        adxm_usridle_loop = 1;
        ChangeThreadPriority(adxm_id_usridle, 1);
        WakeupThread(adxm_id_usridle);
        ResumeThread(adxm_id_usridle);
    }
    adxm_usridle_exit = 0;
    adxm_usridle_loop = 0;
    adxm_id_usridle = 0;
}

static void adxm_ShutdownMwIdleThrd(void)
{
    while (adxm_mwidle_exit == 0) {
        adxm_mwidle_loop = 1;
        ChangeThreadPriority(adxm_id_mwidle, 1);
        WakeupThread(adxm_id_mwidle);
        ResumeThread(adxm_id_mwidle);
    }
    adxm_mwidle_exit = 0;
    adxm_mwidle_loop = 0;
    adxm_id_mwidle = 0;
}

static void adxm_ShutdownVsyncThrd(void)
{
    while (adxm_vsync_exit == 0) {
        adxm_vsync_loop = 1;
        ChangeThreadPriority(adxm_id_vsync, 1);
        WakeupThread(adxm_id_vsync);
        ResumeThread(adxm_id_vsync);
    }
    adxm_vsync_exit = 0;
    adxm_vsync_loop = 0;
    adxm_id_vsync = 0;
}

static void adxm_ShutdownFsThrd(void)
{
    while (adxm_fs_exit == 0) {
        adxm_fs_loop = 1;
        ChangeThreadPriority(adxm_id_fs, 1);
        WakeupThread(adxm_id_fs);
        ResumeThread(adxm_id_fs);
    }
    adxm_fs_exit = 0;
    adxm_fs_loop = 0;
    adxm_id_fs = 0;
}

static void adxm_ShutdownUsrVsyncThrd(void)
{
    while (adxm_usrvsync_exit == 0) {
        adxm_usrvsync_loop = 1;
        ChangeThreadPriority(adxm_id_usrvsync, 1);
        WakeupThread(adxm_id_usrvsync);
        ResumeThread(adxm_id_usrvsync);
    }
    adxm_usrvsync_exit = 0;
    adxm_usrvsync_loop = 0;
    adxm_id_usrvsync = 0;
}

static void adxm_ShutdownSafeThrd(void)
{
    while (adxm_safe_exit == 0) {
        adxm_safe_loop = 1;
        ChangeThreadPriority(adxm_id_safe, 1);
        WakeupThread(adxm_id_safe);
        ResumeThread(adxm_id_safe);
    }
    adxm_safe_exit = 0;
    adxm_safe_loop = 0;
    adxm_id_safe = 0;
}

void ADXM_Lock(void)
{
    SVM_Lock();
}

void ADXM_Unlock(void)
{
    SVM_Unlock();
}

Sint32 ADXM_GetLockLevel(void)
{
    return adxm_lock_level;
}

/* the V-blank handler: wakes the V-sync and file system threads, runs the V-blank servers, then the handler it replaced */
Sint32 ADXPS2_ExecVint(Sint32 mode)
{
    adxt_vsync_cnt++;
    if (adxps2_exec_vint == 0) {
        adxps2_exec_vint = 1;
        if (adxm_init_level > 0) {
            if (adxm_vsyncproc_exec_flag != 1) {
                adxm_iWakeupThread(adxm_id_vsync);
            }
            if (adxm_fsproc_exec_flag != 1) {
                adxm_iWakeupThread(adxm_id_fs);
            }
            if (adxm_IsSetupThrdEx() == 1) {
                if (adxm_usrvsyncproc_exec_flag != 1) {
                    adxm_iWakeupThread(adxm_id_usrvsync);
                }
            }
            adxm_vint_cnt++;
        }
        SVM_ExecSvrVint();
        adxps2_exec_vint = 0;
    }
    if (adxm_old_cbf != NULL) {
        return adxm_old_cbf(mode);
    }
    return 0;
}

Sint32 ADXM_ExecVint(Sint32 mode)
{
    return ADXPS2_ExecVint(mode);
}

Sint32 ADXM_ExecMain(void)
{
    return SVM_ExecSvrMain();
}

void ADXPS2_ResumeIdleThrd(void)
{
    if (adxm_ResumeThread(adxm_id_mwidle) == adxm_id_mwidle) {
        adxm_WakeupThread(adxm_id_mwidle);
    }
    if (adxm_IsSetupThrdEx() == 1) {
        if (adxm_ResumeThread(adxm_id_usridle) == adxm_id_usridle) {
            adxm_WakeupThread(adxm_id_usridle);
        }
    }
}

/* wakes the main thread if it is waiting in ADXM_WaitVsync */
void ADXPS2_WakeupMainThrd(void)
{
    struct ThreadParam tp;

    if (adxm_waiting_main_th_flag != 1) {
        return;
    }
    ReferThreadStatus(adxm_id_main, &tp);
    if (tp.status == THS_WAIT || tp.status == THS_WAITSUSPEND) {
        if (WakeupThread(adxm_id_main) == adxm_id_main) {
            adxm_waiting_main_th_flag = 0;
        }
    }
}

void ADXPS2_SleepMainThrd(void)
{
    adxm_waiting_main_th_flag = 1;
    adxm_SleepThread();
}

/* lets the idle threads run until the next V-sync */
void ADXM_WaitVsync(void)
{
    ADXPS2_ResumeIdleThrd();
    ADXPS2_SleepMainThrd();
}

void ADXPS2_WaitVsync(void)
{
    ADXM_WaitVsync();
}

Sint32 ADXPS2_ExecServerEx(void *obj)
{
    if (adxps2_exec_svr == 0) {
        adxps2_exec_svr = 1;
        ADXT_ExecServer();
        ADXT_ExecFsSvr();
        adxps2_exec_svr = 0;
    }
    return 0;
}

/* the file system server's thread is one below the V-sync's; the idle thread's is fixed */
void ADXPS2_SetupThrd(ADXPS2_TPRM *tprm)
{
    ADXM_TPRM mtprm;
    ADXM_TPRM *mp;

    if (tprm != NULL) {
        mtprm.prio_main = tprm->prio_main;
        mtprm.prio_lock = tprm->prio_lock;
        mtprm.prio_safe = tprm->prio_safe;
        mtprm.prio_vsync = tprm->prio_vsync;
        mtprm.prio_fs = tprm->prio_vsync + 1;
        mtprm.prio_mwidle = 25;
        mp = &mtprm;
    } else {
        mp = NULL;
    }
    ADXM_SetupThrd(mp);
}

void ADXPS2_ShutdownThrd(void)
{
    ADXM_ShutdownThrd();
}

void ADXPS2_ExecServer(void)
{
    ADXM_Lock();
    if (adxps2_exec_svr == 0) {
        adxps2_exec_svr = 1;
        ADXM_Unlock();
        ADXT_ExecServer();
        ADXT_ExecFsSvr();
        adxps2_exec_svr = 0;
    } else {
        ADXM_Unlock();
    }
}

void ADXPS2_Lock(void)
{
    SVM_Lock();
}

void ADXPS2_Unlock(void)
{
    SVM_Unlock();
}

void ADXM_SetupThrdEx(ADXM_TPRM_EX *tprm)
{
    struct ThreadParam tp;

    ADXM_READ(adxps2_build);
    if (adxm_init_level == 0) {
        SVM_Init();
        SVM_SetCbLock(adxm_lock, NULL);
        SVM_SetCbUnlock(adxm_unlock, NULL);
        if (tprm == NULL) {
            adxm_save_tprm.prio_main = 24;
            adxm_save_tprm.prio_lock = 1;
            adxm_save_tprm.prio_safe = 8;
            adxm_save_tprm.prio_usrvsync = 15;
            adxm_save_tprm.prio_vsync = 16;
            adxm_save_tprm.prio_fs = 18;
            adxm_save_tprm.prio_mwidle = 25;
            adxm_save_tprm.prio_usridle = 26;
            adxm_save_tprm.stack_usrvsync = NULL;
            adxm_save_tprm.stksize_usrvsync = 0;
            adxm_save_tprm.stack_usridle = NULL;
            adxm_save_tprm.stksize_usridle = 0;
        } else {
            adxm_save_tprm.prio_main = tprm->prio_main;
            adxm_save_tprm.prio_lock = tprm->prio_lock;
            adxm_save_tprm.prio_safe = tprm->prio_safe;
            adxm_save_tprm.prio_usrvsync = tprm->prio_usrvsync;
            adxm_save_tprm.prio_vsync = tprm->prio_vsync;
            adxm_save_tprm.prio_fs = tprm->prio_fs;
            adxm_save_tprm.prio_mwidle = tprm->prio_mwidle;
            adxm_save_tprm.prio_usridle = tprm->prio_usridle;
            adxm_save_tprm.stack_usrvsync = tprm->stack_usrvsync;
            adxm_save_tprm.stksize_usrvsync = tprm->stksize_usrvsync;
            adxm_save_tprm.stack_usridle = tprm->stack_usridle;
            adxm_save_tprm.stksize_usridle = tprm->stksize_usridle;
        }
        adxm_id_main = GetThreadId();
        ReferThreadStatus(adxm_id_main, &tp);
        adxm_main_prio_def = tp.currentPriority;
        adxm_SetupSafeThrd();
        adxm_SetupUsrVsyncThrd(adxm_save_tprm.stack_usrvsync, adxm_save_tprm.stksize_usrvsync);
        adxm_SetupVsyncThrd();
        adxm_SetupFsThrd();
        adxm_SetupMwIdleThrd();
        adxm_SetupUsrIdleThrd(adxm_save_tprm.stack_usridle, adxm_save_tprm.stksize_usridle);
        ChangeThreadPriority(adxm_id_main, adxm_save_tprm.prio_main);
        SVM_SetCbBdr(SVM_SVTYPE_MWIDLE, adxm_goto_mwidle_border, NULL);
        SVM_SetCbBdr(SVM_SVTYPE_USRIDLE, adxm_goto_usridle_border, NULL);
        adxm_init_ex = 1;
    }
    adxm_init_level++;
}

void ADXM_ShutdownThrdEx(void)
{
    if (--adxm_init_level != 0) {
        return;
    }
    adxm_ShutdownPreProcedure();
    adxm_ShutdownUsrIdleThrd();
    adxm_ShutdownMwIdleThrd();
    adxm_ShutdownFsThrd();
    adxm_ShutdownVsyncThrd();
    adxm_ShutdownUsrVsyncThrd();
    adxm_ShutdownSafeThrd();
    ChangeThreadPriority(adxm_id_main, adxm_main_prio_def);
    SVM_SetCbLock(NULL, NULL);
    SVM_SetCbUnlock(NULL, NULL);
    adxm_init_ex = 0;
    SVM_Finish();
}

void ADXM_SetCbUsrVsync(SVM_SVRFN func, void *obj)
{
    SVM_SetCbSvrId(SVM_SVTYPE_USRVSYNC, 0, func, obj);
}

void ADXM_SetCbUsrIdle(SVM_SVRFN func, void *obj)
{
    SVM_SetCbSvrId(SVM_SVTYPE_USRIDLE, 0, func, obj);
}

void ADXM_GotoUsrIdleBdr(void)
{
    SVM_GotoSvrBorder(SVM_SVTYPE_USRIDLE);
}
