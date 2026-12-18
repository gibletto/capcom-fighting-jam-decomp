/* CRI SVM: the server manager. Each kind of server has SVM_SVR_MAX slots for functions, run in turn when the
   game calls that kind's SVM_ExecSvr routine. The locks go through the callbacks the platform library sets. */
#include "cri_svm.h"
#include "stdarg.h"
#include "stddef.h"
#include "stdio.h"
#include "string.h"

/* who holds the lock */
#define SVM_LOCK_TYPE_NONE 0
#define SVM_LOCK_TYPE_SVR 1
#define SVM_LOCK_TYPE_VAR 2
#define SVM_LOCK_TYPE_SYNC 3
#define SVM_LOCK_TYPE_RSC 4
#define SVM_LOCK_TYPE_THRD 5
#define SVM_LOCK_TYPE_ETC 1000

#define SVM_ERRMSG_SIZE 128

typedef struct {
    SVM_SVRFN func;
    void *obj;
} SVM_SVR;

typedef struct {
    SVM_CBFN func;
    void *obj;
} SVM_CB;

typedef struct {
    SVM_ERRFN func;
    void *obj;
} SVM_ERRCB;

Char8 *svm_build = "\nSVM/PS2EE Ver.1.51 Build:Sep 18 2003 09:59:52\n";
volatile Sint32 svm_init_level = 0;
volatile Sint32 svm_lock_level = 0;
volatile Sint32 svm_locking_type = SVM_LOCK_TYPE_NONE;
volatile Sint32 svm_exec_cnt[SVM_SVTYPE_MAX] = { 0 };
Sint32 svm_svr_exec_flag[SVM_SVTYPE_MAX] = { 0 };
Char8 svmerr_msg[SVM_ERRMSG_SIZE] = { 0 };

static SVM_SVR svm_svr_ftbl[SVM_SVTYPE_MAX][SVM_SVR_MAX];
static SVM_CB svm_goto_border_func[SVM_SVTYPE_MAX];
static SVM_CB svm_lock_func;
static SVM_CB svm_unlock_func;
static SVM_ERRCB svm_err_func;
static SVM_TASFN svm_tas_func;

void svm_lock(Sint32 type)
{
    if (svm_lock_func.func != NULL) {
        svm_lock_func.func(svm_lock_func.obj);
        if (svm_lock_level == 0) {
            svm_locking_type = type;
        }
        svm_lock_level++;
    }
}

void svm_unlock(Sint32 type)
{
    if (svm_unlock_func.func != NULL) {
        svm_lock_level--;
        if (svm_lock_level == 0) {
            if (svm_locking_type != type) {
                SVM_CallErr("2103102:SVM:svm_unlock:lock type miss match.(type org=%d, type now=%d)",
                            svm_locking_type, type);
            }
            svm_locking_type = SVM_LOCK_TYPE_NONE;
        }
        svm_unlock_func.func(svm_unlock_func.obj);
    }
}

void SVM_Lock(void)
{
    svm_lock(SVM_LOCK_TYPE_SVR);
}

void SVM_Unlock(void)
{
    svm_unlock(SVM_LOCK_TYPE_SVR);
}

void SVM_LockVar(void)
{
    svm_lock(SVM_LOCK_TYPE_VAR);
}

void SVM_LockSync(void)
{
    svm_lock(SVM_LOCK_TYPE_SYNC);
}

void SVM_LockRsc(void)
{
    svm_lock(SVM_LOCK_TYPE_RSC);
}

void SVM_LockThrd(void)
{
    svm_lock(SVM_LOCK_TYPE_THRD);
}

void SVM_LockEtc(void)
{
    svm_lock(SVM_LOCK_TYPE_ETC);
}

void SVM_UnlockVar(void)
{
    svm_unlock(SVM_LOCK_TYPE_VAR);
}

void SVM_UnlockSync(void)
{
    svm_unlock(SVM_LOCK_TYPE_SYNC);
}

void SVM_UnlockRsc(void)
{
    svm_unlock(SVM_LOCK_TYPE_RSC);
}

void SVM_UnlockThrd(void)
{
    svm_unlock(SVM_LOCK_TYPE_THRD);
}

void SVM_UnlockEtc(void)
{
    svm_unlock(SVM_LOCK_TYPE_ETC);
}

Sint32 SVM_GetLockType(void)
{
    return svm_locking_type;
}

void SVM_CallErr(const Char8 *fmt, ...)
{
    va_list ap;

    memset(svmerr_msg, 0, sizeof(svmerr_msg));
    va_start(ap, fmt);
    vsprintf(svmerr_msg, fmt, ap);
    va_end(ap);
    if (svm_err_func.func != NULL) {
        svm_err_func.func(svm_err_func.obj, svmerr_msg);
    }
}

void SVM_CallErr1(const Char8 *msg)
{
    strncpy(svmerr_msg, msg, SVM_ERRMSG_SIZE - 1);
    if (svm_err_func.func != NULL) {
        svm_err_func.func(svm_err_func.obj, svmerr_msg);
    }
}

void SVM_CallErr2(const Char8 *msg1, const Char8 *msg2)
{
    strncpy(svmerr_msg, msg1, SVM_ERRMSG_SIZE - 1);
    strncat(svmerr_msg, msg2, SVM_ERRMSG_SIZE - 1);
    if (svm_err_func.func != NULL) {
        svm_err_func.func(svm_err_func.obj, svmerr_msg);
    }
}

/* val in decimal, in at most len - 1 characters. As shipped it writes the digits (as values, not characters) into
   str and then copies the empty buf over them, so str comes back empty. */
void SVM_ItoA(long val, Char8 *str, long len)
{
    static Char8 buf[32];
    long i;
    long n;

    for (i = 0; i < 32; i++) {
        str[i] = val % 10;
        val /= 10;
        if (val == 0) {
            str[i] = '\0';
            break;
        }
    }
    n = strlen(buf);
    if (n >= len - 1) {
        n = len - 1;
    }
    for (i = 0; i < n; i++) {
        str[i] = buf[n - 1 - i];
    }
    str[i] = '\0';
}

/* val1 and val2, a space apart; the second gets sizeof (Char8 *) less the string's length */
void SVM_ItoA2(long val1, long val2, Char8 *str, long len)
{
    SVM_ItoA(val1, str, len);
    strncat(str, " ", len - (strlen(str) + 1));
    SVM_ItoA(val2, str + strlen(str), sizeof(str) - strlen(str));
}

Sint32 SVM_SetCbSvr(Sint32 svtype, SVM_SVRFN func, void *obj)
{
    SVM_SVR *svr;
    Sint32 i;

    SVM_Lock();
    for (i = 0; i < SVM_SVR_MAX; i++) {
        svr = &svm_svr_ftbl[svtype][i];
        if (svr->func == NULL) {
            svr->func = func;
            svr->obj = obj;
            break;
        }
    }
    if (i == SVM_SVR_MAX) {
        SVM_CallErr1("1051001:SVM_SetCbSvr:too many server function");
    }
    SVM_Unlock();
    if (i == SVM_SVR_MAX) {
        return -1;
    }
    return i;
}

void SVM_DelCbSvr(Sint32 svtype, Sint32 id)
{
    if (id < 0 || id >= SVM_SVR_MAX) {
        SVM_CallErr1("1051002:SVM_DelCbSvr:illegal id");
    }
    SVM_Lock();
    svm_svr_ftbl[svtype][id].func = NULL;
    svm_svr_ftbl[svtype][id].obj = NULL;
    SVM_Unlock();
}

void SVM_SetCbSvrId(Sint32 svtype, Sint32 id, SVM_SVRFN func, void *obj)
{
    SVM_SVR *svr;

    if (id < 0 || id >= SVM_SVR_MAX) {
        SVM_CallErr1("1071201:SVM_SetCbSvrId:illegal id");
    }
    if (svtype < 0 || id >= SVM_SVTYPE_MAX) { /* sic: id, not svtype */
        SVM_CallErr1("1071202:SVM_SetCbSvrId:illegal svtype");
    }
    SVM_Lock();
    svr = &svm_svr_ftbl[svtype][id];
    if (svr->func != NULL) {
        SVM_CallErr1("2100801:SVM_SetCbSvrId:over write callback function.");
    }
    svr->func = func;
    svr->obj = obj;
    SVM_Unlock();
}

void SVM_SetCbBdr(Sint32 svtype, SVM_CBFN func, void *obj)
{
    SVM_Lock();
    svm_goto_border_func[svtype].func = func;
    svm_goto_border_func[svtype].obj = obj;
    SVM_Unlock();
}

void SVM_GotoSvrBorder(Sint32 svtype)
{
    if (svm_goto_border_func[svtype].func != NULL) {
        svm_goto_border_func[svtype].func(svm_goto_border_func[svtype].obj);
    }
}

void SVM_SetCbErr(SVM_ERRFN func, void *obj)
{
    SVM_Lock();
    svm_err_func.func = func;
    svm_err_func.obj = obj;
    SVM_Unlock();
}

void SVM_SetCbLock(SVM_CBFN func, void *obj)
{
    svm_lock_func.func = func;
    svm_lock_func.obj = obj;
}

void SVM_SetCbUnlock(SVM_CBFN func, void *obj)
{
    svm_unlock_func.func = func;
    svm_unlock_func.obj = obj;
}

Sint32 SVM_ExecSvrFunc(Sint32 svtype)
{
    Sint32 i;
    Sint32 rv;

    rv = 0;
    for (i = 0; i < SVM_SVR_MAX; i++) {
        if (svm_svr_ftbl[svtype][i].func != NULL) {
            svm_svr_exec_flag[svtype] = 1;
            rv |= svm_svr_ftbl[svtype][i].func(svm_svr_ftbl[svtype][i].obj);
            svm_svr_exec_flag[svtype] = 0;
        }
    }
    svm_exec_cnt[svtype]++;
    return rv;
}

Sint32 SVM_ExecSvrFuncId(Sint32 svtype, Sint32 id)
{
    SVM_SVR *svr;
    Sint32 rv;

    rv = 0;
    if (id < 0 || id >= SVM_SVR_MAX) {
        SVM_CallErr1("1071301:SVM_ExecSvrFuncId:illegal id");
    }
    if (svtype < 0 || id >= SVM_SVTYPE_MAX) { /* sic: id, not svtype */
        SVM_CallErr1("1071302:SVM_ExecSvrFuncId:illegal svtype");
    }
    svr = &svm_svr_ftbl[svtype][id];
    if (svr->func != NULL) {
        rv = svr->func(svr->obj);
    }
    return rv;
}

Sint32 SVM_ExecSvrVint(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_VINT);
}

Sint32 SVM_ExecSvrUsrVsync(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_USRVSYNC);
}

Sint32 SVM_ExecSvrVsync(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_VSYNC);
}

Sint32 SVM_ExecSvrUhigh(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_UHIGH);
}

Sint32 SVM_ExecSvrFs(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_FS);
}

Sint32 SVM_ExecSvrMain(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_MAIN);
}

Sint32 SVM_ExecSvrMwIdle(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_MWIDLE);
}

Sint32 SVM_ExecSvrUsrIdle(void)
{
    return SVM_ExecSvrFunc(SVM_SVTYPE_USRIDLE);
}

/* the user idle server's count is out of reach */
Sint32 SVM_GetExecCount(Sint32 svtype)
{
    if (svtype < 0 || svtype >= SVM_SVTYPE_USRIDLE) {
        return 0;
    }
    return svm_exec_cnt[svtype];
}

/* clears the first SVM_SVR_MAX kinds' counts only */
void svm_reset_variable(void)
{
    Sint32 i;

    memset(svm_svr_exec_flag, 0, sizeof(svm_svr_exec_flag));
    memset(&svm_lock_func, 0, sizeof(svm_lock_func));
    memset(&svm_unlock_func, 0, sizeof(svm_unlock_func));
    for (i = 0; i < SVM_SVR_MAX; i++) {
        svm_exec_cnt[i] = 0;
    }
    svm_tas_func = NULL;
}

void SVM_Init(void)
{
    if (svm_init_level == 0) {
        svm_reset_variable();
    }
    svm_init_level++;
}

void SVM_Finish(void)
{
    svm_init_level--;
    if (svm_init_level == 0) {
        svm_reset_variable();
        memset(&svm_err_func, 0, sizeof(svm_err_func));
    }
}

/* sets *flag; TRUE if it wasn't set before */
Sint32 SVM_TestAndSet(volatile Sint32 *flag)
{
    Sint32 rv;

    if (svm_tas_func != NULL) {
        rv = svm_tas_func(flag);
    } else {
        SVM_Lock();
        rv = *flag != 1;
        *flag = 1;
        SVM_Unlock();
    }
    return rv;
}

/* only when none is set; clearing it with NULL therefore does nothing once one is */
Sint32 SVM_SetCbTestAndSet(SVM_TASFN func)
{
    if (svm_tas_func != NULL) {
        return 0;
    }
    svm_tas_func = func;
    return 1;
}

Sint32 SVM_DelCbTestAndSet(void)
{
    return SVM_SetCbTestAndSet(NULL);
}
