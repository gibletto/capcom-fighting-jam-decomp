/* CRI SRD: the read server under DVCI and HTCI, one request at a time to the DVD or to the host. */
#ifndef CRI_SRD_H
#define CRI_SRD_H

#include "cri_xpt.h"
#include "libcdvd.h"

/* SRD_GetStat's results */
#define SRD_STAT_STOP 0
#define SRD_STAT_REQ 1  /* requested, not yet started */
#define SRD_STAT_EXEC 2 /* reading */
#define SRD_STAT_COMPLETE 3
#define SRD_STAT_ERR 9

typedef struct _srd_obj *SRD;

SRD SRD_Create(void);
void SRD_Destroy(SRD srd);
Sint32 SRD_ReqRdDvd(SRD srd, Sint32 lsn, Sint32 nsct, void *buf, sceCdRMode *mode);
Sint32 SRD_GetStat(SRD srd);
void SRD_WaitComplete(SRD srd);
void SRD_WaitCompleteVoid(void);
void SRD_Break(SRD srd);
Sint32 SRD_IsExecute(void);
void SRD_ExecServer(void);
Sint32 SRD_GetDevTypeNow(void);
Sint32 SRD_GetErrCode(void);
void SRD_WaitForExecServer(void);
void SRD_LockedForDvdExec(Sint32 sw);
void SRD_LockedForHstExec(Sint32 sw);
void SRD_LockedForGetError(Sint32 sw);
void SRD_CallForGetError(Sint32 sw);
void SRD_SetError(void);
Sint32 SRD_GetReadStatusDvd(void);
Sint32 SRD_GetReadStatusHost(void);
Sint32 SRD_GetReadStatus(void);
Sint32 SRD_DebugPrint(void);
Sint32 SRD_GetReadEndCount(void);
Sint32 SRD_GetReadBeginCount(void);
void SRD_SetHistory(Sint32 code);
Sint32 SRD_GetHistory(void);
Sint32 SRD_SetDvdSeekPos(Sint32 pos);
Sint32 SRD_ReqRdHst(SRD srd, Sint32 fd, Sint32 sct, Sint64 nbyte, void *buf);
void SRD_SetFilesystem64(Sint32 sw);
Sint32 SRD_GetFilesystem64(void);
void SRD_SetLockHost(Sint32 sw);
Sint32 SRD_GetLockHost(void);

/* the host's file calls, each under SRD's lock and with 64-bit offsets when SRD_SetFilesystem64 is on */
Sint32 SRD_SceOpen(Char8 *fname, Sint32 mode);
Sint32 SRD_SceClose(Sint32 fd);
Sint32 SRD_SceRead(Sint32 fd, void *buf, Sint32 nbyte);
Sint64 SRD_SceLseek(Sint32 fd, Sint64 ofst, Sint32 whence);
Sint32 SRD_SceIoctl(Sint32 fd, Sint32 req, void *arg);

#endif
