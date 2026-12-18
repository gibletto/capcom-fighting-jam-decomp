/* CRI SRD: the read server under DVCI and HTCI. A request is queued by SRD_ReqRdDvd or SRD_ReqRdHst
   and run by SRD_ExecServer, the DVD's through libcdvd and the host's through SCE_NOWAIT file calls. */
#include "cri_srd.h"
#include "cri_svm.h"
#include "eekernel.h"
#include "sifdev.h"
#include <stddef.h>
#include <string.h>

/* SRD_OBJ's devtype */
#define SRD_DEV_DVD 1
#define SRD_DEV_HST 2

typedef struct _srd_obj {
    Sint8 used;
    Sint8 devtype;
    Sint8 stat;
    Sint8 rsv;
    Sint32 brkflag; /* set by SRD_Break, seen by the server */
    Sint32 lsn;
    Sint32 nsct;
    void *buf;
    sceCdRMode mode;
    void *hstbuf;
    Sint64 nbyte;
    Sint64 sct;
    Sint32 fd;
    Sint32 err;
} SRD_OBJ;

SRD_OBJ srd_obj = {0};
Char8 *volatile srd_build = "\nSRD/PS2EE Ver.2.18a Build:Sep 18 2003 10:00:14\n";
Sint32 srd_enter_fg = 0;
volatile Sint32 srd_dvd_exec_locked = 0;
volatile Sint32 srd_hst_exec_locked = 0;
volatile Sint32 srd_geterror_locked = 0;
volatile Sint32 srd_geterror_call = 1;
volatile Uint32 srd_wait_svr_cnt = 0;
volatile Sint32 srd_debug_geterror = 0;
volatile Sint32 srd_debug_rdbg_cnt = 0;
volatile Sint32 srd_debug_rded_cnt = 0;
volatile Sint32 srd_create_cnt = 0;
volatile Sint32 srd_destroy_cnt = 0;
volatile Sint32 srd_history_pre = 0;
volatile Sint32 srd_history = 0;
Sint32 srd_filesystem64 = 0;
Sint32 srd_host_lock = 0;

static void srd_wait_hst(SRD srd);
static void srd_sw_lock(void);
static void srd_sw_unlock(void);

static void srd_reset_obj(void)
{
    srd_build;
    memset(&srd_obj, 0, sizeof(SRD_OBJ));
}

SRD SRD_Create(void)
{
    SRD srd;
    SRD ret = NULL;

    SVM_LockVar();
    srd = &srd_obj;
    if (srd->used == 0) {
        srd_reset_obj();
        srd->used = 1;
        srd_create_cnt++;
        srd->rsv = -1;
        srd->stat = SRD_STAT_STOP;
        srd->brkflag = 0;
        ret = srd;
    }
    SVM_UnlockVar();
    return ret;
}

void SRD_Destroy(SRD srd)
{
    SVM_LockVar();
    if (srd != &srd_obj) {
        scePrintf("SRD: SRD_Destroy, invalidate srd handle. hn=%0x, srd_obj=%08x\r\n", srd, &srd_obj);
    } else {
        if (srd->stat != SRD_STAT_STOP && srd->stat != SRD_STAT_COMPLETE && srd->stat != SRD_STAT_ERR) {
            scePrintf("SRD: invalid SRD_Destroy.\r\n");
        }
        srd_reset_obj();
        srd_obj.used = 0;
        srd_destroy_cnt++;
    }
    SVM_UnlockVar();
}

Sint32 SRD_ReqRdDvd(SRD srd, Sint32 lsn, Sint32 nsct, void *buf, sceCdRMode *mode)
{
    Sint32 ret = 0;
    Sint32 busy;

    SRD_SetHistory(0x1200);
    busy = sceCdSync(1);
    SRD_SetHistory(0x1201);
    if (busy == 1) {
        return 0;
    }
    SVM_LockVar();
    if (srd->stat == SRD_STAT_STOP || srd->stat == SRD_STAT_COMPLETE || srd->stat == SRD_STAT_ERR) {
        srd->devtype = SRD_DEV_DVD;
        srd->stat = SRD_STAT_REQ;
        srd->lsn = lsn;
        srd->mode = *mode;
        srd->nsct = nsct;
        srd->buf = buf;
        srd->brkflag = 0;
        ret = 1;
    }
    SVM_UnlockVar();
    return ret;
}

Sint32 SRD_ReqRdHst(SRD srd, Sint32 fd, Sint32 sct, Sint64 nbyte, void *buf)
{
    Sint32 ret = 0;

    SVM_LockVar();
    if (srd->stat == SRD_STAT_STOP || srd->stat == SRD_STAT_COMPLETE || srd->stat == SRD_STAT_ERR) {
        srd->devtype = SRD_DEV_HST;
        srd->stat = SRD_STAT_REQ;
        ret = 1;
        srd->fd = fd;
        srd->hstbuf = buf;
        srd->nbyte = nbyte;
        srd->sct = sct;
        srd->brkflag = 0;
    }
    SVM_UnlockVar();
    return ret;
}

Sint32 SRD_GetStat(SRD srd)
{
    return srd->stat;
}

static void srd_wait(void)
{
    Sint32 i;

    for (i = 0; i < 0x4000; i++) {
    }
}

static void srd_wait_dvd(SRD srd)
{
    SRD_SetHistory(0x1300);
    sceCdSync(0);
    SRD_SetHistory(0x1301);
}

static void srd_wait_hst(SRD srd)
{
    Sint32 busy;
    Sint32 ret;
    Sint32 cnt = 0;

    busy = 1;
    while (busy == 1) {
        SRD_SetHistory(0x1100);
        ret = SRD_SceIoctl(srd->fd, SCE_FS_EXECUTING, &busy);
        SRD_SetHistory(0x1101);
        if (ret < 0) {
            srd->stat = SRD_STAT_ERR;
            srd->err = ret;
            break;
        }
        srd_wait();
        cnt++;
        if (cnt > 0x9000) {
            scePrintf("SRD: srd_wait_hst timeout.\r\n");
            break;
        }
    }
}

void SRD_WaitComplete(SRD srd)
{
    Sint16 i;
    Sint8 stat;

    for (i = 0; i < 1000; i++) {
        SVM_Lock();
        if (srd_enter_fg == 1) {
            SVM_Unlock();
            srd_wait();
        } else {
            srd_enter_fg = 1;
            SVM_Unlock();
            break;
        }
    }
    stat = srd->stat;
    if (stat == SRD_STAT_EXEC) {
        if (srd_obj.devtype == SRD_DEV_DVD) {
            srd_wait_dvd(srd);
        }
        if (srd_obj.devtype == SRD_DEV_HST) {
            srd_wait_hst(srd);
        }
        if (srd->stat != SRD_STAT_ERR) {
            srd->stat = SRD_STAT_COMPLETE;
            srd_debug_rded_cnt++;
        }
    }
    srd_enter_fg = 0;
}

void SRD_WaitCompleteVoid(void)
{
    SRD_WaitComplete(&srd_obj);
}

void SRD_Break(SRD srd)
{
    SVM_LockVar();
    if (srd == NULL) {
        scePrintf("SRD: SRD_Break handle is NULL\r\n");
    } else if (srd->brkflag == 1) {
        scePrintf("SRD: Already Break!\r\n");
    } else {
        srd->brkflag = 1;
    }
    SVM_UnlockVar();
}

/* gives 1 on a drive error, kept in err */
static Sint32 srd_check_dvd_error(SRD srd)
{
    Sint32 err;

    if (srd_geterror_call == 0) {
        return 0;
    }
    if (srd->stat != SRD_STAT_EXEC) {
        return 0;
    }
    srd_debug_geterror = 1;
    if (srd_geterror_locked == 1) {
        SVM_LockRsc();
        SRD_SetHistory(0x1400);
        err = sceCdGetError();
        SRD_SetHistory(0x1401);
        SVM_UnlockRsc();
    } else {
        SRD_SetHistory(0x1500);
        err = sceCdGetError();
        SRD_SetHistory(0x1501);
    }
    srd_debug_geterror = 0;
    if (err != SCECdErFAIL && err != SCECdErNO) {
        srd->err = err;
        scePrintf("SRD: Drive Error (sceCdGetError = 0x%x)\r\n", err);
        return 1;
    }
    return 0;
}

static void srd_exec_dvd(SRD srd)
{
    Sint32 ret;
    Sint32 err;

    if (srd->brkflag == 1) {
        switch (srd->stat) {
        case SRD_STAT_EXEC:
            SRD_SetHistory(0x1600);
            ret = sceCdBreak();
            SRD_SetHistory(0x1601);
            if (ret == 0) {
                scePrintf("SRD: sceCdBreak is fail. %d\n", srd_debug_geterror);
            }
            SRD_SetHistory(0x1700);
            sceCdSync(0);
            SRD_SetHistory(0x1701);
            srd->stat = SRD_STAT_STOP;
            srd_debug_rded_cnt++;
            break;
        case SRD_STAT_REQ:
        case SRD_STAT_COMPLETE:
        case SRD_STAT_ERR:
            srd->stat = SRD_STAT_STOP;
            break;
        case SRD_STAT_STOP:
            break;
        }
        srd->brkflag = 0;
    }
    if (srd->stat == SRD_STAT_REQ) {
        SRD_SetHistory(0x1800);
        ret = sceCdRead(srd->lsn, srd->nsct, srd->buf, &srd->mode);
        SRD_SetHistory(0x1801);
        if (ret == 1) {
            srd_debug_rdbg_cnt++;
            srd->stat = SRD_STAT_EXEC;
        } else {
            srd->stat = SRD_STAT_ERR;
            srd->err = -1;
        }
    }
    if (srd->stat == SRD_STAT_EXEC) {
        SRD_SetHistory(0x1900);
        ret = sceCdSync(1);
        SRD_SetHistory(0x1901);
        err = srd_check_dvd_error(srd);
        if (ret == 0) {
            if (err == 1) {
                srd->stat = SRD_STAT_ERR;
            } else {
                srd->stat = SRD_STAT_COMPLETE;
            }
            srd_debug_rded_cnt++;
        }
    }
}

static void srd_exec_hst(SRD srd)
{
    Sint64 ret;
    Sint32 busy;

    if (srd->brkflag == 1) {
        switch (srd->stat) {
        case SRD_STAT_EXEC:
            srd_wait_hst(srd);
            srd->stat = SRD_STAT_STOP;
            srd_debug_rded_cnt++;
        case SRD_STAT_REQ:
        case SRD_STAT_COMPLETE:
        case SRD_STAT_ERR:
            srd->stat = SRD_STAT_STOP;
            break;
        case SRD_STAT_STOP:
            break;
        }
        srd->brkflag = 0;
    }
    if (srd->stat == SRD_STAT_REQ) {
        SRD_SetHistory(0x2000);
        ret = SRD_SceLseek(srd->fd, srd->sct << 11, SCE_SEEK_SET);
        SRD_SetHistory(0x2001);
        if (ret < 0) {
            srd->stat = SRD_STAT_ERR;
            srd->err = ret;
        }
        SRD_SetHistory(0x2100);
        ret = SRD_SceRead(srd->fd, srd->hstbuf, srd->nbyte);
        SRD_SetHistory(0x2101);
        if (ret >= 0) {
            srd->stat = SRD_STAT_EXEC;
            srd_debug_rdbg_cnt++;
        } else {
            srd->stat = SRD_STAT_ERR;
            srd->err = ret;
        }
    }
    if (srd->stat == SRD_STAT_EXEC) {
        SRD_SetHistory(0x2200);
        if (SRD_SceIoctl(srd->fd, SCE_FS_EXECUTING, &busy) < 0) {
            SRD_SetHistory(0x2201);
            srd->stat = SRD_STAT_ERR;
            srd->err = -1;
        } else {
            SRD_SetHistory(0x2202);
            if (busy == 0) {
                srd->stat = SRD_STAT_COMPLETE;
                srd_debug_rded_cnt++;
            }
        }
    }
}

Sint32 SRD_IsExecute(void)
{
    return srd_enter_fg;
}

void SRD_ExecServer(void)
{
    SRD srd = &srd_obj;

    if (SVM_TestAndSet(&srd_enter_fg) == 0) {
        return;
    }
    if (srd->devtype == SRD_DEV_DVD) {
        if (srd_dvd_exec_locked == 1) {
            SVM_LockRsc();
        }
        srd_exec_dvd(srd);
        if (srd_dvd_exec_locked == 1) {
            SVM_UnlockRsc();
        }
    }
    if (srd->devtype == SRD_DEV_HST) {
        if (srd_hst_exec_locked == 1) {
            SVM_LockRsc();
        }
        srd_exec_hst(srd);
        if (srd_hst_exec_locked == 1) {
            SVM_UnlockRsc();
        }
    }
    srd_enter_fg = 0;
}

Sint32 SRD_GetDevTypeNow(void)
{
    return srd_obj.devtype;
}

Sint32 SRD_GetErrCode(void)
{
    return srd_obj.err;
}

void SRD_WaitForExecServer(void)
{
    srd_wait_svr_cnt = 0;
    while (srd_enter_fg == 1) {
        srd_wait_svr_cnt++;
        if (srd_wait_svr_cnt > 0x19640000) {
            scePrintf("SRD: SRD_WaitForExecServer timeout.(10sec)\n");
            break;
        }
    }
}

void SRD_LockedForDvdExec(Sint32 sw)
{
    SRD_WaitForExecServer();
    srd_dvd_exec_locked = (Sint8)sw;
}

void SRD_LockedForHstExec(Sint32 sw)
{
    SRD_WaitForExecServer();
    srd_hst_exec_locked = (Sint8)sw;
}

void SRD_LockedForGetError(Sint32 sw)
{
    SRD_WaitForExecServer();
    srd_geterror_locked = (Sint8)sw;
}

void SRD_CallForGetError(Sint32 sw)
{
    SRD_WaitForExecServer();
    srd_geterror_call = (Sint8)sw;
}

void SRD_SetError(void)
{
    srd_obj.stat = SRD_STAT_ERR;
}

Sint32 SRD_GetReadStatusDvd(void)
{
    Sint32 ret;

    SRD_SetHistory(0x2300);
    ret = sceCdSync(1);
    SRD_SetHistory(0x2301);
    return ret;
}

Sint32 SRD_GetReadStatusHost(void)
{
    SRD srd = &srd_obj;
    Sint32 busy;

    if (srd->stat == SRD_STAT_EXEC) {
        SVM_Lock();
        SRD_SetHistory(0x2400);
        if (SRD_SceIoctl(srd->fd, SCE_FS_EXECUTING, &busy) < 0) {
            SRD_SetHistory(0x2401);
        } else {
            SRD_SetHistory(0x2402);
            if (busy != 0) {
                SVM_Unlock();
                return 1;
            }
        }
        SVM_Unlock();
    }
    return 0;
}

/* 2 while the DVD reads, 1 while the host does */
Sint32 SRD_GetReadStatus(void)
{
    if (srd_obj.devtype == SRD_DEV_DVD) {
        return SRD_GetReadStatusDvd() * 2;
    }
    if (srd_obj.devtype == SRD_DEV_HST) {
        return SRD_GetReadStatusHost();
    }
    return 0;
}

Sint32 SRD_DebugPrint(void)
{
    scePrintf("SRD: SRD Info.\n");
    scePrintf(" srd_enter_fg       = %d\n", srd_enter_fg);
    scePrintf(" srd_debug_geterror = %d\n", srd_debug_geterror);
    scePrintf(" srd_obj.stat       = %d\n", srd_obj.stat);
    if (srd_obj.devtype == SRD_DEV_DVD) {
        scePrintf(" srd_obj.devtype    = DVD\n");
    }
    if (srd_obj.devtype == SRD_DEV_HST) {
        scePrintf(" srd_obj.devtype    = HOST\n");
    }
    scePrintf(" Read Status(DVD=2/HST=1) = %d\n", SRD_GetReadStatus());
    return 0;
}

Sint32 SRD_GetReadEndCount(void)
{
    return srd_debug_rded_cnt;
}

Sint32 SRD_GetReadBeginCount(void)
{
    return srd_debug_rdbg_cnt;
}

void SRD_SetHistory(Sint32 code)
{
    srd_history_pre = srd_history;
    srd_history = code;
}

Sint32 SRD_GetHistory(void)
{
    return srd_history;
}

void SRD_SetFilesystem64(Sint32 sw)
{
    srd_filesystem64 = sw;
    if (sw == 1) {
        scePrintf("SRD: 64bit Host filesystem.\r\n");
    }
}

Sint32 SRD_GetFilesystem64(void)
{
    return srd_filesystem64;
}

void SRD_SetLockHost(Sint32 sw)
{
    srd_hst_exec_locked = (Sint8)sw;
    srd_host_lock = srd_hst_exec_locked;
    if (sw == 1) {
        scePrintf("SRD: Enable HostLock\r\n");
    }
}

Sint32 SRD_GetLockHost(void)
{
    return srd_host_lock;
}

static void srd_sw_lock(void)
{
    if (srd_host_lock == 1) {
        SVM_LockRsc();
    }
}

static void srd_sw_unlock(void)
{
    if (srd_host_lock == 1) {
        SVM_UnlockRsc();
    }
}

/* seeks the DVD unless the server is running; gives sceCdGetError's code if the seek fails */
Sint32 SRD_SetDvdSeekPos(Sint32 pos)
{
    Sint32 err = 0;
    Sint32 ret;

    if (SVM_TestAndSet(&srd_enter_fg) == 0) {
        return 0;
    }
    SRD_SetHistory(0x9600);
    ret = sceCdSeek(pos);
    SRD_SetHistory(0x9601);
    if (ret == 0) {
        err = sceCdGetError();
    }
    srd_enter_fg = 0;
    return err;
}

Sint64 SRD_SceLseek(Sint32 fd, Sint64 ofst, Sint32 whence)
{
    Sint64 ret;

    srd_sw_lock();
    if (srd_filesystem64 == 1) {
        ret = sceLseek64(fd, ofst, whence);
        if (ret < 0) {
            scePrintf("SRD: sceLseek64 error = %d\r\n", ret);
        }
    } else {
        ret = sceLseek(fd, ofst, whence);
        if (ret < 0) {
            scePrintf("SRD: sceLseek error = %d\r\n", ret);
        }
    }
    srd_sw_unlock();
    return ret;
}

Sint32 SRD_SceIoctl(Sint32 fd, Sint32 req, void *arg)
{
    Sint32 ret;

    srd_sw_lock();
    ret = sceIoctl(fd, req, arg);
    if (ret < 0) {
        scePrintf("SRD: sceIoctl error = %d\r\n", ret);
    }
    srd_sw_unlock();
    return ret;
}

Sint32 SRD_SceOpen(Char8 *fname, Sint32 mode)
{
    Sint32 ret;

    srd_sw_lock();
    ret = sceOpen(fname, mode);
    if (ret < 0) {
        scePrintf("SRD: sceOpen error = %d\r\n", ret);
    }
    srd_sw_unlock();
    return ret;
}

Sint32 SRD_SceClose(Sint32 fd)
{
    Sint32 ret;

    srd_sw_lock();
    ret = sceClose(fd);
    if (ret < 0) {
        scePrintf("SRD: sceClose error = %d\r\n", ret);
    }
    srd_sw_unlock();
    return ret;
}

Sint32 SRD_SceRead(Sint32 fd, void *buf, Sint32 nbyte)
{
    Sint32 ret;

    srd_sw_lock();
    ret = sceRead(fd, buf, nbyte);
    if (ret < 0) {
        scePrintf("SRD: sceRead error = %d\r\n", ret);
    }
    srd_sw_unlock();
    return ret;
}
