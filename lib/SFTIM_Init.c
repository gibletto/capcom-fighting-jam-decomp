/* CRI SFD's timer: the time a handle plays at, from the vsyncs, the user's frames, an external clock or the user's
   function, and when each frame is due */
#include "cri_sfd.h"
#include "cri_uty.h"
#include "stddef.h"

/* the picture rates, in frames per 1000 seconds, by their index in a stream */
const Sint32 SFTIM_prate[9] = {1, 23976, 24000, 25000, 29970, 30000, 50000, 59940, 60000};

/* a time code's converter, by its picture rate and whether it drops frames */
typedef void (*SFTIM_TC2TIME)(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);

static void sftim_Tc2TimeN(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);
static void sftim_Tc2Time23N(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);
static void sftim_Tc2Time29N(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);
static void sftim_Tc2Time59N(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);
static void sftim_Tc2Time23D(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);
static void sftim_Tc2Time29D(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);
static void sftim_Tc2Time59D(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit);

static const SFTIM_TC2TIME sftim_tc2time[9][2] = {
    {NULL, NULL},
    {sftim_Tc2Time23N, sftim_Tc2Time23D},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2Time29N, sftim_Tc2Time29D},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2Time59N, sftim_Tc2Time59D},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
};

/* the audio's and the video's start, in samples, as last found */
Sint32 sftim_as_pts = 0;
Sint32 sftim_a_sample = 0;
Sint32 sftim_v_time = 0;
Sint32 sftim_v_sample = 0;

static void sftim_HnVbIn(SFD sfd);
static void sftim_CntupHnVbIn(SFD sfd);
static Sint32 sftim_IsTimeIncre(SFD sfd);
static Sint32 sftim_IsVbinStIncre(SFD sfd, SFTIM_OBJ *tim);
static void sftim_ResetVtimeTmr(SFD sfd, SFTIM_OBJ *tim);
static void sftim_GetVtimeTmr(SFD sfd, SFTIM_OBJ *tim, Sint32 *time, Sint32 *tunit);
static Sint32 sftim_IsAudioStagnant(SFD sfd);
static Sint32 sfdtim_GetTimeAfterSeek(SFD sfd, Sint32 *time, Sint32 *tunit);
static Sint32 sftim_GetTimeNone(SFD sfd, Sint32 *time, Sint32 *tunit);
static Sint32 sftim_GetTimeVsync(SFD sfd, Sint32 *time, Sint32 *tunit);
static Sint32 sftim_GetTimeUfrm(SFD sfd, Sint32 *time, Sint32 *tunit);
static Sint32 sftim_GetTimeExtClock(SFD sfd, Sint32 *time, Sint32 *tunit);
static void sftim_UpdateTime(SFD sfd);
static void sftim_AddHnVbIn(SFD sfd, Sint32 time, Sint32 tunit);
static void sftim_AddExtClock(SFD sfd, Sint32 time, Sint32 tunit);
static void sftim_IsTakeOffExecTime(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *exec);
static void sftim_IsGrExecTime(SFD sfd, Sint32 *exec, Float32 ftime, Float32 fnow);

void SFTIM_Init(SFTIM_LIBWORK *tim, Sint32 vhz)
{
    tim->vbcnt = 0;
    tim->unused = 0;
    tim->vhz = vhz;
}

void SFTIM_Finish(SFTIM_LIBWORK *tim)
{
}

void SFTIM_InitHn(SFD sfd, SFTIM_OBJ *tim)
{
    Sint32 i;

    SFTIM_SetTimeFn(sfd, sftim_GetTimeNone, SFTIM_TMODE_NONE);
    SFTIM_SetTimeFn(sfd, sftim_GetTimeVsync, SFTIM_TMODE_VSYNC);
    SFTIM_SetTimeFn(sfd, NULL, SFTIM_TMODE_AUDIO);
    SFTIM_SetTimeFn(sfd, sftim_GetTimeUfrm, SFTIM_TMODE_UFRM);
    SFTIM_SetTimeFn(sfd, NULL, SFTIM_TMODE_USR);
    SFTIM_SetTimeFn(sfd, sftim_GetTimeExtClock, SFTIM_TMODE_EXTCLOCK);
    tim->isskipfn = NULL;
    SFTIM_InitTcode(&tim->tcode);
    SFTIM_InitTtu(&tim->ttu[3], 0);
    SFTIM_InitTtu(&tim->ttu[0], 0x7FFFFFFF);
    SFTIM_InitTtu(&tim->ttu[1], -1);
    SFTIM_InitTtu(&tim->ttu[2], -1);
    SFTIM_InitTtu(&tim->ttu[4], -1);
    SFTIM_InitTtu(&tim->ttu[5], 0x7FFFFFFF);
    tim->stime = 0;
    tim->stunit = 0;
    tim->vpts = -1;
    tim->apts = -1;
    tim->frmcnt = 0;
    tim->con_tot = 0;
    tim->con_cnt = 0;
    for (i = 0; i < SFTIM_CON_NUM; i++) {
        tim->con_time[i] = 0;
    }
    tim->que_tunit = 1;
    tim->unused3 = 0;
    tim->que_widx = 0;
    tim->que_ridx = 0;
    for (i = 0; i < SFTIM_CON_NUM; i++) {
        tim->que[i] = 0;
    }
    tim->vterm_time = SFTIM_TIME_NONE;
    tim->vterm_tunit = 1;
    tim->dec_time = SFTIM_TIME_NONE;
    tim->dec_tunit = 1;
    tim->last_time = SFTIM_TIME_NONE;
    tim->last_tunit = 1;
    tim->itime = SFTIM_TIME_NONE;
    tim->itime_ave = 0x7FFFFFFF;
    tim->itime_max = 0;
    tim->itime_min = 0x7FFFFFFF;
    tim->nusrfrm = 0;
    tim->vbtime = 0;
    tim->speed = 1000;
    tim->ndisp = 0;
    tim->disp_time = 0;
    tim->disp_tunit = 1;
    tim->grcnt = 100;
    tim->grnow = -1.0f;
    tim->grexec = 0;
    tim->grtime = -1.0f;
    tim->vbinst = -1;
    tim->vtime_base = tim->vbtime;
    tim->extclkfn = NULL;
    tim->ext_last = SFTIM_TIME_NONE;
    tim->ext_time = 0;
    tim->ext_tunit = 1;
}

void SFTIM_InitTtu(SFTIM_TTU *ttu, Sint32 time)
{
    ttu->set = 0;
    SFTIM_InitTcode(&ttu->tcode);
    ttu->time = time;
    ttu->tunit = 1;
}

void SFTIM_InitTcode(SFTIM_TCODE *tc)
{
    tc->prate = 0;
    tc->drop = 0;
    tc->hour = 0;
    tc->min = 0;
    tc->sec = 0;
    tc->frm = 0;
    tc->pic = 0;
    tc->fld = 0;
}

/* a picture's interval: the shortest and the longest, and an average that comes down slowly */
void SFTIM_UpdateItime(SFTIM_OBJ *tim, Sint32 itime)
{
    Sint32 d;
    Sint32 dec;

    if (tim->itime == SFTIM_TIME_NONE) {
        tim->itime = itime;
        return;
    }
    d = itime - tim->itime;
    if (d == 0) {
        return;
    }
    tim->itime = itime;
    tim->itime_max = (d < tim->itime_max) ? tim->itime_max : d;
    tim->itime_min = (tim->itime_min < d) ? tim->itime_min : d;
    if (tim->itime_ave == 0x7FFFFFFF) {
        tim->itime_ave = d;
    } else if (d < tim->itime_ave) {
        dec = (tim->itime_ave - d) / 8;
        if (dec == 0) {
            tim->itime_ave = d;
        } else {
            tim->itime_ave -= dec;
        }
    } else {
        tim->itime_ave = d;
    }
}

/* when the next picture is due after time */
Sint32 SFTIM_GetNextItime(SFTIM_OBJ *tim, Sint32 time)
{
    Sint32 nave;
    Sint32 nmax;
    Sint32 next;

    nave = tim->itime + tim->itime_ave;
    nmax = tim->itime + tim->itime_max;
    if (time < nave) {
        next = nave;
    } else if (time < nmax) {
        next = nmax;
    } else {
        next = 0x7FFFFFFF;
    }
    return next;
}

/* a vsync: each handle's vsync time moves */
void SFTIM_VbIn(void)
{
    SFTIM_LIBWORK *tim;
    Sint32 i;

    tim = &SFLIB_libwork.tim;
    tim->vbcnt++;
    for (i = 0; i < SFD_NHN; i++) {
        if (SFLIB_libwork.hn[i] != NULL) {
            sftim_HnVbIn(SFLIB_libwork.hn[i]);
        }
    }
}

static void sftim_HnVbIn(SFD sfd)
{
    sftim_CntupHnVbIn(sfd);
    if (SFSET_GetCond(sfd, SFD_COND_UPDATE_VSYNC) == 1) {
        sftim_UpdateTime(sfd);
    }
}

static void sftim_CntupHnVbIn(SFD sfd)
{
    SFTIM_OBJ *tim;

    tim = &sfd->tim;
    if (sftim_IsTimeIncre(sfd) != 0) {
        tim->vbtime += tim->speed;
    }
    if (sftim_IsVbinStIncre(sfd, tim) != 0) {
        tim->vbinst += tim->speed;
    }
}

/* the time moves while the handle plays and isn't paused */
static Sint32 sftim_IsTimeIncre(SFD sfd)
{
    SFD_PLYINF *plyinf;

    plyinf = &sfd->plyinf;
    if (sfd->stat != SFD_STAT_PLAYING) {
        return 0;
    }
    if (sfd->pause != 0) {
        return 0;
    }
    return plyinf->bpa == 0;
}

static Sint32 sftim_IsVbinStIncre(SFD sfd, SFTIM_OBJ *tim)
{
    if (tim->vbinst == -1) {
        return 0;
    }
    return sfd->rqst_stat == SFD_STAT_PLAYING;
}

static void sftim_ResetVtimeTmr(SFD sfd, SFTIM_OBJ *tim)
{
    if (SFSET_GetCond(sfd, SFD_COND_UPDATE_VSYNC) == 1) {
        tim->vtime_base = tim->vbtime;
    } else {
        tim->vtime_base = tim->ext_time;
    }
}

/* the time since the last update */
static void sftim_GetVtimeTmr(SFD sfd, SFTIM_OBJ *tim, Sint32 *time, Sint32 *tunit)
{
    SFTIM_LIBWORK *libtim;

    libtim = &SFLIB_libwork.tim;
    if (SFSET_GetCond(sfd, SFD_COND_UPDATE_VSYNC) == 1) {
        *time = tim->vbtime - tim->vtime_base;
        *tunit = libtim->vhz;
    } else {
        *time = tim->ext_time - tim->vtime_base;
        *tunit = tim->ext_tunit;
    }
}

Sint32 SFTIM_IsStagnant(SFD sfd)
{
    if (sftim_IsAudioStagnant(sfd) != 0) {
        SFLIB_SetErr(sfd, SFD_ERR_STAGNANT);
        return 1;
    }
    return 0;
}

/* the time hasn't moved for longer than the condition allows */
static Sint32 sftim_IsAudioStagnant(SFD sfd)
{
    Sint32 limit;
    Sint32 time;
    Sint32 tunit;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    limit = SFSET_GetCond(sfd, SFD_COND_STAGNANT_TIME);
    if (limit == 0) {
        return 0;
    }
    sftim_GetVtimeTmr(sfd, &sfd->tim, &time, &tunit);
    return limit < time / tunit;
}

/* the audio's start, in samples at sfreq */
Sint32 SFTIM_GetAudioStartSample(SFTIM_OBJ *tim, Sint32 sfreq)
{
    Sint32 smpl;

    if (tim->apts < 0) {
        return -1;
    }
    smpl = UTY_MulDiv(tim->apts, sfreq, 22500);
    sftim_as_pts = tim->apts;
    sftim_a_sample = smpl;
    return smpl;
}

/* the video's start, in samples at sfreq */
Sint32 SFTIM_GetVideoStartSample(SFTIM_OBJ *tim, Sint32 sfreq, Sint32 *set)
{
    SFTIM_TTU *ttu5;
    SFTIM_TTU *ttu4;
    Sint32 time;
    Sint32 tunit;
    Sint32 smpl;

    ttu5 = &tim->ttu[5];
    ttu4 = &tim->ttu[4];
    *set = ttu5->set;
    if (*set != 0) {
        time = ttu5->time;
        tunit = ttu5->tunit;
    } else if (ttu4->time >= 0) {
        time = ttu4->time;
        tunit = ttu4->tunit;
    } else {
        return -1;
    }
    smpl = UTY_MulDiv(time, sfreq, tunit);
    sftim_v_time = time;
    sftim_v_sample = smpl;
    return smpl;
}

void SFTIM_SetStartTime(SFTIM_OBJ *tim, Sint32 time, Sint32 tunit)
{
    tim->stime = time;
    tim->stunit = tunit;
}

Sint32 SFD_GetTime(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETTIME);
    }
    return SFTIM_GetTimeSub(sfd, time, tunit);
}

/* the time from the start of the stream: past the start time, or the video's */
Sint32 SFTIM_GetTimeSub(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    SFTIM_TTU *ttu;
    SFTIM_OBJ *tim;
    Sint32 ecode;

    ttu = &sfd->tim.ttu[5];
    tim = &sfd->tim;
    ecode = sfdtim_GetTimeAfterSeek(sfd, time, tunit);
    if (*tunit == 1) {
        return ecode;
    }
    if (*tunit == tim->stunit) {
        *time += tim->stime;
    } else if (ttu->set != 0) {
        *time += UTY_MulDiv(ttu->time, *tunit, ttu->tunit);
    }
    return ecode;
}

Sint32 SFD_GetTimeAfterSeek(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETTIMEAFTERSEEK);
    }
    return sfdtim_GetTimeAfterSeek(sfd, time, tunit);
}

static Sint32 sfdtim_GetTimeAfterSeek(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    return SFTIM_GetTime(sfd, time, tunit);
}

/* the time of the last update, or now if there was none */
Sint32 SFTIM_GetTime(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    SFTIM_OBJ *tim;

    tim = &sfd->tim;
    if (tim->last_time == SFTIM_TIME_NONE) {
        return SFTIM_GetNowTime(sfd, time, tunit);
    }
    *time = tim->last_time;
    *tunit = tim->last_tunit;
    return 0;
}

Sint32 SFD_GetNowTime(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETNOWTIME);
    }
    return SFTIM_GetNowTime(sfd, time, tunit);
}

/* the time now, from the time mode's function */
Sint32 SFTIM_GetNowTime(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    SFLIB_CS cs;
    SFTIM_OBJ *tim;
    SFTIM_TIMEFN fn;
    Sint32 ecode;

    SFLIB_LockCs(&cs);
    tim = &sfd->tim;
    fn = tim->timefn[SFSET_GetCond(sfd, SFD_COND_TMODE)];
    if (fn == NULL) {
        fn = sftim_GetTimeNone;
    }
    ecode = fn(sfd, time, tunit);
    SFLIB_UnlockCs(&cs);
    return ecode;
}

static Sint32 sftim_GetTimeNone(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
        return 0;
    }
    *time = -2;
    *tunit = 1;
    return 0;
}

static Sint32 sftim_GetTimeVsync(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    SFTIM_OBJ *tim;

    if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
        return 0;
    }
    tim = &sfd->tim;
    *time = tim->vbtime;
    *tunit = SFLIB_libwork.tim.vhz;
    return 0;
}

static Sint32 sftim_GetTimeUfrm(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    SFTIM_ChkRegularTime(sfd, time, tunit);
    return 0;
}

/* the external clock's time, moving only while the time does */
static Sint32 sftim_GetTimeExtClock(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    SFTIM_OBJ *tim;
    Sint32 ecode;
    Sint32 clk;
    Sint32 clkunit;

    tim = &sfd->tim;
    if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
        return 0;
    }
    if (tim->extclkfn == NULL) {
        *time = -2;
        *tunit = 1;
        return 0;
    }
    ecode = tim->extclkfn(sfd, &clk, &clkunit);
    if (sftim_IsTimeIncre(sfd) != 0 && tim->ext_last != SFTIM_TIME_NONE) {
        tim->ext_time += clk - tim->ext_last;
    }
    tim->ext_last = clk;
    tim->ext_tunit = clkunit;
    *time = tim->ext_time;
    *tunit = tim->ext_tunit;
    return ecode;
}

/* the handle is playing (or stopping); else the time is -1 */
Sint32 SFTIM_ChkRegularTime(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    if (sfd->stat != SFD_STAT_PLAYING && sfd->stat != -SFD_STAT_PLAYING && sfd->stat != SFD_STAT_PLAYEND
        && sfd->stat != -SFD_STAT_PLAYEND) {
        *time = -1;
        *tunit = 1;
        return 0;
    }
    return 1;
}

Sint32 SFD_OutUsrFrmSync(SFD sfd)
{
    SFTIM_OBJ *tim;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_OUTUSRFRMSYNC);
    }
    tim = &sfd->tim;
    tim->nusrfrm++;
    sfd->run_flg = 1;
    return 0;
}

Sint32 SFD_SetUsrIsSkipFn(SFD sfd, SFTIM_ISSKIPFN fn)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETUSRISSKIPFN);
    }
    sfd->tim.isskipfn = fn;
    return 0;
}

Sint32 SFD_CmpTime(Sint32 time1, Sint32 tunit1, Sint32 time2, Sint32 tunit2)
{
    return UTY_CmpTime(time1, tunit1, time2, tunit2);
}

Sint32 SFD_SetUsrTimeFn(SFD sfd, SFTIM_TIMEFN fn)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETUSRTIMEFN);
    }
    SFTIM_SetTimeFn(sfd, fn, SFTIM_TMODE_USR);
    SFSET_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_USR);
    return 0;
}

/* the time follows fn's clock; without one, the vsyncs */
Sint32 SFD_SetExtClockFn(SFD sfd, SFTIM_TIMEFN fn)
{
    SFTIM_OBJ *tim;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETEXTCLOCKFN);
    }
    tim = &sfd->tim;
    if (fn != NULL) {
        tim->extclkfn = fn;
        SFSET_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_EXTCLOCK);
        SFSET_SetCond(sfd, SFD_COND_UPDATE_VSYNC, 0);
    } else {
        SFSET_SetCond(sfd, SFD_COND_UPDATE_VSYNC, 1);
        SFSET_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_VSYNC);
        tim->extclkfn = NULL;
    }
    return 0;
}

Sint32 SFD_UpdateTime(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_UPDATETIME);
    }
    if (SFSET_GetCond(sfd, SFD_COND_UPDATE_VSYNC) == 1) {
        return 0;
    }
    sftim_UpdateTime(sfd);
    return 0;
}

/* take the time now as the handle's; a change restarts the stagnation's count and wakes the server */
static void sftim_UpdateTime(SFD sfd)
{
    SFTIM_OBJ *tim;
    Sint32 time;
    Sint32 tunit;

    tim = &sfd->tim;
    SFTIM_GetNowTime(sfd, &time, &tunit);
    if (tim->last_time != time || tim->last_tunit != tunit) {
        sftim_ResetVtimeTmr(sfd, tim);
        tim->last_time = time;
        tim->last_tunit = tunit;
    }
    sfd->run_flg = 1;
}

void SFTIM_SetTimeFn(SFD sfd, SFTIM_TIMEFN fn, Sint32 tmode)
{
    SFTIM_OBJ *tim;

    tim = &sfd->tim;
    tim->timefn[tmode] = fn;
}

/* a time code's time */
void SFTIM_Tc2Time(SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    Sint32 prate;
    SFTIM_TC2TIME fn;

    prate = SFTIM_prate[tc->prate];
    fn = sftim_tc2time[tc->prate][tc->drop];
    if (fn == NULL) {
        SFLIB_SetErr(NULL, SFD_ERR_TC2TIME);
        *time = 0;
        *tunit = 1;
        return;
    }
    fn(prate, tc, time, tunit);
}

static void sftim_Tc2TimeN(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    Sint32 hour;
    Sint32 min;
    Sint32 sec;
    Sint32 frm;
    Sint32 fld;

    hour = tc->hour;
    min = tc->min;
    sec = tc->sec;
    frm = tc->frm + tc->pic;
    fld = tc->fld;
    *time = hour * 3600 * prate + min * 60 * prate + sec * prate + frm * 1000 + fld * 500;
    *tunit = prate;
}

static void sftim_Tc2Time23N(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    sftim_Tc2TimeN(24000, tc, time, tunit);
    *tunit = prate;
}

static void sftim_Tc2Time29N(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    sftim_Tc2TimeN(30000, tc, time, tunit);
    *tunit = prate;
}

static void sftim_Tc2Time59N(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    sftim_Tc2TimeN(60000, tc, time, tunit);
    *tunit = prate;
}

/* the drop-frame codes: 2 frames of each minute but every tenth aren't counted */
static void sftim_Tc2Time23D(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    Sint32 hour;
    Sint32 min;
    Sint32 sec;
    Sint32 frm;
    Sint32 fld;

    hour = tc->hour;
    min = tc->min;
    sec = tc->sec;
    frm = tc->frm + tc->pic;
    fld = tc->fld;
    *time = (hour * 86292 + min * 1438 + min / 10 * 2 + sec * 24 + frm) * 1000 + fld * 500;
    *tunit = prate;
}

static void sftim_Tc2Time29D(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    Sint32 hour;
    Sint32 min;
    Sint32 sec;
    Sint32 frm;
    Sint32 fld;

    hour = tc->hour;
    min = tc->min;
    sec = tc->sec;
    frm = tc->frm + tc->pic;
    fld = tc->fld;
    *time = (hour * 107892 + min * 1798 + min / 10 * 2 + sec * 30 + frm) * 1000 + fld * 500;
    *tunit = prate;
}

static void sftim_Tc2Time59D(Sint32 prate, SFTIM_TCODE *tc, Sint32 *time, Sint32 *tunit)
{
    Sint32 hour;
    Sint32 min;
    Sint32 sec;
    Sint32 frm;
    Sint32 fld;

    hour = tc->hour;
    min = tc->min;
    sec = tc->sec;
    frm = tc->frm + tc->pic;
    fld = tc->fld;
    *time = (hour * 215892 + min * 3598 + min / 10 * 2 + sec * 60 + frm) * 1000 + fld * 500;
    *tunit = prate;
}

/* switch 2 moves the vsync and the external clock's times on by a video frame */
void SFTIM_Pause(SFD sfd, Sint32 sw)
{
    Sint32 time;
    Sint32 tunit;

    if (sw == 0 || sw == 1) {
        return;
    }
    if (sw != 2) {
        return;
    }
    SFTIM_GetTimeOneFrmVideo(sfd, &time, &tunit);
    sftim_AddHnVbIn(sfd, time, tunit);
    sftim_AddExtClock(sfd, time, tunit);
}

static void sftim_AddHnVbIn(SFD sfd, Sint32 time, Sint32 tunit)
{
    SFTIM_OBJ *tim;
    Sint32 add;

    tim = &sfd->tim;
    add = UTY_MulDiv(SFLIB_libwork.tim.vhz, time, tunit);
    tim->vbtime += add;
    tim->vbinst += add;
}

static void sftim_AddExtClock(SFD sfd, Sint32 time, Sint32 tunit)
{
    SFTIM_OBJ *tim;

    tim = &sfd->tim;
    tim->ext_time += UTY_MulDiv(tim->ext_tunit, time, tunit);
}

/* a video frame's time; 29.97 frames a second when the rate isn't known */
void SFTIM_GetTimeOneFrmVideo(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    Sint32 prate;

    prate = sfd->mvinf.prate;
    if (prate == 0) {
        *time = 0;
        *tunit = 29970;
        return;
    }
    *time = 1000;
    *tunit = SFTIM_prate[prate];
}

Sint32 SFD_GetFps(SFD sfd, Sint32 *fps)
{
    *fps = -1;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETFPS);
    }
    if (sfd->mvinf.prate != 0) {
        *fps = SFTIM_prate[sfd->mvinf.prate];
    }
    return 0;
}

/* the picture rate at the play's speed */
Sint32 SFD_GetPlayFps(SFD sfd, Sint32 *fps)
{
    SFTIM_OBJ *tim;

    *fps = -1;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETPLAYFPS);
    }
    tim = &sfd->tim;
    if (sfd->mvinf.prate != 0) {
        *fps = UTY_MulDiv(SFTIM_prate[sfd->mvinf.prate], tim->speed, 1000);
        return 0;
    }
    return 0;
}

/* a frame of the video decoder is due */
Sint32 SFTIM_IsGetFrmTime(SFD sfd, SFD_FRMINF *frminf)
{
    if (frminf == NULL) {
        return 0;
    }
    return SFTIM_IsGetFrmTimeTunit(sfd, frminf->time, frminf->tunit);
}

Sint32 SFTIM_IsGetFrmTimeTunit(SFD sfd, Sint32 time, Sint32 tunit)
{
    Sint32 exec;
    Sint32 *cond;

    cond = sfd->cond;
    if (cond[SFD_COND_TIMESYNC] != 0) {
        return 1;
    }
    SFTIM_IsExecTime(sfd, time, tunit, &exec, cond[SFD_COND_GETFRM_LEAD]);
    return exec;
}

Sint32 SFD_OutDispSync(SFD sfd, Sint32 time, Sint32 tunit)
{
    SFTIM_OBJ *tim;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_OUTDISPSYNC);
    }
    tim = &sfd->tim;
    tim->ndisp++;
    tim->disp_time = time;
    tim->disp_tunit = tunit;
    sfd->run_flg = 1;
    return 0;
}

/* a frame of time is to be drawn now */
Sint32 SFD_IsDrawTime(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *draw)
{
    Sint32 *cond;

    *draw = 0;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_ISDRAWTIME);
    }
    cond = sfd->cond;
    if (cond[SFD_COND_TIMESYNC] == 0) {
        *draw = 1;
        return 0;
    }
    if (sfd->rqst_stat != SFD_STAT_PLAYING) {
        *draw = 0;
        return 0;
    }
    SFTIM_IsExecTime(sfd, time, tunit, draw, cond[SFD_COND_DRAW_LEAD]);
    return 0;
}

/* time has come, lead vsyncs early: before the time starts, at the take off; on the vsync time, once reached; on
   the others, within a tolerance, by sftim_IsGrExecTime */
void SFTIM_IsExecTime(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *exec, Sint32 lead)
{
    SFTIM_LIBWORK *libtim;
    Sint32 now;
    Sint32 nowunit;
    Float32 ftime;
    Float32 fnow;

    libtim = &SFLIB_libwork.tim;
    SFTIM_GetTime(sfd, &now, &nowunit);
    if (nowunit == 1) {
        if (now == -2) {
            *exec = 1;
            return;
        }
        sftim_IsTakeOffExecTime(sfd, time, tunit, exec);
        return;
    }
    now += nowunit * lead / libtim->vhz;
    ftime = time * 10000.0f / tunit;
    fnow = now * 10000.0f / nowunit;
    if (sfd->cond[SFD_COND_TMODE] != SFTIM_TMODE_VSYNC) {
        sftim_IsGrExecTime(sfd, exec, ftime, fnow);
    } else if (ftime <= fnow) {
        *exec = 1;
    } else {
        *exec = 0;
    }
}

/* before the time starts: due once the vsyncs since the play started reach it */
static void sftim_IsTakeOffExecTime(SFD sfd, Sint32 time, Sint32 tunit, Sint32 *exec)
{
    SFTIM_OBJ *tim;
    SFTIM_LIBWORK *libtim;

    tim = &sfd->tim;
    libtim = &SFLIB_libwork.tim;
    if (tim->vbinst < 0) {
        tim->vbinst = 0;
        *exec = 1;
        return;
    }
    if (UTY_CmpTime(time, tunit, tim->vbinst, libtim->vhz) != 0) {
        *exec = 1;
    } else {
        *exec = 0;
    }
}

/* the other time modes: due within the condition's tolerance; a frame that keeps coming due early waits once in a
   while */
static void sftim_IsGrExecTime(SFD sfd, Sint32 *exec, Float32 ftime, Float32 fnow) {
{
    SFTIM_OBJ *tim;
    Float32 tol;
    Sint32 limit;

    tol = sfd->cond[SFD_COND_GR_TOLERANCE];
    tim = &sfd->tim;
    if (fnow + tol < ftime) {
        *exec = 0;
        return;
    }
    if (ftime <= fnow - tol) {
        *exec = 1;
        if (tim->grtime == ftime || tim->grnow == ftime) {
            return;
        }
        tim->grnow = ftime;
        tim->grcnt++;
        return;
    }
    limit = 0;
    if (SFLIB_libwork.tim.vhz == 59940 && sfd->mvinf.prate < 3 && tim->speed == 1000) {
        limit = 1;
    }
    if (tim->grcnt <= limit) {
        *exec = tim->grexec;
    } else if (fnow < ftime) {
        *exec = 0;
    } else {
        *exec = 1;
    }
    tim->grcnt = 0;
    tim->grtime = ftime;
    tim->grexec = *exec;
}
   }

/* the video has ended: the time has reached its end */
Sint32 SFTIM_IsVideoTerm(SFD sfd)
{
    SFTIM_OBJ *tim;
    Sint32 vtime;
    Sint32 vtunit;
    Sint32 now;
    Sint32 nowunit;

    tim = &sfd->tim;
    vtime = tim->vterm_time;
    vtunit = tim->vterm_tunit;
    if (sfd->plyinf.nvfrm == 0) {
        return 1;
    }
    if (vtime == SFTIM_TIME_NONE) {
        return 0;
    }
    SFTIM_GetTime(sfd, &now, &nowunit);
    return UTY_CmpTime(vtime + vtunit * 2000 / 59940, vtunit, now, nowunit) != 0;
}

void SFTIM_SetSpeed(SFD sfd, Sint32 speed)
{
    sfd->tim.speed = speed;
}

Sint32 SFTIM_GetSpeed(SFD sfd)
{
    return sfd->tim.speed;
}
