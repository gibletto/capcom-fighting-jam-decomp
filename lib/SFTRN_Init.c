/* CRI SFD's transfers: the library calls each transfer's setup, and a handle's transfers are linked through its
   buffers by which ones the stream needs, from the input to the outputs. */
#include "cri_sfd.h"
#include "stddef.h"

static Sint32 sftrn_CallTrEntry(const SFTRN_ENTRY *trentry, Sint32 id);
static void sftrn_InitTrData(SFTRN_OBJ *trn, void *trif);
static Sint32 sftrn_BuildAll(SFD sfd, void **trsetup);
static void sftrn_BuildSystem(SFD sfd, void **trsetup);
static void sftrn_BuildVideo(SFD sfd, void **trsetup);
static void sftrn_BuildAudio(SFD sfd, void **trsetup);
static void sftrn_BuildUsr(SFD sfd, void **trsetup);
static void sftrn_ConnTrnBuf0(SFD sfd, Sint32 trno, Sint32 bufno);
static void sftrn_ConnTrnBufV(SFD sfd, Sint32 trno, Sint32 bufno);
static void sftrn_ConnTrnBufA(SFD sfd, Sint32 trno, Sint32 bufno);
static void sftrn_ConnTrnBufU(SFD sfd, Sint32 trno, Sint32 bufno);
static void sftrn_ConnTrnBuf(SFD sfd, Sint32 trno, Sint32 obuf, Sint32 bufno);
static void sftrn_ConnBufTrn(SFD sfd, Sint32 bufno, Sint32 trno);

Sint32 SFTRN_Init(SFTRN_ENTRY *trn, const SFTRN_ENTRY *trentry)
{
    *trn = *trentry;
    return sftrn_CallTrEntry(trentry, SFTRN_FN_INIT);
}

Sint32 SFTRN_Finish(SFTRN_ENTRY *trn)
{
    return sftrn_CallTrEntry(trn, SFTRN_FN_FINISH);
}

/* calls one routine of each transfer in turn, up to the first that fails */
static Sint32 sftrn_CallTrEntry(const SFTRN_ENTRY *trentry, Sint32 id)
{
    Sint32 ecode;
    Sint32 i;

    ecode = 0;
    for (i = 0; i < SFTRN_ENTRY_NUM; i++) {
        if (trentry->trif[i] == NULL) {
            break;
        }
        ecode = trentry->trif[i][id](NULL, 0, 0, 0);
        if (ecode != 0) {
            break;
        }
    }
    return ecode;
}

Sint32 SFTRN_InitHn(SFD sfd, SFTRN_OBJ *trn, SFD_CREPRM *cprm, Sint32 unused)
{
    Sint32 *trsetup;
    Sint32 i;

    trsetup = cprm->trsetup;
    for (i = 0; i < SFTRN_NUM; i++, trn++) {
        trn->work.adr = NULL;
        sftrn_InitTrData(trn, (void *)trsetup[i]);
    }
    if (sftrn_BuildAll(sfd, (void **)trsetup) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_BUILD);
    }
    return 0;
}

static void sftrn_InitTrData(SFTRN_OBJ *trn, void *trif)
{
    Sint32 i;

    trn->term_flg = 0;
    trn->prep_flg = 0;
    trn->trif = trif;
    trn->ibuf = SFBUF_NUM;
    for (i = 0; i < SFTRN_OBUF_NUM; i++) {
        trn->obuf[i] = SFBUF_NUM;
    }
    trn->rtot = -1;
}

/* the input feeds the system decoder if there is one, else the one decoder there is */
static Sint32 sftrn_BuildAll(SFD sfd, void **trsetup)
{
    if (trsetup[SFTRN_SD] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFTRN_IN, SFBUF_SYS);
        sftrn_BuildSystem(sfd, trsetup);
    } else if (trsetup[SFTRN_VD] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFTRN_IN, SFBUF_VSTM);
        sftrn_BuildVideo(sfd, trsetup);
        SFSET_SetCond(sfd, SFD_COND_AUDIO, 0);
        sfd->cond2[SFD_COND_AUDIO] = 0;
    } else if (trsetup[SFTRN_AD] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFTRN_IN, SFBUF_ASTM);
        sftrn_BuildAudio(sfd, trsetup);
        SFSET_SetCond(sfd, SFD_COND_VIDEO, 0);
        sfd->cond2[SFD_COND_VIDEO] = 0;
    } else if (trsetup[SFTRN_UO] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFTRN_IN, SFBUF_USR);
        sftrn_BuildUsr(sfd, trsetup);
        SFSET_SetCond(sfd, SFD_COND_AUDIO, 0);
        SFSET_SetCond(sfd, SFD_COND_VIDEO, 0);
        sfd->cond2[SFD_COND_AUDIO] = 0;
        sfd->cond2[SFD_COND_VIDEO] = 0;
    } else {
        return -1;
    }
    return 0;
}

static void sftrn_BuildSystem(SFD sfd, void **trsetup)
{
    sftrn_ConnBufTrn(sfd, SFBUF_SYS, SFTRN_SD);
    if (trsetup[SFTRN_VD] != NULL) {
        sftrn_ConnTrnBufV(sfd, SFTRN_SD, SFBUF_VSTM);
        sftrn_BuildVideo(sfd, trsetup);
    } else {
        SFSET_SetCond(sfd, SFD_COND_VIDEO, 0);
        sfd->cond2[SFD_COND_VIDEO] = 0;
    }
    if (trsetup[SFTRN_AD] != NULL) {
        sftrn_ConnTrnBufA(sfd, SFTRN_SD, SFBUF_ASTM);
        sftrn_BuildAudio(sfd, trsetup);
    } else {
        SFSET_SetCond(sfd, SFD_COND_AUDIO, 0);
        sfd->cond2[SFD_COND_AUDIO] = 0;
    }
    if (trsetup[SFTRN_UO] != NULL) {
        sftrn_ConnTrnBufU(sfd, SFTRN_SD, SFBUF_USR);
        sftrn_BuildUsr(sfd, trsetup);
    }
}

static void sftrn_BuildVideo(SFD sfd, void **trsetup)
{
    sftrn_ConnBufTrn(sfd, SFBUF_VSTM, SFTRN_VD);
    sftrn_ConnTrnBuf0(sfd, SFTRN_VD, SFBUF_VFRM);
    if (trsetup[SFTRN_VD2] != NULL) {
        sftrn_ConnBufTrn(sfd, SFBUF_VFRM, SFTRN_VD2);
        sftrn_ConnTrnBuf0(sfd, SFTRN_VD2, SFBUF_VFRM2);
        sftrn_ConnBufTrn(sfd, SFBUF_VFRM2, SFTRN_VO);
    } else {
        sftrn_ConnBufTrn(sfd, SFBUF_VFRM, SFTRN_VO);
    }
}

static void sftrn_BuildAudio(SFD sfd, void **trsetup)
{
    sftrn_ConnBufTrn(sfd, SFBUF_ASTM, SFTRN_AD);
    sftrn_ConnTrnBuf0(sfd, SFTRN_AD, SFBUF_APCM);
    if (trsetup[SFTRN_AD2] != NULL) {
        sftrn_ConnBufTrn(sfd, SFBUF_APCM, SFTRN_AD2);
        sftrn_ConnTrnBuf0(sfd, SFTRN_AD2, SFBUF_APCM2);
        sftrn_ConnBufTrn(sfd, SFBUF_APCM2, SFTRN_AO);
    } else {
        sftrn_ConnBufTrn(sfd, SFBUF_APCM, SFTRN_AO);
    }
}

static void sftrn_BuildUsr(SFD sfd, void **trsetup)
{
    sftrn_ConnBufTrn(sfd, SFBUF_USR, SFTRN_UO);
}

static void sftrn_ConnTrnBuf0(SFD sfd, Sint32 trno, Sint32 bufno)
{
    sftrn_ConnTrnBuf(sfd, trno, SFTRN_OBUF_V, bufno);
}

static void sftrn_ConnTrnBufV(SFD sfd, Sint32 trno, Sint32 bufno)
{
    sftrn_ConnTrnBuf(sfd, trno, SFTRN_OBUF_V, bufno);
}

static void sftrn_ConnTrnBufA(SFD sfd, Sint32 trno, Sint32 bufno)
{
    sftrn_ConnTrnBuf(sfd, trno, SFTRN_OBUF_A, bufno);
}

static void sftrn_ConnTrnBufU(SFD sfd, Sint32 trno, Sint32 bufno)
{
    sftrn_ConnTrnBuf(sfd, trno, SFTRN_OBUF_U, bufno);
}

static void sftrn_ConnTrnBuf(SFD sfd, Sint32 trno, Sint32 obuf, Sint32 bufno)
{
    SFTRN_OBJ *trn;
    SFBUF_OBJ *buf;

    trn = &sfd->trn[trno];
    trn->obuf[obuf] = bufno;
    buf = &sfd->buf[bufno];
    buf->wtrn = trno;
}

static void sftrn_ConnBufTrn(SFD sfd, Sint32 bufno, Sint32 trno)
{
    SFTRN_OBJ *trn;
    SFBUF_OBJ *buf;

    trn = &sfd->trn[trno];
    buf = &sfd->buf[bufno];
    trn->ibuf = bufno;
    buf->rtrn = trno;
}

/* calls one routine of each of a handle's transfers, up to the first that fails */
Sint32 SFTRN_CallTrSetup(SFD sfd, Sint32 id)
{
    SFTRN_OBJ *trn;
    Sint32 ecode;
    Sint32 i;

    trn = sfd->trn;
    ecode = 0;
    for (i = 0; i < SFTRN_NUM; i++, trn++) {
        if (trn->trif != NULL) {
            ecode = trn->trif[id](sfd, 0, 0, 0);
            if (ecode != 0) {
                break;
            }
        }
    }
    return ecode;
}

/* calls one routine of one transfer, if the handle has it */
Sint32 SFTRN_CallTrtTrif(SFD sfd, Sint32 trno, Sint32 id, Sint32 arg1, Sint32 arg2)
{
    SFTRN_OBJ *trn;

    trn = &sfd->trn[trno];
    if (trn->trif == NULL) {
        return 0;
    }
    return trn->trif[id](sfd, arg1, arg2, 0);
}

void SFTRN_SetPrepFlg(SFD sfd, Sint32 trno, Sint32 flg)
{
    SFTRN_OBJ *trn = &sfd->trn[trno];

    trn->prep_flg = flg;
}

Sint32 SFTRN_GetPrepFlg(SFD sfd, Sint32 trno)
{
    SFTRN_OBJ *trn = &sfd->trn[trno];

    return trn->prep_flg;
}

void SFTRN_SetTermFlg(SFD sfd, Sint32 trno, Sint32 flg)
{
    SFTRN_OBJ *trn = &sfd->trn[trno];

    trn->term_flg = flg;
}

Sint32 SFTRN_GetTermFlg(SFD sfd, Sint32 trno)
{
    SFTRN_OBJ *trn = &sfd->trn[trno];

    return trn->term_flg;
}

Sint32 SFTRN_IsSetup(SFD sfd, Sint32 trno)
{
    SFTRN_OBJ *trn = &sfd->trn[trno];

    return trn->trif != NULL;
}
