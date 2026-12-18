/* CRI SFD's concatenated play: the files' time totals, so a time can be found within its own file */
#include "cri_sfd.h"
#include "cri_uty.h"
#include "stddef.h"

Sint32 SFD_SetConcatPlay(SFD sfd)
{
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETCONCATPLAY);
    }
    SFSET_SetCond(sfd, SFD_COND_ENDCODE_SKIP, 1);
    return 0;
}

Sint32 SFCON_IsEndcodeSkip(SFD sfd)
{
    return SFSET_GetCond(sfd, SFD_COND_ENDCODE_SKIP) != 0;
}

Sint32 SFCON_IsSystemEndcodeSkip(SFD sfd)
{
    if (SFSET_GetCond(sfd, SFD_COND_ENDCODE_SKIP) != 0 || SFSET_GetCond(sfd, SFD_COND_SYSTEM_ENDCODE_SKIP) != 0) {
        return 1;
    }
    return 0;
}

Sint32 SFCON_IsVideoEndcodeSkip(SFD sfd)
{
    if (SFSET_GetCond(sfd, SFD_COND_ENDCODE_SKIP) != 0 || SFSET_GetCond(sfd, SFD_COND_VIDEO_ENDCODE_SKIP) != 0) {
        return 1;
    }
    return 0;
}

/* adds a finished file's time */
void SFCON_UpdateConcatTime(SFD sfd, Sint32 time)
{
    SFTIM_OBJ *tim;
    SFLIB_CS cs;
    Sint32 cnt;

    tim = &sfd->tim;
    SFLIB_LockCs(&cs);
    cnt = tim->con_cnt;
    cnt++;
    tim->con_tot += time;
    tim->con_time[cnt % SFTIM_CON_NUM] = tim->con_tot;
    tim->con_cnt = cnt;
    SFLIB_UnlockCs(&cs);
}

/* 1 if queued, 0 when the queue is full */
Sint32 SFCON_WriteTotSmplQue(SFD sfd, Sint32 smpl, Sint32 tunit)
{
    SFTIM_OBJ *tim;
    SFLIB_CS cs;
    Sint32 ret;

    tim = &sfd->tim;
    SFLIB_LockCs(&cs);
    ret = 0;
    if (tim->que_widx - tim->que_ridx < SFTIM_CON_NUM) {
        tim->que_tunit = tunit;
        tim->que[tim->que_widx % SFTIM_CON_NUM] = smpl;
        tim->que_widx++;
        ret = 1;
    }
    SFLIB_UnlockCs(&cs);
    return ret;
}

/* 1 if one was read, 0 (and a total of -1) when the queue is empty */
Sint32 SFCON_ReadTotSmplQue(SFD sfd, Sint32 *smpl, Sint32 *tunit)
{
    SFTIM_OBJ *tim;
    SFLIB_CS cs;
    Sint32 ret;

    tim = &sfd->tim;
    SFLIB_LockCs(&cs);
    if (tim->que_widx - tim->que_ridx <= 0) {
        *smpl = -1;
        ret = 0;
    } else {
        *tunit = tim->que_tunit;
        *smpl = tim->que[tim->que_ridx % SFTIM_CON_NUM];
        tim->que_ridx++;
        ret = 1;
    }
    SFLIB_UnlockCs(&cs);
    return ret;
}

/* the play time, made relative to the start of the file playing (*fno, counting back from the last) */
Sint32 SFD_GetTimePerFile(SFD sfd, Sint32 *time, Sint32 *tunit, Sint32 *fno)
{
    SFTIM_OBJ *tim;
    SFLIB_CS cs;
    Sint32 ecode;
    Sint32 cnt;
    Sint32 tot;
    Sint32 unit;
    Sint32 i;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_GETTIMEPERFILE);
    }
    unit = sfd->tim.ttu[5].tunit;
    *fno = 0;
    tim = &sfd->tim;
    ecode = SFTIM_GetTimeSub(sfd, time, tunit);
    tot = 0;
    if (tim->con_tot == 0) {
        return ecode;
    }
    if (*tunit == 1) {
        return ecode;
    }
    SFLIB_LockCs(&cs);
    cnt = tim->con_cnt;
    for (i = 0; i < SFTIM_CON_NUM; i++) {
        tot = UTY_MulDiv(tim->con_time[cnt % SFTIM_CON_NUM], *tunit, unit);
        if (*time >= tot) {
            break;
        }
        cnt--;
    }
    *fno = cnt;
    *time -= tot;
    if (*time < 0) {
        *time = 0;
    }
    SFLIB_UnlockCs(&cs);
    return ecode;
}
