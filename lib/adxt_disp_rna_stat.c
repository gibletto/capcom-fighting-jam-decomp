/* CRI ADXT: a talk's handle: making it, starting and stopping it, and what it plays at. */
#include "cri_adxps2.h"
#include "cri_adxt.h"
#include "cri_lsc.h"
#include "eekernel.h"
#include "stddef.h"
#include "string.h"

#define ADXT_OBUF_SIZE 0x2000 /* samples in a channel's ring buffer */
#define ADXT_OBUF_DIST 0x2060 /* and from one channel's to the next */
#define ADXT_IBUF_XLEN 36     /* the stream buffer's extra room, past its sectors */
#define ADXT_FNAME_LEN 256    /* the file name's room, after the stream buffer */
#define ADXT_EOS_SCT 25    /* ADXSTM_SetEos's setting for a talk's stream */
#define ADXT_PL2_WORK_LEN 0x400

/* an ADX block: 32 samples of a channel in 18 bytes */
#define ADX_BLK_SMPL 32
#define ADX_BLK_LEN 18

/* the units ADXT_GetTime counts in, a second's worth */
#define ADXT_TIME_UNIT_NTSC 5994 /* hundredths of a field */
#define ADXT_TIME_UNIT_PAL 5000

Sint32 adxt_time_mode = 0; /* 0: time by the samples played, 1 or 2: by the fields shown, checked against them */
volatile Sint32 adxt_tsvr_enter_cnt = 0; /* the step ADXT_ExecServer is at, 0 when it isn't running */
Sint32 adxt_def_svrfreq = 0;
void (*ahxdetachfunc)(ADXT adxt) = NULL;
void (*ac3detachfunc)(ADXT adxt) = NULL;
void (*ac3stopfunc)(ADXT adxt) = NULL;
void (*pl2detachfunc)(ADXT adxt) = NULL;
Sint32 adxt_time_adjust_cnt = 0;
Sint32 adxt_time_adjust_sw = 1;
Sint32 adxt_svrcnt = 0;
Sint32 adxt_svrcnt_sjd = 0;
Sint32 adxt_svrcnt_rna = 0;
Sint32 adxt_svrcnt_adxf = 0;
Sint32 adxt_svrcnt_adxstm = 0;
Sint32 adxt_svrcnt_hndl = 0;
Sint32 adxt_mviop_f = 0;
Sint32 adxt_mviop_d = 0;
Sint32 adxt_mvtmp_d = 0;
Sint32 adxt_time_unit = 0;
Float32 adxt_diff_av = 0.0f; /* how far the samples' time is from the fields', in milliseconds */

/* prints how full the first channel's joints on the EE and the IOP are */
void adxt_disp_rna_stat(ADXT adxt)
{
    ADXRNA rna = adxt->rna;
    SJ sjiop = PS2RNA_GetSjiop(rna, 0);
    SJ sjtmp = PS2RNA_GetSjtmp(rna, 0);
    Sint32 ntmp0 = sjtmp->vtbl->GetNumData(sjtmp, SJ_LIN_DATA);
    Sint32 ntmp2 = sjtmp->vtbl->GetNumData(sjtmp, SJ_LIN_FREE);
    Sint32 niop0 = SJRMT_GetNumData(sjiop, SJ_LIN_DATA);
    Sint32 niop2 = SJRMT_GetNumData(sjiop, SJ_LIN_FREE);

    scePrintf("ntmp0=%4d, ntmp2=%4d, sum=%4d\n", ntmp0, ntmp2, ntmp0 + ntmp2);
    scePrintf("niop0=%4d, niop2=%4d, sum=%4d\n", niop0, niop2, niop0 + niop2);
    scePrintf("stat=%4d, ttl=%4d\n", adxt->stat, ntmp0 + ntmp2 + niop0 + niop2);
}

ADXT ADXT_Create(Sint32 maxnch, void *work, Sint32 worksize)
{
    ADXT adxt;
    Sint8 *wk = (Sint8 *)(((Uint32)work + 63) & ~63);
    Sint32 wksize = worksize - (wk - (Sint8 *)work);
    Sint32 nch;
    Sint32 i;
    Sint32 ch;

    if (maxnch < 0 || work == NULL || worksize < 0) {
        ADXERR_CallErrFunc1("E02080804 ADXT_Create: parameter error");
        return NULL;
    }
    nch = (maxnch == 4) ? 1 : maxnch;
    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        if (adxt_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXT_MAX_OBJ) {
        return NULL;
    }
    adxt = &adxt_obj[i];
    memset(adxt, 0, sizeof(ADXT_OBJ));
    adxt->maxnch = nch;
    adxt->ibuf = wk + nch * ADXT_OBUF_DIST * 2;
    adxt->ibufbsize = (wksize - nch * ADXT_OBUF_DIST * 2 - (ADXT_IBUF_XLEN + ADXT_FNAME_LEN)) / ADXT_SCT_LEN * ADXT_SCT_LEN;
    adxt->ibufxsize = ADXT_IBUF_XLEN;
    adxt->sji = NULL;
    adxt->fnbuf = (Char8 *)&adxt->ibuf[adxt->ibufbsize + adxt->ibufxsize];
    adxt->obuf = (Sint16 *)wk;
    adxt->obufsize = ADXT_OBUF_SIZE;
    adxt->obufdist = ADXT_OBUF_DIST;
    adxt->sjf = SJRBF_Create(adxt->ibuf, adxt->ibufbsize, adxt->ibufxsize);
    if (adxt->sjf == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    adxt->stm = ADXSTM_Create(adxt->sjf, 0);
    if (adxt->stm == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    for (ch = 0; ch < nch; ch++) {
        adxt->sjo[ch] = SJRBF_Create((Sint8 *)(adxt->obuf + adxt->obufdist * ch), adxt->obufsize * 2,
                                    (adxt->obufdist - adxt->obufsize) * 2);
        if (adxt->sjo[ch] == NULL) {
            ADXT_Destroy(adxt);
            return NULL;
        }
    }
    adxt->sjd = ADXSJD_Create(adxt->sjf, nch, adxt->sjo);
    if (adxt->sjd == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    adxt->rna = ADXRNA_Create(adxt->sjo, nch);
    if (adxt->rna == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    adxt->lsc = LSC_Create(adxt->sjf);
    if (adxt->lsc == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    LSC_SetStmHndl(adxt->lsc, adxt->stm);
    ADXCRS_Lock();
    adxt->svrfreq = adxt_def_svrfreq;
    adxt->maxsct = adxt->ibufbsize / ADXT_SCT_LEN;
    adxt->minsct = adxt->maxsct * 0.85f;
    adxt->outvol = 0;
    for (ch = 0; ch < nch; ch++) {
        adxt->outpan[ch] = ADXT_PAN_AUTO;
    }
    adxt->outbalance = 0;
    adxt->lpflg = 1;
    adxt->trp = 0;
    adxt->wpos = 0;
    adxt->mofst = 0;
    adxt->ercode = 0;
    adxt->edecpos = 0;
    adxt->edeccnt = 0;
    adxt->eshrtcnt = 0;
    adxt->autorcvr = 1;
    adxt->pause_flag = 0;
    adxt->time_ofst = 0;
    ADXT_SetLnkSw(adxt, 0);
    adxt->used = 1;
    ADXCRS_Unlock();
    return adxt;
}

/* a stereo talk with Dolby Pro Logic II, its work at the start of work */
ADXT ADXT_Create3D(void *work, Sint32 worksize)
{
    ADXT adxt = ADXT_Create(2, (Sint8 *)work + ADXT_PL2_WORK_LEN, worksize - ADXT_PL2_WORK_LEN);

    if (adxt == NULL) {
        return NULL;
    }
    ADXT_AttachDolbyProLogicII(adxt, work, ADXT_PL2_WORK_LEN);
    return adxt;
}

void adxt_detach_ahx(ADXT adxt)
{
    if (ahxdetachfunc != NULL) {
        ahxdetachfunc(adxt);
    }
}

void adxt_detach_ac3(ADXT adxt)
{
    if (ac3detachfunc != NULL) {
        ac3detachfunc(adxt);
    }
}

void adxt_detach_pl2(ADXT adxt)
{
    if (pl2detachfunc != NULL) {
        pl2detachfunc(adxt);
    }
}

void ADXT_Destroy(ADXT adxt)
{
    ADXRNA rna;
    ADXSJD sjd;
    ADXSTM stm;
    LSC lsc;
    struct _adxamp_obj *amp;
    SJ sj;
    SJ sjo;
    Sint32 i;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080805 ADXT_Destroy: parameter error");
        return;
    }
    adxt_detach_ahx(adxt);
    adxt_detach_ac3(adxt);
    adxt_detach_pl2(adxt);
    if (adxt->used == 1) {
        ADXT_Stop(adxt);
    }
    rna = adxt->rna;
    if (rna != NULL) {
        adxt->rna = NULL;
        ADXRNA_Destroy(rna);
    }
    sjd = adxt->sjd;
    if (sjd != NULL) {
        adxt->sjd = NULL;
        ADXSJD_Destroy(sjd);
    }
    stm = adxt->stm;
    if (stm != NULL) {
        adxt->stm = NULL;
        ADXSTM_EntryEosFunc(stm, NULL, NULL);
        ADXSTM_Destroy(stm);
    }
    lsc = adxt->lsc;
    if (lsc != NULL) {
        adxt->lsc = NULL;
        LSC_Destroy(lsc);
    }
    ADXCRS_Lock();
    sj = adxt->sjf;
    if (sj != NULL) {
        adxt->sjf = NULL;
        sj->vtbl->Destroy(sj);
    }
    for (i = 0; i < adxt->maxnch; i++) {
        sjo = adxt->sjo[i];
        if (sjo != NULL) {
            adxt->sjo[i] = NULL;
            sjo->vtbl->Destroy(sjo);
        }
        sj = adxt->ampsji[i];
        if (sj != NULL) {
            adxt->ampsji[i] = NULL;
            sj->vtbl->Destroy(sj);
        }
        sj = adxt->ampsjo[i];
        if (sj != NULL) {
            adxt->ampsjo[i] = NULL;
            sj->vtbl->Destroy(sj);
        }
    }
    amp = adxt->amp;
    if (amp != NULL) {
        adxt->amp = NULL;
        ADXAMP_Destroy(amp);
    }
    memset(adxt, 0, sizeof(ADXT_OBJ));
    adxt->used = 0;
    ADXCRS_Unlock();
}

void ADXT_DestroyAll(void)
{
    Sint32 i;

    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        if (adxt_obj[i].used == 1) {
            ADXT_Destroy(&adxt_obj[i]);
        }
    }
}

void ADXT_CloseAllHandles(void)
{
    ADXT_DestroyAll();
}

void adxt_start_sj(ADXT adxt, SJ sj)
{
    Sint32 i;

    for (i = 0; i < adxt->maxnch; i++) {
        adxt->sjo[i]->vtbl->Reset(adxt->sjo[i]);
    }
    ADXSJD_SetInSj(adxt->sjd, sj);
    adxt->sji = sj;
    ADXSJD_Start(adxt->sjd);
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->lesct = 0x7FFFFFFF;
    adxt->trpnsmpl = -1;
    adxt->lpcnt = 0;
    adxt->pstready_flag = 0;
    adxt->tvofst = 0;
    adxt->decofst = 0;
    adxt->svcnt = adxt_vsync_cnt;
    if (adxt->amp != NULL) {
        ADXAMP_Start(adxt->amp);
    }
}

void adxt_start_stm(ADXT adxt, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct)
{
    ADXSTM_SetBufSize(adxt->stm, adxt->minsct * ADXT_SCT_LEN, adxt->maxsct * ADXT_SCT_LEN);
    ADXSTM_SetEos(adxt->stm, ADXT_EOS_SCT);
    ADXSTM_EntryEosFunc(adxt->stm, NULL, NULL);
    ADXSTM_Seek(adxt->stm, 0);
    ADXSTM_StopNw(adxt->stm);
    ADXSTM_ReleaseFileNw(adxt->stm);
    ADXSTM_BindFileNw(adxt->stm, fname, dir, ofst, nsct);
    ADXSTM_Start(adxt->stm);
    adxt_start_sj(adxt, adxt->sjf);
}

void ADXT_StartSj(ADXT adxt, SJ sj)
{
    if (adxt == NULL || sj == NULL) {
        ADXERR_CallErrFunc1("E02080812 ADXT_StartSj: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    ADXCRS_Lock();
    adxt_start_sj(adxt, sj);
    adxt->pmode = ADXT_PMODE_SJ;
    ADXT_SetLnkSw(adxt, 1);
    ADXCRS_Unlock();
}

void ADXT_StopWithoutLsc(ADXT adxt)
{
    SJ sj;

    ADXCRS_Lock();
    ADXRNA_SetTransSw(adxt->rna, 0);
    ADXRNA_SetPlaySw(adxt->rna, 0);
    PS2RNA_SetDiscardSw(adxt->rna, 1);
    ADXSJD_Stop(adxt->sjd);
    if (adxt->pmode == ADXT_PMODE_MEM) {
        sj = adxt->sji;
        if (sj != NULL) {
            adxt->sji = NULL;
            sj->vtbl->Destroy(sj);
        }
    }
    if (adxt->amp != NULL) {
        ADXAMP_Stop(adxt->amp);
    }
    adxt->sji = NULL;
    adxt->stat = ADXT_STAT_STOP;
    adxt->stmstart = 0;
    ADXCRS_Unlock();
}

void ADXT_Stop(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080813 ADXT_Stop: parameter error");
        return;
    }
    if (ac3stopfunc != NULL) {
        ADXSJD_Stop(adxt->sjd);
        ac3stopfunc(adxt);
    }
    if (adxt->stm != NULL) {
        ADXSTM_ReleaseFileNw(adxt->stm);
    }
    if (adxt->pmode == ADXT_PMODE_SLFILE) {
        LSC_Stop(adxt->lsc);
        if (adxt->sji != NULL) {
            adxt->sji->vtbl->Reset(adxt->sji);
        }
    }
    ADXT_StopWithoutLsc(adxt);
}

Sint32 ADXT_GetStat(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080814 ADXT_GetStat: parameter error");
        return -1;
    }
    return adxt->stat;
}

void ADXT_SetTimeMode(Sint32 mode)
{
    if (mode == 1) {
        adxt_time_unit = ADXT_TIME_UNIT_NTSC;
    } else if (mode == 2) {
        adxt_time_unit = ADXT_TIME_UNIT_PAL;
    }
    adxt_time_mode = mode;
}

/* the time played, as samples (ncount) at the sampling rate (tscale): as the voices count them */
void ADXT_GetTimeSfreq(ADXT adxt, Sint32 *ncount, Sint32 *tscale)
{
    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        ADXRNA_GetTime(adxt->rna, ncount, tscale);
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        *ncount = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        *tscale = ADXSJD_GetSfreq(adxt->sjd);
        *ncount = *ncount * (16 / ADXSJD_GetOutBps(adxt->sjd));
    } else {
        *ncount = 0;
        *tscale = 1;
    }
    *ncount += adxt->time_ofst;
}

/* and as the samples decoded less those not played yet */
void ADXT_GetTimeSfreq2(ADXT adxt, Sint32 *ncount, Sint32 *tscale)
{
    Sint32 ndec;
    Sint32 nrest;

    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        *tscale = ADXSJD_GetSfreq(adxt->sjd);
        ndec = ADXSJD_GetDecNumSmpl(adxt->sjd);
        nrest = ADXRNA_GetNumData(adxt->rna);
        nrest += ADXT_GetNumSmplObuf(adxt, 0);
        *ncount = ndec - nrest + adxt->decofst;
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        *ncount = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        *tscale = ADXSJD_GetSfreq(adxt->sjd);
        *ncount = *ncount * (16 / ADXSJD_GetOutBps(adxt->sjd));
        *ncount += adxt->decofst;
    } else {
        *ncount = 0;
        *tscale = 1;
    }
    *ncount += adxt->time_ofst;
}

void adxt_time_adjust_trap(void)
{
    adxt_time_adjust_cnt++;
}

/* the time played. With adxt_time_mode set, counted in fields since the start and set back to the samples' time
   when the two are more than 60 ms apart. */
void ADXT_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale)
{
    Sint32 nsmpl;
    Sint32 sfreq;
    Sint32 mode;

    if (adxt == NULL || ncount == NULL || tscale == NULL) {
        ADXERR_CallErrFunc1("E02080815 ADXT_GetTime: parameter error");
        return;
    }
    if (adxt_time_mode == 0) {
        ADXT_GetTimeSfreq2(adxt, ncount, tscale);
        return;
    }
    adxt_diff_av = 0.0f;
    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        if (adxt->pause_flag == 0) {
            *ncount = (adxt_vsync_cnt - adxt->svcnt) * 100 + adxt->tvofst;
        } else {
            *ncount = adxt->tvofst;
        }
        ADXT_GetTimeSfreq2(adxt, &nsmpl, &sfreq);
        adxt_diff_av = ((Float32)nsmpl / sfreq - (Float32)*ncount / adxt_time_unit) * 1000.0f;
        if (adxt_diff_av > 60.0f || adxt_diff_av < -60.0f) {
            if (adxt_time_adjust_sw == 1) {
                mode = adxt_time_mode;
                adxt_time_mode = 0;
                ADXT_GetTime(adxt, &nsmpl, &sfreq);
                adxt_time_mode = mode;
                adxt_time_adjust_trap();
            }
            adxt->tvofst = (Float32)nsmpl / sfreq * adxt_time_unit;
            adxt->svcnt = adxt_vsync_cnt;
        }
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        nsmpl = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        sfreq = ADXSJD_GetSfreq(adxt->sjd);
        nsmpl = nsmpl * (16 / ADXSJD_GetOutBps(adxt->sjd));
        *ncount = (Float32)nsmpl / sfreq * adxt_time_unit;
        *ncount += (Sint32)(adxt->tvofst + 1);
    } else {
        *ncount = 0;
    }
    *ncount += adxt->time_ofst;
    *tscale = adxt_time_unit;
}

/* the time played in hundredths of a second */
Sint32 ADXT_GetTimeReal(ADXT adxt)
{
    Sint32 ncount;
    Sint32 tscale;

    ADXT_GetTime(adxt, &ncount, &tscale);
    return (Float32)ncount / tscale * 100.0f;
}

Sint32 ADXT_GetNumSmpl(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080817 ADXT_GetNumSmpl: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetTotalNumSmpl(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetSfreq(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080819 ADXT_GetSfreq: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetSfreq(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetNumChan(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080820 ADXT_GetNumChan: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetNumChan(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetHdrLen(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080822 ADXT_GetHdrLen: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetHdrLen(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetFmtBps(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080821 ADXT_GetFmtBps: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetFmtBps(adxt->sjd);
    }
    return 0;
}

/* keeps the pan with the data's own added, but gives the voice pan alone */
void ADXT_SetOutPan(ADXT adxt, Sint32 ch, Sint32 pan)
{
    Sint32 defpan;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080825 ADXT_SetOutPan: parameter error");
        return;
    }
    defpan = ADXSJD_GetDefPan(adxt->sjd, ch);
    if (defpan == ADXT_PAN_AUTO) {
        defpan = 0;
    }
    adxt->outpan[ch] = defpan + pan;
    if (ch < adxt->maxnch) {
        ADXRNA_SetOutPan(adxt->rna, ch, pan);
    } else {
        ADXERR_CallErrFunc1("E8101208 ADXT_SetOutPan: parameter error");
    }
}

Sint32 ADXT_GetOutPan(ADXT adxt, Sint32 ch)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080826 ADXT_GetOutPan: parameter error");
        return 0;
    }
    return adxt->outpan[ch];
}

void ADXT_SetOutBalance(ADXT adxt, Sint32 bal)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080870 ADXT_SetOutBalance: parameter error");
        return;
    }
    ADXRNA_SetOutBalance(adxt->rna, bal);
    adxt->outbalance = ADXRNA_GetOutBalance(adxt->rna);
}

Sint32 ADXT_GetOutBalance(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080871 ADXT_GetOutBalance: parameter error");
        return 0;
    }
    return adxt->outbalance;
}

void ADXT_SetOutVol(ADXT adxt, Sint32 vol)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080823 ADXT_SetOutVol: parameter error");
        return;
    }
    adxt->outvol = vol;
    ADXRNA_SetOutVol(adxt->rna, adxt->outvol + ADXSJD_GetDefOutVol(adxt->sjd));
}

Sint32 ADXT_GetOutVol(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080824 ADXT_GetOutVol: parameter error");
        return 0;
    }
    return adxt->outvol;
}

Sint32 ADXT_GetDefOutVol(ADXT adxt)
{
    return ADXSJD_GetDefOutVol(adxt->sjd);
}

Sint32 ADXT_GetDefOutPan(ADXT adxt, Sint32 ch)
{
    return ADXSJD_GetDefPan(adxt->sjd, ch);
}

Uint8 *ADXT_GetDataId(ADXT adxt)
{
    return ADXSJD_GetDataId(adxt->sjd);
}

void ADXT_SetDefSvrFreq(Sint32 freq)
{
    adxt_def_svrfreq = freq;
}

void ADXT_SetSvrFreq(ADXT adxt, Sint32 freq)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080840 ADXT_SetSvrFreq: parameter error");
        return;
    }
    adxt->svrfreq = freq;
}

/* lets the stream buffer fall to time seconds of nch channels at sfreq before it reads again */
void ADXT_SetReloadTime(ADXT adxt, Float32 time, Sint32 nch, Sint32 sfreq)
{
    Sint32 nsct;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080838 ADXT_SetReloadTime: parameter error");
        return;
    }
    nsct = (Sint32)(time * sfreq) / ADX_BLK_SMPL * nch * ADX_BLK_LEN / ADXT_SCT_LEN;
    adxt->minsct = (nsct < adxt->maxsct) ? nsct : adxt->maxsct;
}

void ADXT_SetReloadSct(ADXT adxt, Sint32 minsct)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080839 ADXT_SetReloadSct: parameter error");
        return;
    }
    adxt->minsct = minsct;
}

Sint32 ADXT_GetNumSctIbuf(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080834 ADXT_GetNumSctIbuf: parameter error");
        return -1;
    }
    if (adxt->sji != NULL) {
        return adxt->sji->vtbl->GetNumData(adxt->sji, SJ_LIN_DATA) / ADXT_SCT_LEN;
    }
    return 0;
}

Sint32 ADXT_GetNumSmplObuf(ADXT adxt, Sint32 ch)
{
    SJ sj;

    if (adxt == NULL || ch < 0) {
        ADXERR_CallErrFunc1("E02080837 ADXT_GetNumSmplObuf: parameter error");
        return -1;
    }
    sj = adxt->sjo[ch];
    if (sj != NULL) {
        return sj->vtbl->GetNumData(sj, SJ_LIN_DATA) / 2; /* bytes to samples */
    }
    return 0;
}

/* seconds of sound in the stream buffer */
Float32 ADXT_GetIbufRemainTime(ADXT adxt)
{
    Float32 time = 0.0f;
    Sint32 nbyte;
    Sint32 nch;
    Sint32 sfreq;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080835 ADXT_GetIbufRemainTime: parameter error");
        return -1.0f;
    }
    if (ADXT_GetStat(adxt) >= ADXT_STAT_PREP && adxt->sji != NULL) {
        nbyte = adxt->sji->vtbl->GetNumData(adxt->sji, SJ_LIN_DATA);
        nch = ADXT_GetNumChan(adxt);
        sfreq = ADXT_GetSfreq(adxt);
        time = (Float32)(nbyte / (nch * ADX_BLK_LEN) * ADX_BLK_SMPL) / sfreq;
    }
    return time;
}

Sint32 ADXT_IsIbufSafety(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080836 ADXT_IsIbufSafety: parameter error");
        return -1;
    }
    if (adxt->sji != NULL) {
        if (adxt->sji->vtbl->GetNumData(adxt->sji, SJ_LIN_DATA) < adxt->minsct * ADXT_SCT_LEN) {
            return 0;
        }
        return 1;
    }
    return 0;
}

void ADXT_SetAutoRcvr(ADXT adxt, Sint32 rcvr)
{
    adxt->autorcvr = rcvr;
}

Sint32 ADXT_IsCompleted(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080802 ADXT_IsCompleted: parameter error");
        return -1;
    }
    return adxt->stat == ADXT_STAT_PLAYEND;
}

void ADXT_ExecServer(void)
{
    Sint32 i;

    ADXCRS_Lock();
    if (adxt_tsvr_enter_cnt != 0) {
        ADXCRS_Unlock();
        return;
    }
    adxt_tsvr_enter_cnt = 1;
    ADXCRS_Unlock();
    ADXCRS_Lock();
    ADXSJD_ExecServer();
    adxt_tsvr_enter_cnt = 2;
    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        if (adxt_obj[i].used == 1) {
            ADXT_ExecHndl(&adxt_obj[i]);
        }
    }
    adxt_tsvr_enter_cnt = 3;
    ADXRNA_ExecServer();
    adxt_tsvr_enter_cnt = 0;
    ADXCRS_Unlock();
}

void ADXT_ExecDecServer(void)
{
    ADXT_ExecServer();
}

Sint32 ADXT_GetErrCode(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080843 ADXT_GetErrCode: parameter error");
        return -1;
    }
    return adxt->ercode;
}

void ADXT_ClearErrCode(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080844 ADXT_ClearErrCode: parameter error");
        return;
    }
    adxt->ercode = 0;
    adxt->edecpos = 0;
    adxt->edeccnt = 0;
    adxt->eshrtcnt = 0;
}

Sint32 ADXT_GetLpCnt(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080829 ADXT_GetLpCnt: parameter error");
        return -1;
    }
    return adxt->lpcnt;
}

void ADXT_SetLpFlg(ADXT adxt, Sint32 flg)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080828 ADXT_SetLpFlg: parameter error");
        return;
    }
    adxt->lpflg = flg;
}

SJ ADXT_GetInputSj(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080833 ADXT_GetInputSj: parameter error");
        return NULL;
    }
    return adxt->sji;
}

void ADXT_SetWaitPlayStart(ADXT adxt, Sint32 flg)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080830 ADXT_SetWaitPlayStart: parameter error");
        return;
    }
    adxt->pstwait_flag = flg;
}

Sint32 ADXT_IsReadyPlayStart(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080831 ADXT_IsReadyPlayStart: parameter error");
        return -1;
    }
    return adxt->pstready_flag;
}

void ADXT_Pause(ADXT adxt, Sint32 sw)
{
    Sint32 stat;
    Sint32 mode;
    Sint32 nsmpl;
    Sint32 sfreq;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080846 ADXT_Pause: parameter error");
        return;
    }
    stat = adxt->stat;
    if (sw == adxt->pause_flag) {
        return;
    }
    ADXCRS_Lock();
    adxt->pause_flag = sw;
    if (stat == ADXT_STAT_PLAYING || stat == ADXT_STAT_DECEND) {
        if (sw == 1) {
            ADXRNA_SetPlaySw(adxt->rna, 0);
        } else {
            ADXRNA_SetPlaySw(adxt->rna, 1);
            adxt->svcnt = adxt_vsync_cnt;
        }
        mode = adxt_time_mode;
        adxt_time_mode = 0;
        ADXT_GetTime(adxt, &nsmpl, &sfreq);
        adxt_time_mode = mode;
        adxt->tvofst = (Float32)nsmpl / sfreq * adxt_time_unit;
    }
    ADXCRS_Unlock();
}

Sint32 ADXT_GetStatPause(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080847 ADXT_GetStatPause: parameter error");
        return 0;
    }
    return adxt->pause_flag;
}

void ADXT_PauseAll(Sint32 sw)
{
    ADXRNA_PauseAll(sw);
}

Sint32 ADXT_GetStatPauseAll(void)
{
    return ADXRNA_GetStatPauseAll();
}

/* the PS2's voices have none of these */
void ADXT_SetTranspose(ADXT adxt, Sint32 transps, Sint32 detune)
{
}

void ADXT_GetTranspose(ADXT adxt, Sint32 *transps, Sint32 *detune)
{
}

ADXSTM ADXT_GetStm(ADXT adxt)
{
    return adxt->stm;
}

void ADXT_TermSupply(ADXT adxt)
{
    ADXSJD_TermSupply(adxt->sjd);
}

void ADXT_SetDrctLvl(ADXT adxt, Sint32 lvl)
{
}

Sint32 ADXT_GetDrctLvl(ADXT adxt)
{
    return 0;
}

void ADXT_SetFx(ADXT adxt, Sint32 fxch, Sint32 fxlvl)
{
}

void ADXT_GetFx(ADXT adxt, Sint32 *fxch, Sint32 *fxlvl)
{
}

void ADXT_SetFilter(ADXT adxt, Sint32 coff, Sint32 q)
{
}

void ADXT_GetFilter(ADXT adxt, Sint32 *coff, Sint32 *q)
{
}

void ADXT_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj)
{
    ADXERR_EntryErrFunc(func, obj);
}

/* skips nsmpl samples while paused, and restarts the clock from where that leaves it */
Sint32 ADXT_DiscardSmpl(ADXT adxt, Sint32 nsmpl)
{
    Sint32 ret;
    Sint32 mode;
    Sint32 ncount;
    Sint32 sfreq;

    if (adxt->pause_flag == 0) {
        return 0;
    }
    ret = ADXRNA_DiscardData(adxt->rna, nsmpl);
    ADXT_ExecServer();
    mode = adxt_time_mode;
    adxt_time_mode = 0;
    ADXT_GetTime(adxt, &ncount, &sfreq);
    adxt_time_mode = mode;
    adxt->tvofst = (Float32)ncount / sfreq * adxt_time_unit;
    adxt->svcnt = adxt_vsync_cnt;
    return ret;
}

void ADXT_SetTimeOfst(ADXT adxt, Sint32 ofst)
{
    adxt->time_ofst = ofst;
}

void ADXT_SetLnkSw(ADXT adxt, Sint32 sw)
{
    adxt->lnkflg = sw;
    if (adxt->sjd != NULL) {
        ADXSJD_SetLnkSw(adxt->sjd, sw);
    }
}

Sint32 ADXT_GetLnkSw(ADXT adxt)
{
    return adxt->lnkflg;
}

void ADXT_EntryFltFunc(ADXT adxt, void *func, void *obj)
{
    ADXSJD_EntryFltFunc(adxt->sjd, func, obj);
}

Sint32 ADXT_GetDecNumSmpl(ADXT adxt)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080818 ADXT_GetDecNumSmpl: parameter error");
        return -1;
    }
    return ADXSJD_GetDecNumSmpl(adxt->sjd);
}

/* the ADX data's first two bytes, big-endian */
#define ADXT_GET_BE16(p) ((Uint16)((*(Uint16 *)(p) << 8) | (*(Uint16 *)(p) >> 8)))

#define ADXT_HDR_MARK 0x8000
#define ADXT_END_MARK 0x8001

Sint32 ADXT_IsHeader(Uint8 *buf, Sint32 bsize, Sint32 *hdrlen)
{
    Sint16 len;
    Sint8 fmt;
    Sint8 nbits;
    Sint8 blklen;
    Sint8 nch;
    Sint32 nsmpl;
    Sint32 blksmpl;
    Sint32 sfreq;

    if (bsize < 2) {
        return 0;
    }
    if (ADXT_GET_BE16(buf) != ADXT_HDR_MARK) {
        return 0;
    }
    if (ADX_DecodeInfo(buf, bsize, &len, &fmt, &nbits, &blklen, &nch, &sfreq, &nsmpl, &blksmpl) < 0) {
        return 0;
    }
    *hdrlen = len;
    return 1;
}

Sint32 ADXT_IsEndcode(Uint8 *buf, Sint32 bsize, Sint32 *endlen)
{
    if (bsize < 2) {
        return 0;
    }
    if (ADXT_GET_BE16(buf) != ADXT_END_MARK) {
        return 0;
    }
    *endlen = bsize;
    return 1;
}

/* puts nsmpl samples of nch channels' silence into the input joint, in whole blocks, from up to two chunks
   (the free space may wrap); returns the samples it put */
Sint32 ADXT_InsertSilence(ADXT adxt, Sint32 nch, Sint32 nsmpl)
{
    SJ sj;
    SJCK ck;
    SJCK rest;
    Sint32 blklen;
    Sint32 nbyte;
    Sint32 len;
    Sint32 total;

    sj = adxt->sji;
    if (sj == NULL) {
        return 0;
    }
    blklen = nch * ADX_BLK_LEN;
    nbyte = nsmpl / ADX_BLK_SMPL * blklen;
    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, nbyte, &ck);
    len = ck.len / blklen * blklen;
    total = len; /* the first chunk's bytes */
    memset(ck.data, 0, total);
    SJ_SplitChunk(&ck, total, &ck, &rest);
    sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &rest);
    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, nbyte - total, &ck);
    len = ck.len / blklen * blklen;
    memset(ck.data, 0, len);
    SJ_SplitChunk(&ck, len, &ck, &rest);
    sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &rest);
    return (total + len) / blklen * ADX_BLK_SMPL;
}

void ADXT_SetOutputMono(Sint32 flag)
{
    ADX_SetDecodeSteAsMonoSw(flag);
}

void ADXT_SetKeyString(ADXT adxt, Char8 *str)
{
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080860 ADXT_SetKeyString: parameter error");
        return;
    }
    ADXSJD_SetExtString(adxt->sjd, str);
}

void ADXT_SetDefKeyString(Char8 *str)
{
    ADXSJD_SetDefExtString(str);
}

ADXRNA ADXT_GetRna(ADXT adxt)
{
    return adxt->rna;
}
