/* CRI ADXSTM: a stream. The file system server reads a file a request's worth of sectors at a time into an SJ's
   free space and puts it on the SJ's data line. Its handles come from two pools of adxstmf_obj: the real-time
   streams, which read little at a time, and the normal ones. */
#include "cri_adxt.h"
#include "cri_svm.h"
#include "stddef.h"
#include "string.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define ADXSTM_RT_MAX_SCT 256 /* a stream reading less than this a time is a real-time one */
#define ADXSTM_RQ_SCT 512     /* a request's sectors until SetReqRdSize */

Sint32 adxstmf_rtim_ofst = 0;
Sint32 adxstmf_rtim_num = 16;
Sint32 adxstmf_nrml_ofst = 16;
Sint32 adxstmf_nrml_num = 24;
volatile Sint32 adxstmf_execsvr_flg = 0; /* 1: a server is working the handles */
Sint32 adxstmf_num_rtry = -1; /* the failed reads a stream takes before its error, none if negative */
Sint32 adxstm_sj_internal_error_cnt = 0;
ADXSTM_OBJ adxstmf_obj[ADXSTM_MAX_OBJ] = {0};

void ADXT_SetupRtimeNumStm(Sint32 num)
{
    adxstmf_rtim_num = num;
}

/* the normal pool is the last num handles */
void ADXT_SetupNrmlNumStm(Sint32 num)
{
    adxstmf_nrml_ofst = ADXSTM_MAX_OBJ - num;
    adxstmf_nrml_num = num;
}

Sint32 ADXSTM_Init(void)
{
    memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
    return 1;
}

void ADXSTM_Reset(void)
{
}

void ADXSTM_Finish(void)
{
}

/* A handle from a pool, set up for a stream of flen bytes from sector ofst of cvfs into sj. */
void ADXSTMF_SetupHandleMember(ADXSTM stm, CVFS cvfs, Sint32 ofst, Sint32 flen, SJ sj)
{
    Sint32 nsct;

    ADXCRS_Lock();
    stm->cvfs = cvfs;
    stm->ofst = ofst;
    stm->rqsct = ADXSTM_RQ_SCT;
    stm->sj = sj;
    stm->flen = flen;
    stm->stat = ADXSTM_STAT_STOP;
    nsct = flen / ADXT_SCT_LEN;
    if (flen - nsct * ADXT_SCT_LEN > 0) {
        nsct++;
    }
    stm->fsct = nsct;
    stm->cursct = 0;
    stm->maxsct = ADXSTM_NSCT_ALL;
    stm->eos = nsct;
    stm->rdflg = 0;
    if (sj != NULL) {
        stm->bsize_min = stm->bsize_max = stm->bsize =
            sj->vtbl->GetNumData(sj, SJ_LIN_FREE) + sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
    }
    stm->used = 1;
    stm->pause = 0;
    ADXCRS_Unlock();
}

ADXSTM ADXSTMF_CreateCvfsRt(CVFS cvfs, Sint32 ofst, Sint32 flen, SJ sj)
{
    ADXSTM stm;
    Sint32 i;

    stm = NULL;
    for (i = 0; i < adxstmf_rtim_num; i++) {
        stm = &adxstmf_obj[adxstmf_rtim_ofst + i];
        if (stm->used == 0) {
            break;
        }
    }
    if (i == adxstmf_rtim_num) {
        return NULL;
    }
    ADXSTMF_SetupHandleMember(stm, cvfs, ofst, flen, sj);
    return stm;
}

ADXSTM ADXSTMF_CreateCvfs(CVFS cvfs, Sint32 ofst, Sint32 flen, SJ sj)
{
    ADXSTM stm;
    Sint32 i;

    stm = NULL;
    for (i = 0; i < adxstmf_nrml_num; i++) {
        stm = &adxstmf_obj[adxstmf_nrml_ofst + i];
        if (stm->used == 0) {
            break;
        }
    }
    if (i == adxstmf_nrml_num) {
        return NULL;
    }
    ADXSTMF_SetupHandleMember(stm, cvfs, ofst, flen, sj);
    return stm;
}

ADXSTM ADXSTM_Create(SJ sj, Sint32 maxsct)
{
    ADXSTM stm;

    if (maxsct < ADXSTM_RT_MAX_SCT) {
        stm = ADXSTMF_CreateCvfsRt(NULL, 0, 0, sj);
    } else {
        stm = ADXSTMF_CreateCvfs(NULL, 0, 0, sj);
    }
    return stm;
}

void ADXSTM_Destroy(ADXSTM stm)
{
    if (stm != NULL) {
        ADXSTM_Stop(stm);
        ADXSTM_ReleaseFile(stm);
        stm->used = 0;
        memset(stm, 0, sizeof(ADXSTM_OBJ));
    }
}

/* the server opens the file */
void ADXSTM_BindFileNw(ADXSTM stm, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct)
{
    SVM_Lock();
    stm->ofst = ofst;
    stm->flen = nsct * ADXT_SCT_LEN;
    stm->fsct = nsct;
    stm->fname = fname;
    stm->dir = dir;
    stm->bindflg = 1;
    SVM_Unlock();
}

void ADXSTM_BindFile(ADXSTM stm, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct)
{
    ADXSTM_BindFileNw(stm, fname, dir, ofst, nsct);
    do {
        ADXT_ExecFsSvr();
    } while (stm->bindflg != 0);
}

void ADXSTM_ReleaseFileNw(ADXSTM stm)
{
    ADXSTM_StopNw(stm);
    SVM_Lock();
    if (stm->opened == 1) {
        stm->closeflg = 1;
    }
    stm->bindflg = 0;
    SVM_Unlock();
}

void ADXSTM_ReleaseFile(ADXSTM stm)
{
    ADXSTM_Stop(stm);
    ADXSTM_ReleaseFileNw(stm);
    while (stm->opened != 0) {
        ADXT_ExecFsSvr();
    }
}

Sint32 ADXSTM_IsOpenedFile(ADXSTM stm)
{
    return stm->opened;
}

Sint32 ADXSTM_GetStat(ADXSTM stm)
{
    return stm->stat;
}

Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 pos)
{
    stm->cursct = pos;
    if (stm->fsct < pos) {
        stm->cursct = stm->fsct;
    }
    return stm->cursct;
}

Sint32 ADXSTM_Tell(ADXSTM stm)
{
    if (stm->cvfs == NULL) {
        return 0;
    }
    return stm->cursct;
}

void adxstm_start_sub(ADXSTM stm)
{
    stm->rdbyte = 0;
    stm->nrtry = 0;
    if (stm->fsct == 0) {
        stm->stat = ADXSTM_STAT_READEND;
    } else {
        stm->stat = ADXSTM_STAT_READING;
    }
    stm->rdflg = 0;
    stm->ck.data = NULL;
    stm->ck.len = 0;
    stm->startflg = 1;
}

Sint32 ADXSTM_Start(ADXSTM stm)
{
    ADXCRS_Lock();
    adxstm_start_sub(stm);
    stm->maxsct = ADXSTM_NSCT_ALL;
    ADXCRS_Unlock();
    return 1;
}

/* reads nsct sectors at most */
Sint32 ADXSTM_Start2(ADXSTM stm, Sint32 nsct)
{
    ADXCRS_Lock();
    adxstm_start_sub(stm);
    stm->maxsct = nsct;
    ADXCRS_Unlock();
    return 1;
}

/* a read that is out stops when it ends */
void ADXSTM_StopNw(ADXSTM stm)
{
    SVM_Lock();
    if (stm->stat == ADXSTM_STAT_READING && stm->rdflg == 1) {
        stm->stopflg = 1;
        if (stm->startflg == 1) {
            stm->startflg = 0;
        }
    } else {
        stm->stat = ADXSTM_STAT_STOP;
    }
    SVM_Unlock();
}

void ADXSTM_Stop(ADXSTM stm)
{
    ADXSTM_StopNw(stm);
    do {
        ADXT_ExecFsSvr();
    } while (stm->stat != ADXSTM_STAT_STOP || stm->ck.data != NULL);
}

void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj)
{
    stm->eosfn = func;
    stm->eosobj = obj;
}

/* a negative eos is the end of the file */
void ADXSTM_SetEos(ADXSTM stm, Sint32 eos)
{
    if (eos >= 0) {
        stm->eos = eos;
    } else {
        stm->eos = stm->fsct;
    }
}

void adxstm_sj_internal_error(void)
{
    adxstm_sj_internal_error_cnt++;
}

/* A reading stream's step: the read that is out is put on the SJ's data line when it ends; with none out, the
   next goes out into the SJ's free space. */
void adxstmf_stat_exec(ADXSTM stm)
{
    SJCK ck1;
    SJCK ck2;
    SJ sj;
    Sint32 stat;
    Sint32 nbyte;
    Sint32 fsct;
    Sint32 nsct;

    sj = stm->sj;
    stat = cvFsGetStat(stm->cvfs);
    SVM_Lock();
    if (stm->rdflg == 1) {
        if (stat == CVFS_STAT_COMPLETE) {
            stm->rdflg = 0;
            SVM_Unlock();
            nbyte = stm->rdsct * ADXT_SCT_LEN;
            SJ_SplitChunk(&stm->ck, nbyte, &ck1, &ck2);
            sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck1);
            sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &ck2);
            stm->cursct += stm->rdsct;
            stm->rdbyte += nbyte;
            stm->ck.data = NULL;
            stm->ck.len = 0;
            fsct = stm->fsct;
            if (stm->cursct == stm->eos && stm->eosfn != NULL) {
                stm->eosfn(stm->eosobj);
            }
            if (stm->cursct >= fsct || (stm->rdbyte / ADXT_SCT_LEN >= stm->maxsct && stm->maxsct < ADXSTM_NSCT_ALL)) {
                stm->stat = ADXSTM_STAT_READEND;
            }
            stm->nrtry = 0;
            return;
        } else if (stat == CVFS_STAT_ERR) {
            stm->rdflg = 0;
            SVM_Unlock();
            sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &stm->ck);
            stm->ck.data = NULL;
            stm->ck.len = 0;
        } else {
            SVM_Unlock();
            return;
        }
    } else {
        stm->rdflg = 1;
        stm->ck.data = NULL;
        stm->ck.len = 0;
        SVM_Unlock();
        if (stm->pause == 1) {
            stm->rdflg = 0;
            return;
        }
        if (stm->stopflg == 1) {
            stm->rdflg = 0;
            return;
        }
        if (stm->fsct == 0) {
            stm->stat = ADXSTM_STAT_READEND;
            stm->rdsct = 0;
            stm->rdflg = 0;
            return;
        }
        if (sj == NULL || sj->vtbl == NULL) {
            stm->rdflg = 0;
            adxstm_sj_internal_error();
            return;
        }
        if (stm->bsize - sj->vtbl->GetNumData(sj, SJ_LIN_FREE) >= stm->bsize_min) {
            stm->rdflg = 0;
            return;
        }
        sj->vtbl->GetChunk(sj, SJ_LIN_FREE, stm->bsize_max, &ck2);
        nsct = ck2.len / ADXT_SCT_LEN;
        nsct = MIN(nsct, stm->eos - stm->cursct);
        nsct = MIN(nsct, stm->fsct - stm->cursct);
        nsct = MIN(nsct, stm->rqsct);
        cvFsSeek(stm->cvfs, stm->ofst + stm->cursct, CVFS_SEEK_SET);
        stm->rdsct = cvFsReqRd(stm->cvfs, nsct, ck2.data);
        stm->ck.data = ck2.data;
        stm->ck.len = ck2.len;
        if (stm->rdsct > 0) {
            return;
        }
        sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &stm->ck);
        stm->ck.data = NULL;
        stm->ck.len = 0;
        stm->rdflg = 0;
        if (cvFsGetStat(stm->cvfs) != CVFS_STAT_ERR) {
            return;
        }
    }
    /* a read failed */
    if (adxstmf_num_rtry >= 0) {
        if (stm->nrtry >= adxstmf_num_rtry) {
            stm->stat = ADXSTM_STAT_ERROR;
        } else {
            stm->nrtry++;
        }
    }
}

/* A handle's step: what Stop, ReleaseFile and BindFile asked for, then the read. */
void ADXSTMF_ExecHndl(ADXSTM stm)
{
    CVFS cvfs;
    Sint32 nsct;
    Sint32 flen;

    if (stm->rdflg == 0) {
        if (stm->stopflg == 1) {
            stm->stopflg = 0;
            if (stm->startflg == 0) {
                stm->stat = ADXSTM_STAT_STOP;
            }
        }
        if (stm->closeflg == 1) {
            cvfs = stm->cvfs;
            if (cvfs != NULL) {
                stm->cvfs = NULL;
                cvFsClose(cvfs);
            }
            stm->closeflg = 0;
            stm->opened = 0;
        }
        SVM_Lock();
        if (stm->bindflg == 1) {
            stm->opened = 1;
            SVM_Unlock();
            if (stm->cvfs == NULL) {
                stm->cvfs = cvFsOpen(stm->fname, stm->dir, 0);
                if (stm->cvfs == NULL) {
                    ADXERR_CallErrFunc2("E02110501 adxstmf_stat_exec: can't open ", stm->fname);
                    stm->stat = ADXSTM_STAT_ERROR;
                    stm->opened = 0;
                    stm->bindflg = 0;
                    return;
                }
                /* the file's sectors: a stream bound to all of it gets them, others are cut to fit */
                cvFsSeek(stm->cvfs, 0, CVFS_SEEK_END);
                nsct = cvFsTell(stm->cvfs);
                cvFsSeek(stm->cvfs, 0, CVFS_SEEK_SET);
                flen = nsct * ADXT_SCT_LEN;
                if (stm->flen == ADXSTM_NSCT_ALL * ADXT_SCT_LEN) {
                    stm->flen = flen;
                    stm->fsct = nsct;
                } else {
                    if (stm->ofst > nsct) {
                        stm->ofst = nsct;
                    }
                    if (stm->fsct + stm->ofst > nsct) {
                        stm->fsct = nsct - stm->ofst;
                        stm->flen = stm->fsct * ADXT_SCT_LEN;
                    }
                }
                ADXSTM_Seek(stm, 0);
                stm->bindflg = 0;
            }
        } else {
            SVM_Unlock();
        }
        if (stm->startflg == 1) {
            stm->startflg = 0;
        }
    }
    if (stm->stat == ADXSTM_STAT_READING && stm->opened == 1) {
        adxstmf_stat_exec(stm);
    }
}

void ADXSTM_ExecServer(void)
{
    ADXSTM stm;
    Sint32 i;

    if (SVM_TestAndSet(&adxstmf_execsvr_flg) == 0) {
        return;
    }
    for (i = 0; i < ADXSTM_MAX_OBJ; i++) {
        stm = &adxstmf_obj[i];
        if (stm->used == 1) {
            ADXSTMF_ExecHndl(stm);
        }
    }
    adxstmf_execsvr_flg = 0;
}

Sint32 ADXSTM_GetCurOfst(ADXSTM stm, Sint32 *ofst)
{
    *ofst = ADXSTM_Tell(stm);
    return 1;
}

Sint32 ADXSTM_GetBufSize(ADXSTM stm, Sint32 *min, Sint32 *max)
{
    *min = stm->bsize_min;
    *max = stm->bsize_max;
    return 1;
}

SJ ADXSTM_GetSj(ADXSTM stm)
{
    return stm->sj;
}

Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 min, Sint32 max)
{
    stm->bsize_min = min;
    stm->bsize_max = max;
    return 1;
}

Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 nsct)
{
    stm->rqsct = nsct;
    return 1;
}

void ADXSTM_EntryErrFunc(ADXSTM stm, void (*func)(void *obj, Char8 *msg), void *obj)
{
}

Sint32 ADXSTM_GetFileLen(ADXSTM stm)
{
    return stm->flen;
}

Sint32 ADXSTM_GetFileSct(ADXSTM stm)
{
    return stm->fsct;
}

void ADXSTM_SetPause(ADXSTM stm, Sint32 sw)
{
    stm->pause = sw;
}

Sint32 ADXSTM_GetPause(ADXSTM stm)
{
    return stm->pause;
}

void ADXSTM_GetCvdfsStat(ADXSTM stm, Sint32 *stat)
{
    *stat = cvFsGetStat(stm->cvfs);
}

/* no sector addresses here */
Sint32 ADXSTM_GetFad(ADXSTM stm, Sint32 *fad)
{
    *fad = 0;
    return 1;
}

Sint32 ADXSTM_GetFsizeSct(Char8 *fname, Sint32 *nsct)
{
    Sint32 nbyte;
    Sint32 n;

    nbyte = cvFsGetFileSize(fname);
    n = nbyte / ADXT_SCT_LEN;
    *nsct = n;
    if (nbyte - n * ADXT_SCT_LEN > 0) {
        *nsct = n + 1;
    }
    return 1;
}

Sint32 ADXSTM_GetFsizeByte(Char8 *fname, Sint32 *nbyte)
{
    *nbyte = cvFsGetFileSize(fname);
    return 1;
}

void ADXSTM_SetSj(ADXSTM stm, SJ sj)
{
    stm->sj = sj;
    ADXCRS_Lock();
    stm->bsize = sj->vtbl->GetNumData(sj, SJ_LIN_FREE) + sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
    ADXCRS_Unlock();
    stm->bsize_max = stm->bsize;
    stm->bsize_min = stm->bsize;
}

void ADXSTM_SetRdSct(ADXSTM stm, Sint32 nsct)
{
    stm->fsct = nsct;
    stm->flen = nsct * ADXT_SCT_LEN;
}

void ADXSTM_SetOfst(ADXSTM stm, Sint32 ofst)
{
    stm->ofst = ofst;
    ADXSTM_Seek(stm, 0);
}

void ADXT_SetNumRetry(Sint32 num)
{
    adxstmf_num_rtry = num;
}

Sint32 ADXSTM_GetReadFlg(ADXSTM stm)
{
    return stm->rdflg;
}

/* opens the file now, working the handle itself while no server is */
void ADXSTM_OpenCvfs(ADXSTM stm)
{
    if (stm->fname == NULL) {
        return;
    }
    if (stm->cvfs != NULL) {
        return;
    }
    stm->bindflg = 1;
    do {
        if (SVM_TestAndSet(&adxstmf_execsvr_flg) == 1) {
            ADXSTMF_ExecHndl(stm);
            adxstmf_execsvr_flg = 0;
        }
    } while (stm->bindflg != 0);
}
