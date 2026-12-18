/* CRI LSC: the stream loader, which reads a queue of files into a stream joint one after another. */
#ifndef CRI_LSC_H
#define CRI_LSC_H

#include "cri_adxt.h"
#include "cri_sj.h"
#include "cri_xpt.h"

#define LSC_MAX_OBJ 16
#define LSC_MAX_STM 16 /* the files one loader can queue */

/* a loader's status */
#define LSC_STAT_STOP 0
#define LSC_STAT_END 1 /* the queue has run out */
#define LSC_STAT_EXEC 2
#define LSC_STAT_ERR 3

/* a queued file's status */
#define LSC_STM_STAT_WAIT 0
#define LSC_STM_STAT_READ 1
#define LSC_STM_STAT_END 2

/* a queued file */
typedef struct {
    Sint32 id;
    Char8 *fname;
    Sint32 fsum; /* the sum of the name's bytes, to catch a name changed while it waits */
    void *dir;
    Sint32 ofst;
    Sint32 nsct;
    Sint32 stat;
    Sint32 rdsct; /* sectors read so far */
} LSC_STM;

typedef struct _lsc_obj {
    Sint8 used;
    Sint8 stat;
    Sint8 reading; /* the ADX stream has been started */
    Sint8 lpflg;   /* requeue each file once it has been read */
    Sint8 pause;
    SJ sj;
    Sint32 unused1[2];
    Sint32 flowlim; /* the stream's buffer size */
    Sint32 bufsize; /* the joint's size */
    Sint32 wpos;
    Sint32 rpos;
    Sint32 nstm;
    ADXSTM adxstm;
    Sint32 eos; /* the sector the stream stops at */
    Sint32 unused2;
    Sint32 unused3; /* only ever cleared */
    LSC_STM stm[LSC_MAX_STM];
} LSC_OBJ;

typedef LSC_OBJ *LSC;

typedef Sint32 LSC_CRS;

/* LSC locks through SJ's critical section */
#define LSC_LOCK() do { SJCRS_Lock(); } while (0)
typedef void (*LSC_STATFN)(void *obj1, void *obj2);
typedef void (*LSC_ERRFN)(void *obj, Char8 *msg);

extern LSC_OBJ lsc_obj[LSC_MAX_OBJ];

void LSC_Init(void);
void LSC_Finish(void);
LSC lsc_Alloc(void);
LSC LSC_Create(SJ sj);
void LSC_Destroy(LSC lsc);
void LSC_SetStmHndl(LSC lsc, ADXSTM adxstm);
Sint32 LSC_EntryFname(LSC lsc, Char8 *fname);
Sint32 LSC_EntryFileRange(LSC lsc, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
void LSC_ResetEntry(LSC lsc);
void LSC_Start(LSC lsc);
void LSC_Stop(LSC lsc);
void LSC_Pause(LSC lsc, Sint32 sw);
void LSC_ExecServer(void);
Sint32 LSC_GetStat(LSC lsc);
Sint32 LSC_GetNumStm(LSC lsc);
Sint32 LSC_GetStmId(LSC lsc, Sint32 no);
Char8 *LSC_GetStmFname(LSC lsc, Sint32 id);
Sint32 LSC_GetStmStat(LSC lsc, Sint32 id);
Sint32 LSC_GetStmRdSct(LSC lsc, Sint32 id);
void LSC_SetFlowLimit(LSC lsc, Sint32 min);
Sint32 LSC_GetFlowLimit(LSC lsc);
void LSC_EntryChgStatFunc(LSC_STATFN func, void *obj1, void *obj2);
void LSC_CallStatFunc(void);
void LSC_SetLpFlg(LSC lsc, Sint32 flg);
void LSC_LockCrs(LSC_CRS *crs);
void LSC_UnlockCrs(LSC_CRS *crs);
void LSC_EntryErrFunc(LSC_ERRFN func, void *obj);
void LSC_CallErrFunc(const Char8 *fmt, ...);
void lsc_EntrySvrInt(void);
void lsc_DeleteSvrInt(void);
void lsc_StatWait(LSC lsc);
void lsc_StatRead(LSC lsc);
void lsc_StatEnd(LSC lsc);
void lsc_ExecHndl(LSC lsc);

#endif
