/* CRI HTCI: the host device's interface to CVFS. A file is found in the file list cache or else opened with
   sceOpen, and read through an SRD made for each request; a file's size is 64-bit. */
#include "cri_cvfs.h"
#include "cri_htci.h"
#include "cri_srd.h"
#include "cri_svm.h"
#include "eekernel.h"
#include "sifdev.h"
#include "stddef.h"
#include "string.h"

#define HTCI_WAIT_CNT 0x2000

Char8 *volatile htci_build = "\nHTCI/PS2EE Ver.2.68 Build:Sep 18 2003 10:00:11\n";
CVFS_ERRFN htg_ci_err_func = NULL;
void *htg_ci_err_obj = NULL;
Sint32 htci_execserver_enter_flg = 0;
CVFS_DEVIF htci_vtbl = {
    htCiExecServer,
    htCiEntryErrFunc,
    htCiGetFileSize,
    NULL,
    (void *(*)(Char8 *, void *, Sint32))htCiOpen,
    (void (*)(void *))htCiClose,
    (Sint32 (*)(void *, Sint32, Sint32))htCiSeek,
    (Sint32 (*)(void *))htCiTell,
    (Sint32 (*)(void *, Sint32, void *))htCiReqRd,
    NULL,
    (void (*)(void *))htCiStopTr,
    (Sint32 (*)(void *))htCiGetStat,
    (Sint32 (*)(void *))htCiGetSctLen,
    NULL,
    (Sint32 (*)(void *))htCiGetNumTr,
    NULL,
    htCiIsExistFile,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    htCiOptFn1,
    NULL,
};
HTCI_OBJ htg_ci_obj[HTCI_MAX_OBJ] = {0};
Char8 htg_ci_fname[HTCI_FNAME_MAX] = {0};

void htCiSetFileSystem64(Sint32 sw)
{
    SRD_SetFilesystem64(sw);
}

Sint32 htCiGetFileSystem64(void)
{
    return SRD_GetFilesystem64();
}

void htCiSetLockHost(Sint32 sw)
{
    SRD_SetLockHost(sw);
}

Sint32 htCiGetLockHost(void)
{
    return SRD_GetLockHost();
}

CVFS_DEVIF *htCiGetInterface(void)
{
    htci_build;
    htCiSetRootDir(NULL);
    htCiSetAccessName(NULL);
    return &htci_vtbl;
}

/* a short busy wait between htCiStopTr's polls */
void htci_wait(void)
{
    Sint32 i;

    for (i = HTCI_WAIT_CNT - 1; i > -1; i -= 32) {
    }
}

void htci_call_errfn(void *obj, Char8 *msg)
{
    if (htg_ci_err_func != NULL) {
        htg_ci_err_func(htg_ci_err_obj, msg, obj);
    }
}

Sint32 htci_is_exec_hn(void)
{
    Sint32 i;

    for (i = 0; i < HTCI_MAX_OBJ; i++) {
        if (htg_ci_obj[i].used == 1 && htg_ci_obj[i].stat == CVFS_STAT_EXEC) {
            return 1;
        }
    }
    return 0;
}

/* whether the handle's SCE_NOWAIT call is still running */
Sint32 htci_is_exec_hn_one(HTCI htci)
{
    Sint32 ret;

    SRD_SetHistory(0x4000);
    ret = SRD_SceIoctl(htci->fd, SCE_FS_EXECUTING, &htci->exec);
    SRD_SetHistory(0x4001);
    if (ret < 0) {
        return 0;
    }
    return htci->exec != 1;
}

/* clears what the request reads past the end of the file */
void htci_zero_padding(HTCI htci)
{
    Uint64 end;
    Sint32 pad;

    end = ((Uint64)htci->skpos + htci->rqsct) * HTCI_SCT_LEN;
    if (htci->fsize < end) {
        pad = end - htci->fsize;
        memset((Uint8 *)htci->rdadr + htci->rqsct * HTCI_SCT_LEN - pad, 0, pad);
    }
}

/* ends the handle's request once its SRD has */
void htCiExecHndl(HTCI htci)
{
    if (htci->srd == NULL) {
        return;
    }
    SVM_LockVar();
    switch (SRD_GetStat(htci->srd)) {
    case SRD_STAT_ERR:
        htci->stat = CVFS_STAT_ERR;
        SRD_Destroy(htci->srd);
        htci->srd = NULL;
        break;
    case SRD_STAT_COMPLETE:
        htci->trsct = htci->rqsct;
        htci->skpos += htci->trsct;
        htci->stat = CVFS_STAT_COMPLETE;
        SRD_Destroy(htci->srd);
        htci->srd = NULL;
        break;
    case SRD_STAT_STOP:
        htci->stat = CVFS_STAT_STOP;
        SRD_Destroy(htci->srd);
        htci->srd = NULL;
        break;
    case SRD_STAT_REQ:
    case SRD_STAT_EXEC:
        break;
    }
    SVM_UnlockVar();
}

void htCiExecServer(void)
{
    Sint32 i;

    if (SVM_TestAndSet(&htci_execserver_enter_flg) == 0) {
        return;
    }
    for (i = 0; i < HTCI_MAX_OBJ; i++) {
        if (htg_ci_obj[i].used == 1) {
            htCiExecHndl(&htg_ci_obj[i]);
        }
    }
    htci_execserver_enter_flg = 0;
}

void htCiEntryErrFunc(CVFS_ERRFN func, void *obj)
{
    htg_ci_err_func = func;
    htg_ci_err_obj = obj;
}

Sint32 htCiIsExistFile(Char8 *fname)
{
    HTCI_FINF finf;
    Sint32 fd;

    if (fname == NULL) {
        return 0;
    }
    htci_get_finf(fname, &finf);
    if (finf.fsize == 0) {
        htci_conv_fname(fname, htg_ci_fname);
        SRD_SetHistory(0x4200);
        fd = SRD_SceOpen(htg_ci_fname, SCE_RDONLY);
        SRD_SetHistory(0x4201);
        if (fd < 0) {
            return 0;
        }
        SRD_SetHistory(0x4300);
        SRD_SceClose(fd);
        SRD_SetHistory(0x4301);
    }
    return 1;
}

Sint32 htCiGetFileSize(Char8 *fname)
{
    return htCiGetFileSize64(fname);
}

Sint64 htCiGetFileSize64(Char8 *fname)
{
    HTCI_FINF finf;
    Sint32 fd;
    Sint64 size;

    if (fname == NULL) {
        htci_call_errfn(NULL, "E0092704:fname is null.(htCiGetFileSize)");
        return 0;
    }
    htci_get_finf(fname, &finf);
    if (finf.fsize == 0) {
        htci_conv_fname(fname, htg_ci_fname);
        SRD_SetHistory(0x4400);
        fd = SRD_SceOpen(htg_ci_fname, SCE_RDONLY);
        SRD_SetHistory(0x4401);
        if (fd < 0) {
            if (htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
                scePrintf("HTCI: sceOpen failed. \"%s\"\n", htg_ci_fname);
            }
            htci_call_errfn(NULL, "E0092705:sceOpen fail.(htCiGetFileSize)");
            return 0;
        }
        if (fd == 0x10004) {
            if (htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
                scePrintf("HTCI: sceOpen failed. IOP Module version is invalid.\n");
            }
            htci_call_errfn(NULL, "E0082101:sceOpen fail.(htCiGetFileSize)");
            return 0;
        }
        if (fd == 0x13) {
            if (htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
                scePrintf("HTCI: sceOpen failed. file desc is insufficient.\n");
            }
            htci_call_errfn(NULL, "E0082101:sceOpen fail.(htCiGetFileSize)");
            return 0;
        }
        SRD_SetHistory(0x4600);
        SRD_SceLseek(fd, 0, SCE_SEEK_SET);
        SRD_SetHistory(0x4601);
        SRD_SetHistory(0x4600);
        size = SRD_SceLseek(fd, 0, SCE_SEEK_END);
        SRD_SetHistory(0x4601);
        if (size < 0) {
            htci_call_errfn(NULL, "E0092706:sceLseek fail.(htCiGetFileSize)");
            SRD_SetHistory(0x4500);
            SRD_SceClose(fd);
            SRD_SetHistory(0x4501);
            return 0;
        }
        SRD_SetHistory(0x5000);
        fd = SRD_SceClose(fd);
        SRD_SetHistory(0x5001);
        if (fd < 0) {
            htci_call_errfn(NULL, "E0092707:sceClose fail.(htCiGetFileSize)");
            return 0;
        }
    } else {
        size = finf.fsize;
    }
    return size;
}

/* the size of the file open as fd, which is left at its start... or 0 */
Sint64 htci_get_fsize_opened(Sint32 fd)
{
    Sint64 size;

    SRD_SetHistory(0x4700);
    size = SRD_SceLseek(fd, 0, SCE_SEEK_SET);
    SRD_SetHistory(0x4701);
    if (size < 0) {
        return 0;
    }
    SRD_SetHistory(0x4800);
    size = SRD_SceLseek(fd, 0, SCE_SEEK_END);
    SRD_SetHistory(0x4801);
    if (size < 0) {
        return 0;
    }
    return size;
}

/* the last free handle */
HTCI htci_alloc(void)
{
    HTCI htci = NULL;
    Sint32 i;

    for (i = 0; i < HTCI_MAX_OBJ; i++) {
        if (htg_ci_obj[i].used == 0) {
            htci = &htg_ci_obj[i];
        }
    }
    return htci;
}

void htci_free(HTCI htci)
{
    memset(htci, 0, sizeof(HTCI_OBJ));
}

/* opens fname for reading (rw 0) with htg_ci_open_mode */
HTCI htCiOpen(Char8 *fname, void *dir, Sint32 rw)
{
    HTCI_FINF finf = {0};
    HTCI htci;

    if (fname == NULL) {
        htci_call_errfn(NULL, "E0092708:fname is null.(htCiOpen)");
        return NULL;
    }
    if (rw != 0) {
        htci_call_errfn(NULL, "E0092709:rw is illigal.(htCiOpen)");
        return NULL;
    }
    htci = htci_alloc();
    if (htci == NULL) {
        htci_call_errfn(NULL, "E0092710:not enough handle resource.(htCiOpen)");
        return NULL;
    }
    htci_get_finf(fname, &finf);
    if (finf.fsize == 0) {
        htci_conv_fname(fname, htg_ci_fname);
        if (htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
            scePrintf("HTCI: File cache was not hit. \"%s\"\n", fname);
        }
        htci->fsize = htCiGetFileSize64(fname);
        if (htci->fsize == 0) {
            return NULL;
        }
        SRD_SetHistory(0x4900);
        htci->fd = SRD_SceOpen(htg_ci_fname, htg_ci_open_mode);
        SRD_SetHistory(0x4901);
        if (htci->fd < 0) {
            htci_call_errfn(NULL, "E0092711:sceOpen fail.(htCiOpen)");
            htci_free(htci);
            return NULL;
        }
        htci->fcache = 0;
    } else {
        htci->fcache = 1;
        htci->fd = finf.fd;
        htci->fsize = finf.fsize;
    }
    htci->skpos = 0;
    htci->rdadr = NULL;
    htci->rqsct = 0;
    htci->fsctsize = (htci->fsize + HTCI_SCT_LEN - 1) / HTCI_SCT_LEN;
    htci->exec = 0;
    htci->stat = CVFS_STAT_STOP;
    htci->used = 1;
    return htci;
}

/* closes the file unless the file list cache keeps it open */
void htCiClose(HTCI htci)
{
    Sint32 ret;

    if (htci == NULL) {
        return;
    }
    if (htci->stat != CVFS_STAT_STOP && htci->stat != CVFS_STAT_COMPLETE) {
        htCiStopTr(htci);
    }
    if (htci->fcache == 0) {
        SRD_SetHistory(0x5000);
        ret = SRD_SceClose(htci->fd);
        SRD_SetHistory(0x5001);
        if (ret < 0 && htg_ci_dbg_out_lv == HTCI_DBG_OUT_ALL) {
            scePrintf("HTCI: Failed sceClose\n");
        }
    }
    htci->used = 0;
    htci_free(htci);
}

/* in sectors, kept within the file */
Sint32 htCiSeek(HTCI htci, Sint32 ofst, Sint32 whence)
{
    if (htci == NULL) {
        htci_call_errfn(NULL, "E0092712:handl is null.");
        return 0;
    }
    if (whence == CVFS_SEEK_SET) {
        htci->skpos = ofst;
    } else if (whence == CVFS_SEEK_END) {
        htci->skpos = htci->fsctsize + ofst;
    } else if (whence == CVFS_SEEK_CUR) {
        htci->skpos += ofst;
    }
    htci->trsct = 0;
    htci->skpos = (htci->skpos < htci->fsctsize) ? htci->skpos : htci->fsctsize;
    htci->skpos = (htci->skpos < 0) ? 0 : htci->skpos;
    return htci->skpos;
}

Sint32 htCiTell(HTCI htci)
{
    if (htci == NULL) {
        htci_call_errfn(NULL, "E0092712:handl is null.");
        return 0;
    }
    return htci->skpos;
}

/* starts reading nsct sectors into buf (no more than the file holds, the rest of the last sector cleared);
   with htg_ci_open_mode SCE_RDONLY it waits for them. Returns the sectors requested. */
Sint32 htCiReqRd(HTCI htci, Sint32 nsct, void *buf)
{
    Uint64 nbyte;

    if (htci == NULL) {
        htci_call_errfn(NULL, "E0092712:handl is null.");
        return 0;
    }
    if (nsct < 0) {
        htci_call_errfn(htci, "E0092713:nsct < 0.(htCiReqRd)");
        return 0;
    }
    if (buf == NULL) {
        htci_call_errfn(htci, "E0092714:buf is null.(htCiReqRd)");
        return 0;
    }
    if (htci_is_exec_hn() == 1) {
        return 0;
    }
    if (htci->stat == CVFS_STAT_EXEC) {
        return 0;
    }
    if (nsct == 0) {
        htci->stat = CVFS_STAT_COMPLETE;
        return 0;
    }
    htci->srd = SRD_Create();
    if (htci->srd == NULL) {
        return 0;
    }
    htci->rdadr = buf;
    htci->rqsct = (nsct < htci->fsctsize - htci->skpos) ? nsct : htci->fsctsize - htci->skpos;
    nbyte = nsct * HTCI_SCT_LEN;
    if (htci->fsize < nbyte) {
        nbyte = htci->fsize;
    }
    htci_zero_padding(htci);
    if (SRD_ReqRdHst(htci->srd, htci->fd, htci->skpos, nbyte, buf) == 0) {
        return 0;
    }
    if (htg_ci_open_mode == SCE_RDONLY) {
        SRD_WaitForExecServer();
        SRD_ExecServer();
        htci->skpos += htci->rqsct;
        SRD_Destroy(htci->srd);
        htci->srd = NULL;
        htci->stat = CVFS_STAT_COMPLETE;
        htci->trsct = htci->rqsct;
    } else {
        htci->stat = CVFS_STAT_EXEC;
        htci->trsct = 0;
    }
    htci->exec = 0;
    return htci->rqsct;
}

/* breaks the handle's read and waits for its SRD to stop */
void htCiStopTr(HTCI htci)
{
    Sint32 cnt = 0;

    if (htci == NULL) {
        htci_call_errfn(NULL, "E0082401:handl is null.");
        return;
    }
    if (htci->stat != CVFS_STAT_STOP && htci->stat != CVFS_STAT_COMPLETE) {
        if (htci->srd != NULL) {
            SRD_Break(htci->srd);
        }
        while (1) {
            SRD_ExecServer();
            htCiExecServer();
            htCiGetStat(htci);
            if (htci->stat != CVFS_STAT_EXEC) {
                break;
            }
            cnt++;
            if (cnt > HTCI_STOPTR_TIMEOUT) {
                if (htg_ci_dbg_out_lv != HTCI_DBG_OUT_NONE) {
                    scePrintf("HTCI: htCiStopTr timeout.\r\n");
                }
                break;
            }
            htci_wait();
        }
        htci->stat = CVFS_STAT_STOP;
        htci->trsct = 0;
    }
}

Sint32 htCiGetStat(HTCI htci)
{
    if (htci == NULL) {
        htci_call_errfn(NULL, "E0092712:handl is null.");
        return CVFS_STAT_STOP;
    }
    return htci->stat;
}

Sint32 htCiGetSctLen(HTCI htci)
{
    return HTCI_SCT_LEN;
}

/* the bytes the last request read */
Sint32 htCiGetNumTr(HTCI htci)
{
    if (htci == NULL) {
        htci_call_errfn(NULL, "E0092712:handl is null.");
        return 0;
    }
    if (htci->stat == CVFS_STAT_COMPLETE) {
        return htci->trsct * HTCI_SCT_LEN;
    }
    return 0;
}

Sint64 htci_get_filesize64(Char8 *fname)
{
    return htCiGetFileSize64(fname);
}

/* the 64-bit byte counts' halves for CVFS's 64-bit calls; a read ends at the end of the file */
Sint32 htci_getnumtr_upper(HTCI htci)
{
    Uint64 n;

    n = (Uint64)htci->trsct * HTCI_SCT_LEN;
    if (htci->fsize < n) {
        n = htci->fsize;
    }
    return (Sint64)n >> 32;
}

Sint32 htci_getnumtr_lower(HTCI htci)
{
    Uint64 n;

    n = (Uint64)htci->trsct * HTCI_SCT_LEN;
    if (htci->fsize < n) {
        n = htci->fsize;
    }
    return n & 0xFFFFFFFF;
}

Sint32 htci_filesize_upper(Char8 *fname)
{
    return htci_get_filesize64(fname) >> 32;
}

Sint32 htci_filesize_lower(Char8 *fname)
{
    return htci_get_filesize64(fname) & 0xFFFFFFFF;
}

Sint32 htCiOptFn1(void *obj, Sint32 cmd, void *arg1, void *arg2)
{
    Sint32 ret = 0;

    if (obj == NULL) {
        return 0;
    }
    switch (cmd) {
    case CVFS_OPT_NUMTR64_HI:
        ret = htci_getnumtr_upper(obj);
        break;
    case CVFS_OPT_NUMTR64_LO:
        ret = htci_getnumtr_lower(obj);
        break;
    case CVFS_OPT_FSIZE64_HI:
        ret = htci_filesize_upper(obj);
        break;
    case CVFS_OPT_FSIZE64_LO:
        ret = htci_filesize_lower(obj);
        break;
    case CVFS_OPT_FSIZEEX64_HI:
        ret = htci_filesize_upper(obj);
        break;
    case CVFS_OPT_FSIZEEX64_LO:
        ret = htci_filesize_lower(obj);
        break;
    case CVFS_OPT_FSYS64INFO:
        ret = 1;
        break;
    }
    return ret;
}
