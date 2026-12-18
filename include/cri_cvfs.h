/* CRI CVFS: one file interface over the devices a game registers (the DVD, the host), each named like "CDROM" and
   chosen by a "DEVICE:" prefix on a file name or by the default device. */
#ifndef CRI_CVFS_H
#define CRI_CVFS_H

#include "cri_xpt.h"

#define CVFS_FNAME_MAX 297 /* a file name's buffer, its terminator included */

/* a handle's status */
#define CVFS_STAT_STOP 0
#define CVFS_STAT_COMPLETE 1
#define CVFS_STAT_EXEC 2
#define CVFS_STAT_ERR 3

/* Seek's origins */
#define CVFS_SEEK_SET 0
#define CVFS_SEEK_CUR 1
#define CVFS_SEEK_END 2

/* OptFn1's commands */
#define CVFS_OPT_SETCURVOL 1
#define CVFS_OPT_ADDVOL 2
#define CVFS_OPT_DELVOL 3
#define CVFS_OPT_GETNUMFILES 4
#define CVFS_OPT_GETVOLINFO 5
#define CVFS_OPT_SETDEFVOL 6
#define CVFS_OPT_NEEDDEVNAME 100 /* the device wants file names with their "DEVICE:" prefix */
#define CVFS_OPT_NUMTR64_HI 200
#define CVFS_OPT_NUMTR64_LO 201
#define CVFS_OPT_FSIZE64_HI 202
#define CVFS_OPT_FSIZE64_LO 203
#define CVFS_OPT_FSIZEEX64_HI 204
#define CVFS_OPT_FSIZEEX64_LO 205
#define CVFS_OPT_FSYS64INFO 299
#define CVFS_OPT_FSIZE_BYHNDL 300

typedef void (*CVFS_ERRFN)(void *obj, Char8 *msg, void *arg);

/* a device's functions: what its GetInterface returns */
typedef struct {
    void (*ExecServer)(void);
    void (*EntryErrFunc)(CVFS_ERRFN func, void *obj);
    Sint32 (*GetFileSize)(Char8 *fname);
    Sint32 (*GetFreeSize)(void);
    void *(*Open)(Char8 *fname, void *dir, Sint32 rw);
    void (*Close)(void *fd);
    Sint32 (*Seek)(void *fd, Sint32 ofst, Sint32 whence);
    Sint32 (*Tell)(void *fd);
    Sint32 (*ReqRd)(void *fd, Sint32 nsct, void *buf);
    Sint32 (*ReqWr)(void *fd, Sint32 nsct, void *buf);
    void (*StopTr)(void *fd);
    Sint32 (*GetStat)(void *fd);
    Sint32 (*GetSctLen)(void *fd);
    void (*SetSctLen)(void *fd, Sint32 len);
    Sint32 (*GetNumTr)(void *fd);
    Sint32 (*ChangeDir)(Char8 *dirname);
    Sint32 (*IsExistFile)(Char8 *fname);
    Sint32 (*GetNumFiles)(void);
    Sint32 (*LoadDirInfo)(Char8 *dirname, void *buf, Sint32 num);
    Sint32 (*GetMaxByteRate)(void *fd);
    Sint32 (*MakeDir)(Char8 *dirname);
    Sint32 (*RemoveDir)(Char8 *dirname);
    Sint32 (*DeleteFile)(Char8 *fname);
    Sint32 (*GetFileSizeEx)(Char8 *fname, void *arg);
    Sint32 (*OptFn1)(void *obj, Sint32 cmd, void *arg1, void *arg2);
    Sint32 (*OptFn2)(void *obj, Sint32 cmd, void *arg1, void *arg2);
} CVFS_DEVIF;

typedef CVFS_DEVIF *(*CVFS_GETIFFN)(void);

/* an open file */
typedef struct {
    CVFS_DEVIF *dev;
    void *fd; /* the device's handle */
} CVFS_OBJ;

typedef CVFS_OBJ *CVFS;

void cvFsCallUsrErrFn(void *obj, Char8 *msg, void *arg);
void cvFsError(Char8 *msg);
void cvFsInit(void);
void cvFsFinish(void);
void cvFsAddDev(Char8 *devname, CVFS_GETIFFN getif, void *prm); /* prm: unused here */
void cvFsDelDev(Char8 *devname);
void cvFsSetDefDev(Char8 *devname);
Char8 *cvFsGetDefDev(void);
CVFS cvFsOpen(Char8 *fname, void *dir, Sint32 rw);
void cvFsClose(CVFS cvfs);
Sint32 cvFsTell(CVFS cvfs);
Sint32 cvFsSeek(CVFS cvfs, Sint32 ofst, Sint32 whence);
Sint32 cvFsReqRd(CVFS cvfs, Sint32 nsct, void *buf);
Sint32 cvFsReqWr(CVFS cvfs, Sint32 nsct, void *buf);
void cvFsStopTr(CVFS cvfs);
void cvFsExecServer(void);
Sint32 cvFsGetStat(CVFS cvfs);
Sint32 cvFsGetFileSize(Char8 *fname);
Sint32 cvFsGetFileSizeEx(Char8 *fname, void *arg);
Sint32 cvFsGetFileSizeByHndl(CVFS cvfs);
Sint32 cvFsGetFreeSize(Char8 *devname);
Sint32 cvFsGetSctLen(CVFS cvfs);
void cvFsSetSctLen(CVFS cvfs, Sint32 len);
Sint32 cvFsGetNumTr(CVFS cvfs);
Sint32 cvFsChangeDir(Char8 *dirname);
Sint32 cvFsIsExistFile(Char8 *fname);
Sint32 cvFsGetNumFiles(Char8 *devname);
Sint32 cvFsLoadDirInfo(Char8 *dirname, void *buf, Sint32 num);
Sint32 cvFsGetMaxByteRate(CVFS cvfs);
Sint32 cvFsMakeDir(Char8 *dirname);
Sint32 cvFsRemoveDir(Char8 *dirname);
Sint32 cvFsDeleteFile(Char8 *fname);
Char8 *cvFsGetDevName(CVFS cvfs);
void cvFsEntryErrFunc(CVFS_ERRFN func, void *obj);
Sint32 cvFsOptFn1(CVFS cvfs, Sint32 cmd, void *arg1, void *arg2);
Sint32 cvFsOptFn2(CVFS cvfs, Sint32 cmd, void *arg1, void *arg2);
Sint32 cvFsSetCurVolume(Char8 *devname, void *img);
Sint32 cvFsAddVolume(Char8 *devname, Char8 *volname, void *img);
Sint32 cvFsAddVolumeEx(Char8 *devname, Char8 *volname, void *img, void *arg);
Sint32 cvFsDelVolume(Char8 *devname, Char8 *volname);
Sint32 cvFsGetVolumeInfo(Char8 *devname, Char8 *volname, void *info);
void cvFsSetDefVol(Char8 *devname, Char8 *volname);
Sint32 cvFsIsExistDevice(Char8 *devname);
Sint64 cvFsGetNumTr64(CVFS cvfs);
Sint64 cvFsGetFileSize64(Char8 *fname);
Sint64 cvFsGetFileSizeEx64(Char8 *fname, void *arg);
Sint32 cvFsGetFsys64Info(CVFS cvfs);

/* splits "DEVICE:file" into devname and fname2: global, though only CVFS calls it */
void getDevName(Char8 *devname, Char8 *fname2, Char8 *fname);

#endif
