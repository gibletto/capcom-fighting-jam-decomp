/* CRI DVCI: the DVD device's interface to CVFS. A file is found in the file list cache or else by
   sceCdLayerSearchFile, and read by sector through an SRD made for each request. */
#include "cri_cvfs.h"
#include "cri_dvci.h"
#include "cri_srd.h"
#include "eekernel.h"
#include "libcdvd.h"
#include "stddef.h"
#include "cri_svm.h"
#include "string.h"

#define DVCI_IMAGE_SCT 0x7FFFFFFF /* the "DVD-ROM" image's size in sectors: all of the disc */

Char8 *volatile dvg_ci_build = "\nDVCI/PS2EE Ver.2.64 Build:Sep 18 2003 10:00:10\n";
CVFS_ERRFN dvg_ci_err_func = NULL;
void *dvg_ci_err_obj = NULL;
Sint32 dvg_ci_dvd_layer = 0;
Sint32 dvci_execserver_enter_flg = 0;
CVFS_DEVIF dvg_ci_vtbl = {
    dvCiExecServer,
    dvCiEntryErrFunc,
    dvCiGetFileSize,
    NULL,
    (void *(*)(Char8 *, void *, Sint32))dvCiOpen,
    (void (*)(void *))dvCiClose,
    (Sint32 (*)(void *, Sint32, Sint32))dvCiSeek,
    (Sint32 (*)(void *))dvCiTell,
    (Sint32 (*)(void *, Sint32, void *))dvCiReqRd,
    NULL,
    (void (*)(void *))dvCiStopTr,
    (Sint32 (*)(void *))dvCiGetStat,
    (Sint32 (*)(void *))dvCiGetSctLen,
    NULL,
    (Sint32 (*)(void *))dvCiGetNumTr,
    NULL,
    dvCiIsExistFile,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    dvCiOptFn1,
    NULL,
};
DVCI_OBJ dvg_ci_obj[DVCI_MAX_OBJ] = {0};
Char8 dvg_ci_fname[DVCI_FNAME_MAX] = {0};

CVFS_DEVIF *dvCiGetInterface(void)
{
    dvg_ci_build;
    dvCiSetRootDir(NULL);
    return &dvg_ci_vtbl;
}

void dvci_call_errfn(void *obj, Char8 *msg)
{
    if (dvg_ci_err_func != NULL) {
        dvg_ci_err_func(dvg_ci_err_obj, msg, obj);
    }
}

Sint32 dvCiCdSearchFile(sceCdlFILE *fp, Char8 *fname)
{
    Sint32 ret;

    SRD_SetHistory(0x8000);
    ret = sceCdLayerSearchFile(fp, fname, dvg_ci_dvd_layer);
    SRD_SetHistory(0x8001);
    return ret;
}

Sint32 dvci_is_exec_hn(void)
{
    Sint32 i;

    for (i = 0; i < DVCI_MAX_OBJ; i++) {
        if (dvg_ci_obj[i].used == 1 && dvg_ci_obj[i].stat == CVFS_STAT_EXEC) {
            return 1;
        }
    }
    return 0;
}

/* ends the handle's request once its SRD has */
void dvCiExecHndl(DVCI dvci)
{
    if (dvci->srd == NULL) {
        return;
    }
    SVM_LockVar();
    switch (SRD_GetStat(dvci->srd)) {
    case SRD_STAT_ERR:
        dvci->stat = CVFS_STAT_ERR;
        SRD_Destroy(dvci->srd);
        dvci->srd = NULL;
        break;
    case SRD_STAT_COMPLETE:
        dvci->trsct = dvci->rqsct;
        dvci->skpos += dvci->trsct;
        dvci->stat = CVFS_STAT_COMPLETE;
        SRD_Destroy(dvci->srd);
        dvci->srd = NULL;
        break;
    case SRD_STAT_STOP:
        dvci->stat = CVFS_STAT_STOP;
        SRD_Destroy(dvci->srd);
        dvci->srd = NULL;
        break;
    case SRD_STAT_REQ:
    case SRD_STAT_EXEC:
        break;
    }
    SVM_UnlockVar();
}

void dvCiExecServer(void)
{
    Sint32 i;

    if (SVM_TestAndSet(&dvci_execserver_enter_flg) == 0) {
        return;
    }
    for (i = 0; i < DVCI_MAX_OBJ; i++) {
        if (dvg_ci_obj[i].used == 1) {
            dvCiExecHndl(&dvg_ci_obj[i]);
        }
    }
    dvci_execserver_enter_flg = 0;
}

void dvCiEntryErrFunc(CVFS_ERRFN func, void *obj)
{
    dvg_ci_err_func = func;
    dvg_ci_err_obj = obj;
}

/* to capitals, '/' to '\' */
void dvci_to_large_to_yen(Char8 *str)
{
    Uint32 i;
    Uint32 len;

    len = strlen(str);
    for (i = 0; i < len; i++) {
        if (str[i] == '/') {
            str[i] = '\\';
        }
        if (str[i] >= 'a' && str[i] <= 'z') {
            str[i] -= 'a' - 'A';
        }
    }
}

Sint32 dvCiIsExistFile(Char8 *fname)
{
    sceCdlFILE fp;

    if (fname == NULL) {
        return 0;
    }
    dvci_get_fstate(fname, &fp);
    if (fp.size == 0) {
        dvci_conv_fname(fname, dvg_ci_fname);
        SRD_SetHistory(0x8100);
        sceCdSync(0);
        SRD_SetHistory(0x8101);
        if (dvCiCdSearchFile(&fp, dvg_ci_fname) == 0) {
            return 0;
        }
    }
    return 1;
}

Sint32 dvCiGetFileSize(Char8 *fname)
{
    sceCdlFILE fp;

    if (fname == NULL) {
        dvci_call_errfn(NULL, "E0092901:fname is null.(dvCiGetFileSize)");
        return 0;
    }
    dvci_get_fstate(fname, &fp);
    if (fp.size == 0) {
        dvci_conv_fname(fname, dvg_ci_fname);
        SRD_SetHistory(0x8200);
        sceCdSync(0);
        SRD_SetHistory(0x8201);
        if (dvCiCdSearchFile(&fp, dvg_ci_fname) == 0) {
            if (dvg_ci_dbg_out_lv != DVCI_DBG_OUT_NONE) {
                scePrintf("DVCI: sceCdSearchFile failed. \"%s\"\n", dvg_ci_fname);
            }
            dvci_call_errfn(NULL, "E0092902:can't find file.(dvCiGetFileSize)");
            return 0;
        }
    }
    return fp.size;
}

/* the last free handle */
DVCI dvci_alloc(void)
{
    DVCI dvci = NULL;
    Sint32 i;

    for (i = 0; i < DVCI_MAX_OBJ; i++) {
        if (dvg_ci_obj[i].used == 0) {
            dvci = &dvg_ci_obj[i];
        }
    }
    return dvci;
}

void dvci_free(DVCI dvci)
{
    memset(dvci, 0, sizeof(DVCI_OBJ));
}

/* opens fname for reading (rw 0); "DVD-ROM" opens the whole disc */
DVCI dvCiOpen(Char8 *fname, void *dir, Sint32 rw)
{
    DVCI dvci;
    Sint32 image;

    if (fname == NULL) {
        dvci_call_errfn(NULL, "E0092908:fname is null.(dvCiOpen)");
        return NULL;
    }
    if (rw != 0) {
        dvci_call_errfn(NULL, "E0092909:rw is illigal.(dvCiOpen)");
        return NULL;
    }
    dvci = dvci_alloc();
    if (dvci == NULL) {
        dvci_call_errfn(NULL, "E0092910:not enough handle resource.(dvCiOpen)");
        return NULL;
    }
    image = dvci_get_fstate(fname, &dvci->fdf);
    if (dvci->fdf.size == 0) {
        dvci_conv_fname(fname, dvg_ci_fname);
        if (dvg_ci_dbg_out_lv != DVCI_DBG_OUT_NONE) {
            scePrintf("DVCI: File cache was not hit. \"%s\"\n", dvg_ci_fname);
        }
        SRD_SetHistory(0x8300);
        sceCdSync(0);
        SRD_SetHistory(0x8301);
        if (dvCiCdSearchFile(&dvci->fdf, dvg_ci_fname) == 0) {
            dvci_call_errfn(NULL, "E0092911:sceCdSearchFile fail.(dvCiOpen)");
            dvci_free(dvci);
            return NULL;
        }
        dvci->fcache = 0;
    } else {
        dvci->fcache = 1;
    }
    dvci->fsctsize = (dvci->fdf.size + DVCI_SCT_LEN - 1) / DVCI_SCT_LEN;
    dvci->used = 1;
    dvci->fsize = dvci->fdf.size;
    dvci->skpos = 0;
    dvci->rdadr = NULL;
    dvci->rqsct = 0;
    dvci->trsct = 0;
    dvci->stat = CVFS_STAT_STOP;
    dvci->srd = NULL;
    if (image == 1) {
        dvci->fsctsize = DVCI_IMAGE_SCT;
    }
    return dvci;
}

void dvCiClose(DVCI dvci)
{
    if (dvci == NULL) {
        return;
    }
    if (dvci->stat != CVFS_STAT_STOP && dvci->stat != CVFS_STAT_COMPLETE) {
        dvCiStopTr(dvci);
    }
    dvci->used = 0;
    dvci_free(dvci);
}

/* in sectors, kept within the file */
Sint32 dvCiSeek(DVCI dvci, Sint32 ofst, Sint32 whence)
{
    if (dvci == NULL) {
        dvci_call_errfn(NULL, "E0092912:handl is null.");
        return 0;
    }
    if (whence == CVFS_SEEK_SET) {
        dvci->skpos = ofst;
    } else if (whence == CVFS_SEEK_END) {
        dvci->skpos = dvci->fsctsize + ofst;
    } else if (whence == CVFS_SEEK_CUR) {
        dvci->skpos += ofst;
    }
    dvci->trsct = 0;
    dvci->skpos = (dvci->skpos < dvci->fsctsize) ? dvci->skpos : dvci->fsctsize;
    dvci->skpos = (dvci->skpos < 0) ? 0 : dvci->skpos;
    return dvci->skpos;
}

Sint32 dvCiTell(DVCI dvci)
{
    if (dvci == NULL) {
        dvci_call_errfn(NULL, "E0092912:handl is null.");
        return 0;
    }
    return dvci->skpos;
}

/* starts reading nsct sectors into buf (fewer at the end of the file); with dvg_ci_rdmode
   DVCI_RDMODE_SYNC it waits for them. Returns the sectors requested. */
Sint32 dvCiReqRd(DVCI dvci, Sint32 nsct, void *buf)
{
    if (dvci == NULL) {
        dvci_call_errfn(NULL, "E0092912:handl is null.");
        return 0;
    }
    if (nsct < 0) {
        dvci_call_errfn(dvci, "E0092913:nsct < 0.(dvCiReqRd)");
        return 0;
    }
    if (buf == NULL) {
        dvci_call_errfn(dvci, "E0092914:buf is null.(dvCiReqRd)");
        return 0;
    }
    if (dvci->stat == CVFS_STAT_EXEC) {
        return 0;
    }
    if (nsct == 0) {
        dvci->stat = CVFS_STAT_COMPLETE;
        return 0;
    }
    dvci->srd = SRD_Create();
    if (dvci->srd == NULL) {
        return 0;
    }
    dvci->rmode.trycount = dvg_ci_cdrmode.trycount;
    dvci->rmode.spindlctrl = dvg_ci_cdrmode.spindlctrl;
    dvci->rmode.datapattern = dvg_ci_cdrmode.datapattern;
    dvci->rdadr = buf;
    dvci->rqsct = (nsct < dvci->fsctsize - dvci->skpos) ? nsct : dvci->fsctsize - dvci->skpos;
    InvalidDCache(buf, (Uint8 *)buf + dvci->rqsct * DVCI_SCT_LEN - 1);
    if (SRD_ReqRdDvd(dvci->srd, dvci->fdf.lsn + dvci->skpos, dvci->rqsct, dvci->rdadr, &dvci->rmode) == 0) {
        SRD_Destroy(dvci->srd);
        return 0;
    }
    if (dvg_ci_rdmode == DVCI_RDMODE_SYNC) {
        sceCdSync(0);
        SRD_WaitForExecServer();
        SRD_ExecServer();
        SRD_WaitComplete(dvci->srd);
        SRD_Destroy(dvci->srd);
        dvci->srd = NULL;
        dvci->trsct = nsct;
        dvci->stat = CVFS_STAT_COMPLETE;
        dvci->skpos += dvci->rqsct;
    } else {
        dvci->stat = CVFS_STAT_EXEC;
    }
    return dvci->rqsct;
}

/* breaks the handle's read and waits for its SRD to stop */
void dvCiStopTr(DVCI dvci)
{
    Sint32 cnt = 0;

    if (dvci == NULL) {
        dvci_call_errfn(NULL, "E0092912:handl is null.");
        return;
    }
    if (dvci->stat != CVFS_STAT_STOP && dvci->stat != CVFS_STAT_COMPLETE) {
        if (dvci->srd != NULL) {
            SRD_Break(dvci->srd);
        }
        while (1) {
            SRD_ExecServer();
            dvCiExecServer();
            dvCiGetStat(dvci);
            if (dvci->stat != CVFS_STAT_EXEC) {
                break;
            }
            cnt++;
            if (cnt > DVCI_STOPTR_TIMEOUT) {
                if (dvg_ci_dbg_out_lv != DVCI_DBG_OUT_NONE) {
                    scePrintf("DVCI: dvCiStopTr timeout. (10sec)\r\n");
                }
                break;
            }
        }
        dvci->stat = CVFS_STAT_STOP;
        dvci->trsct = 0;
    }
}

Sint32 dvCiGetStat(DVCI dvci)
{
    if (dvci == NULL) {
        dvci_call_errfn(NULL, "E0092912:handl is null.");
        return CVFS_STAT_STOP;
    }
    return dvci->stat;
}

Sint32 dvCiGetSctLen(DVCI dvci)
{
    return DVCI_SCT_LEN;
}

/* the bytes the last request read */
Sint32 dvCiGetNumTr(DVCI dvci)
{
    if (dvci == NULL) {
        dvci_call_errfn(NULL, "E0092912:handl is null.");
        return 0;
    }
    if (dvci->stat == CVFS_STAT_COMPLETE) {
        return dvci->trsct * DVCI_SCT_LEN;
    }
    return 0;
}

void dvCiSetOutputDebugLevel(Sint32 lv)
{
    dvg_ci_dbg_out_lv = lv;
}

Sint32 dvCiGetOutputDebugLevel(void)
{
    return dvg_ci_dbg_out_lv;
}

/* the layer sceCdLayerSearchFile searches: 0 or 1 */
void dvCiSetDvdLayer(Sint32 layer)
{
    dvg_ci_dvd_layer = layer;
    if (layer < 0 || layer > 1) {
        dvg_ci_dvd_layer = 0;
    }
}

Sint32 dvCiGetDvdLayer(void)
{
    return dvg_ci_dvd_layer;
}

Sint32 dvci_getfilesize32(Char8 *fname)
{
    sceCdlFILE fp;

    dvci_get_fstate(fname, &fp);
    if (fp.size == 0) {
        dvci_conv_fname(fname, dvg_ci_fname);
        SRD_SetHistory(0x8400);
        sceCdSync(0);
        SRD_SetHistory(0x8401);
        if (dvCiCdSearchFile(&fp, dvg_ci_fname) == 0) {
            if (dvg_ci_dbg_out_lv != DVCI_DBG_OUT_NONE) {
                scePrintf("DVCI: sceCdSearchFile failed. \"%s\"\n", dvg_ci_fname);
            }
            return 0;
        }
    }
    return fp.size;
}

/* the 64-bit byte counts' halves for CVFS's 64-bit calls; files on the disc fit in 32 bits */
Sint32 dvci_getnumtr_upper(DVCI dvci)
{
    return ((Sint64)dvci->trsct * DVCI_SCT_LEN) >> 32;
}

Sint32 dvci_getnumtr_lower(DVCI dvci)
{
    return (Sint64)dvci->trsct * DVCI_SCT_LEN & 0xFFFFFFFF;
}

Sint32 dvci_filesize_upper(Char8 *fname)
{
    return 0;
}

Sint32 dvci_filesize_lower(Char8 *fname)
{
    return dvci_getfilesize32(fname);
}

Sint32 dvCiOptFn1(void *obj, Sint32 cmd, void *arg1, void *arg2)
{
    Sint32 ret = 0;

    if (obj == NULL) {
        return 0;
    }
    switch (cmd) {
    case CVFS_OPT_NUMTR64_HI:
        ret = dvci_getnumtr_upper(obj);
        break;
    case CVFS_OPT_NUMTR64_LO:
        ret = dvci_getnumtr_lower(obj);
        break;
    case CVFS_OPT_FSIZE64_HI:
        ret = dvci_filesize_upper(obj);
        break;
    case CVFS_OPT_FSIZE64_LO:
        ret = dvci_filesize_lower(obj);
        break;
    case CVFS_OPT_FSIZEEX64_HI:
        ret = dvci_filesize_upper(obj);
        break;
    case CVFS_OPT_FSIZEEX64_LO:
        ret = dvci_filesize_lower(obj);
        break;
    case CVFS_OPT_FSYS64INFO:
        ret = 1;
        break;
    }
    return ret;
}
