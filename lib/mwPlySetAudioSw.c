/* CRI MWSFD: a handle's settings and the counts and handles under it, most passed on to SFD. */
#include "cri_mwsfd.h"
#include "cri_lsc.h"
#include "cri_mpv.h"
#include "stddef.h"

#define MWSFD_SCT_SIZE 2048 /* a sector's bytes */

void mwPlySetAudioSw(MWPLY mwply, Sint32 sw)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122617 mwPlySetAudioSw: handle is invalid.");
        return;
    }
    SFD_SetCond(mwply->sfd, SFD_COND_AUDIO, sw);
}

SFD mwPlyGetSfdHn(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122640: mwPlyGetSfdHn: handle is invalid.");
        return NULL;
    }
    return mwply->sfd;
}

ADXT mwPlyGetAdxtHn(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122639: mwPlyGetAdxtHn: handle is invalid.");
        return NULL;
    }
    return MWSFD_GetAdxtHn(mwply);
}

/* the frames skipped by the decoder or dropped from the display */
Sint32 mwPlyGetNumDropFrm(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E202232: mwPlyGetNumDropFrm: handle is invalid.");
        return 0;
    }
    return mwPlyGetNumSkipDec(mwply) + mwPlyGetNumSkipDisp(mwply);
}

/* the pictures the decoder skipped, the empty B pictures aside */
Sint32 mwPlyGetNumSkipDec(MWPLY mwply)
{
    SFD_PLYINF plyinf;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122619: mwPlyGetNumSkipDec: handle is invalid.");
        return 0;
    }
    SFD_GetPlyInf(mwPlyGetSfdHn(mwply), &plyinf);
    return plyinf.nskip - plyinf.nemptyb;
}

void mwPlySetBpicSkip(MWPLY mwply, Sint32 sw)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122628: mwPlySetBpicSkip: handle is invalid.");
        return;
    }
    SFD_SetCond(mwply->sfd, SFD_COND_DEC_B, sw != 1);
}

void mwPlySetAudioCh(MWPLY mwply, Sint32 ch)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122616 mwPlySetAudioCh: handle is invalid.");
        return;
    }
    if (SFD_SetAudioCh(mwply->sfd, ch) != 0) {
        MWSFSVM_Error("E10911A mwPlySetAudioCh: Invalid ch no.");
        return;
    }
}

Sint32 mwPlyGetNumAudioCh(MWPLY mwply)
{
    SFD_MVINF mvinf;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2080801 mwPlyGetNumAudioCh: handle is invalid.");
        return -1;
    }
    MWSFD_GetMvInf(mwply, &mvinf);
    return mvinf.naud;
}

void mwPlySetVideoCh(MWPLY mwply, Sint32 ch)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2080601 mwPlySetVideoCh: handle is invalid.");
        return;
    }
    if (SFD_SetVideoCh(mwply->sfd, ch) != 0) {
        MWSFSVM_Error("E2080602 mwPlySetVideoCh: Invalid ch no.");
        return;
    }
}

Sint32 mwPlyGetNumVideoCh(MWPLY mwply)
{
    SFD_MVINF mvinf;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2080802 mwPlyGetNumVideoCh: handle is invalid.");
        return -1;
    }
    MWSFD_GetMvInf(mwply, &mvinf);
    return mvinf.nvid;
}

Sint32 MWSFD_GetPlyInf(MWPLY mwply, SFD_PLYINF *plyinf)
{
    return SFD_GetPlyInf(mwply->sfd, plyinf);
}

Sint32 MWSFD_GetMvInf(MWPLY mwply, SFD_MVINF *mvinf)
{
    return SFD_GetMvInf(mwply->sfd, mvinf);
}

/* with mwply NULL, the library's condition */
void MWSFD_SetCond(MWPLY mwply, Sint32 id, Sint32 val)
{
    SFD sfd;

    sfd = NULL;
    if (mwply != NULL) {
        sfd = mwply->sfd;
    }
    SFD_SetCond(sfd, id, val);
}

void MWSFD_GetCond(MWPLY mwply, Sint32 id, Sint32 *val)
{
    SFD sfd;

    sfd = NULL;
    if (mwply != NULL) {
        sfd = mwply->sfd;
    }
    SFD_GetCond(sfd, id, val);
}

ADXSTM MWSFD_GetStmHn(MWPLY mwply)
{
    return mwply->stm;
}

Sint32 MWSFD_GetInputSjBufSize(MWPLY mwply)
{
    return mwply->rbf_bsize;
}

/* the stream reads again once its ring holds fewer than min bytes, up to max */
void MWSFD_SetFlowLimit(MWPLY mwply, Sint32 min, Sint32 max)
{
    MWSTM_SetFlowLimit(mwply->stm, min, max);
    MWSFLSC_SetFlowLimit(mwply, min);
}

Sint32 MWSFD_GetFlowLimit(MWPLY mwply, Sint32 *min, Sint32 *max)
{
    return MWSTM_GetFlowLimit(mwply->stm, min, max);
}

Sint32 MWSFD_SetRdSct(MWPLY mwply, Sint32 nsct)
{
    return MWSTM_SetRdSct(mwply->stm, nsct);
}

Sint32 MWSFD_SetTrSct(MWPLY mwply, Sint32 nsct)
{
    return MWSTM_SetTrSct(mwply->stm, nsct);
}

void MWSFD_AdjustGetFrmTiming(MWPLY mwply, Sint32 nvsync)
{
    SFD_SetCond(mwply->sfd, SFD_COND_GETFRM_LEAD, nvsync);
}

Sint32 MWSFD_IsEnableHndl(MWPLY mwply)
{
    if (mwply == NULL) {
        return 0;
    }
    return mwply->used;
}

LSC MWSFD_GetLscHn(MWPLY mwply)
{
    return mwply->lsc;
}

ADXT MWSFD_GetAdxtHn(MWPLY mwply)
{
    return mwply->adxt;
}

SFX MWSFD_GetSfxHn(MWPLY mwply)
{
    return mwply->sfx;
}

/* the play ends after sec seconds */
void mwPlySetLimitTime(MWPLY mwply, Sint32 sec)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122625: mwPlySetLimitTime: handle is invalid.");
        return;
    }
    MWSFD_SetCond(mwply, SFD_COND_AUTOSTOP_TIME, sec * 1000);
}

/* while playing, SFD's state decides */
MwsfdStat mwSfdGetStat(MWPLY mwply)
{
    Sint32 sfdstat;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_INVALIDHN);
        MWSFSVM_Error("W2004 mwSfdGetStat: handle is invalid");
        return MWSFD_STAT_STOP;
    }
    if (mwply->stat == MWSFD_STAT_PLAYING) {
        sfdstat = SFD_GetHnStat(mwply->sfd);
        if (sfdstat == SFD_STAT_PLAYING || sfdstat == SFD_STAT_PLAYEND) {
            return MWSFD_STAT_PLAYING;
        }
        if (sfdstat < 0) {
            return MWSFD_STAT_ERROR;
        }
        return MWSFD_STAT_PREP;
    }
    return mwply->stat;
}

/* on, the frames keep time with the audio where the stream has it */
void mwPlySetAsync(MWPLY mwply, Sint32 sw)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (sw == 0) {
        SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_NONE);
    } else if (mwply->cprm.ftype == MWSFD_FTYPE_SFD) {
        SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_AUDIO);
    } else {
        SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_VSYNC);
    }
}

void mwPlySetSyncMode(MWPLY mwply, Sint32 mode)
{
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122626: mwPlySetSyncMode: handle is invalid.");
        return;
    }
    sfd = mwply->sfd;
    if (mode == MWSFD_SYNCMODE_NONE) {
        SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_NONE);
        return;
    }
    if (mode == MWSFD_SYNCMODE_VSYNC) {
        SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_VSYNC);
        return;
    }
    if (mode == MWSFD_SYNCMODE_AUDIO) {
        if (mwply->cprm.ftype == MWSFD_FTYPE_SFD) {
            SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_AUDIO);
        } else {
            SFD_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_VSYNC);
        }
        return;
    }
}

Sint32 mwPlyGetSyncMode(MWPLY mwply)
{
    Sint32 tmode;
    Sint32 mode;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E2010802: mwPlyGetSyncMode: handle is invalid.");
        return -1;
    }
    SFD_GetCond(mwply->sfd, SFD_COND_TMODE, &tmode);
    switch (tmode) {
    case SFTIM_TMODE_NONE:
        mode = MWSFD_SYNCMODE_NONE;
        break;
    case SFTIM_TMODE_VSYNC:
        mode = MWSFD_SYNCMODE_VSYNC;
        break;
    case SFTIM_TMODE_AUDIO:
        mode = MWSFD_SYNCMODE_AUDIO;
        break;
    default:
        MWSFSVM_Error("E2010803: mwPlyGetSyncMode: mode is invalid.");
        mode = -1;
        break;
    }
    return mode;
}

/* the decoded frames waiting to be taken */
Sint32 mwPlyGetNumDecPool(MWPLY mwply)
{
    Sint32 nfrm;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122621: mwPlyGetNumDecPool: handle is invalid.");
        return 0;
    }
    if (SFD_GetNumFrm(mwply->sfd, &nfrm) != 0) {
        MWSFSVM_Error("E1121601 mwPlyGetNumDecPool");
    }
    return nfrm;
}

Sint32 mwPlyGetNumTotalDec(MWPLY mwply)
{
    SFD_PLYINF plyinf;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122620: mwPlyGetNumTotalDec: handle is invalid.");
        return 0;
    }
    MWSFD_GetPlyInf(mwply, &plyinf);
    return plyinf.nvfrm;
}

/* the free bytes in the input buffer */
Sint32 mwPlyGetNumIbufRoom(MWPLY mwply)
{
    SFBUF_RINGCK rck;

    SFD_GetWritePtr(mwply->sfd, &rck);
    return rck.ck[0].len + rck.ck[1].len;
}

/* 0 in 1 when there is no time yet */
void mwSfdGetTime(MWPLY mwply, Sint32 *time, Sint32 *tunit)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122603 mwSfdGetTime; handle is invalid.");
        *time = 0;
        *tunit = 1;
        return;
    }
    if (SFD_GetTime(mwply->sfd, time, tunit) != 0) {
        MWSFLIB_SetErrCode(MWSFD_ERR_SFD_GETTIME);
        MWSFSVM_Error("E2006 mwSfdGetTime; can't get time");
        *time = 0;
        *tunit = 1;
    }
    if (*time < 0) {
        *time = 0;
        *tunit = 1;
    }
}

void mwPlySetFastHalfpel(MWPLY mwply, Sint32 sw)
{
    SFD_SetMpvCond(mwply->sfd, MPV_COND_FASTHALFPEL, sw);
}

void mwPlySetAdjustY16(MWPLY mwply, Sint32 sw)
{
    SFD_SetMpvCond(mwply->sfd, MPV_COND_Y16, sw);
}

void mwSfdSetOutVol(MWPLY mwply, Sint32 vol)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122605 mwSfdSetOutVol: handle is invalid.");
        return;
    }
    MWSFRNA_SetOutVol(mwply, vol);
}

Sint32 mwSfdGetOutVol(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122606 mwSfdGetOutVol: handle is invalid.");
        return 0;
    }
    return MWSFRNA_GetOutVol(mwply);
}

void mwSfdSetOutPan(MWPLY mwply, Sint32 ch, Sint32 pan)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122607 mwSfdSetOutPan: handle is invalid.");
        return;
    }
    MWSFRNA_SetOutPan(mwply, ch, pan);
}

Sint32 mwSfdGetOutPan(MWPLY mwply, Sint32 ch)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122608 mwSfdGetOutPan: handle is invalid.");
        return 0;
    }
    return MWSFRNA_GetOutPan(mwply, ch);
}

void mwPlySetIpicOnly(MWPLY mwply, Sint32 sw)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (sw == 1) {
        SFD_SetMpvCond(sfd, MPV_COND_IPIC_ONLY, 1);
    } else {
        SFD_SetMpvCond(sfd, MPV_COND_IPIC_ONLY, 0);
    }
}

void mwPlySetNeverSkip(MWPLY mwply, Sint32 sw)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (sw == 1) {
        SFD_SetCond(sfd, SFD_COND_NOSKIP, 1);
    } else {
        SFD_SetCond(sfd, SFD_COND_NOSKIP, 0);
    }
}

/* func is called on each picture decoded (sfd is read before mwply is checked) */
void mwPlyEntryDecExecCb(MWPLY mwply, SFPLY_PICFN func)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (mwply != NULL) {
        SFD_SetCond(sfd, SFD_COND_DECPICFN, (Sint32)func);
    }
}

/* and on each one skipped */
void mwPlyEntryDecSkipCb(MWPLY mwply, SFPLY_PICFN func)
{
    SFD sfd;

    sfd = mwply->sfd;
    if (mwply != NULL) {
        SFD_SetCond(sfd, SFD_COND_SKIPPICFN, (Sint32)func);
    }
}

Sint32 mwPlyGetNumSkipEmptyB(MWPLY mwply)
{
    SFD_PLYINF plyinf;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122623: mwPlyGetNumSkipEmptyB: handle is invalid.");
        return 0;
    }
    MWSFD_GetPlyInf(mwply, &plyinf);
    return plyinf.nemptyb;
}

void mwPlySetEmptyBpicSkip(MWPLY mwply, Sint32 sw)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122627: mwPlySetEmptyBpicSkip: handle is invalid.");
        return;
    }
    SFD_SetCond(mwPlyGetSfdHn(mwply), SFD_COND_EMPTYB_DEC, sw != 1);
}

/* the file stream's ring */
SJ mwPlyGetInputSj(MWPLY mwply)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E1122624: mwPlyGetInputSj: handle is invalid.");
        return NULL;
    }
    return mwply->sjrbf;
}

void mwPlyGetPlyInf(MWPLY mwply, MwsfdPlyInf *plyinf)
{
    SFD_PLYINF sfdinf;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E202191: mwPlyGetPlyInf: handle is invalid.");
        return;
    }
    SFD_GetPlyInf(mwPlyGetSfdHn(mwply), &sfdinf);
    plyinf->ndrop = mwPlyGetNumDropFrm(mwply);
    plyinf->nskip_dec = mwPlyGetNumSkipDec(mwply);
    plyinf->nskip_disp = mwPlyGetNumSkipDisp(mwply);
    plyinf->nskip_emptyb = mwPlyGetNumSkipEmptyB(mwply);
    plyinf->nbpa = sfdinf.nbpa;
}

/* the stream reads again once its ring holds less than sec seconds at the most bits a second */
void mwPlySetReloadTime(MWPLY mwply, Float32 sec)
{
    Sint32 bsize;
    Sint32 min;

    bsize = mwply->rbf_bsize;
    min = (Sint32)((Float32)(mwply->cprm.max_bps / 8 / MWSFD_SCT_SIZE * MWSFD_SCT_SIZE) * sec);
    if (min > bsize) {
        min = bsize;
    }
    MWSFD_SetFlowLimit(mwply, min, bsize);
}

Sint32 mwPlyGetFsizeByte(MWPLY mwply)
{
    ADXSTM stm;
    Sint32 nbyte;

    stm = mwply->stm;
    if (stm == NULL) {
        return 0;
    }
    MWSTM_GetFsizeByte(stm, &nbyte);
    return nbyte;
}

/* the file stream is reading, or the seamless player's */
Sint32 mwPlyGetStatRead(MWPLY mwply)
{
    ADXSTM stm;
    LSC lsc;

    if (mwply == NULL) {
        return 0;
    }
    stm = mwply->stm;
    lsc = mwply->lsc;
    if (stm == NULL) {
        if (lsc != NULL) {
            stm = lsc->adxstm;
            if (stm != NULL) {
                return MWSTM_GetReadFlg(stm);
            }
        }
        return 0;
    }
    return MWSTM_GetReadFlg(stm);
}

/* speed in 1000ths of normal */
void mwPlySetSpeed(MWPLY mwply, Sint32 speed)
{
    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E302251: mwPlySetSpeed: handle is invalid.");
        return;
    }
    SFD_SetSpeed(mwPlyGetSfdHn(mwply), speed);
}

/* speed as a multiple of normal, rounded to 1000ths */
void mwPlySetFloatSpeed(MWPLY mwply, Float32 speed)
{
    SFD sfd;
    Float64 fspeed;
    Sint32 ispeed;

    if (MWSFD_IsEnableHndl(mwply) == 0) {
        MWSFSVM_Error("E211051: mwPlySetFloatSpeed: handle is invalid.");
        return;
    }
    sfd = mwPlyGetSfdHn(mwply);
    fspeed = speed * 1000.0f + 0.5;
    ispeed = (Sint32)fspeed;
    if (ispeed > fspeed) {
        ispeed--;
    }
    SFD_SetSpeed(sfd, ispeed);
}

void mwPlyAttachMpa(MWPLY mwply)
{
}

void mwPlyDetachMpa(MWPLY mwply)
{
}

void MWSFD_SetElementOutSjd(MWPLY mwply, Sint32 id, SJ sj, SFMPS_ELEMFN fn, void *obj)
{
    SFD_SetElementOutSj(mwply->sfd, id, sj, fn, obj);
}

/* UTY_InitTmr's channel for the audio's timer, -1 for none */
void mwPlySetTimerCh(Sint32 ch)
{
    if (ch < -1 || ch > 1) {
        MWSFSVM_Error("E309101 : Timer channel is only -1, 0, 1.");
        return;
    }
    SFD_SetCond(NULL, SFD_COND_TMR_CH, ch);
}

Sint32 mwPlyGetTimerCh(void)
{
    Sint32 ch;

    SFD_GetCond(NULL, SFD_COND_TMR_CH, &ch);
    return ch;
}
