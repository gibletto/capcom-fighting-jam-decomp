/* CRI CVFS: the device table and the open handles, and the file functions, each of which finds its device (from
   the file name or the handle) and calls the device's own. A name's "DEVICE:" prefix picks the device; without
   one, the default device. */
#include "cri_cvfs.h"
#include "stddef.h"
#include "stdio.h"
#include "string.h"

#define CVFS_MAX_OBJ 40
#define CVFS_MAX_DEV 32
#define CVFS_DEVNAME_LEN 12
#define CVFS_DEFDEV_LEN 9
#define CVFS_DIRNAME_LEN 48 /* cvFsMakeDir's buffers */

typedef struct {
    CVFS_DEVIF *dev;
    Char8 name[CVFS_DEVNAME_LEN];
} CVFS_DEV;

/* the volume commands' argument */
typedef struct {
    void *img;
    Char8 *volname;
    void *arg;
    Sint32 reserved[2];
} CVFS_VOLARG;

Char8 *volatile cvfs_build = "\nCVFS/PS2EE Ver.2.34 Build:Sep 18 2003 10:00:09\n";
static CVFS_ERRFN cvfs_errfn = NULL;
static void *cvfs_errobj = NULL;
Sint32 cvfs_init_cnt = 0;

static CVFS_OBJ cvfs_obj[CVFS_MAX_OBJ];
static CVFS_DEV cvfs_tbl[CVFS_MAX_DEV];
static Char8 cvfs_defdev[CVFS_DEFDEV_LEN];
static Char8 add_dev_tmp[CVFS_FNAME_MAX]; /* addDevName's copy of the name it prefixes */

static CVFS_DEVIF *addDevice(Char8 *devname, CVFS_GETIFFN getif);
static CVFS_DEVIF *getDevice(Char8 *devname);
static void toUpperStr(Char8 *str);
static Sint32 isExistDev(Char8 *devname, Sint32 len);
static CVFS_DEVIF *variousProc(Char8 *devname, Char8 *fname2, Char8 *fname);
static CVFS allocCvFsHn(void);
static void releaseCvFsHn(CVFS cvfs);
static void getDefDev(Char8 *devname);
static Sint32 isNeedDevName(Char8 *devname);
static void addDevName(Char8 *devname, Char8 *fname);

void cvFsCallUsrErrFn(void *obj, Char8 *msg, void *arg)
{
    if (cvfs_errfn != NULL) {
        cvfs_errfn(cvfs_errobj, msg, arg);
    }
}

void cvFsError(Char8 *msg)
{
    cvFsCallUsrErrFn(&cvfs_errobj, msg, NULL);
}

void cvFsInit(void)
{
    Sint32 i;

    cvfs_build;
    if (cvfs_init_cnt == 0) {
        for (i = 0; i < CVFS_MAX_OBJ; i++) {
            cvfs_obj[i].dev = NULL;
            cvfs_obj[i].fd = NULL;
        }
        for (i = 0; i < CVFS_MAX_DEV; i++) {
            cvfs_tbl[i].name[0] = '\0';
        }
        memset(cvfs_defdev, 0, sizeof(cvfs_defdev));
        cvfs_defdev[0] = '\0';
    }
    cvfs_init_cnt++;
}

/* closes what is still open */
void cvFsFinish(void)
{
    Sint32 i;

    cvfs_init_cnt--;
    if (cvfs_init_cnt == 0) {
        for (i = 0; i < CVFS_MAX_OBJ; i++) {
            if (cvfs_obj[i].dev != NULL) {
                cvfs_obj[i].dev->Close(cvfs_obj[i].fd);
            }
            cvfs_obj[i].dev = NULL;
            cvfs_obj[i].fd = NULL;
        }
        for (i = 0; i < CVFS_MAX_DEV; i++) {
            cvfs_tbl[i].name[0] = '\0';
        }
        memset(cvfs_defdev, 0, sizeof(cvfs_defdev));
        cvfs_defdev[0] = '\0';
    }
}

void cvFsAddDev(Char8 *devname, CVFS_GETIFFN getif, void *prm)
{
    CVFS_DEVIF *dev;

    cvfs_build;
    if (devname == NULL) {
        cvFsError("cvFsAddDev #1:illegal device name");
        return;
    }
    if (getif == NULL) {
        cvFsError("cvFsAddDev #2:illegal I/F func name");
        return;
    }
    dev = addDevice(devname, getif);
    if (dev == NULL) {
        cvFsError("cvFsAddDev #3:failed added a device");
        return;
    }
    if (dev->EntryErrFunc != NULL) {
        dev->EntryErrFunc(cvFsCallUsrErrFn, NULL);
    }
}

static CVFS_DEVIF *addDevice(Char8 *devname, CVFS_GETIFFN getif)
{
    CVFS_DEVIF *dev;
    Sint32 i = 0;

    toUpperStr(devname);
    dev = getif();
    if (getDevice(devname) != NULL) {
        return dev;
    }
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].name[0] == '\0') {
            break;
        }
    }
    if (i == CVFS_MAX_DEV) {
        return NULL;
    }
    cvfs_tbl[i].dev = dev;
    memcpy(cvfs_tbl[i].name, devname, strlen(devname) + 1);
    return dev;
}

static CVFS_DEVIF *getDevice(Char8 *devname)
{
    Uint32 i;
    Sint32 len;

    len = strlen(devname);
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(devname, cvfs_tbl[i].name, len) == 0) {
            return cvfs_tbl[i].dev;
        }
    }
    return NULL;
}

static void toUpperStr(Char8 *str)
{
    Uint32 i;
    Uint32 len;

    len = strlen(str);
    for (i = 0; i < len + 1; i++) {
        if (str[i] >= 'a' && str[i] <= 'z') {
            str[i] -= 'a' - 'A';
        }
    }
}

void cvFsDelDev(Char8 *devname)
{
    Uint32 i;
    Sint32 len;

    if (devname == NULL) {
        cvFsError("cvFsDelDev #1:illegal device name");
        return;
    }
    len = strlen(devname);
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(devname, cvfs_tbl[i].name, len) == 0) {
            cvfs_tbl[i].name[0] = '\0';
            return;
        }
    }
}

/* an empty name clears the default */
void cvFsSetDefDev(Char8 *devname)
{
    Sint32 len;

    if (devname == NULL) {
        cvFsError("cvFsSetDefDev #1:illegal device name");
        return;
    }
    len = strlen(devname);
    if (len == 0) {
        cvfs_defdev[0] = '\0';
        return;
    }
    toUpperStr(devname);
    if (isExistDev(devname, len) == 1) {
        memcpy(cvfs_defdev, devname, len + 1);
        return;
    }
    cvFsError("cvFsSetDefDev #2:unknown device name");
}

static Sint32 isExistDev(Char8 *devname, Sint32 len)
{
    Sint32 i;

    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(devname, cvfs_tbl[i].name, len) == 0) {
            return 1;
        }
    }
    return 0;
}

Char8 *cvFsGetDefDev(void)
{
    return cvfs_defdev;
}

/* the device for a split name, falling back on the default device and the whole name */
static CVFS_DEVIF *variousProc(Char8 *devname, Char8 *fname2, Char8 *fname)
{
    CVFS_DEVIF *dev;

    if (devname[0] == '\0') {
        getDefDev(devname);
        if (devname[0] == '\0') {
            return NULL;
        }
    }
    addDevName(devname, fname2);
    dev = getDevice(devname);
    if (dev == NULL) {
        getDefDev(devname);
        dev = getDevice(devname);
        if (dev == NULL) {
            return NULL;
        }
        strcpy(fname2, fname);
    }
    return dev;
}

CVFS cvFsOpen(Char8 *fname, void *dir, Sint32 rw)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 fname2[CVFS_FNAME_MAX];
    CVFS cvfs;
    CVFS_DEVIF *dev;

    if (fname == NULL) {
        cvFsError("cvFsOpen #1:illegal file name");
        return NULL;
    }
    getDevName(devname, fname2, fname);
    if (fname2[0] == '\0') {
        cvFsError("cvFsOpen #1:illegal file name");
        return NULL;
    }
    cvfs = allocCvFsHn();
    if (cvfs == NULL) {
        cvFsError("cvFsOpen #3:failed handle alloced");
        return NULL;
    }
    if (devname == NULL) { /* never: devname is an array, as in the other functions' same check */
        cvFsError("cvFsOpen #2:illegal device name");
        return NULL;
    }
    dev = variousProc(devname, fname2, fname);
    cvfs->dev = dev;
    if (dev == NULL) {
        releaseCvFsHn(cvfs);
        cvFsError("cvFsOpen #4:device not found");
        return NULL;
    }
    if (dev->Open != NULL) {
        cvfs->fd = dev->Open(fname2, dir, rw);
    } else {
        releaseCvFsHn(cvfs);
        cvFsError("cvFsOpen #5:vtbl error");
        return NULL;
    }
    if (cvfs->fd == NULL) {
        releaseCvFsHn(cvfs);
        cvFsError("cvFsOpen #6:open failed");
        return NULL;
    }
    return cvfs;
}

static CVFS allocCvFsHn(void)
{
    Sint32 i;

    for (i = 0; i < CVFS_MAX_OBJ; i++) {
        if (cvfs_obj[i].fd == NULL) {
            break;
        }
    }
    if (i == CVFS_MAX_OBJ) {
        return NULL;
    }
    return &cvfs_obj[i];
}

static void releaseCvFsHn(CVFS cvfs)
{
    cvfs->fd = NULL;
    cvfs->dev = NULL;
}

/* splits "DEVICE:file" into its device and file names; a one-letter device ("C:") stays part of the file name */
void getDevName(Char8 *devname, Char8 *fname2, Char8 *fname)
{
    Sint32 i;
    Sint32 j;

    if (fname == NULL) {
        return;
    }
    for (i = 0; i < CVFS_FNAME_MAX; i++) {
        if (fname[i] == ':' || fname[i] == '\0') {
            break;
        }
        devname[i] = fname[i];
    }
    if (fname[i] == '\0') {
        devname[i] = '\0';
        memcpy(fname2, devname, strlen(devname) + 1);
        devname[0] = '\0';
        return;
    }
    devname[i] = '\0';
    i++;
    if (i == 2) {
        devname[0] = '\0';
        i = 0;
    }
    for (j = i; j < CVFS_FNAME_MAX; j++) {
        if (fname[j] == '\0') {
            break;
        }
        fname2[j - i] = fname[j];
    }
    fname2[j - i] = '\0';
    toUpperStr(devname);
}

static void getDefDev(Char8 *devname)
{
    Sint32 len;

    len = strlen(cvfs_defdev);
    if (cvfs_defdev[0] == '\0') {
        devname[0] = '\0';
    } else {
        memcpy(devname, cvfs_defdev, len + 1);
    }
}

void cvFsClose(CVFS cvfs)
{
    if (cvfs == NULL) {
        cvFsError("cvFsClose #1:handle error");
        return;
    }
    if (cvfs->dev->Close != NULL) {
        cvfs->dev->Close(cvfs->fd);
        releaseCvFsHn(cvfs);
        return;
    }
    cvFsError("cvFsClose #2:vtbl error");
}

Sint32 cvFsTell(CVFS cvfs)
{
    Sint32 ofst;

    if (cvfs == NULL) {
        cvFsError("cvFsTell #1:handle error");
        return 0;
    }
    if (cvfs->dev->Tell != NULL) {
        ofst = cvfs->dev->Tell(cvfs->fd);
    } else {
        ofst = 0;
        cvFsError("cvFsTell #2:vtbl error");
    }
    return ofst;
}

Sint32 cvFsSeek(CVFS cvfs, Sint32 ofst, Sint32 whence)
{
    Sint32 pos;

    if (cvfs == NULL) {
        cvFsError("cvFsSeek #1:handle error");
        return 0;
    }
    if (cvfs->dev->Seek != NULL) {
        pos = cvfs->dev->Seek(cvfs->fd, ofst, whence);
    } else {
        pos = 0;
        cvFsError("cvFsSeek #2:vtbl error");
    }
    return pos;
}

Sint32 cvFsReqRd(CVFS cvfs, Sint32 nsct, void *buf)
{
    Sint32 n;

    if (cvfs == NULL) {
        cvFsError("cvFsReqRd #1:handle error");
        return 0;
    }
    if (cvfs->dev->ReqRd != NULL) {
        n = cvfs->dev->ReqRd(cvfs->fd, nsct, buf);
    } else {
        n = 0;
        cvFsError("cvFsReqRd #2:vtbl error");
    }
    return n;
}

Sint32 cvFsReqWr(CVFS cvfs, Sint32 nsct, void *buf)
{
    Sint32 n = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsReqWr #1:handle error");
        return 0;
    }
    if (cvfs->dev->ReqWr != NULL) {
        n = cvfs->dev->ReqWr(cvfs->fd, nsct, buf);
    } else {
        cvFsError("cvFsReqWr #2:vtbl error");
    }
    return n;
}

void cvFsStopTr(CVFS cvfs)
{
    if (cvfs == NULL) {
        cvFsError("cvFsStopTr #1:handle error");
        return;
    }
    if (cvfs->dev->StopTr != NULL) {
        cvfs->dev->StopTr(cvfs->fd);
        return;
    }
    cvFsError("cvFsStopTr #2:vtbl error");
}

void cvFsExecServer(void)
{
    Sint32 i;

    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].dev != NULL && cvfs_tbl[i].dev->ExecServer != NULL) {
            cvfs_tbl[i].dev->ExecServer();
        }
    }
}

Sint32 cvFsGetStat(CVFS cvfs)
{
    Sint32 stat = CVFS_STAT_ERR;

    if (cvfs == NULL) {
        cvFsError("cvFsGetStat #1:handle error");
        return CVFS_STAT_ERR;
    }
    if (cvfs->dev->GetStat != NULL) {
        stat = cvfs->dev->GetStat(cvfs->fd);
    } else {
        cvFsError("cvFsGetStat #2:vtbl error");
    }
    return stat;
}

Sint32 cvFsGetFileSize(Char8 *fname)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 fname2[CVFS_FNAME_MAX];
    CVFS_DEVIF *dev;
    Sint32 size;

    if (fname == NULL) {
        cvFsError("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    getDevName(devname, fname2, fname);
    if (fname2[0] == '\0') {
        cvFsError("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    if (devname == NULL) {
        cvFsError("cvFsGetFileSize #2:illegal device name");
        return 0;
    }
    dev = variousProc(devname, fname2, fname);
    if (dev == NULL) {
        cvFsError("cvFsGetFileSize #3:device not found");
    }
    if (dev->GetFileSize != NULL) {
        size = dev->GetFileSize(fname2);
    } else {
        cvFsError("cvFsGetFileSize #4:vtbl error");
        return 0;
    }
    return size;
}

Sint32 cvFsGetFileSizeEx(Char8 *fname, void *arg)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 fname2[CVFS_FNAME_MAX];
    Sint32 size;
    CVFS_DEVIF *dev;

    if (fname == NULL) {
        cvFsError("cvFsGetFileSizeEx #1:illegal file name");
        return 0;
    }
    getDevName(devname, fname2, fname);
    if (fname2[0] == '\0') {
        cvFsError("cvFsGetFileSizeEx #1:illegal file name");
        return 0;
    }
    if (devname == NULL) {
        cvFsError("cvFsGetFileSizeEx #2:illegal device name");
        return 0;
    }
    dev = variousProc(devname, fname2, fname);
    if (dev == NULL) {
        cvFsError("cvFsGetFileSizeEx #3:device not found");
    }
    if (dev->GetFileSizeEx != NULL) {
        size = dev->GetFileSizeEx(fname2, arg);
    } else {
        cvFsError("cvFsGetFileSizeEx #4:vtbl error");
        return 0;
    }
    return size;
}

/* 0x7FFFFFFF when the device can't tell */
Sint32 cvFsGetFileSizeByHndl(CVFS cvfs)
{
    Sint32 size;

    if (cvfs == NULL) {
        cvFsError("cvFsGetFileSizeByHndl #1:illegal file handle");
        return -1;
    }
    size = 0x7FFFFFFF;
    if (cvfs->dev->OptFn1 != NULL) {
        size = cvfs->dev->OptFn1(cvfs->fd, CVFS_OPT_FSIZE_BYHNDL, NULL, NULL);
    }
    return size;
}

Sint32 cvFsGetFreeSize(Char8 *devname)
{
    Char8 name[CVFS_FNAME_MAX];
    Sint32 size = 0;
    Sint32 len;
    Sint32 i;
    CVFS_DEVIF *dev;

    if (devname == NULL || devname[0] == '\0') {
        getDefDev(name);
        if (name[0] == '\0') {
            cvFsError("cvFsGetFreeSize #5:device not found");
            return 0;
        }
    } else {
        memcpy(name, devname, strlen(devname) + 1);
    }
    len = strlen(name);
    if (len <= 0) {
        cvFsError("cvFsGetFreeSize #5:device not found");
        return 0;
    }
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(name, cvfs_tbl[i].name, len) == 0) {
            dev = cvfs_tbl[i].dev;
            if (dev != NULL) {
                if (dev->GetFreeSize != NULL) {
                    size = dev->GetFreeSize();
                }
            } else {
                cvFsError("cvFsGetFreeSize #6:vtbl error");
                return 0;
            }
        }
    }
    return size;
}

Sint32 cvFsGetSctLen(CVFS cvfs)
{
    Sint32 len = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsGetSctLen #1:handle error");
        return 0;
    }
    if (cvfs->dev->GetSctLen != NULL) {
        len = cvfs->dev->GetSctLen(cvfs->fd);
    } else {
        cvFsError("cvFsGetSctLen #2:vtbl error");
    }
    return len;
}

void cvFsSetSctLen(CVFS cvfs, Sint32 len)
{
    if (cvfs == NULL) {
        cvFsError("cvFsSetSctLen #3:handle error");
        return;
    }
    if (cvfs->dev->SetSctLen != NULL) {
        cvfs->dev->SetSctLen(cvfs->fd, len);
        return;
    }
    cvFsError("cvFsSetSctLen #4:vtbl error");
}

Sint32 cvFsGetNumTr(CVFS cvfs)
{
    Sint32 n = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsGetNumTr #1:handle error");
        return 0;
    }
    if (cvfs->dev->GetNumTr != NULL) {
        n = cvfs->dev->GetNumTr(cvfs->fd);
    } else {
        cvFsError("cvFsGetNumTr #2:vtbl error");
    }
    return n;
}

Sint32 cvFsChangeDir(Char8 *dirname)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 dirname2[CVFS_FNAME_MAX];
    Sint32 ret;
    CVFS_DEVIF *dev;

    if (dirname == NULL) {
        cvFsError("cvFsChangeDir #1:illegal directory name");
        return -1;
    }
    getDevName(devname, dirname2, dirname);
    if (dirname2[0] == '\0') {
        cvFsError("cvFsChangeDir #1:illegal directory name");
        return -1;
    }
    if (devname == NULL) {
        cvFsError("cvFsChangeDir #2:illegal device name");
        return -1;
    }
    dev = variousProc(devname, dirname2, dirname);
    if (dev == NULL) {
        cvFsError("cvFsChangeDir #3:device not found");
    }
    if (dev->ChangeDir != NULL) {
        ret = dev->ChangeDir(dirname2);
    } else {
        cvFsError("cvFsChangeDir #4:vtbl error");
        return -1;
    }
    return ret;
}

Sint32 cvFsIsExistFile(Char8 *fname)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 fname2[CVFS_FNAME_MAX];
    CVFS_DEVIF *dev;

    getDevName(devname, fname2, fname);
    if (fname2[0] == '\0') {
        cvFsError("cvFsIsExistFile #1:illegal file name");
        return 0;
    }
    if (devname == NULL) {
        cvFsError("cvFsIsExistFile #2:illegal device name");
        return 0;
    }
    dev = variousProc(devname, fname2, fname);
    if (dev == NULL) {
        cvFsError("cvFsIsExistFile #3:device not found");
    }
    if (dev->IsExistFile != NULL) {
        return dev->IsExistFile(fname2);
    }
    cvFsError("cvFsIsExistFile #4:vtbl error");
    return 0;
}

/* a device that wants prefixed names counts through OptFn1 */
Sint32 cvFsGetNumFiles(Char8 *devname)
{
    CVFS_VOLARG volarg;
    Sint32 num = 0;
    Sint32 len;
    Sint32 i;
    CVFS_DEVIF *dev;

    len = strlen(devname);
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(devname, cvfs_tbl[i].name, len) == 0) {
            dev = cvfs_tbl[i].dev;
            if (isNeedDevName(devname)) {
                if (dev != NULL && dev->OptFn1 != NULL) {
                    volarg.volname = devname;
                    num = dev->OptFn1(&volarg, CVFS_OPT_GETNUMFILES, NULL, NULL);
                    break;
                }
            } else if (dev != NULL && dev->GetNumFiles != NULL) {
                num = dev->GetNumFiles();
                break;
            }
        }
    }
    return num;
}

Sint32 cvFsLoadDirInfo(Char8 *dirname, void *buf, Sint32 num)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 dirname2[CVFS_FNAME_MAX];
    Sint32 n;
    CVFS_DEVIF *dev;

    getDevName(devname, dirname2, dirname);
    n = 0;
    if (devname[0] == '\0') {
        getDefDev(devname);
        if (devname[0] == '\0') {
            cvFsError("cvFsIsExistFile #2:illegal device name");
            return 0;
        }
    }
    addDevName(devname, dirname2);
    dev = getDevice(devname);
    if (dev != NULL && dev->LoadDirInfo != NULL) {
        n = dev->LoadDirInfo(dirname, buf, num);
    }
    return n;
}

Sint32 cvFsGetMaxByteRate(CVFS cvfs)
{
    if (cvfs == NULL) {
        cvFsError("cvFsGetMaxByteRate #1:handle error");
    } else if (cvfs->dev->GetMaxByteRate != NULL) {
        return cvfs->dev->GetMaxByteRate(cvfs->fd);
    } else {
        cvFsError("cvFsGetMaxByteRate #2:vtbl error");
    }
    return 0;
}

Sint32 cvFsMakeDir(Char8 *dirname)
{
    Char8 devname[CVFS_DIRNAME_LEN];
    Char8 dirname2[CVFS_DIRNAME_LEN];
    Sint32 ret;
    CVFS_DEVIF *dev;

    if (dirname == NULL) {
        cvFsError("cvFsMakeDir #1:illegal directory name");
        return -1;
    }
    getDevName(devname, dirname2, dirname);
    if (dirname2[0] == '\0') {
        cvFsError("cvFsMakeDir #1:illegal directory name");
        return -1;
    }
    if (devname == NULL) {
        cvFsError("cvFsMakeDir #2:illegal device name");
        return -1;
    }
    dev = variousProc(devname, dirname2, dirname);
    if (dev == NULL) {
        cvFsError("cvFsMakeDir #3:device not found");
    }
    if (dev->MakeDir != NULL) {
        ret = dev->MakeDir(dirname2);
    } else {
        cvFsError("cvFsMakeDir #4:vtbl error");
        return -1;
    }
    return ret;
}

Sint32 cvFsRemoveDir(Char8 *dirname)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 dirname2[CVFS_FNAME_MAX];
    Sint32 ret;
    CVFS_DEVIF *dev;

    if (dirname == NULL) {
        cvFsError("cvFsRemoveDir #1:illegal directory name");
        return -1;
    }
    getDevName(devname, dirname2, dirname);
    if (dirname2[0] == '\0') {
        cvFsError("cvFsRemoveDir #1:illegal directory name");
        return -1;
    }
    if (devname == NULL) {
        cvFsError("cvFsRemoveDir #2:illegal device name");
        return -1;
    }
    dev = variousProc(devname, dirname2, dirname);
    if (dev == NULL) {
        cvFsError("cvFsRemoveDir #3:device not found");
    }
    if (dev->RemoveDir != NULL) {
        ret = dev->RemoveDir(dirname2);
    } else {
        cvFsError("cvFsRemoveDir #4:vtbl error");
        return -1;
    }
    return ret;
}

Sint32 cvFsDeleteFile(Char8 *fname)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 fname2[CVFS_FNAME_MAX];
    Sint32 ret;
    CVFS_DEVIF *dev;

    if (fname == NULL) {
        cvFsError("cvFsDeleteFile #1:illegal file name");
        return -1;
    }
    getDevName(devname, fname2, fname);
    if (fname2[0] == '\0') {
        cvFsError("cvFsDeleteFile #1:illegal file name");
        return -1;
    }
    if (devname == NULL) {
        cvFsError("cvFsDeleteFile #2:illegal device name");
        return -1;
    }
    dev = variousProc(devname, fname2, fname);
    if (dev == NULL) {
        cvFsError("cvFsDeleteFile #3:device not found");
    }
    if (dev->DeleteFile != NULL) {
        ret = dev->DeleteFile(fname2);
    } else {
        cvFsError("cvFsDeleteFile #4:vtbl error");
        return -1;
    }
    return ret;
}

Char8 *cvFsGetDevName(CVFS cvfs)
{
    Sint32 i;

    if (cvfs == NULL) {
        cvFsError("cvFsGetDevName #1:vtbl error");
        return NULL;
    }
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].dev == cvfs->dev) {
            break;
        }
    }
    return cvfs_tbl[i].name;
}

void cvFsEntryErrFunc(CVFS_ERRFN func, void *obj)
{
    if (func == NULL) {
        cvfs_errfn = NULL;
        cvfs_errobj = NULL;
    } else {
        cvfs_errfn = func;
        cvfs_errobj = obj;
    }
}

Sint32 cvFsOptFn1(CVFS cvfs, Sint32 cmd, void *arg1, void *arg2)
{
    Sint32 ret = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsOptFn1 #1:handle error");
        return 0;
    }
    if (cvfs->dev->OptFn1 != NULL) {
        ret = cvfs->dev->OptFn1(cvfs->fd, cmd, arg1, arg2);
    } else {
        cvFsError("cvFsOptFn1 #2:vtbl error");
    }
    return ret;
}

Sint32 cvFsOptFn2(CVFS cvfs, Sint32 cmd, void *arg1, void *arg2)
{
    Sint32 ret = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsOptFn2 #1:handle error");
        return 0;
    }
    if (cvfs->dev->OptFn2 != NULL) {
        ret = cvfs->dev->OptFn2(cvfs->fd, cmd, arg1, arg2);
    } else {
        cvFsError("cvFsOptFn2 #2:vtbl error");
    }
    return ret;
}

Sint32 cvFsSetCurVolume(Char8 *devname, void *img)
{
    CVFS_VOLARG volarg;
    CVFS_DEVIF *dev;

    if (devname == NULL) {
        cvFsError("cvFsSetCurVolume #1:illegal device name");
        return -1;
    }
    if (img == NULL) {
        cvFsError("cvFsSetCurVolume #2:illegal image handle");
        return -1;
    }
    dev = getDevice(devname);
    if (dev == NULL) {
        cvFsError("cvFsSetCurVolume #3:device not found");
        return -1;
    }
    memset(&volarg, 0, sizeof(volarg));
    volarg.img = img;
    if (dev->OptFn1 != NULL) {
        return dev->OptFn1(&volarg, CVFS_OPT_SETCURVOL, NULL, NULL);
    }
    return -1;
}

/* superseded by cvFsAddVolumeEx */
Sint32 cvFsAddVolume(Char8 *devname, Char8 *volname, void *img)
{
    return 0;
}

Sint32 cvFsAddVolumeEx(Char8 *devname, Char8 *volname, void *img, void *arg)
{
    CVFS_VOLARG volarg;
    CVFS_DEVIF *dev;

    if (devname == NULL) {
        cvFsError("cvFsAddVolumeEx #1:illegal device name");
        return -1;
    }
    if (volname == NULL) {
        cvFsError("cvFsAddVolumeEx #2:illegal volume name");
        return -1;
    }
    if (img == NULL) {
        cvFsError("cvFsAddVolumeEx #3:illegal image handle");
        return -1;
    }
    dev = getDevice(devname);
    if (dev == NULL) {
        cvFsError("cvFsAddVolumeEx #3:device not found");
        return -1;
    }
    memset(&volarg, 0, sizeof(volarg));
    volarg.img = img;
    volarg.volname = volname;
    volarg.arg = arg;
    if (dev->OptFn1 != NULL) {
        return dev->OptFn1(&volarg, CVFS_OPT_ADDVOL, NULL, NULL);
    }
    return -1;
}

Sint32 cvFsDelVolume(Char8 *devname, Char8 *volname)
{
    CVFS_VOLARG volarg;
    CVFS_DEVIF *dev;

    if (devname == NULL) {
        cvFsError("cvFsDelVolume #1:illegal device name");
        return -1;
    }
    if (volname == NULL) {
        cvFsError("cvFsDelVolume #2:illegal volume name");
        return -1;
    }
    dev = getDevice(devname);
    if (dev == NULL) {
        cvFsError("cvFsDelVolume #3:device not found");
        return -1;
    }
    memset(&volarg, 0, sizeof(volarg));
    volarg.volname = volname;
    if (dev->OptFn1 != NULL) {
        return dev->OptFn1(&volarg, CVFS_OPT_DELVOL, NULL, NULL);
    }
    return -1;
}

Sint32 cvFsGetVolumeInfo(Char8 *devname, Char8 *volname, void *info)
{
    CVFS_VOLARG volarg;
    CVFS_DEVIF *dev;

    if (devname == NULL) {
        cvFsError("cvFsGetVolumeInfo #1:illegal device name");
        return -1;
    }
    if (volname == NULL) {
        cvFsError("cvFsGetVolumeInfo #2:illegal volume name");
        return -1;
    }
    dev = getDevice(devname);
    if (dev == NULL) {
        cvFsError("cvFsGetVolumeInfo #3:device not found");
        return -1;
    }
    memset(&volarg, 0, sizeof(volarg));
    volarg.volname = volname;
    volarg.arg = info;
    if (dev->OptFn1 != NULL) {
        return dev->OptFn1(&volarg, CVFS_OPT_GETVOLINFO, NULL, NULL);
    }
    return -1;
}

void cvFsSetDefVol(Char8 *devname, Char8 *volname)
{
    CVFS_VOLARG volarg;
    CVFS_DEVIF *dev;

    if (devname == NULL) {
        cvFsError("cvFsSetDefVol #1:illegal device name");
        return;
    }
    if (volname == NULL) {
        cvFsError("cvFsSetDefVol #2:illegal volume name");
        return;
    }
    dev = getDevice(devname);
    if (dev == NULL) {
        cvFsError("cvFsSetDefVol #3:device not found");
        return;
    }
    memset(&volarg, 0, sizeof(volarg));
    volarg.volname = volname;
    if (dev->OptFn1 != NULL) {
        dev->OptFn1(&volarg, CVFS_OPT_SETDEFVOL, NULL, NULL);
    }
}

static Sint32 isNeedDevName(Char8 *devname)
{
    CVFS_DEVIF *dev;
    Sint32 need;

    dev = getDevice(devname);
    if (dev == NULL) {
        return 0;
    }
    if (dev->OptFn1 != NULL) {
        need = dev->OptFn1(NULL, CVFS_OPT_NEEDDEVNAME, NULL, NULL);
    } else {
        need = 0;
    }
    return need;
}

/* puts the "DEVICE:" prefix back on fname for a device that wants it */
static void addDevName(Char8 *devname, Char8 *fname)
{
    if (devname == NULL) {
        devname = cvFsGetDefDev();
    }
    if (isNeedDevName(devname) == 1) {
        strcpy(add_dev_tmp, fname);
        sprintf(fname, "%s:%s", devname, add_dev_tmp);
    }
}

Sint32 cvFsIsExistDevice(Char8 *devname)
{
    return getDevice(devname) != NULL;
}

Sint64 cvFsGetNumTr64(CVFS cvfs)
{
    Sint64 n = 0;
    Sint32 hi;
    Uint32 lo;

    if (cvfs == NULL) {
        cvFsError("cvFsGetNumTr64 #1:handle error");
        return 0;
    }
    if (cvfs->dev->OptFn1 != NULL) {
        hi = cvfs->dev->OptFn1(cvfs->fd, CVFS_OPT_NUMTR64_HI, NULL, NULL);
        lo = cvfs->dev->OptFn1(cvfs->fd, CVFS_OPT_NUMTR64_LO, NULL, NULL);
        n = ((Sint64)hi << 32) + lo;
    }
    return n;
}

Sint64 cvFsGetFileSize64(Char8 *fname)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 fname2[CVFS_FNAME_MAX];
    Sint64 size = 0;
    Sint32 hi;
    Uint32 lo;
    CVFS_DEVIF *dev;

    getDevName(devname, fname2, fname);
    dev = variousProc(devname, fname2, fname);
    if (dev->OptFn1 != NULL) {
        hi = dev->OptFn1(fname, CVFS_OPT_FSIZE64_HI, fname2, NULL);
        lo = dev->OptFn1(fname, CVFS_OPT_FSIZE64_LO, fname2, NULL);
        size = ((Sint64)hi << 32) + lo;
    }
    return size;
}

/* looks the device up before splitting the name, so from whatever devname holds */
Sint64 cvFsGetFileSizeEx64(Char8 *fname, void *arg)
{
    Char8 devname[CVFS_FNAME_MAX];
    Char8 fname2[CVFS_FNAME_MAX];
    Sint64 size;
    Sint32 hi;
    Uint32 lo;
    CVFS_DEVIF *dev;

    dev = getDevice(devname);
    if (dev == NULL) {
        return 0;
    }
    getDevName(devname, fname2, fname);
    size = 0;
    if (dev->OptFn1 != NULL) {
        hi = dev->OptFn1(fname, CVFS_OPT_FSIZEEX64_HI, fname2, arg);
        lo = dev->OptFn1(fname, CVFS_OPT_FSIZEEX64_LO, fname2, arg);
        size = ((Sint64)hi << 32) + lo;
    }
    return size;
}

Sint32 cvFsGetFsys64Info(CVFS cvfs)
{
    Sint32 info = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsGetFsys64Info #1:handle error");
        return 0;
    }
    if (cvfs->dev->OptFn1 != NULL) {
        info = cvfs->dev->OptFn1(cvfs->fd, CVFS_OPT_FSYS64INFO, NULL, NULL);
    }
    return info;
}
