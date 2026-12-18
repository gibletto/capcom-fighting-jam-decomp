/* CRI LSC's server: moves the file at the head of each loader's queue from waiting to read to done. */
#include "cri_lsc.h"
#include "stddef.h"
#include "string.h"

/* starts the stream on the waiting file */
void lsc_StatWait(LSC lsc)
{
    LSC_STM *stm;
    Char8 *fname;
    Sint32 sum;
    Uint32 len;
    Uint32 i;

    stm = &lsc->stm[lsc->rpos];
    if (lsc->nstm <= 0) {
        return;
    }
    ADXSTM_StopNw(lsc->adxstm);
    ADXSTM_ReleaseFileNw(lsc->adxstm);
    fname = stm->fname;
    len = strlen(fname);
    sum = 0;
    for (i = 0; i < len; i++) {
        sum += (Uint8)fname[i];
    }
    if (sum != stm->fsum) {
        LSC_CallErrFunc("E0013: '%s' is different from entry file name.(LSC_ExecServer)\n", stm->fname);
        return;
    }
    ADXSTM_BindFileNw(lsc->adxstm, stm->fname, stm->dir, stm->ofst, stm->nsct);
    ADXSTM_SetEos(lsc->adxstm, stm->nsct);
    lsc->eos = stm->nsct;
    stm->rdsct = 0;
    lsc->reading = 0;
    ADXSTM_SetBufSize(lsc->adxstm, lsc->flowlim, lsc->bufsize);
    ADXSTM_Seek(lsc->adxstm, 0);
    ADXSTM_Start(lsc->adxstm);
    lsc->reading = 1;
    stm->stat = LSC_STM_STAT_READ;
}

/* follows the stream */
void lsc_StatRead(LSC lsc)
{
    LSC_STM *stm;
    Sint32 stat;

    if (lsc->adxstm == NULL) {
        LSC_CallErrFunc("E0007: lsc->fp=NULL\n");
        return;
    }
    stm = &lsc->stm[lsc->rpos];
    stat = ADXSTM_GetStat(lsc->adxstm);
    if (stat == ADXSTM_STAT_ERROR) {
        lsc->stat = LSC_STAT_ERR;
    } else if (stat == ADXSTM_STAT_READING) {
        stm->rdsct = ADXSTM_Tell(lsc->adxstm);
    } else if (stat == ADXSTM_STAT_READEND) {
        stm->rdsct = lsc->eos;
        stm->stat = LSC_STM_STAT_END;
    }
}

/* takes the read file off the queue, and with the loop flag puts it back on the end */
void lsc_StatEnd(LSC lsc)
{
    LSC_STM *stm;
    Char8 *fname;
    void *dir;
    Sint32 ofst;
    Sint32 nsct;

    fname = NULL;
    dir = NULL;
    ofst = 0;
    nsct = 0;
    if (lsc->adxstm == NULL) {
        return;
    }
    if (lsc->lpflg == 1) {
        stm = &lsc->stm[lsc->rpos];
        fname = stm->fname;
        dir = stm->dir;
        ofst = stm->ofst;
        nsct = stm->nsct;
    }
    lsc->rpos = (lsc->rpos + 1) % LSC_MAX_STM;
    lsc->nstm--;
    if (lsc->nstm <= 0) {
        LSC_CallStatFunc();
        lsc->stat = LSC_STAT_END;
    }
    if (lsc->lpflg == 1) {
        LSC_EntryFileRange(lsc, fname, dir, ofst, nsct);
    }
}

void lsc_ExecHndl(LSC lsc)
{
    if (lsc->pause != 1 && lsc->stat == LSC_STAT_EXEC && lsc->nstm > 0) {
        if (lsc->stm[lsc->rpos].stat == LSC_STM_STAT_READ) {
            lsc_StatRead(lsc);
        }
        if (lsc->stm[lsc->rpos].stat == LSC_STM_STAT_END) {
            lsc_StatEnd(lsc);
        }
        if (lsc->stm[lsc->rpos].stat == LSC_STM_STAT_WAIT) {
            lsc_StatWait(lsc);
        }
    }
}
