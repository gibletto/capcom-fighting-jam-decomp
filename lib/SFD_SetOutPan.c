/* CRI SFD's automatic audio output: the audio decoder's transfer plays the sound itself, so this transfer passes
   the controls on to it and follows its buffer's flags. */
#include "cri_sfd.h"
#include "stddef.h"

static Sint32 SFAOAP_Init(void);
static Sint32 SFAOAP_Finish(void);
static Sint32 SFAOAP_ExecServer(SFD sfd);
static Sint32 sfaoap_OutputServer(SFD sfd);
static void sfaoap_ChkPrepFlg(SFD sfd);
static void sfaoap_ChkTermFlg(SFD sfd);
static Sint32 SFAOAP_Create(SFD sfd);
static void sfaoap_InitInf(SFAOAP_OBJ *ao);
static Sint32 SFAOAP_Destroy(void);
static Sint32 SFAOAP_Standby(SFD sfd);
static Sint32 SFAOAP_Start(SFD sfd);
static Sint32 SFAOAP_Stop(SFD sfd);
static Sint32 SFAOAP_Pause(SFD sfd, Sint32 sw);
static Sint32 SFAOAP_GetWrite(SFD sfd);
static Sint32 SFAOAP_AddWrite(SFD sfd);
static Sint32 SFAOAP_GetRead(SFD sfd);
static Sint32 SFAOAP_AddRead(SFD sfd);
static Sint32 SFAOAP_Seek(void);

const SFTRN_FN SFD_tr_ao_auto_p[SFTRN_FN_NUM] = {
    SFAOAP_Init,  SFAOAP_Finish,   SFAOAP_ExecServer, SFAOAP_Create,  SFAOAP_Destroy, SFAOAP_Standby, SFAOAP_Start,
    SFAOAP_Stop,  SFAOAP_Pause,    SFAOAP_GetWrite,   SFAOAP_AddWrite, SFAOAP_GetRead, SFAOAP_AddRead, SFAOAP_Seek,
};

void SFD_SetOutPan(SFD sfd, Sint32 ch, Sint32 pan)
{
    SFAOAP_OBJ *ao;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_SETOUTPAN);
        return;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return;
    }
    ao = sfd->trn[SFTRN_AO].work.adr;
    ao->setoutpan(sfd, ch, pan);
}

Sint32 SFD_GetOutPan(SFD sfd, Sint32 ch)
{
    SFAOAP_OBJ *ao;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_GETOUTPAN);
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    ao = sfd->trn[SFTRN_AO].work.adr;
    return ao->getoutpan(sfd, ch);
}

void SFD_SetOutVol(SFD sfd, Sint32 vol)
{
    SFAOAP_OBJ *ao;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_SETOUTVOL);
        return;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return;
    }
    ao = sfd->trn[SFTRN_AO].work.adr;
    ao->setoutvol(sfd, vol);
}

Sint32 SFD_GetOutVol(SFD sfd)
{
    SFAOAP_OBJ *ao;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, SFD_ERR_GETOUTVOL);
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    ao = sfd->trn[SFTRN_AO].work.adr;
    return ao->getoutvol(sfd);
}

void SFAOAP_SetSpeed(SFD sfd, Sint32 speed)
{
    SFAOAP_OBJ *ao;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return;
    }
    ao = sfd->trn[SFTRN_AO].work.adr;
    if (ao->setspeed != NULL) {
        ao->setspeed(sfd, speed);
    }
}

static Sint32 SFAOAP_Init(void)
{
    return 0;
}

static Sint32 SFAOAP_Finish(void)
{
    return 0;
}

static Sint32 SFAOAP_ExecServer(SFD sfd)
{
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    return sfaoap_OutputServer(sfd);
}

static Sint32 sfaoap_OutputServer(SFD sfd)
{
    sfaoap_ChkPrepFlg(sfd);
    sfaoap_ChkTermFlg(sfd);
    return 0;
}

/* ready, and ended, when its buffer is */
static void sfaoap_ChkPrepFlg(SFD sfd)
{
    if (SFTRN_GetPrepFlg(sfd, SFTRN_AO) != 1 && SFBUF_GetPrepFlg(sfd, sfd->trn[SFTRN_AO].ibuf) == 1) {
        SFTRN_SetPrepFlg(sfd, SFTRN_AO, 1);
    }
}

static void sfaoap_ChkTermFlg(SFD sfd)
{
    if (SFTRN_GetTermFlg(sfd, SFTRN_AO) != 1 && SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_AO].ibuf) == 1) {
        SFTRN_SetTermFlg(sfd, SFTRN_AO, 1);
    }
}

static Sint32 SFAOAP_Create(SFD sfd)
{
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    sfd->trn[SFTRN_AO].work.adr = &sfd->ao;
    sfaoap_InitInf(&sfd->ao);
    return 0;
}

static void sfaoap_InitInf(SFAOAP_OBJ *ao)
{
}

static Sint32 SFAOAP_Destroy(void)
{
    return 0;
}

/* the audio decoder's transfer does the work */
static Sint32 SFAOAP_Standby(SFD sfd)
{
    Sint32 ecode;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    ecode = SFTRN_CallTrtTrif(sfd, SFTRN_AD, SFTRN_FN_STANDBY, 0, 0);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

static Sint32 SFAOAP_Start(SFD sfd)
{
    Sint32 ecode;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    ecode = SFTRN_CallTrtTrif(sfd, SFTRN_AD, SFTRN_FN_START, 0, 0);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

static Sint32 SFAOAP_Stop(SFD sfd)
{
    Sint32 ecode;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    ecode = SFTRN_CallTrtTrif(sfd, SFTRN_AD, SFTRN_FN_STOP, 0, 0);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

static Sint32 SFAOAP_Pause(SFD sfd, Sint32 sw)
{
    Sint32 ecode;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    ecode = SFTRN_CallTrtTrif(sfd, SFTRN_AD, SFTRN_FN_PAUSE, sw, 0);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

static Sint32 SFAOAP_GetWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_AO_NORW);
}

static Sint32 SFAOAP_AddWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_AO_NORW);
}

static Sint32 SFAOAP_GetRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_AO_NORW);
}

static Sint32 SFAOAP_AddRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_AO_NORW);
}

static Sint32 SFAOAP_Seek(void)
{
    return 0;
}
