/* SFPLY: the handles' server, their states, and their creation and reset */
#include "cri_sfd.h"
#include "cri_uty.h"
#include "cri_mem.h"
#include "stddef.h"

/* a 32-byte aligned address */
#define SFPLY_ALIGN32(p) (((Uint32)(p) + 31) & ~31)

/* the conditions a handle starts with; SFD_COND_DFLCHK checks it was built whole */
const Sint32 SFPLY_cond_dfl[] = {
    1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
    0, 0, 1, 1, 0, 1, 0, 1, -3, 1,
    -4, 1, 0, 3, 4096, 0, 1, 60, 1, -1,
    -1, 0, 0, 0, 0, 0, 0, 0, 1, 1,
    -30000, -14000, 8000, 59940, 4000, 4000, 41, 0, 0, 0,
    0, 5, 0, 5, 35820000, 0, 0, 0, 0x7FFFFFFF, 0,
    0, 1, 10, 16683, 200000, 0, 0, 1, 66732, 133464,
    512000, 1, 1, 0, SFD_DFLCHK, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0,
};

static void sfply_ChkCondDfl(void);
static void sfply_ExecOne(SFD sfd);
static void sfply_ExecOneSub(SFD sfd);
static Sint32 sfply_TrExecServer(SFD sfd);
static Sint32 sfply_StatStop(SFD sfd);
static Sint32 sfply_StatPrep(SFD sfd);
static Sint32 sfply_IsPrepEnd(SFD sfd);
static void sfply_AdjustPrepEnd(SFD sfd);
static void sfply_FixAvPlay(SFD sfd);
static void sfply_AdjustSyncMode(SFD sfd);
static void sfply_AdjustEtrg(SFD sfd);
static Sint32 sfply_StatStby(SFD sfd);
static Sint32 sfply_StatPlay(SFD sfd);
static Sint32 sfply_StatFin(SFD sfd);
static Sint32 sfply_IsStartSync(SFD sfd);
static Sint32 sfply_ChkBpa(SFD sfd);
static Sint32 sfply_IsBpaOn(SFD sfd);
static Sint32 sfply_IsBpaOff(SFD sfd);
static Sint32 sfply_IsAnyoneTerm(SFD sfd);
static Sint32 sfply_EnoughViData(SFD sfd);
static Sint32 sfply_EnoughAiData(SFD sfd);
static Sint32 sfply_ChkFin(SFD sfd);
static Sint32 sfply_IsEtime(SFD sfd);
static Sint32 sfply_IsEtrg(SFD sfd);
static Sint32 sfply_IsStagnant(SFD sfd);
static Sint32 sfply_IsPlayTimeAutoStop(SFD sfd);
static Sint32 sfply_Fin(SFD sfd);
static Sint32 sfply_ChkCrePara(SFD_CREPRM *cprm);
static Sint32 sfply_SearchFreeHn(void);
static SFD sfply_InitHn(SFD_CREPRM *cprm, Sint32 unused);
static void sfply_InitMvInf(SFD_MVINF *mvinf);
static void sfply_InitPlyInf(SFD_PLYINF *plyinf);
static void sfply_InitTmrInf(SFD_TMRINF *tmrinf);
static Sint32 sfply_TrCreate(SFD sfd);
static Sint32 sfply_TrDestroy(SFD sfd);
static Sint32 sfply_Start(SFD sfd);
static Sint32 sfply_TrStart(SFD sfd);
static Sint32 sfply_TrStop(SFD sfd);
static Sint32 sfply_ResetHn(SFD sfd);

void SFPLY_Init(void)
{
    sfply_ChkCondDfl();
}

static void sfply_ChkCondDfl(void)
{
    if (SFPLY_cond_dfl[SFD_COND_DFLCHK] != SFD_DFLCHK) {
        SFLIB_SetErr(NULL, SFD_ERR_CONDDFL);
    }
}

void SFD_VbIn(void)
{
    SFTIM_VbIn();
}

void SFD_VbOut(void)
{
}

/* an active handle waits until it is run */
Sint32 SFD_IsHnSvrWait(SFD sfd)
{
    if (sfd->stat < SFD_STAT_STOP || sfd->stat > SFD_STAT_PLAYING) {
        return 1;
    }
    return sfd->run_flg == 0;
}

Sint32 SFD_IsSvrWait(void)
{
    SFD *hn = SFLIB_libwork.hn;
    Sint32 i;

    for (i = 0; i < SFD_NHN; i++) {
        if (hn[i] != NULL && SFD_IsHnSvrWait(hn[i]) == 0) {
            return 0;
        }
    }
    return 1;
}

Sint32 SFD_ExecOne(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_EXECONE);
    }
    sfd->run_flg = 1;
    sfply_ExecOne(sfd);
    return 0;
}

Sint32 SFD_ExecServer(void)
{
    SFD *hn = SFLIB_libwork.hn;
    Sint32 i;

    for (i = 0; i < SFD_NHN; i++) {
        if (hn[i] != NULL) {
            sfply_ExecOne(hn[i]);
        }
    }
    return SFPLY_DecideSvrStat();
}

/* runs the transfers, then moves the handle on by its state; timed */
static void sfply_ExecOne(SFD sfd)
{
    Sint32 stat;
    Sint64 t;

    stat = sfd->stat;
    if (stat < SFD_STAT_STOP || stat > SFD_STAT_PLAYING) {
        return;
    }
    if (sfd->run_flg == 0) {
        return;
    }
    sfd->run_flg = 0;
    t = UTY_GetTmr();
    if (stat >= SFD_STAT_PREP && stat <= SFD_STAT_PLAYING) {
        sfply_ExecOneSub(sfd);
    }
    stat = sfd->stat;
    switch (stat) {
    case 0:
        break;
    case SFD_STAT_STOP:
        stat = sfply_StatStop(sfd);
        break;
    case SFD_STAT_PREP:
        stat = sfply_StatPrep(sfd);
        break;
    case SFD_STAT_STANDBY:
        stat = sfply_StatStby(sfd);
        break;
    case SFD_STAT_PLAYING:
        stat = sfply_StatPlay(sfd);
        break;
    case SFD_STAT_PLAYEND:
        stat = sfply_StatFin(sfd);
        break;
    }
    sfd->stat = stat;
    SFTMR_AddTsum(&sfd->tmrinf.tsum[SFD_TMR_EXEC], UTY_GetTmr() - t);
}

static void sfply_ExecOneSub(SFD sfd)
{
    sfply_TrExecServer(sfd);
    SFSEE_ExecServer(sfd);
}

static Sint32 sfply_TrExecServer(SFD sfd)
{
    return SFTRN_CallTrSetup(sfd, SFTRN_FN_EXECSVR);
}

static Sint32 sfply_StatStop(SFD sfd)
{
    Sint32 stat = sfd->stat;

    switch (sfd->rqst_stat) {
    case SFD_STAT_PREP:
    case SFD_STAT_STANDBY:
    case SFD_STAT_PLAYING:
    case SFD_STAT_PLAYEND:
        stat = SFD_STAT_PREP;
        break;
    }
    return stat;
}

/* once the outputs are ready: standby, or the play if asked and in sync */
static Sint32 sfply_StatPrep(SFD sfd)
{
    Sint32 stat = sfd->stat;
    Sint32 rqst = sfd->rqst_stat;

    if (sfply_IsPrepEnd(sfd) == 0) {
        return stat;
    }
    sfply_AdjustPrepEnd(sfd);
    switch (rqst) {
    case SFD_STAT_PREP:
        stat = SFD_STAT_PREP;
        break;
    case SFD_STAT_STANDBY:
        stat = SFD_STAT_STANDBY;
        break;
    case SFD_STAT_PLAYING:
    case SFD_STAT_PLAYEND:
        if (sfply_IsStartSync(sfd) != 0) {
            sfply_TrStart(sfd);
            stat = SFD_STAT_PLAYING;
        } else {
            stat = SFD_STAT_STANDBY;
        }
        break;
    }
    return stat;
}

/* the video and audio outputs are ready or ended, where the stream has them */
static Sint32 sfply_IsPrepEnd(SFD sfd)
{
    Sint32 vprep;
    Sint32 aprep;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 0) {
        vprep = 1;
    } else {
        vprep = SFTRN_GetPrepFlg(sfd, SFTRN_VO);
        vprep |= SFTRN_GetTermFlg(sfd, SFTRN_VO);
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        aprep = 1;
    } else {
        aprep = SFTRN_GetPrepFlg(sfd, SFTRN_AO);
        aprep |= SFTRN_GetTermFlg(sfd, SFTRN_AO);
    }
    if (vprep == 0 || aprep == 0) {
        return 0;
    }
    return 1;
}

static void sfply_AdjustPrepEnd(SFD sfd)
{
    sfply_FixAvPlay(sfd);
    sfply_AdjustSyncMode(sfd);
    sfply_AdjustEtrg(sfd);
}

/* a stream with no video or audio data after all has none */
static void sfply_FixAvPlay(SFD sfd)
{
    Sint32 *cond = sfd->cond;

    if (cond[SFD_COND_VIDEO] == 1 && SFBUF_GetWTot(sfd, SFBUF_VSTM) == 0 && SFBUF_GetRTot(sfd, SFBUF_VSTM) == 0) {
        cond[SFD_COND_VIDEO] = 0;
    }
    if (cond[SFD_COND_AUDIO] == 1 && SFBUF_GetWTot(sfd, SFBUF_ASTM) == 0 && SFBUF_GetRTot(sfd, SFBUF_ASTM) == 0) {
        cond[SFD_COND_AUDIO] = 0;
    }
    SFSEE_FixAvPlay(sfd, cond[SFD_COND_VIDEO], cond[SFD_COND_AUDIO]);
}

/* the time follows the vsyncs without audio, and the audio without video */
static void sfply_AdjustSyncMode(SFD sfd)
{
    Sint32 *cond = sfd->cond;

    if (cond[SFD_COND_AUDIO] == 0 && cond[SFD_COND_TMODE] == SFTIM_TMODE_AUDIO) {
        SFSET_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_VSYNC);
    }
    if (cond[SFD_COND_VIDEO] == 0 && cond[SFD_COND_TMODE] == SFTIM_TMODE_VSYNC) {
        SFSET_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_AUDIO);
    }
}

/* the play ends with the outputs the stream has; with both, as set */
static void sfply_AdjustEtrg(SFD sfd)
{
    Sint32 *cond = sfd->cond;
    Uint32 av;
    Sint32 etrg;

    av = 0;
    if (cond[SFD_COND_AUDIO] == 1) {
        av |= 1;
    }
    if (cond[SFD_COND_VIDEO] == 1) {
        av |= 2;
    }
    switch (av) {
    case 1:
        etrg = SFD_ETRG_AUDIO;
        break;
    case 2:
        etrg = SFD_ETRG_VIDEO;
        break;
    case 3:
        etrg = SFSET_GetCond(sfd, SFD_COND_ETRG);
        break;
    default:
        etrg = SFD_ETRG_ANY;
        break;
    }
    SFSET_SetCond(sfd, SFD_COND_ETRG, etrg);
}

static Sint32 sfply_StatStby(SFD sfd)
{
    Sint32 stat = sfd->stat;

    switch (sfd->rqst_stat) {
    case SFD_STAT_PREP:
        stat = SFD_STAT_PREP;
        break;
    case SFD_STAT_STANDBY:
        stat = SFD_STAT_STANDBY;
        break;
    case SFD_STAT_PLAYING:
    case SFD_STAT_PLAYEND:
        if (sfply_IsStartSync(sfd) != 0) {
            sfply_TrStart(sfd);
            stat = SFD_STAT_PLAYING;
        }
        break;
    }
    return stat;
}

static Sint32 sfply_StatPlay(SFD sfd)
{
    Sint32 stat;

    if (sfply_ChkFin(sfd) != 0 || sfply_ChkBpa(sfd) != 0) {
        return sfd->stat;
    }
    stat = sfd->stat;
    switch (sfd->rqst_stat) {
    case SFD_STAT_PREP:
    case SFD_STAT_STANDBY:
    case SFD_STAT_PLAYING:
        break;
    case SFD_STAT_PLAYEND:
        stat = SFD_STAT_PLAYEND;
        break;
    }
    return stat;
}

static Sint32 sfply_StatFin(SFD sfd)
{
    return sfd->stat;
}

/* the play starts with the video once its first frame is drawn, a lead of vsyncs in */
static Sint32 sfply_IsStartSync(SFD sfd)
{
    Sint32 *cond = sfd->cond;
    SFTIM_OBJ *tim = &sfd->tim;

    if (cond[SFD_COND_TIMESYNC] == 0) {
        return 1;
    }
    if (cond[SFD_COND_VIDEO] == 0) {
        return 1;
    }
    if (tim->ndisp != 0) {
        return 1;
    }
    if (tim->vbinst >= cond[SFD_COND_DRAW_LEAD]) {
        return 1;
    }
    return sfply_IsEtrg(sfd) != 0;
}

/* pauses the play while the buffers run short, and goes on when they fill */
static Sint32 sfply_ChkBpa(SFD sfd)
{
    SFLIB_CS cs;
    SFD_PLYINF *plyinf = &sfd->plyinf;
    Sint32 ecode;

    SFLIB_LockCs(&cs);
    ecode = 0;
    if (plyinf->bpa == 0) {
        if (sfply_IsBpaOn(sfd) != 0) {
            plyinf->bpa = 1;
            plyinf->nbpa++;
            ecode = SFPL2_Pause(sfd, 1);
        }
    } else if (sfply_IsBpaOff(sfd) != 0) {
        plyinf->bpa = 0;
        ecode = SFPL2_Pause(sfd, 0);
    }
    SFLIB_UnlockCs(&cs);
    return ecode;
}

/* the streams are used up and the time has caught the decoded video */
static Sint32 sfply_IsBpaOn(SFD sfd)
{
    SFD_PLYINF *plyinf = &sfd->plyinf;
    SFTIM_OBJ *tim;
    Sint32 time;
    Sint32 tunit;
    Sint32 dtime;
    Sint32 dtunit;

    if (SFSET_GetCond(sfd, SFD_COND_BPA) == 0) {
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_TMODE) == SFTIM_TMODE_NONE) {
        return 0;
    }
    if (sfd->pause != 0) {
        return 0;
    }
    if (sfd->stat != SFD_STAT_PLAYING) {
        return 0;
    }
    if (sfply_IsAnyoneTerm(sfd) != 0) {
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 1 && plyinf->vempty == 0) {
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 1 && SFBUF_RingGetDataSiz(sfd, SFBUF_ASTM) > 0) {
        return 0;
    }
    if (SFTRN_IsSetup(sfd, SFTRN_SD) != 0 && SFBUF_RingGetDataSiz(sfd, SFBUF_SYS) > 0) {
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 1 && sfply_EnoughViData(sfd) != 0) {
        return 0;
    }
    SFTIM_GetTime(sfd, &time, &tunit);
    tim = &sfd->tim;
    dtunit = tim->dec_tunit;
    dtime = tim->dec_time;
    dtime -= UTY_MulDiv(SFSET_GetCond(sfd, SFD_COND_BPA_ON_TIME), dtunit, 1000000);
    if (time <= 0 || dtime <= 0) {
        return 0;
    }
    return SFD_CmpTime(time, tunit, dtime, dtunit) == 0;
}

/* a stream ended, has filled, or the time is back behind the decoded video */
static Sint32 sfply_IsBpaOff(SFD sfd)
{
    SFTIM_OBJ *tim;
    Sint32 time;
    Sint32 tunit;
    Sint32 dtime;
    Sint32 dtunit;

    if (sfply_IsAnyoneTerm(sfd) != 0) {
        return 1;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 1 && sfply_EnoughViData(sfd) != 0) {
        return 1;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 1 && sfply_EnoughAiData(sfd) != 0) {
        return 1;
    }
    SFTIM_GetTime(sfd, &time, &tunit);
    tim = &sfd->tim;
    dtunit = tim->dec_tunit;
    dtime = tim->dec_time;
    dtime -= UTY_MulDiv(SFSET_GetCond(sfd, SFD_COND_BPA_OFF_TIME), dtunit, 1000000);
    return SFD_CmpTime(time, tunit, dtime, dtunit) != 0;
}

static Sint32 sfply_IsAnyoneTerm(SFD sfd)
{
    Uint32 i;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) != 0 && SFTRN_GetTermFlg(sfd, SFTRN_VO) != 0) {
        return 1;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) != 0 && SFTRN_GetTermFlg(sfd, SFTRN_AO) != 0) {
        return 1;
    }
    for (i = 0; i < SFBUF_NUM; i++) {
        if (SFBUF_GetTermFlg(sfd, i) != 0) {
            return 1;
        }
    }
    return 0;
}

/* the video decoder's input holds 80% of its ring, or the set amount */
static Sint32 sfply_EnoughViData(SFD sfd)
{
    SFBUF_RING *ring = &sfd->buf[sfd->trn[SFTRN_VD].ibuf].u.ring;
    Sint32 n;

    n = ring->sup.sj->vtbl->GetNumData(ring->sup.sj, SJ_LIN_DATA);
    if (n < ring->sup.bsize * 80 / 100 && n < SFSET_GetCond(sfd, SFD_COND_BPA_VIDATA)) {
        return 0;
    }
    return 1;
}

static Sint32 sfply_EnoughAiData(SFD sfd)
{
    SFBUF_RING *ring = &sfd->buf[sfd->trn[SFTRN_AD].ibuf].u.ring;
    Sint32 n;

    n = ring->sup.sj->vtbl->GetNumData(ring->sup.sj, SJ_LIN_DATA);
    if (n < ring->sup.bsize * 80 / 100) {
        return 0;
    }
    return 1;
}

static Sint32 sfply_ChkFin(SFD sfd)
{
    if (sfply_IsEtime(sfd) != 0 || sfply_IsEtrg(sfd) != 0 || sfply_IsStagnant(sfd) != 0
        || sfply_IsPlayTimeAutoStop(sfd) != 0) {
        return sfply_Fin(sfd);
    }
    return 0;
}

/* the time has passed the end time */
static Sint32 sfply_IsEtime(SFD sfd)
{
    Sint32 *cond = sfd->cond;
    Sint32 etime = cond[SFD_COND_ETIME];
    Sint32 etunit = cond[SFD_COND_ETUNIT];
    Sint32 time;
    Sint32 tunit;

    if (etime == SFD_ETIME_NONE) {
        return 0;
    }
    SFTIM_GetTime(sfd, &time, &tunit);
    if (time < 0) {
        return 0;
    }
    return UTY_CmpTime(time, tunit, etime, etunit) == 0;
}

/* the outputs SFD_COND_ETRG names have ended */
static Sint32 sfply_IsEtrg(SFD sfd)
{
    Sint32 *cond = sfd->cond;
    Sint32 vterm;
    Sint32 aterm;
    Sint32 ret;

    if (cond[SFD_COND_AUDIO] == 0 && cond[SFD_COND_VIDEO] == 0) {
        return 1;
    }
    ret = 0;
    vterm = SFTRN_GetTermFlg(sfd, SFTRN_VO);
    aterm = SFTRN_GetTermFlg(sfd, SFTRN_AO);
    switch ((Uint32)SFSET_GetCond(sfd, SFD_COND_ETRG)) {
    case SFD_ETRG_ALL:
        ret = aterm & vterm;
        break;
    case SFD_ETRG_AUDIO:
        ret = aterm;
        break;
    case SFD_ETRG_VIDEO:
        ret = vterm;
        break;
    case SFD_ETRG_ANY:
        ret = aterm | vterm;
        break;
    }
    return ret;
}

static Sint32 sfply_IsStagnant(SFD sfd)
{
    SFD_PLYINF *plyinf = &sfd->plyinf;

    if (sfd->stat != SFD_STAT_PLAYING || sfd->pause == 1 || plyinf->bpa == 1) {
        return 0;
    }
    return SFTIM_IsStagnant(sfd) != 0;
}

static Sint32 sfply_IsPlayTimeAutoStop(SFD sfd)
{
    SFD_PLYINF *plyinf = &sfd->plyinf;
    Sint32 time;
    Sint32 tunit;

    if (sfd->stat != SFD_STAT_PLAYING || sfd->pause == 1 || plyinf->bpa == 1) {
        return 0;
    }
    if (SFTIM_GetTimeSub(sfd, &time, &tunit) != 0) {
        return 0;
    }
    if (time < 0) {
        return 0;
    }
    return SFD_CmpTime(SFSET_GetCond(sfd, SFD_COND_AUTOSTOP_TIME), 1000, time, tunit) != 0;
}

static Sint32 sfply_Fin(SFD sfd)
{
    Sint32 ecode;

    ecode = sfply_TrStop(sfd);
    if (ecode == 0) {
        sfd->rqst_stat = SFD_STAT_PLAYEND;
    }
    return ecode;
}

/* idle, working while a handle is, else ended */
Sint32 SFPLY_DecideSvrStat(void)
{
    SFLIB_CS cs;
    Sint32 cnt[3];
    SFD *hn;
    Sint32 i;
    Sint32 svrstat;
    Sint32 stat;

    SFLIB_LockCs(&cs);
    cnt[SFD_SVRSTAT_IDLE] = 0;
    cnt[SFD_SVRSTAT_EXEC] = 0;
    cnt[SFD_SVRSTAT_END] = 0;
    hn = SFLIB_libwork.hn;
    for (i = 0; i < SFD_NHN; i++) {
        if (hn[i] != NULL) {
            stat = hn[i]->stat;
            if (stat == 0) {
                svrstat = SFD_SVRSTAT_IDLE;
            } else if (stat == SFD_STAT_PLAYEND || stat < 0) {
                svrstat = SFD_SVRSTAT_END;
            } else {
                svrstat = SFD_SVRSTAT_EXEC;
            }
            cnt[svrstat]++;
        }
    }
    if (cnt[SFD_SVRSTAT_EXEC] != 0) {
        svrstat = SFD_SVRSTAT_EXEC;
    } else if (cnt[SFD_SVRSTAT_END] != 0) {
        svrstat = SFD_SVRSTAT_END;
    } else {
        svrstat = SFD_SVRSTAT_IDLE;
    }
    SFLIB_libwork.svrstat = svrstat;
    SFLIB_UnlockCs(&cs);
    return svrstat;
}

SFD SFD_Create(SFD_CREPRM *cprm, Sint32 unused)
{
    SFD *hn = SFLIB_libwork.hn;
    Sint32 no;

    if (sfply_ChkCrePara(cprm) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_CREPRM);
        return NULL;
    }
    no = sfply_SearchFreeHn();
    if (no == -1) {
        return NULL;
    }
    hn[no] = sfply_InitHn(cprm, unused);
    return hn[no];
}

static Sint32 sfply_ChkCrePara(SFD_CREPRM *cprm)
{
    if (cprm->buf == NULL) {
        return -1;
    }
    if (cprm->wksize < sizeof(SFD_OBJ) + 32) {
        return -1;
    }
    return 0;
}

static Sint32 sfply_SearchFreeHn(void)
{
    SFD *hn = SFLIB_libwork.hn;
    Sint32 i;

    for (i = 0; i < SFD_NHN; i++) {
        if (hn[i] == NULL) {
            return i;
        }
    }
    return -1;
}

/* the handle in cprm's work memory, its buffers in cprm's buffer memory, both 32-byte aligned */
static SFD sfply_InitHn(SFD_CREPRM *cprm, Sint32 unused)
{
    SFD sfd;
    Sint8 *work;

    work = cprm->work;
    UTY_MemsetDword(work, 0, cprm->wksize / 4);
    sfd = (SFD)SFPLY_ALIGN32(work);
    cprm->buf = (Sint8 *)SFPLY_ALIGN32(cprm->buf);
    sfd->rqst_stat = 0;
    sfd->stat = 0;
    sfd->cprm = *cprm;
    sfd->pause = 0;
    sfd->run_flg = 1;
    sfd->pause_cnt = 0;
    SFHDS_InitFhd(&sfd->fhd);
    sfply_InitMvInf(&sfd->mvinf);
    sfply_InitPlyInf(&sfd->plyinf);
    sfply_InitTmrInf(&sfd->tmrinf);
    SFLIB_InitErrInf(&sfd->err);
    MEM_Copy(sfd->cond, SFLIB_libwork.cond, sizeof(sfd->cond));
    MEM_Copy(sfd->cond2, SFLIB_libwork.cond, sizeof(sfd->cond2));
    SFTIM_InitHn(sfd, &sfd->tim);
    if (SFBUF_InitHn(sfd, sfd->buf, cprm) != 0) {
        return NULL;
    }
    SFTRN_InitHn(sfd, sfd->trn, cprm, unused);
    SFSEE_InitHn(&sfd->see);
    if (sfply_TrCreate(sfd) != 0) {
        return NULL;
    }
    sfd->rqst_stat = SFD_STAT_STOP;
    sfd->stat = SFD_STAT_STOP;
    return sfd;
}

static void sfply_InitMvInf(SFD_MVINF *mvinf)
{
    UTY_MemsetDword(mvinf, 0, sizeof(SFD_MVINF) / 4);
    mvinf->width = 0;
    mvinf->height = 0;
    mvinf->mb_width = 0;
    mvinf->mb_height = 0;
    mvinf->brate = 0;
    mvinf->prate = 0;
    mvinf->mux_rate = 0;
    mvinf->fixed_flag = 1;
    mvinf->vbvbsize = 0;
    mvinf->naud = -1;
    mvinf->nvid = -1;
    mvinf->nprv = -1;
}

static void sfply_InitPlyInf(SFD_PLYINF *plyinf)
{
    UTY_MemsetDword(plyinf, 0, sizeof(SFD_PLYINF) / 4);
    plyinf->nvfrm = 0;
    plyinf->nskip = 0;
    plyinf->dct_cnt1 = 0;
    plyinf->dct_cnt2 = 0;
    plyinf->nemptyb = 0;
    plyinf->getfrm = 0;
    plyinf->bpa = 0;
    plyinf->nbpa = 0;
    plyinf->vempty = 0;
    plyinf->nofrm = 0;
    plyinf->nlock = 0;
}

static void sfply_InitTmrInf(SFD_TMRINF *tmrinf)
{
    Sint32 i;

    UTY_MemsetDword(tmrinf, 0, sizeof(SFD_TMRINF) / 4);
    for (i = 0; i < SFD_TMR_EXEC; i++) {
        SFTMR_InitTsum(&tmrinf->tsum[i]);
    }
    SFTMR_InitTsum(&tmrinf->tsum[SFD_TMR_EXEC]);
}

/* n pictures decoded, for the count and the callback */
void SFPLY_AddDecPic(SFD sfd, Sint32 n, Sint32 arg)
{
    SFD_PLYINF *plyinf = &sfd->plyinf;
    SFPLY_PICFN fn;

    plyinf->nvfrm += n;
    fn = (SFPLY_PICFN)SFSET_GetCond(sfd, SFD_COND_DECPICFN);
    if (fn != NULL) {
        fn(sfd, arg, plyinf);
    }
}

void SFPLY_AddSkipPic(SFD sfd, Sint32 n, Sint32 arg)
{
    SFD_PLYINF *plyinf = &sfd->plyinf;
    SFPLY_PICFN fn;

    plyinf->nskip += n;
    fn = (SFPLY_PICFN)SFSET_GetCond(sfd, SFD_COND_SKIPPICFN);
    if (fn != NULL) {
        fn(sfd, arg, plyinf);
    }
}

static Sint32 sfply_TrCreate(SFD sfd)
{
    return SFTRN_CallTrSetup(sfd, SFTRN_FN_CREATE);
}

Sint32 SFD_Destroy(SFD sfd)
{
    SFD *hn;
    Sint32 ecode;
    Sint32 i;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_DESTROY);
    }
    SFPLY_Stop(sfd);
    SFHDS_FinishFhd(&sfd->fhd);
    SFBUF_DestroySj(sfd);
    ecode = sfply_TrDestroy(sfd);
    hn = SFLIB_libwork.hn;
    for (i = 0; i < SFD_NHN; i++) {
        if (hn[i] == sfd) {
            hn[i] = NULL;
        }
    }
    return ecode;
}

static Sint32 sfply_TrDestroy(SFD sfd)
{
    sfd->stat = 0;
    sfd->rqst_stat = 0;
    return SFTRN_CallTrSetup(sfd, SFTRN_FN_DESTROY);
}

/* the play, or only the header's reading */
Sint32 SFD_Start(SFD sfd)
{
    Sint32 ecode;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_START);
    }
    if (SFSET_GetCond(sfd, SFD_COND_HEADANALY) == 1) {
        ecode = SFPL2_Standby(sfd);
    } else {
        ecode = sfply_Start(sfd);
    }
    sfd->run_flg = 1;
    return ecode;
}

static Sint32 sfply_Start(SFD sfd)
{
    sfd->rqst_stat = SFD_STAT_PLAYING;
    return 0;
}

static Sint32 sfply_TrStart(SFD sfd)
{
    Sint32 ecode;

    ecode = SFTRN_CallTrtTrif(sfd, SFTRN_AO, SFTRN_FN_START, 0, 0);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

Sint32 SFD_Stop(SFD sfd)
{
    Sint32 ecode;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_STOP);
    }
    ecode = SFPLY_Stop(sfd);
    sfd->run_flg = 1;
    return ecode;
}

/* stops the outputs and makes the handle again, with its conditions */
Sint32 SFPLY_Stop(SFD sfd)
{
    SFLIB_CS cs;
    Sint32 ecode;

    if (sfd->stat == SFD_STAT_STOP) {
        return 0;
    }
    ecode = sfply_TrStop(sfd);
    if (ecode != 0) {
        return ecode;
    }
    SFLIB_LockCs(&cs);
    SFPLY_SetResetFlg(1);
    ecode = sfply_ResetHn(sfd);
    SFPLY_SetResetFlg(0);
    SFLIB_UnlockCs(&cs);
    return ecode;
}

/* set while a handle is being reset */
void SFPLY_SetResetFlg(Sint32 flg)
{
    SFLIB_libwork.reset_para[0] = flg;
}

Sint32 SFPLY_GetResetFlg(void)
{
    return SFLIB_libwork.reset_para[0];
}

static Sint32 sfply_TrStop(SFD sfd)
{
    Sint32 ecode;

    if (sfd->stat == SFD_STAT_PLAYING) {
        ecode = SFTRN_CallTrtTrif(sfd, SFTRN_AO, SFTRN_FN_STOP, 0, 0);
        if (ecode != 0) {
            return ecode;
        }
    }
    sfd->stat = SFD_STAT_STOP;
    sfd->rqst_stat = SFD_STAT_STOP;
    return 0;
}

static Sint32 sfply_ResetHn(SFD sfd)
{
    SFD_CREPRM cprm;
    SFBUF_RINGCK rck;
    Sint32 cond[SFD_COND_NUM];
    Sint32 supply;
    Sint32 nbyte;
    Sint32 ecode;

    nbyte = 0;
    cprm = sfd->cprm;
    supply = sfd->cond[SFD_COND_RESET_SUPPLY];
    if (supply != 0) {
        SFD_GetWritePtr(sfd, &rck);
        nbyte = rck.unused2[0];
    }
    SFHDS_FinishFhd(&sfd->fhd);
    SFBUF_DestroySj(sfd);
    ecode = sfply_TrDestroy(sfd);
    if (ecode != 0) {
        return ecode;
    }
    MEM_Copy(cond, sfd->cond2, sizeof(cond));
    sfd = sfply_InitHn(&cprm, 0);
    if (sfd == NULL) {
        return SFLIB_SetErr(NULL, SFD_ERR_RESET);
    }
    MEM_Copy(sfd->cond, cond, sizeof(cond));
    MEM_Copy(sfd->cond2, cond, sizeof(cond));
    if (supply != 0) {
        ecode = SFD_GetWritePtr(sfd, &rck);
        if (ecode != 0) {
            return ecode;
        }
        ecode = SFD_AddWritePtr(sfd, nbyte, rck.unused2[0]);
        if (ecode != 0) {
            return ecode;
        }
        SFD_TermSupply(sfd);
    }
    return 0;
}

Sint32 SFD_GetWritePtr(SFD sfd, SFBUF_RINGCK *rck)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETWRITEPTR);
    }
    return SFTRN_CallTrtTrif(sfd, SFTRN_IN, SFTRN_FN_GETWRITE, (Sint32)rck, 0);
}

Sint32 SFD_AddWritePtr(SFD sfd, Sint32 nbyte, Sint32 unused)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_ADDWRITEPTR);
    }
    return SFTRN_CallTrtTrif(sfd, SFTRN_IN, SFTRN_FN_ADDWRITE, nbyte, unused);
}

/* the input has no more data */
Sint32 SFD_TermSupply(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_ADDWRITEPTR);
    }
    SFBUF_SetTermFlg(sfd, sfd->trn[SFTRN_IN].obuf[0], 1);
    sfd->run_flg = 1;
    return 0;
}

Sint32 SFPLY_IsTermSupply(SFD sfd)
{
    return SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_IN].obuf[0]) != 0;
}

/* the next frame to show, NULL for none */
Sint32 SFD_GetFrm(SFD sfd, SFD_FRMINF **frminf)
{
    Sint32 ecode;

    *frminf = NULL;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETFRM);
    }
    ecode = SFTRN_CallTrtTrif(sfd, SFTRN_VO, SFTRN_FN_GETFRM, (Sint32)frminf, 0);
    if (*frminf != NULL) {
        sfd->plyinf.getfrm = 1;
    }
    return ecode;
}

Sint32 SFD_RelFrm(SFD sfd, SFD_FRMINF *frminf)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_RELFRM);
    }
    sfd->plyinf.getfrm = 0;
    return SFTRN_CallTrtTrif(sfd, SFTRN_VO, SFTRN_FN_RELFRM, (Sint32)frminf, 0);
}

Sint32 SFD_SetSupplySj(SFD sfd, SFBUF_SUPSJ *sup)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETSUPPLYSJ);
    }
    return SFBUF_SetSupplySj(sfd, sup);
}
