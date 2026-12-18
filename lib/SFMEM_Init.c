/* CRI SFD's input from memory: the program writes the stream into the input transfer's buffer itself, so most of
   the transfer's routines have nothing to do, and it cannot be read from. */
#include "cri_sfd.h"

static Sint32 SFMEM_Init(void);
static Sint32 SFMEM_Finish(void);
static Sint32 SFMEM_ExecServer(SFD sfd);
static Sint32 SFMEM_Create(void);
static Sint32 SFMEM_Destroy(void);
static Sint32 SFMEM_Standby(void);
static Sint32 SFMEM_Start(void);
static Sint32 SFMEM_Stop(void);
static Sint32 SFMEM_Pause(void);
static Sint32 SFMEM_GetWrite(SFD sfd, void *ring);
static Sint32 SFMEM_AddWrite(SFD sfd, Sint32 nbyte, Sint32 unused);
static Sint32 SFMEM_GetRead(SFD sfd);
static Sint32 SFMEM_AddRead(SFD sfd);
static Sint32 SFMEM_Seek(void);

const SFTRN_FN SFD_tr_in_mem[SFTRN_FN_NUM] = {
    SFMEM_Init,    SFMEM_Finish,   SFMEM_ExecServer, SFMEM_Create, SFMEM_Destroy,  SFMEM_Standby, SFMEM_Start,
    SFMEM_Stop,    SFMEM_Pause,    SFMEM_GetWrite,   SFMEM_AddWrite, SFMEM_GetRead, SFMEM_AddRead, SFMEM_Seek,
};

static Sint32 SFMEM_Init(void)
{
    return 0;
}

static Sint32 SFMEM_Finish(void)
{
    return 0;
}

/* the stream is all there: its buffer is ready from the start */
static Sint32 SFMEM_ExecServer(SFD sfd)
{
    SFBUF_SetPrepFlg(sfd, sfd->trn[SFTRN_IN].obuf[0], 1);
    return 0;
}

static Sint32 SFMEM_Create(void)
{
    return 0;
}

static Sint32 SFMEM_Destroy(void)
{
    return 0;
}

static Sint32 SFMEM_Standby(void)
{
    return 0;
}

static Sint32 SFMEM_Start(void)
{
    return 0;
}

static Sint32 SFMEM_Stop(void)
{
    return 0;
}

static Sint32 SFMEM_Pause(void)
{
    return 0;
}

static Sint32 SFMEM_GetWrite(SFD sfd, void *ring)
{
    return SFBUF_RingGetWrite(sfd, sfd->trn[SFTRN_IN].obuf[0], ring);
}

static Sint32 SFMEM_AddWrite(SFD sfd, Sint32 nbyte, Sint32 unused)
{
    return SFBUF_RingAddWrite(sfd, sfd->trn[SFTRN_IN].obuf[0], nbyte, unused);
}

static Sint32 SFMEM_GetRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_NOREAD);
}

static Sint32 SFMEM_AddRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_NOREAD);
}

static Sint32 SFMEM_Seek(void)
{
    return 0;
}
