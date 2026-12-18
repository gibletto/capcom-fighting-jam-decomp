/* CRI ADXT: the talk's server, stepping it through its states, looping it, and catching it when it stalls. */
#include "cri_adxps2.h"
#include "cri_adxt.h"
#include "cri_lsc.h"
#include "cri_sj.h"
#include "stddef.h"
#include "string.h"

#define ADXT_ERRNUM_LEN 16 /* two numbers, as text */
#define ADXT_EOS_NONE 0x7FFFFFFF /* the stream reads to the end of the file */
#define ADXT_READ_ALL 0x7FFFFFFF
#define ADXT_MIN_NDATA 64 /* fewer bytes or samples than this and the joint is as good as empty */
#define ADXT_STALL_SEC 5  /* seconds a talk may go without decoding before it is in error */
#define ADXT_STARVE_SEC 20 /* and, before it plays, without data */

Sint32 adxt_dbg_nch = 0;
Sint32 adxt_dbg_ndt = 0;
Sint32 adxt_dbg_rna_ndata = 0;

extern volatile Sint32 adxt_vsync_cnt; /* volatile here, as where it is defined; adx_tlk reads it as plain */

/* the loop's end: go back to its start, in the decoder and, playing from memory, in the input */
void adxt_trap_entry_lps(void *obj)
{
    ADXT adxt = obj;
    ADXSJD sjd = adxt->sjd;
    Sint32 stpos = ADXSJD_GetLpStartPos(sjd);
    Sint32 stofst = ADXSJD_GetLpStartOfst(sjd);
    Sint32 endpos = ADXSJD_GetLpEndPos(sjd);

    ADXSJD_TakeSnapshot(sjd);
    ADXSJD_SetTrapCnt(sjd, 0);
    adxt->trpnsmpl = endpos - stpos;
    ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl);
    ADXSJD_SetTrapDtLen(sjd, stofst);
    ADXSJD_SetDecPos(sjd, stpos);
    ADXSJD_EntryTrapFunc(sjd, adxt_trap_entry, adxt);
}

void adxt_trap_entry(void *obj)
{
    ADXT adxt = obj;
    ADXSJD sjd = adxt->sjd;
    SJ sji = adxt->sji;
    SJCK ck;
    Sint32 stpos = ADXSJD_GetLpStartPos(sjd);
    Sint32 stofst = ADXSJD_GetLpStartOfst(sjd);
    Sint32 endpos = ADXSJD_GetLpEndPos(sjd);

    if (adxt->stm == NULL && adxt->lpflg == 0) {
        ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
        return;
    }
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, adxt->lp_skiplen, &ck);
    if (ck.len < adxt->lp_skiplen) {
        ADXERR_CallErrFunc1("E8101201 adxt_trap_entry: not enough data");
    }
    sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck);
    ADXSJD_SetTrapCnt(sjd, 0);
    adxt->trpnsmpl = endpos - stpos;
    ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl);
    ADXSJD_SetTrapDtLen(sjd, stofst);
    ADXSJD_SetDecPos(sjd, stpos);
    if (adxt->pmode == ADXT_PMODE_MEM) {
        sji->vtbl->Reset(sji);
        sji->vtbl->GetChunk(sji, SJ_LIN_DATA, stofst, &ck);
        sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck);
    }
    ADXSJD_RestoreSnapshot(sjd);
    adxt->lpcnt++;
}

/* the stream has read to the loop's end: read the loop again, or no more */
void adxt_eos_entry(void *obj)
{
    ADXT adxt = obj;
    ADXSTM stm = adxt->stm;
    ADXSJD sjd = adxt->sjd;
    Sint32 ofst;

    if (stm == NULL || sjd == NULL) {
        return;
    }
    ofst = ADXSJD_GetLpStartOfst(sjd);
    if (adxt->lpflg == 0) {
        ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
        ADXSTM_SetEos(adxt->stm, ADXT_EOS_NONE);
    } else {
        ADXSTM_Seek(stm, ofst / ADXT_SCT_LEN);
    }
}

/* the voices' pans: the talk's added to the data's, left and right apart when neither says */
void adxt_set_outpan(ADXT adxt)
{
    Sint32 nch = ADXSJD_GetNumChan(adxt->sjd);
    Sint32 defpan[ADXT_MAX_NCH];
    Sint32 ch;

    for (ch = 0; ch < ADXT_MAX_NCH; ch++) {
        defpan[ch] = ADXSJD_GetDefPan(adxt->sjd, ch);
    }
    if (nch == 1) {
        if (adxt->outpan[0] == ADXT_PAN_AUTO && defpan[0] == ADXT_PAN_AUTO) {
            ADXRNA_SetOutPan(adxt->rna, 0, 0);
        } else if (adxt->outpan[0] != ADXT_PAN_AUTO && defpan[0] == ADXT_PAN_AUTO) {
            ADXRNA_SetOutPan(adxt->rna, 0, adxt->outpan[0]);
        } else if (adxt->outpan[0] == ADXT_PAN_AUTO) {
            ADXRNA_SetOutPan(adxt->rna, 0, defpan[0]);
        } else {
            ADXRNA_SetOutPan(adxt->rna, 0, (Sint16)(adxt->outpan[0] & 0xFFFF) + defpan[0]); /* read again */
        }
        return;
    }
    if (adxt->outpan[0] == ADXT_PAN_AUTO && defpan[0] == ADXT_PAN_AUTO) {
        ADXRNA_SetOutPan(adxt->rna, 0, ADXT_PAN_LEFT);
    } else if (adxt->outpan[0] != ADXT_PAN_AUTO && defpan[0] == ADXT_PAN_AUTO) {
        ADXRNA_SetOutPan(adxt->rna, 0, adxt->outpan[0]);
    } else if (adxt->outpan[0] == ADXT_PAN_AUTO) {
        ADXRNA_SetOutPan(adxt->rna, 0, defpan[0]);
    } else {
        ADXRNA_SetOutPan(adxt->rna, 0, adxt->outpan[0] + defpan[0]);
    }
    if (adxt->outpan[1] == ADXT_PAN_AUTO && defpan[1] == ADXT_PAN_AUTO) {
        ADXRNA_SetOutPan(adxt->rna, 1, ADXT_PAN_RIGHT);
    } else if (adxt->outpan[1] != ADXT_PAN_AUTO && defpan[1] == ADXT_PAN_AUTO) {
        ADXRNA_SetOutPan(adxt->rna, 1, adxt->outpan[1]);
    } else if (adxt->outpan[1] == ADXT_PAN_AUTO) {
        ADXRNA_SetOutPan(adxt->rna, 1, defpan[1]);
    } else {
        ADXRNA_SetOutPan(adxt->rna, 1, (Sint16)(adxt->outpan[1] & 0xFFFF) + defpan[1]);
    }
}

/* the data has ended: with the link switch on and another file's header after its footer, decode on into that */
void adxt_nlp_trap_entry(void *obj)
{
    ADXT adxt = obj;
    ADXSJD sjd = adxt->sjd;
    SJ sji = adxt->sji;
    SJCK ck1;
    SJCK rest1;
    SJCK ck2;
    SJCK rest2;
    Sint16 len;
    Sint16 len2;
    Sint32 ofst;
    Sint32 ofst2;
    Sint32 found;
    Sint32 found2;

    if (adxt->lnkflg == 0) {
        return;
    }
    len2 = 0;
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, ADXT_READ_ALL, &ck1);
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, ADXT_READ_ALL, &ck2);
    if (ADX_DecodeFooter(ck1.data, ck1.len, &len) != 0) {
        ADXT_SetLnkSw(adxt, 0);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck2);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck1);
        return;
    }
    ofst = len;
    found = ADX_ScanInfoCode(ck1.data + ofst, ck1.len - ofst, &len);
    found2 = -1;
    if (found != 0) {
        found2 = ADX_ScanInfoCode(ck2.data, ck2.len, &len2);
    }
    ofst += len;
    ofst2 = len2;
    if (found != 0 && found2 != 0) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck2);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck1);
        ADXT_SetLnkSw(adxt, 0);
        return;
    } else if (found == 0) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck2);
        SJ_SplitChunk(&ck1, ofst, &ck1, &rest1);
        sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck1);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &rest1);
    } else {
        sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck1);
        SJ_SplitChunk(&ck2, ofst2, &ck2, &rest2);
        sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck2);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &rest2);
    }
    adxt->decofst += ADXSJD_GetDecNumSmpl(sjd);
    ADXSJD_Stop(sjd);
    ADXSJD_Start(sjd);
    ADXSJD_ExecHndl(sjd);
    if (ADXSJD_GetStat(sjd) != ADXSJD_STAT_DECODE) {
        ADXT_SetLnkSw(adxt, 0);
        return;
    }
    ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
    ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
    ADXSJD_SetTrapDtLen(sjd, 0);
    ADXSJD_SetTrapCnt(sjd, 0);
}

/* starts the stream, then waits for the header and sets the voices from it */
void adxt_stat_decinfo(ADXT adxt)
{
    Sint32 sctlen = ADXT_SCT_LEN;
    ADXSJD sjd = adxt->sjd;
    Char8 num[ADXT_ERRNUM_LEN * 2];
    Sint32 transps = 0;
    Sint32 detune = 0;
    Sint32 nch;
    Sint32 sfreq;
    Sint32 nloop;
    Sint32 nsmpl;
    Sint32 blklen;
    Sint32 endofst;

    if ((adxt->pmode == ADXT_PMODE_FNAME || adxt->pmode == ADXT_PMODE_AFS) && adxt->stmstart == 1) {
        if (ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_READING) {
            return;
        }
        if (adxt->sjf != NULL) {
            adxt->sjf->vtbl->Reset(adxt->sjf);
        }
        adxt_start_stm(adxt, adxt->fname, adxt->dir, adxt->ofst, adxt->nsct);
        adxt->stmstart = 0;
    }
    if (ADXSJD_GetStat(sjd) != ADXSJD_STAT_DECODE) {
        return;
    }
    nch = ADXSJD_GetNumChan(sjd);
    if (nch > adxt->maxnch) {
        ADXERR_ItoA2(nch, adxt->maxnch, num, ADXT_ERRNUM_LEN);
        ADXERR_CallErrFunc2("E9081001 adxt_stat_decinfo: can't play this number of channels", num);
        ADXT_Stop(adxt);
        return;
    }
    sfreq = ADXSJD_GetSfreq(sjd);
    nloop = ADXSJD_GetNumLoop(sjd);
    if (nloop > 0) {
        adxt->maxdecsmpl = sfreq / adxt->svrfreq * 3;
    } else {
        adxt->maxdecsmpl = sfreq / adxt->svrfreq * 3 / 2;
    }
    blklen = ADXSJD_GetBlkSmpl(sjd) * 2;
    adxt->maxdecsmpl = (adxt->maxdecsmpl + blklen) / blklen * blklen;
    ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
    if (nloop > 0) {
        if (adxt->pmode == ADXT_PMODE_MEM) {
            adxt->lp_skiplen = 0;
        } else {
            endofst = ADXSJD_GetLpEndOfst(sjd);
            adxt->lp_skiplen = sctlen - endofst % sctlen;
            adxt->lp_skiplen %= sctlen;
            adxt->lesct = (endofst + sctlen - 1) / sctlen;
            ADXSTM_SetEos(adxt->stm, adxt->lesct);
            ADXSTM_EntryEosFunc(adxt->stm, adxt_eos_entry, adxt);
        }
        ADXSJD_GetLpEndPos(sjd);
        adxt->trpnsmpl = ADXSJD_GetLpStartPos(sjd);
        ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl);
        ADXSJD_SetTrapDtLen(sjd, 0);
        ADXSJD_SetTrapCnt(sjd, 0);
        ADXSJD_EntryTrapFunc(sjd, adxt_trap_entry_lps, adxt);
    } else {
        if (adxt->stm != NULL) {
            ADXSTM_SetEos(adxt->stm, ADXT_EOS_NONE);
        }
        ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
        ADXSJD_SetTrapDtLen(sjd, 0);
        ADXSJD_SetTrapCnt(sjd, 0);
        ADXSJD_EntryTrapFunc(sjd, adxt_nlp_trap_entry, adxt);
    }
    sfreq = ADXSJD_GetSfreq(sjd);
    nch = ADXSJD_GetNumChan(sjd);
    nsmpl = ADXSJD_GetTotalNumSmpl(sjd);
    ADXRNA_SetBitPerSmpl(adxt->rna, ADXSJD_GetOutBps(sjd));
    ADXRNA_SetSfreq(adxt->rna, sfreq);
    ADXRNA_SetNumChan(adxt->rna, nch);
    ADXRNA_SetTotalNumSmpl(adxt->rna, nsmpl);
    ADXRNA_SetOutVol(adxt->rna, adxt->outvol + ADXSJD_GetDefOutVol(adxt->sjd));
    ADXT_GetTranspose(adxt, &transps, &detune);
    if (transps != 0 || detune != 0) {
        ADXT_SetTranspose(adxt, transps, detune);
    }
    adxt_set_outpan(adxt);
    if (adxt->amp != NULL) {
        ADXAMP_SetSfreq(adxt->amp, sfreq);
    }
    if (ADXSJD_GetFormat(sjd) == ADXB_FMT_SPSD) {
        ADXRNA_SetStmHdInfo(adxt->rna, ADXSJD_GetSpsdInfo(sjd));
    }
    ADXRNA_SetTransSw(adxt->rna, 1);
    adxt->stat = ADXT_STAT_PREP;
}

/* waits for enough samples, then plays; once decoding has ended, pads the output with silence */
void adxt_stat_prep(ADXT adxt)
{
    ADXRNA rna = adxt->rna;
    ADXSJD sjd = adxt->sjd;
    Sint32 ndata = ADXRNA_GetNumData(rna);
    Sint32 nroom = ADXRNA_GetNumRoom(rna);
    Sint32 nch;
    Sint32 len;
    Sint32 ch;
    SJ sj;
    SJCK ck;

    if (ndata >= adxt->maxdecsmpl * 2 || ADXSJD_GetBlkSmpl(sjd) >= nroom ||
        ADXSJD_GetStat(adxt->sjd) == ADXSJD_STAT_DECEND) {
        if (adxt->pstwait_flag == 0) {
            if (adxt->pause_flag == 0) {
                ADXRNA_SetPlaySw(rna, 1);
                adxt->tvofst = 0;
                adxt->svcnt = adxt_vsync_cnt;
            }
            adxt->stat = ADXT_STAT_PLAYING;
        }
        adxt->pstready_flag = 1;
    }
    if (ADXSJD_GetStat(adxt->sjd) != ADXSJD_STAT_DECEND) {
        return;
    }
    nch = ADXT_GetNumChan(adxt);
    len = adxt->maxdecsmpl * nch * sizeof(Sint16);
    for (ch = 0; ch < nch; ch++) {
        sj = adxt->sjo[ch];
        sj->vtbl->GetChunk(sj, SJ_LIN_FREE, len, &ck);
        memset(ck.data, 0, ck.len);
        sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
    }
}

/* decoding has ended once the decoder has and the output is nearly empty */
void adxt_stat_playing(ADXT adxt)
{
    SJ sj;
    Sint32 nch;
    Sint32 ch;

    if (ADXSJD_GetStat(adxt->sjd) != ADXSJD_STAT_DECEND) {
        return;
    }
    nch = ADXSJD_GetNumChan(adxt->sjd);
    adxt_dbg_nch = nch;
    for (ch = 0; ch < nch; ch++) {
        sj = adxt->sjo[ch];
        adxt_dbg_ndt = sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
        if (adxt_dbg_ndt >= ADXT_MIN_NDATA) {
            break;
        }
    }
    if (ch == nch) {
        adxt->padsmpl = 0;
        adxt->stat = ADXT_STAT_DECEND;
    }
}

/* fills the output with silence until the voices have played the last sample */
void adxt_stat_decend(ADXT adxt)
{
    SJCK ck[ADXT_MAX_NCH];
    SJCK rest[ADXT_MAX_NCH];
    Sint32 nch;
    Sint32 nsmpl;
    Sint32 ndata;
    Sint32 n;
    Sint32 ch;

    adxt_dbg_rna_ndata = ADXRNA_GetNumData(adxt->rna);
    nch = ADXSJD_GetNumChan(adxt->sjd);
    ADXCRS_Lock();
    nsmpl = adxt->maxdecsmpl;
    for (ch = 0; ch < nch; ch++) {
        adxt->sjo[ch]->vtbl->GetChunk(adxt->sjo[ch], SJ_LIN_FREE, nsmpl * 2, &ck[ch]);
        if (ck[ch].len / sizeof(Sint16) < nsmpl) {
            nsmpl = ck[ch].len / sizeof(Sint16);
        }
    }
    for (ch = 0; ch < nch; ch++) {
        SJ_SplitChunk(&ck[ch], nsmpl * 2, &ck[ch], &rest[ch]);
        memset(ck[ch].data, 0, ck[ch].len);
        adxt->sjo[ch]->vtbl->PutChunk(adxt->sjo[ch], SJ_LIN_DATA, &ck[ch]);
        adxt->sjo[ch]->vtbl->UngetChunk(adxt->sjo[ch], SJ_LIN_FREE, &rest[ch]);
    }
    adxt->padsmpl += nsmpl;
    ADXCRS_Unlock();
    ndata = 0;
    for (ch = 0; ch < nch; ch++) {
        n = adxt->sjo[ch]->vtbl->GetNumData(adxt->sjo[ch], SJ_LIN_DATA) / sizeof(Sint16);
        if (n >= ndata) {
            ndata = n;
        }
    }
    if (ndata + ADXRNA_GetNumData(adxt->rna) - adxt->padsmpl <= 0) {
        ADXRNA_SetTransSw(adxt->rna, 0);
        ADXRNA_SetPlaySw(adxt->rna, 0);
        PS2RNA_SetDiscardSw(adxt->rna, 1);
        adxt->stat = ADXT_STAT_PLAYEND;
    }
}

void adxt_stat_playend(ADXT adxt)
{
}

/* starts the talk again from the start of its data */
void adxt_RcvrReplay(ADXT adxt)
{
    Sint32 ch;

    ADXCRS_Lock();
    ADXRNA_SetTransSw(adxt->rna, 0);
    ADXRNA_SetPlaySw(adxt->rna, 0);
    ADXSJD_Stop(adxt->sjd);
    ADXCRS_Unlock();
    if (adxt->stm != NULL) {
        ADXSTM_Stop(adxt->stm);
        adxt->sji->vtbl->Reset(adxt->sji);
    }
    ADXCRS_Lock();
    for (ch = 0; ch < adxt->maxnch; ch++) {
        adxt->sjo[ch]->vtbl->Reset(adxt->sjo[ch]);
    }
    if (adxt->stm != NULL) {
        ADXSTM_Seek(adxt->stm, 0);
        ADXSTM_Start(adxt->stm);
    }
    adxt_start_sj(adxt, adxt->sji);
    ADXCRS_Unlock();
}

/* a talk is in error when it stops decoding or starves, and is stopped or started again as autorcvr says */
void ADXT_ExecErrChk(ADXT adxt)
{
    Sint32 stat = adxt->stat;
    Sint32 ndec;
    Sint32 ndata;

    if (stat == ADXT_STAT_PLAYING && adxt->pause_flag == 0 && ADXSJD_GetStat(adxt->sjd) != stat) {
        ndec = ADXSJD_GetDecNumSmpl(adxt->sjd);
        if (adxt->edecpos == ndec) {
            adxt->edeccnt++;
            if (adxt->edeccnt > adxt->svrfreq * ADXT_STALL_SEC) {
                adxt->ercode = -2;
            }
        } else {
            adxt->edeccnt = 0;
        }
        adxt->edecpos = ndec;
        if (adxt->ercode != 0) {
            if (adxt->autorcvr == 1 || adxt->autorcvr == 2) {
                ADXT_Stop(adxt);
            }
            if (adxt->autorcvr != 0) {
                adxt->ercode = 0;
                adxt->edeccnt = 0;
            }
        }
    } else {
        adxt->edeccnt = 0;
    }
    if (stat >= ADXT_STAT_DECINFO && stat <= ADXT_STAT_PLAYING && adxt->pause_flag == 0 &&
        ADXSJD_GetStat(adxt->sjd) != ADXSJD_STAT_DECEND) {
        if (adxt->sji != NULL) {
            ndata = adxt->sji->vtbl->GetNumData(adxt->sji, SJ_LIN_DATA);
        } else {
            ndata = 0;
        }
        if (ndata < ADXT_MIN_NDATA) {
            adxt->eshrtcnt++;
            if (stat == ADXT_STAT_PLAYING) {
                if (adxt->eshrtcnt > adxt->svrfreq * ADXT_STALL_SEC) {
                    adxt->ercode = -1;
                }
            } else {
                if (adxt->eshrtcnt > adxt->svrfreq * ADXT_STARVE_SEC) {
                    adxt->ercode = -1;
                }
            }
            if (adxt->ercode != 0) {
                if (adxt->autorcvr == 1) {
                    ADXT_Stop(adxt);
                } else if (adxt->autorcvr == 2) {
                    adxt_RcvrReplay(adxt);
                }
                if (adxt->autorcvr != 0) {
                    adxt->ercode = 0;
                    adxt->eshrtcnt = 0;
                }
            }
        } else {
            adxt->eshrtcnt = 0;
        }
    } else {
        adxt->eshrtcnt = 0;
    }
    if (adxt->stm != NULL && ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_ERROR) {
        if (adxt->autorcvr == 1) {
            ADXT_Stop(adxt);
        } else if (adxt->autorcvr == 2) {
            adxt_RcvrReplay(adxt);
        }
        if (adxt->autorcvr != 0) {
            adxt->ercode = 0;
            adxt->eshrtcnt = 0;
        }
    }
}

void ADXT_ExecRdErrChk(ADXT adxt)
{
    if (adxt->stm != NULL && ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_ERROR) {
        adxt->ercode = -1;
        adxt->stat = ADXT_STAT_ERROR;
    }
    if (adxt->lsc != NULL && LSC_GetStat(adxt->lsc) == LSC_STAT_ERR) {
        adxt->ercode = -1;
        adxt->stat = ADXT_STAT_ERROR;
    }
}

/* tells the decoder there is no more data once the input has all been read */
void ADXT_ExecRdCompChk(ADXT adxt)
{
    if (adxt->stm == NULL || ADXT_GetStat(adxt) == ADXT_STAT_STOP) {
        return;
    }
    switch (adxt->pmode) {
    case ADXT_PMODE_FNAME:
    case ADXT_PMODE_AFS:
        if (ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_READEND) {
            ADXSJD_TermSupply(adxt->sjd);
        }
        break;
    case ADXT_PMODE_MEM:
        ADXSJD_TermSupply(adxt->sjd);
        break;
    case ADXT_PMODE_SJ:
    case ADXT_PMODE_SLFILE:
        break;
    }
}

void ADXT_ExecHndl(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080842 ADXT_ExecHndl: parameter error");
        return;
    }
    if (adxt->stat == ADXT_STAT_PLAYING) {
        adxt_stat_playing(adxt);
    } else if (adxt->stat == ADXT_STAT_DECINFO) {
        adxt_stat_decinfo(adxt);
    } else if (adxt->stat == ADXT_STAT_PREP) {
        adxt_stat_prep(adxt);
    } else if (adxt->stat == ADXT_STAT_DECEND) {
        adxt_stat_decend(adxt);
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        adxt_stat_playend(adxt);
    }
    ADXT_ExecRdCompChk(adxt);
    ADXT_ExecRdErrChk(adxt);
}

/* whether the stream, the talk's own or LSC's, is reading */
Sint32 ADXT_GetStatRead(ADXT adxt)
{
    if (adxt == NULL) {
        return 0;
    }
    if (adxt->stm == NULL) {
        if (adxt->lsc == NULL) {
            return 0;
        }
        if (adxt->lsc->adxstm != NULL) {
            return ADXSTM_GetReadFlg(adxt->lsc->adxstm);
        }
        return 0;
    }
    return ADXSTM_GetReadFlg(adxt->stm);
}
