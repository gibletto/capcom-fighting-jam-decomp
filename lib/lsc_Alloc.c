/* CRI LSC's loaders: each keeps a ring of LSC_MAX_STM queued files and reads them one after another through
   its ADX stream into the joint it was made for. */
#include "cri_lsc.h"
#include "stddef.h"
#include "string.h"

#define LSC_MAX_ID 0x7FFFFFFF
#define LSC_NSCT_ALL 0xFFFFF /* read the whole file */

LSC_STATFN lsc_stat_func = NULL;
void *lsc_stat_obj1 = NULL;
void *lsc_stat_obj2 = NULL;

LSC lsc_Alloc(void)
{
    LSC lsc;
    Sint32 i;

    lsc = NULL;
    for (i = 0; i < LSC_MAX_OBJ; i++) {
        if (lsc_obj[i].used == 0) {
            lsc = &lsc_obj[i];
            break;
        }
    }
    return lsc;
}

LSC LSC_Create(SJ sj)
{
    LSC lsc;
    LSC_CRS crs;
    Sint32 bufsize;
    Sint32 i;

    if (sj == NULL) {
        LSC_CallErrFunc("E0001: Illigal parameter=sj (LSC_Create)\n");
        return NULL;
    }
    LSC_LockCrs(&crs);
    lsc = lsc_Alloc();
    if (lsc == NULL) {
        LSC_CallErrFunc("E0002: Not enough instance (LSC_Create)\n");
    } else {
        lsc->stat = LSC_STAT_STOP;
        lsc->sj = sj;
        bufsize = sj->vtbl->GetNumData(sj, SJ_LIN_FREE) + sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
        lsc->bufsize = bufsize;
        lsc->flowlim = bufsize * 8 / 10;
        for (i = 0; i < LSC_MAX_STM; i++) {
            lsc->stm[i].stat = LSC_STM_STAT_WAIT;
        }
        lsc->used = 1;
    }
    LSC_UnlockCrs(&crs);
    return lsc;
}

void LSC_Destroy(LSC lsc)
{
    if (lsc != NULL) {
        LSC_Stop(lsc);
        lsc->used = 0;
        memset(lsc, 0, sizeof(LSC_OBJ));
    }
}

void LSC_SetStmHndl(LSC lsc, ADXSTM adxstm)
{
    lsc->adxstm = adxstm;
}

Sint32 LSC_EntryFname(LSC lsc, Char8 *fname)
{
    return LSC_EntryFileRange(lsc, fname, NULL, 0, LSC_NSCT_ALL);
}

/* queues the file; returns its ID, or -1 */
Sint32 LSC_EntryFileRange(LSC lsc, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct)
{
    LSC_STM *stm;
    Sint32 id;
    Sint32 last;
    Uint32 len;
    Uint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return -1;
    }
    if (lsc->nstm >= LSC_MAX_STM) {
        return -1;
    }
    if (fname == NULL) {
        LSC_CallErrFunc("E0011: Illigal parameter fname=%s\n", fname);
        return -1;
    }
    stm = &lsc->stm[lsc->wpos];
    stm->fname = fname;
    last = (lsc->wpos + LSC_MAX_STM - 1) % LSC_MAX_STM;
    id = 0;
    if (lsc->stm[last].id != LSC_MAX_ID) {
        id = lsc->stm[last].id + 1;
    }
    stm->id = id;
    len = strlen(fname);
    stm->fsum = 0;
    for (i = 0; i < len; i++) {
        stm->fsum += (Uint8)fname[i];
    }
    stm->dir = dir;
    stm->ofst = ofst;
    stm->nsct = nsct;
    stm->stat = LSC_STM_STAT_WAIT;
    stm->rdsct = 0;
    lsc->wpos = (lsc->wpos + 1) % LSC_MAX_STM;
    lsc->nstm++;
    if (lsc->stat == LSC_STAT_END) {
        lsc->stat = LSC_STAT_EXEC;
    }
    return id;
}

/* empties the queue of a stopped loader */
void LSC_ResetEntry(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return;
    }
    if (lsc->stat == LSC_STAT_STOP) {
        lsc->wpos = 0;
        lsc->rpos = 0;
        lsc->nstm = 0;
    }
}

void LSC_Start(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return;
    }
    if (lsc->stat != LSC_STAT_STOP) {
        LSC_Stop(lsc);
    }
    if (lsc->nstm > 0) {
        lsc->stat = LSC_STAT_EXEC;
    } else {
        lsc->stat = LSC_STAT_END;
    }
}

void LSC_Stop(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return;
    }
    if (lsc->stat != LSC_STAT_STOP) {
        lsc->stat = LSC_STAT_STOP;
        if (lsc->adxstm != NULL && lsc->reading == 1) {
            ADXSTM_Stop(lsc->adxstm);
            lsc->reading = 0;
        }
        lsc->eos = 0;
        LSC_ResetEntry(lsc);
        lsc->unused3 = 0;
    }
}

void LSC_Pause(LSC lsc, Sint32 sw)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return;
    }
    if (sw == 1) {
        lsc->pause = 1;
    } else {
        lsc->pause = 0;
    }
}

void LSC_ExecServer(void)
{
    Sint32 i;

    for (i = 0; i < LSC_MAX_OBJ; i++) {
        if (lsc_obj[i].used == 1) {
            lsc_ExecHndl(&lsc_obj[i]);
        }
    }
}

Sint32 LSC_GetStat(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return -1;
    }
    return lsc->stat;
}

Sint32 LSC_GetNumStm(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return -1;
    }
    return lsc->nstm;
}

/* the ID of the queue's no'th file */
Sint32 LSC_GetStmId(LSC lsc, Sint32 no)
{
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return -1;
    }
    if (no < 0 || no >= lsc->nstm) {
        LSC_CallErrFunc("E0009: Illigal parameter no=%d\n", no);
        return -1;
    }
    i = (lsc->rpos + no) % LSC_MAX_STM;
    return lsc->stm[i].id;
}

Char8 *LSC_GetStmFname(LSC lsc, Sint32 id)
{
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return NULL;
    }
    for (i = 0; i < LSC_MAX_STM; i++) {
        if (lsc->stm[i].id == id) {
            break;
        }
    }
    if (i == LSC_MAX_STM) {
        LSC_CallErrFunc("E0012: Can not find stream ID =%d\n", id);
        return NULL;
    }
    return lsc->stm[i].fname;
}

Sint32 LSC_GetStmStat(LSC lsc, Sint32 id)
{
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return -1;
    }
    for (i = 0; i < LSC_MAX_STM; i++) {
        if (lsc->stm[i].id == id) {
            break;
        }
    }
    if (i == LSC_MAX_STM) {
        LSC_CallErrFunc("E0012: Can not find stream ID =%d\n", id);
        return -1;
    }
    return lsc->stm[i].stat;
}

Sint32 LSC_GetStmRdSct(LSC lsc, Sint32 id)
{
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return 0;
    }
    for (i = 0; i < LSC_MAX_STM; i++) {
        if (lsc->stm[i].id == id) {
            break;
        }
    }
    if (i == LSC_MAX_STM) {
        LSC_CallErrFunc("E0012: Can not find stream ID =%d\n", id);
        return 0;
    }
    return lsc->stm[i].rdsct;
}

void LSC_SetFlowLimit(LSC lsc, Sint32 min)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return;
    }
    if (min < 0 || min > lsc->bufsize) {
        LSC_CallErrFunc("E0010: Illigal parameter min=%d\n", min);
        return;
    }
    lsc->flowlim = min;
}

Sint32 LSC_GetFlowLimit(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return -1;
    }
    return lsc->flowlim;
}

void LSC_EntryChgStatFunc(LSC_STATFN func, void *obj1, void *obj2)
{
    if (func == NULL) {
        lsc_stat_func = NULL;
        lsc_stat_obj1 = NULL;
        lsc_stat_obj2 = NULL;
    } else {
        lsc_stat_func = func;
        lsc_stat_obj1 = obj1;
        lsc_stat_obj2 = obj2;
    }
}

void LSC_CallStatFunc(void)
{
    if (lsc_stat_func != NULL) {
        lsc_stat_func(lsc_stat_obj1, lsc_stat_obj2);
    }
}

void LSC_SetLpFlg(LSC lsc, Sint32 flg)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL\n");
        return;
    }
    lsc->lpflg = flg;
}
