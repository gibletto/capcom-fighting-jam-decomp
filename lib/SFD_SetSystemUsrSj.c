/* CRI SFD's user data output: the decoders copy the stream's user data into the buffer's channels, and the
   transfer itself only follows the buffer's flags. */
#include "cri_sfd.h"
#include "stddef.h"

static Sint32 SFUO_Init(void);
static Sint32 SFUO_Finish(void);
static Sint32 SFUO_ExecServer(SFD sfd);
static void sfuo_ChkTermFlg(SFD sfd);
static Sint32 sfuo_IsTerm(SFD sfd);
static void sfuo_ChkPrepFlg(SFD sfd);
static Sint32 sfuo_IsPrepEnd(SFD sfd);
static Sint32 sfuo_OutputServer(SFD sfd);
static Sint32 SFUO_Create(SFD sfd);
static void sfuo_InitInf(SFD sfd, SFUO_OBJ *uo, Sint32 bufno);
static void sfuo_InitUoch(SFUO_CH *uoch);
static void sfuo_SetUoch(SFUO_CH *uoch, SJ sj, SFD_UOFN fn, SFD_SYSUOFN sysfn, void *sysobj);
static Sint32 SFUO_Destroy(void);
static Sint32 SFUO_Standby(void);
static Sint32 SFUO_Start(void);
static Sint32 SFUO_Stop(void);
static Sint32 SFUO_Pause(void);
static Sint32 SFUO_GetWrite(SFD sfd);
static Sint32 SFUO_AddWrite(SFD sfd);
static Sint32 SFUO_GetRead(SFD sfd);
static Sint32 SFUO_AddRead(SFD sfd);
static Sint32 SFUO_Seek(void);

const SFTRN_FN SFD_tr_uo[SFTRN_FN_NUM] = {
    SFUO_Init, SFUO_Finish, SFUO_ExecServer, SFUO_Create,   SFUO_Destroy,  SFUO_Standby,  SFUO_Start,
    SFUO_Stop, SFUO_Pause,  SFUO_GetWrite,   SFUO_AddWrite, SFUO_GetRead,  SFUO_AddRead,  SFUO_Seek,
};

Sint32 SFD_SetSystemUsrSj(SFD sfd, Sint32 ch, SJ sj, SFD_SYSUOFN fn, void *obj)
{
    SFTRN_OBJ *trn;
    SFUO_OBJ *uo;
    SFUO_CH *uoch;
    Sint32 bufno;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETSYSTEMUSRSJ);
    }
    trn = &sfd->trn[SFTRN_UO];
    bufno = trn->ibuf;
    uo = trn->work.adr;
    if (bufno == SFBUF_NUM) {
        return SFLIB_SetErr(sfd, SFD_ERR_UO_NOBUF);
    }
    uoch = &uo->ch[ch];
    sfuo_SetUoch(uoch, sj, NULL, fn, obj);
    SFBUF_SetUoch(sfd, bufno, ch, uoch);
    return 0;
}

Sint32 SFD_SetUsrSj(SFD sfd, Sint32 ch, SJ sj, SFD_UOFN fn)
{
    SFTRN_OBJ *trn;
    SFUO_OBJ *uo;
    SFUO_CH *uoch;
    Sint32 bufno;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETUSRSJ);
    }
    trn = &sfd->trn[SFTRN_UO];
    bufno = trn->ibuf;
    uo = trn->work.adr;
    if (bufno == SFBUF_NUM) {
        return SFLIB_SetErr(sfd, SFD_ERR_UO_NOBUF);
    }
    uoch = &uo->ch[ch];
    sfuo_SetUoch(uoch, sj, fn, NULL, NULL);
    SFBUF_SetUoch(sfd, bufno, ch, uoch);
    return 0;
}

static Sint32 SFUO_Init(void)
{
    return 0;
}

static Sint32 SFUO_Finish(void)
{
    return 0;
}

static Sint32 SFUO_ExecServer(SFD sfd)
{
    Sint32 ret;

    sfuo_ChkTermFlg(sfd);
    ret = sfuo_OutputServer(sfd);
    sfuo_ChkPrepFlg(sfd);
    return ret;
}

/* ends when its buffer has */
static void sfuo_ChkTermFlg(SFD sfd)
{
    if (SFTRN_GetTermFlg(sfd, SFTRN_UO) != 1 && SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_UO].ibuf) == 1
        && sfuo_IsTerm(sfd) != 0) {
        SFTRN_SetTermFlg(sfd, SFTRN_UO, 1);
    }
}

static Sint32 sfuo_IsTerm(SFD sfd)
{
    return 1;
}

/* ready when its buffer is */
static void sfuo_ChkPrepFlg(SFD sfd)
{
    if (SFTRN_GetPrepFlg(sfd, SFTRN_UO) != 1 && SFBUF_GetPrepFlg(sfd, sfd->trn[SFTRN_UO].ibuf) == 1
        && sfuo_IsPrepEnd(sfd) != 0) {
        SFTRN_SetPrepFlg(sfd, SFTRN_UO, 1);
    }
}

static Sint32 sfuo_IsPrepEnd(SFD sfd)
{
    return 1;
}

static Sint32 sfuo_OutputServer(SFD sfd)
{
    return 0;
}

static Sint32 SFUO_Create(SFD sfd)
{
    SFTRN_OBJ *trn;

    trn = &sfd->trn[SFTRN_UO];
    trn->work.adr = &sfd->uo;
    sfuo_InitInf(sfd, &sfd->uo, trn->ibuf);
    return 0;
}

/* the channels start with no joint */
static void sfuo_InitInf(SFD sfd, SFUO_OBJ *uo, Sint32 bufno)
{
    Sint32 i;

    uo->unused = 0;
    for (i = 0; i < SFUO_CH_NUM; i++) {
        sfuo_InitUoch(&uo->ch[i]);
        SFBUF_SetUoch(sfd, bufno, i, &uo->ch[i]);
    }
}

static void sfuo_InitUoch(SFUO_CH *uoch)
{
    sfuo_SetUoch(uoch, NULL, NULL, NULL, NULL);
}

static void sfuo_SetUoch(SFUO_CH *uoch, SJ sj, SFD_UOFN fn, SFD_SYSUOFN sysfn, void *sysobj)
{
    uoch->sj = sj;
    uoch->fn = fn;
    uoch->sysfn = sysfn;
    uoch->sysobj = sysobj;
}

static Sint32 SFUO_Destroy(void)
{
    return 0;
}

static Sint32 SFUO_Standby(void)
{
    return 0;
}

static Sint32 SFUO_Start(void)
{
    return 0;
}

static Sint32 SFUO_Stop(void)
{
    return 0;
}

static Sint32 SFUO_Pause(void)
{
    return 0;
}

static Sint32 SFUO_GetWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_UO_NORW);
}

static Sint32 SFUO_AddWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_UO_NORW);
}

static Sint32 SFUO_GetRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_UO_NORW);
}

static Sint32 SFUO_AddRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_UO_NORW);
}

static Sint32 SFUO_Seek(void)
{
    return 0;
}
