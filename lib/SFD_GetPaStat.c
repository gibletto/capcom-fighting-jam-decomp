/* CRI SFD's pause, standby, speed and channel controls */
#include "cri_sfd.h"
#include "stddef.h"

static Sint32 sfpl2_PauseExec(SFD sfd, Sint32 sw);
static Sint32 sfpl2_TrPause(SFD sfd, Sint32 sw);

Sint32 SFD_GetPaStat(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_GETPASTAT);
        return 0;
    }
    return sfd->pause;
}

Sint32 SFD_Pause(SFD sfd, Sint32 sw)
{
    Sint32 ecode;
    Sint32 mode;

    ecode = SFLIB_CheckHn(sfd);
    mode = 1;
    if (ecode != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_PAUSE);
    }
    if (sfd->pause != 0) {
        mode = 2;
    }
    if (sw == 0) {
        if (sfd->pause == 0) {
            return 0;
        }
        mode = 0;
    }
    sfd->pause = sw;
    ecode = SFPL2_Pause(sfd, mode);
    sfd->run_flg = 1;
    return ecode;
}

/* 1 pauses and 0 resumes, nesting; 2, a pause asked for while paused, moves a playing handle on one frame */
Sint32 SFPL2_Pause(SFD sfd, Uint32 sw)
{
    Sint32 ecode;

    ecode = 0;
    switch (sw) {
    case 2:
        if (sfd->stat == SFD_STAT_PLAYING) {
            ecode = sfpl2_PauseExec(sfd, sw);
        }
        break;
    case 1:
        if (++sfd->pause_cnt == 1) {
            ecode = sfpl2_PauseExec(sfd, sw);
        }
        break;
    case 0:
        if (--sfd->pause_cnt == 0) {
            ecode = sfpl2_PauseExec(sfd, 0);
        }
        break;
    }
    return ecode;
}

static Sint32 sfpl2_PauseExec(SFD sfd, Sint32 sw)
{
    if (sfd->rqst_stat != SFD_STAT_STANDBY && sfd->rqst_stat != SFD_STAT_PLAYING) {
        return 0;
    }
    SFTIM_Pause(sfd, sw);
    return sfpl2_TrPause(sfd, sw);
}

static Sint32 sfpl2_TrPause(SFD sfd, Sint32 sw)
{
    Sint32 ecode;

    ecode = SFTRN_CallTrtTrif(sfd, SFTRN_AO, SFTRN_FN_PAUSE, sw, 0);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

Sint32 SFD_Standby(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_STANDBY);
    }
    return SFPL2_Standby(sfd);
}

Sint32 SFPL2_Standby(SFD sfd)
{
    sfd->rqst_stat = SFD_STAT_STANDBY;
    return 0;
}

Sint32 SFD_SetSpeed(SFD sfd, Sint32 speed)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETSPEED);
    }
    SFTIM_SetSpeed(sfd, speed);
    SFAOAP_SetSpeed(sfd, speed);
    return 0;
}

Sint32 SFD_SetAudioCh(SFD sfd, Sint32 ch)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETAUDIOCH);
    }
    SFSET_SetCond(sfd, SFD_COND_AUDIOCH, ch);
    return 0;
}

Sint32 SFD_SetVideoCh(SFD sfd, Sint32 ch)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETVIDEOCH);
    }
    SFSET_SetCond(sfd, SFD_COND_VIDEOCH, ch);
    return 0;
}
