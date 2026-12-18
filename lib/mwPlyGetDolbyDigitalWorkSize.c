/* CRI MWSST: a handle's second audio decoder (Dolby Digital), fed its own stream through a joint. The decoder
   itself is a table of calls MWSST_SetIfTbl attaches. */
#include "cri_mwsfd.h"
#include "cri_sfh.h"
#include "stddef.h"

/* the work areas of the decoders the library knows */
#define MWSST_ADX_WKSIZE 0x249E4
#define MWSST_ADX_BSIZE 0x6D60
#define MWSST_ADX_XSIZE 0x800
#define MWSST_AIX_WKSIZE 0x6952C
#define MWSST_AIX_BSIZE 0x13C68
#define MWSST_AIX_XSIZE 0x2000

MWSST_MNG mwsstmng = { NULL, 0 };

Sint32 mwPlyGetDolbyDigitalWorkSize(void)
{
    Sint32 wksize;
    Sint32 bsize;
    Sint32 xsize;

    return MWSST_CalcAdxWorkSize(&wksize, &bsize, &xsize);
}

Sint32 mwPlyGetAdxWorkSize(void)
{
    Sint32 wksize;
    Sint32 bsize;
    Sint32 xsize;

    return MWSST_CalcAdxWorkSize(&wksize, &bsize, &xsize);
}

Sint32 mwPlyGetAixWorkSize(void)
{
    Sint32 wksize;
    Sint32 bsize;
    Sint32 xsize;

    return MWSST_CalcAixWorkSize(&wksize, &bsize, &xsize);
}

Sint32 MWSST_CalcAdxWorkSize(Sint32 *wksize, Sint32 *bsize, Sint32 *xsize)
{
    *wksize = MWSST_ADX_WKSIZE;
    *bsize = MWSST_ADX_BSIZE;
    *xsize = MWSST_ADX_XSIZE;
    return *wksize + *bsize + *xsize;
}

Sint32 MWSST_CalcAixWorkSize(Sint32 *wksize, Sint32 *bsize, Sint32 *xsize)
{
    *wksize = MWSST_AIX_WKSIZE;
    *bsize = MWSST_AIX_BSIZE;
    *xsize = MWSST_AIX_XSIZE;
    return *wksize + *bsize + *xsize;
}

void mwPlySetDolbyDigitalCh(MWPLY mwply, Sint32 ch)
{
    MWSFD_SetSstCh(mwply, ch);
}

/* moves the joint from one audio stream to another */
void MWSFD_SetSstCh(MWPLY mwply, Sint32 ch)
{
    MWSST_OBJ *sst;
    SFD sfd;
    SJ sj;

    sst = &mwply->sst;
    sfd = mwply->sfd;
    sj = sst->sj;
    SFD_SetElementOutSj(sfd, SFH_STMID_AUD + sst->ch, NULL, NULL, NULL);
    SFD_SetElementOutSj(sfd, SFH_STMID_AUD + ch, sj, NULL, NULL);
    sst->ch = ch;
}

SJ mwPlyGetSstInputSj(MWPLY mwply)
{
    return mwply->sst.sj;
}

void *mwPlyGetSstCoreHn(MWPLY mwply)
{
    return mwply->sst.core;
}

/* the first player initializes the decoder */
void MWSST_Init(void)
{
    MWSST_MNG *mng;
    MWSST_IF *iftbl;

    mng = MWSST_GetMngPtr();
    iftbl = MWSST_GetIfTbl();
    if (iftbl == NULL) {
        return;
    }
    if (mng->init_cnt == 0) {
        if (iftbl->Init != NULL) {
            iftbl->Init();
        }
        mng->init_cnt++;
    }
}

/* the last player finishes it */
void MWSST_Finish(void)
{
    MWSST_MNG *mng;
    MWSST_IF *iftbl;

    mng = MWSST_GetMngPtr();
    iftbl = MWSST_GetIfTbl();
    if (iftbl == NULL) {
        return;
    }
    if (mng->init_cnt != 0) {
        mng->init_cnt--;
        if (mng->init_cnt == 0) {
            if (iftbl->Finish != NULL) {
                iftbl->Finish();
            }
        }
    }
}

Sint32 MWSST_CalcWorkSize(Sint32 *wksize, Sint32 *bsize, Sint32 *xsize)
{
    MWSST_IF *iftbl;
    Sint32 size;

    iftbl = MWSST_GetIfTbl();
    size = 0;
    if (iftbl != NULL && iftbl->CalcWorkSize != NULL) {
        size = iftbl->CalcWorkSize(wksize, bsize, xsize);
    }
    return size;
}

void *MWSST_CreateCoreHn(Sint8 *work, Sint32 wksize)
{
    MWSST_IF *iftbl;
    void *core;

    iftbl = MWSST_GetIfTbl();
    core = NULL;
    if (iftbl != NULL && iftbl->CreateCoreHn != NULL) {
        core = iftbl->CreateCoreHn(work, wksize);
    }
    return core;
}

void MWSST_DestroyCoreHn(void *core)
{
    MWSST_IF *iftbl;

    iftbl = MWSST_GetIfTbl();
    if (core != NULL && iftbl != NULL && iftbl->DestroyCoreHn != NULL) {
        iftbl->DestroyCoreHn(core);
    }
}

void MWSST_StartSj(MWSST_OBJ *sst)
{
    MWSST_IF *iftbl;
    void *core;
    SJ sj;

    if (MWSST_IsEnable(sst) != 1) {
        return;
    }
    iftbl = MWSST_GetIfTbl();
    core = sst->core;
    sj = sst->sj;
    if (iftbl != NULL && iftbl->StartSj != NULL) {
        iftbl->StartSj(core, sj);
    }
}

void MWSST_Stop(MWSST_OBJ *sst)
{
    MWSST_IF *iftbl;
    void *core;

    if (MWSST_IsEnable(sst) != 1) {
        return;
    }
    iftbl = MWSST_GetIfTbl();
    core = sst->core;
    if (iftbl != NULL && iftbl->Stop != NULL) {
        iftbl->Stop(core);
    }
}

Sint32 MWSST_GetStat(MWSST_OBJ *sst)
{
    MWSST_IF *iftbl;
    void *core;
    Sint32 stat;

    stat = 0;
    if (MWSST_IsEnable(sst) != 1) {
        return 0;
    }
    iftbl = MWSST_GetIfTbl();
    core = sst->core;
    if (iftbl != NULL && iftbl->GetStat != NULL) {
        stat = iftbl->GetStat(core);
    }
    return stat;
}

void MWSST_GetTime(MWSST_OBJ *sst, Sint32 *time, Sint32 *tunit)
{
    MWSST_IF *iftbl;
    void *core;

    if (MWSST_IsEnable(sst) != 1) {
        return;
    }
    iftbl = MWSST_GetIfTbl();
    core = sst->core;
    if (iftbl != NULL && iftbl->GetTime != NULL) {
        iftbl->GetTime(core, time, tunit);
    }
}

void MWSST_Pause(MWSST_OBJ *sst, Sint32 sw)
{
    MWSST_IF *iftbl;
    void *core;

    if (MWSST_IsEnable(sst) != 1) {
        return;
    }
    iftbl = MWSST_GetIfTbl();
    core = sst->core;
    if (iftbl != NULL && iftbl->Pause != NULL) {
        iftbl->Pause(core, sw);
    }
}

void MWSST_SetOutVol(MWSST_OBJ *sst, Sint32 vol)
{
    MWSST_IF *iftbl;
    void *core;

    if (MWSST_IsEnable(sst) != 1) {
        return;
    }
    iftbl = MWSST_GetIfTbl();
    core = sst->core;
    if (iftbl != NULL && iftbl->SetOutVol != NULL) {
        iftbl->SetOutVol(core, vol);
    }
}

Sint32 MWSST_GetOutVol(MWSST_OBJ *sst)
{
    MWSST_IF *iftbl;
    void *core;
    Sint32 vol;

    vol = 0;
    if (MWSST_IsEnable(sst) != 1) {
        return 0;
    }
    iftbl = MWSST_GetIfTbl();
    core = sst->core;
    if (iftbl != NULL && iftbl->GetOutVol != NULL) {
        vol = iftbl->GetOutVol(core);
    }
    return vol;
}

/* the decoder's work, then the joint's ring, in buf; SFD sends audio stream ch to the joint */
void *MWSST_Create(MWPLY mwply, Sint8 *buf, Sint32 bsize, Sint32 ch)
{
    MWSST_OBJ *sst;
    SFD sfd;
    Sint32 wksize;
    Sint32 sjsize;
    Sint32 xsize;
    void *core;
    SJ sj;

    sst = &mwply->sst;
    if (MWSST_GetIfTbl() == NULL) {
        return NULL;
    }
    MWSST_Init();
    sfd = mwply->sfd;
    sst->bsize = bsize;
    sst->buf = buf;
    sst->ch = ch;
    if (bsize < MWSST_CalcWorkSize(&wksize, &sjsize, &xsize)) {
        MWSFSVM_Error("E303111: MWSST_Create: worksize is short.");
        return NULL;
    }
    sj = SJRBF_Create(buf + wksize, sjsize, xsize);
    if (sj == NULL) {
        MWSFSVM_Error("E303112: MWSST_Create: can't create SJ.");
        return NULL;
    }
    sst->sj = sj;
    core = MWSST_CreateCoreHn(buf, wksize);
    if (core == NULL) {
        MWSFSVM_Error("E303112: MWSST_Create: can't create corehn.");
        return NULL;
    }
    sst->core = core;
    sst->used = 1;
    SFD_SetElementOutSj(sfd, SFH_STMID_AUD + ch, sj, NULL, NULL);
    return core;
}

/* stops the decoder and empties its joint for the next file */
void MWSST_Reset(MWPLY mwply)
{
    MWSST_OBJ *sst;
    SFD sfd;
    void *core;
    SJ sj;
    Sint32 ch;

    sst = &mwply->sst;
    sfd = mwply->sfd;
    MWSST_GetIfTbl();
    core = sst->core;
    sj = sst->sj;
    ch = sst->ch;
    if (MWSST_IsEnable(sst) != 1) {
        return;
    }
    if (core != NULL) {
        MWSST_Stop(core);
    }
    sj->vtbl->Reset(sj);
    SFD_SetElementOutSj(sfd, SFH_STMID_AUD + ch, sj, NULL, NULL);
}

void MWSST_Destroy(MWSST_OBJ *sst)
{
    void *core;
    SJ sj;

    if (MWSST_IsEnable(sst) != 1) {
        return;
    }
    MWSST_GetIfTbl();
    core = sst->core;
    sj = sst->sj;
    if (core == NULL) {
        return;
    }
    MWSFSVM_GotoIdleBorder();
    MWSST_Stop(core);
    sst->used = 0;
    MWSST_DestroyCoreHn(core);
    sj->vtbl->Destroy(sj);
    sst->core = NULL;
    MWSST_Finish();
}

MWSST_MNG *MWSST_GetMngPtr(void)
{
    return &mwsstmng;
}

MWSST_IF *MWSST_GetIfTbl(void)
{
    return mwsstmng.iftbl;
}

void MWSST_SetIfTbl(MWSST_IF *iftbl)
{
    mwsstmng.iftbl = iftbl;
}

/* a link with a decoder attached */
Sint32 MWSST_IsEnable(MWSST_OBJ *sst)
{
    if (MWSST_GetIfTbl() == NULL) {
        return 0;
    }
    if (sst->used != 1) {
        return 0;
    }
    return sst->core != NULL;
}
