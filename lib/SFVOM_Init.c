/* CRI SFD's manual video output: the program takes the decoded frames itself, each when the timer says it is due. */
#include "cri_sfd.h"
#include "stddef.h"

static Sint32 SFVOM_Init(void);
static Sint32 SFVOM_Finish(void);
static Sint32 SFVOM_ExecServer(SFD sfd);
static void sfvom_ChkTermFlg(SFD sfd);
static Sint32 sfvom_IsTerm(SFD sfd);
static void sfvom_ChkPrepFlg(SFD sfd);
static Sint32 sfvom_IsPrepEnd(SFD sfd);
static Sint32 sfvom_OutputServer(SFD sfd);
static Sint32 SFVOM_Create(void);
static Sint32 SFVOM_Destroy(void);
static Sint32 SFVOM_Standby(void);
static Sint32 SFVOM_Start(void);
static Sint32 SFVOM_Stop(void);
static Sint32 SFVOM_Pause(void);
static Sint32 SFVOM_GetWrite(SFD sfd);
static Sint32 SFVOM_AddWrite(SFD sfd);
static Sint32 SFVOM_GetRead(SFD sfd, void **frm);
static Sint32 SFVOM_AddRead(SFD sfd, void *frm);
static Sint32 SFVOM_Seek(void);

const SFTRN_FN SFD_tr_vo_manu[SFTRN_FN_NUM] = {
    SFVOM_Init, SFVOM_Finish, SFVOM_ExecServer, SFVOM_Create,   SFVOM_Destroy,  SFVOM_Standby,  SFVOM_Start,
    SFVOM_Stop, SFVOM_Pause,  SFVOM_GetWrite,   SFVOM_AddWrite, SFVOM_GetRead,  SFVOM_AddRead,  SFVOM_Seek,
};

static Sint32 SFVOM_Init(void)
{
    return 0;
}

static Sint32 SFVOM_Finish(void)
{
    return 0;
}

static Sint32 SFVOM_ExecServer(SFD sfd)
{
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 0) {
        return 0;
    }
    sfvom_ChkTermFlg(sfd);
    ret = sfvom_OutputServer(sfd);
    sfvom_ChkPrepFlg(sfd);
    return ret;
}

/* ends when its buffer has, and the timer too if asked */
static void sfvom_ChkTermFlg(SFD sfd)
{
    if (SFTRN_GetTermFlg(sfd, SFTRN_VO) != 1 && SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_VO].ibuf) == 1
        && sfvom_IsTerm(sfd) != 0) {
        SFTRN_SetTermFlg(sfd, SFTRN_VO, 1);
    }
}

static Sint32 sfvom_IsTerm(SFD sfd)
{
    if (SFSET_GetCond(sfd, SFD_COND_TMODE) == SFTIM_TMODE_NONE) {
        return 1;
    }
    return SFTIM_IsVideoTerm(sfd) != 0;
}

/* ready when its buffer is */
static void sfvom_ChkPrepFlg(SFD sfd)
{
    if (SFTRN_GetPrepFlg(sfd, SFTRN_VO) != 1 && SFBUF_GetPrepFlg(sfd, sfd->trn[SFTRN_VO].ibuf) == 1
        && sfvom_IsPrepEnd(sfd) != 0) {
        SFTRN_SetPrepFlg(sfd, SFTRN_VO, 1);
    }
}

static Sint32 sfvom_IsPrepEnd(SFD sfd)
{
    return 1;
}

static Sint32 sfvom_OutputServer(SFD sfd)
{
    return 0;
}

static Sint32 SFVOM_Create(void)
{
    return 0;
}

static Sint32 SFVOM_Destroy(void)
{
    return 0;
}

static Sint32 SFVOM_Standby(void)
{
    return 0;
}

static Sint32 SFVOM_Start(void)
{
    return 0;
}

static Sint32 SFVOM_Stop(void)
{
    return 0;
}

static Sint32 SFVOM_Pause(void)
{
    return 0;
}

static Sint32 SFVOM_GetWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_VO_NOWRITE);
}

static Sint32 SFVOM_AddWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_VO_NOWRITE);
}

/* the next frame, or NULL until one is due (or while not playing) */
static Sint32 SFVOM_GetRead(SFD sfd, void **frm)
{
    Sint32 ecode;

    if (sfd->stat != SFD_STAT_STANDBY && sfd->stat != SFD_STAT_PLAYING) {
        *frm = NULL;
        return 0;
    }
    ecode = SFBUF_VfrmGetRead(sfd, sfd->trn[SFTRN_VO].ibuf, frm);
    if (ecode != 0) {
        return ecode;
    }
    if (SFTIM_IsGetFrmTime(sfd, *frm) == 0) {
        *frm = NULL;
        return 0;
    }
    return 0;
}

static Sint32 SFVOM_AddRead(SFD sfd, void *frm)
{
    return SFBUF_VfrmAddRead(sfd, sfd->trn[SFTRN_VO].ibuf, frm);
}

static Sint32 SFVOM_Seek(void)
{
    return 0;
}
