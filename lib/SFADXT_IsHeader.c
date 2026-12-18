/* CRI SFD's ADX audio decoder: ADXT plays the audio from a ring of its own, which this transfer fills from its input
   buffer, after skipping the silence and the ADX header before the audio and lining its start up with the video's. */
#include "cri_uty.h"
#include "cri_sfd.h"
#include "cri_mem.h"
#include "stddef.h"
#include "string.h"
#include "math.h"

#define SFADXT_HDR_SIZE 0x120 /* the ADX header SFD's streams have */
#define SFADXT_HDR_CRI 0x11A  /* where its "(c)CRI" is */
#define SFADXT_FRM_SIZE 18    /* an ADX frame: 32 samples of a channel */
#define SFADXT_FRM_SMPL 32
#define SFADXT_COPY_MAX 0x19000 /* the most copied to the ring at once */
#define SFADXT_MUXVER_ALIGNED 108 /* from this multiplexer version on, the audio packets start on frames */
#define SFADXT_ALIGN32(p) (((Uint32)(p) + 31) & ~31)

static void SFADXT_SetOutPan(SFD sfd, Sint32 ch, Sint32 pan);
static Sint32 SFADXT_GetOutPan(SFD sfd, Sint32 ch);
static void SFADXT_SetOutVol(SFD sfd, Sint32 vol);
static Sint32 SFADXT_GetOutVol(SFD sfd);
static void SFADXT_SetSpeed(SFD sfd, Sint32 speed);
static Sint32 SFADXT_Init(void);
static Sint32 SFADXT_Finish(void);
static void sfadxt_HeadDecCallBack(SFD sfd);
static Sint32 SFADXT_ExecServer(SFD sfd);
static Sint32 sfadxt_ExecServerSub(SFD sfd);
static Sint32 sfadxt_SupplyData(SFD sfd, Sint32 *nbyte);
static void sfadxt_GetFreeChunk(SJ sj, Sint32 nbyte, SJCK *ck);
static void sfadxt_PutDataChunk(SJ sj, Sint32 nbyte, SJCK *ck);
static void sfadxt_CopyData(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte);
static void sfadxt_AdjustSync(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte);
static Sint32 sfadxt_AdjDiscard(Sint8 *adr, Sint32 len, Sint32 *endcode);
static Sint32 sfadxt_InsertSilence(SFD sfd, Sint32 nch, Sint32 nsmpl);
static void sfadxt_ExcludeHdr(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte);
static Sint8 *sfadxt_SearchAlign(SFD sfd, Sint8 *adr, Sint32 len);
static void sfadxt_ExcludeSilence(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte);
static Sint32 sfadxt_GetNchSfreq(SFD sfd, Sint32 *nch, Sint32 *sfreq);
static void sfadxt_ChkPrepFlg(SFD sfd);
static Sint32 sfadxt_IsPrepEnd(SFD sfd);
static void sfadxt_ChkTermFlg(SFD sfd, Sint32 nbyte);
static Sint32 sfadxt_RingGetRead(SFD sfd, Sint8 **adr, Sint32 *len);
static Sint32 sfadxt_RingAddRead(SFD sfd, Sint32 nbyte);
static Sint32 sfadxt_GetTermSrc(SFD sfd);
static Sint32 sfadxt_GetTermDst(SFD sfd);
static void sfadxt_SetTermDst(SFD sfd, Sint32 flg);
static void sfadxt_SetAdxtHd(SFD sfd);
static Sint32 sfadxt_IsEndDecinfo(ADXT adxt);
static void sfadxt_SetSvrFreq(SFD sfd);
static Sint32 SFADXT_Create(SFD sfd);
static Sint32 sfadxt_InitInf(SFD sfd, SFADXT_OBJ *work);
static ADXT sfadxt_CreateEx(SFD_ADXTPARA *para);
static ADXT sfadxt_RestoreAdxtHn(void);
static void sfadxt_SetTimeFn(SFD sfd);
static Sint32 sfadxt_GetTime(SFD sfd, Sint32 *time, Sint32 *tunit);
static void sfadxt_GetTimeTst(SFTST_OBJ *tst, ADXT adxt, Sint32 *time, Sint32 *tunit);
static Sint32 SFADXT_Destroy(SFD sfd);
static Sint32 sfadxt_DestroySub(ADXT adxt);
static Sint32 sfadxt_SaveAdxtHn(ADXT adxt);
static Sint32 SFADXT_Standby(void);
static Sint32 SFADXT_Start(SFD sfd);
static Sint32 SFADXT_Stop(SFD sfd);
static Sint32 SFADXT_Pause(SFD sfd, Uint32 sw);
static void sfadxt_WaitStart(SFD sfd, Sint32 flg);
static void sfadxt_DoPause(SFD sfd, Sint32 sw);
static void sfadxt_WtPause(ADXT adxt, SFTST_OBJ *tst, Sint32 sw);
static void sfadxt_GetTimeOneFrmAudio(SFD sfd, Sint32 *nsmpl, Sint32 sfreq);
static Sint32 SFADXT_GetWrite(SFD sfd);
static Sint32 SFADXT_AddWrite(SFD sfd);
static Sint32 SFADXT_GetRead(SFD sfd);
static Sint32 SFADXT_AddRead(SFD sfd);
static Sint32 SFADXT_Seek(SFD sfd);
static SFSEE_AUD *sfadxt_GetHd(SFD sfd);

const SFTRN_FN SFD_tr_ad_adxt[SFTRN_FN_NUM] = {
    SFADXT_Init,  SFADXT_Finish,   SFADXT_ExecServer, SFADXT_Create,   SFADXT_Destroy, SFADXT_Standby, SFADXT_Start,
    SFADXT_Stop,  SFADXT_Pause,    SFADXT_GetWrite,   SFADXT_AddWrite, SFADXT_GetRead, SFADXT_AddRead, SFADXT_Seek,
};

static const Uint8 sfadxt_silence[SFADXT_FRM_SIZE] = {0};

Sint32 sfadxt_stat = 0; /* the ADXT handle's state at the last time taken */

static SFD_ADXTPARA sfadxt_para;
static Sint32 sfadxt_ercode; /* ADXT_GetErrCode's last error */

Sint32 SFADXT_IsHeader(Uint8 *buf, Sint32 len, Sint32 *hdrlen)
{
    *hdrlen = SFADXT_HDR_SIZE;
    if (len < SFADXT_HDR_SIZE) {
        return 0;
    }
    if (buf[0] != 0x80) {
        return 0;
    }
    if (buf[1] != 0) {
        return 0;
    }
    if (strncmp((Char8 *)&buf[SFADXT_HDR_CRI], "(c)CRI", 6) != 0) {
        return 0;
    }
    return 1;
}

Sint32 SFADXT_IsEndcode(Uint8 *buf, Sint32 len, Sint32 *endlen)
{
    *endlen = SFADXT_FRM_SIZE;
    if (len < SFADXT_FRM_SIZE) {
        return 0;
    }
    if (buf[0] != 0x80) {
        return 0;
    }
    return buf[1] == 1;
}

static void SFADXT_SetOutPan(SFD sfd, Sint32 ch, Sint32 pan)
{
    SFADXT_OBJ *work;

    work = sfd->trn[SFTRN_AD].work.adr;
    ADXT_SetOutPan(work->adxt, ch, pan);
}

static Sint32 SFADXT_GetOutPan(SFD sfd, Sint32 ch)
{
    SFADXT_OBJ *work;

    work = sfd->trn[SFTRN_AD].work.adr;
    return ADXT_GetOutPan(work->adxt, ch);
}

static void SFADXT_SetOutVol(SFD sfd, Sint32 vol)
{
    SFADXT_OBJ *work;

    work = sfd->trn[SFTRN_AD].work.adr;
    ADXT_SetOutVol(work->adxt, vol);
}

static Sint32 SFADXT_GetOutVol(SFD sfd)
{
    SFADXT_OBJ *work;

    work = sfd->trn[SFTRN_AD].work.adr;
    return ADXT_GetOutVol(work->adxt);
}

/* the speed in thousandths, as a transpose: cents above 1000 */
static void SFADXT_SetSpeed(SFD sfd, Sint32 speed)
{
    SFTRN_OBJ *trn;
    SFADXT_OBJ *work;
    Float32 cent;
    Sint32 semi;

    trn = &sfd->trn[SFTRN_AD];
    cent = ((Float32)log(speed) - 6.907755f) * 1731.234009f;
    work = trn->work.adr;
    semi = cent * 0.01f;
    ADXT_SetTranspose(work->adxt, semi, (Sint32)cent - semi * 100);
}

/* sets the memory of the handles created from now on */
void SFD_SetAdxtPara(SFD_ADXTPARA *para)
{
    sfadxt_para.bsize = para->bsize;
    sfadxt_para.xsize = para->xsize;
    sfadxt_para.buf = (Sint8 *)SFADXT_ALIGN32(para->buf);
    sfadxt_para.maxnch = para->maxnch;
    sfadxt_para.unused = para->unused;
    sfadxt_para.wksize = para->wksize;
    sfadxt_para.work = (Sint8 *)SFADXT_ALIGN32(para->work);
}

static Sint32 SFADXT_Init(void)
{
    ADXT_Init();
    SFA_Init();
    UTY_MemsetDword(&sfadxt_para, 0, sizeof(SFD_ADXTPARA) / 4);
    return 0;
}

static Sint32 SFADXT_Finish(void)
{
    SFA_Finish();
    ADXT_Finish();
    return 0;
}

/* queues the file's length for concatenated play, once ADXT has its header */
static void sfadxt_HeadDecCallBack(SFD sfd)
{
    SFTIM_OBJ *tim;
    ADXT adxt;
    Sint32 nsmpl;
    Sint32 sfreq;

    tim = &sfd->tim;
    adxt = ((SFADXT_OBJ *)sfd->trn[SFTRN_AD].work.adr)->adxt;
    if (tim->que_widx != tim->que_ridx) {
        return;
    }
    nsmpl = ADXT_GetNumSmpl(adxt);
    sfreq = ADXT_GetSfreq(adxt);
    if (nsmpl <= 0 || sfreq <= 0) {
        return;
    }
    SFCON_WriteTotSmplQue(sfd, nsmpl, sfreq);
}

static Sint32 SFADXT_ExecServer(SFD sfd)
{
    return sfadxt_ExecServerSub(sfd);
}

static Sint32 sfadxt_ExecServerSub(SFD sfd)
{
    Sint32 nbyte;
    Sint32 ecode;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    if (sfadxt_GetTermDst(sfd) == 1) {
        return 0;
    }
    ecode = sfadxt_SupplyData(sfd, &nbyte);
    sfadxt_ChkPrepFlg(sfd);
    sfadxt_ChkTermFlg(sfd, nbyte);
    sfadxt_SetAdxtHd(sfd);
    sfadxt_SetSvrFreq(sfd);
    sfadxt_HeadDecCallBack(sfd);
    return ecode;
}

/* passes the input buffer's data to copyfn; nbyte is how much there was */
static Sint32 sfadxt_SupplyData(SFD sfd, Sint32 *nbyte)
{
    SFADXT_OBJ *work;
    Sint8 *adr;
    Sint32 len;
    Sint32 n;
    Sint32 ecode;

    *nbyte = 0;
    work = sfd->trn[SFTRN_AD].work.adr;
    ecode = sfadxt_RingGetRead(sfd, &adr, &len);
    if (ecode != 0) {
        return ecode;
    }
    *nbyte = len;
    work->copyfn(sfd, adr, len, &n);
    return sfadxt_RingAddRead(sfd, n);
}

static void sfadxt_GetFreeChunk(SJ sj, Sint32 nbyte, SJCK *ck)
{
    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, nbyte, ck);
}

/* puts nbyte of the free chunk ck in as data, and gives the rest back */
static void sfadxt_PutDataChunk(SJ sj, Sint32 nbyte, SJCK *ck)
{
    SJCK rest;

    if (nbyte == 0) {
        sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, ck);
        return;
    }
    SJ_SplitChunk(ck, nbyte, ck, &rest);
    sj->vtbl->PutChunk(sj, SJ_LIN_DATA, ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &rest);
}

static void sfadxt_CopyData(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte)
{
    SFADXT_OBJ *work;
    SJ sj;
    SJCK ck;
    Sint32 n;

    work = sfd->trn[SFTRN_AD].work.adr;
    sj = work->sj;
    sfadxt_GetFreeChunk(sj, work->para.bsize, &ck);
    n = (len < ck.len) ? len : ck.len;
    n = (n > SFADXT_COPY_MAX) ? SFADXT_COPY_MAX : n;
    MEM_Copy(ck.data, adr, n);
    sfadxt_PutDataChunk(sj, n, &ck);
    work->total += n;
    *nbyte = n;
}

/* starts the audio with the video: drops the audio before the video's start, or puts silence before the audio
   where it starts later */
static void sfadxt_AdjustSync(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte)
{
    SFTIM_OBJ *tim;
    SFADXT_OBJ *work;
    Sint32 nch;
    Sint32 sfreq;
    Sint32 set;
    Sint32 endcode;
    Sint32 endlen;
    Sint32 astart;
    Sint32 vstart;
    Sint32 diff;
    Sint32 ndrop;
    Sint32 whole;
    Sint32 n;
    Sint32 nput;
    Sint32 nsil;
    Sint32 ins;

    *nbyte = 0;
    work = sfd->trn[SFTRN_AD].work.adr;
    tim = &sfd->tim;
    if (sfadxt_GetNchSfreq(sfd, &nch, &sfreq) != 0) {
        work->copyfn = sfadxt_CopyData;
        return;
    }
    astart = SFTIM_GetAudioStartSample(tim, sfreq);
    if (astart < 0) {
        return;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 0) {
        SFTIM_SetStartTime(tim, astart, sfreq);
        work->copyfn = sfadxt_CopyData;
        return;
    }
    vstart = SFTIM_GetVideoStartSample(tim, sfreq, &set);
    if (vstart < 0) {
        return;
    }
    SFTIM_SetStartTime(tim, vstart, sfreq);
    n = 0;
    diff = vstart - astart - work->adjsmpl;
    if (diff >= 0) {
        /* drops whole frames up to the video's start */
        endcode = 0;
        ndrop = diff / SFADXT_FRM_SMPL * nch * SFADXT_FRM_SIZE;
        if (ndrop > 0) {
            whole = len / (nch * SFADXT_FRM_SIZE) * nch * SFADXT_FRM_SIZE;
            if (whole < ndrop) {
                nput = whole;
            } else {
                nput = ndrop;
            }
            n = sfadxt_AdjDiscard(adr, nput, &endcode);
            ndrop -= nput;
            work->adjsmpl += n / (nch * SFADXT_FRM_SIZE) * SFADXT_FRM_SMPL;
        }
        if (ndrop <= 0 && set != 0) {
            work->copyfn = sfadxt_CopyData;
            endcode = ADXT_IsEndcode((Uint8 *)adr, len, &endlen);
        }
        if (endcode != 0) {
            SFSET_SetCond(sfd, SFD_COND_AUDIO, 0);
        }
    } else {
        /* puts silence up to the audio's start */
        nsil = -diff;
        if (set != 0) {
            nsil = nsil / SFADXT_FRM_SMPL * SFADXT_FRM_SMPL;
            if (nsil > 0) {
                ins = sfadxt_InsertSilence(sfd, nch, nsil);
                work->adjsmpl -= ins;
                nsil -= ins;
            }
            if (nsil <= 0) {
                work->copyfn = sfadxt_CopyData;
            }
        }
    }
    *nbyte = n;
}

/* the ADX frames among len bytes at adr up to an end code, which sets *endcode */
static Sint32 sfadxt_AdjDiscard(Sint8 *adr, Sint32 len, Sint32 *endcode)
{
    Sint32 n;
    Sint32 endlen;

    *endcode = 0;
    for (n = 0; n < len; n += SFADXT_FRM_SIZE) {
        if (ADXT_IsEndcode((Uint8 *)adr, SFADXT_FRM_SIZE, &endlen) != 0) {
            *endcode = 1;
            break;
        }
        adr += SFADXT_FRM_SIZE;
    }
    return n;
}

static Sint32 sfadxt_InsertSilence(SFD sfd, Sint32 nch, Sint32 nsmpl)
{
    SFADXT_OBJ *work;

    work = sfd->trn[SFTRN_AD].work.adr;
    return ADXT_InsertSilence(work->adxt, nch, nsmpl);
}

/* skips the ADX header, or with an older multiplexer, the bytes before the first whole frame */
static void sfadxt_ExcludeHdr(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte)
{
    SFADXT_OBJ *work;
    Sint32 hdrlen;
    Sint32 n;

    *nbyte = 0;
    work = sfd->trn[SFTRN_AD].work.adr;
    if (len < SFADXT_HDR_SIZE) {
        return;
    }
    if (ADXT_IsHeader((Uint8 *)adr, len, &hdrlen) != 0) {
        n = hdrlen;
    } else if (SFHDS_GetMuxVerNum(sfd) < SFADXT_MUXVER_ALIGNED) {
        n = sfadxt_SearchAlign(sfd, adr, len) - adr;
    } else {
        n = 0;
    }
    *nbyte = n;
    work->copyfn = sfadxt_AdjustSync;
}

/* the start among the first two frames' even bytes from which the frames line up with the furthest end code */
static Sint8 *sfadxt_SearchAlign(SFD sfd, Sint8 *adr, Sint32 len)
{
    Sint8 *end;
    Sint8 *top;
    Sint8 *p;
    Sint8 *last;
    Sint8 *found;
    Sint32 hit;
    Sint32 endlen;

    end = adr + len;
    hit = 0;
    last = NULL;
    found = NULL;
    for (top = adr; top < adr + 2 * SFADXT_FRM_SIZE; top += 2) {
        hit = 0;
        for (p = top; p < end; p += SFADXT_FRM_SIZE) {
            if (*p < 0) {
                hit = 1;
                if (ADXT_IsEndcode((Uint8 *)p, SFADXT_FRM_SIZE, &endlen) != 0 && last < p) {
                    last = p;
                    found = top;
                }
                break;
            }
        }
        if (hit == 0) {
            break;
        }
    }
    if (hit != 0) {
        if (found == NULL) {
            SFLIB_SetErr(sfd, SFD_ERR_ADXT_ALIGN);
            return adr;
        }
        top = found;
    }
    return top;
}

/* skips the silent frames before the header, with an older multiplexer */
static void sfadxt_ExcludeSilence(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte)
{
    SFADXT_OBJ *work;
    Sint32 n;
    Sint32 nch;
    Sint32 sfreq;

    *nbyte = 0;
    work = sfd->trn[SFTRN_AD].work.adr;
    if (SFHDS_GetMuxVerNum(sfd) >= SFADXT_MUXVER_ALIGNED) {
        work->copyfn = sfadxt_ExcludeHdr;
        return;
    }
    for (n = 0; n < len - SFADXT_FRM_SIZE; n += SFADXT_FRM_SIZE) {
        if (memcmp(adr, sfadxt_silence, SFADXT_FRM_SIZE) != 0) {
            work->copyfn = sfadxt_ExcludeHdr;
            break;
        }
        adr += SFADXT_FRM_SIZE;
    }
    *nbyte = n;
    if (sfadxt_GetNchSfreq(sfd, &nch, &sfreq) != 0) {
        return;
    }
    work->adjsmpl += n / (nch * SFADXT_FRM_SIZE) * SFADXT_FRM_SMPL;
}

/* the seek header's channels and sampling rate; -1 without one */
static Sint32 sfadxt_GetNchSfreq(SFD sfd, Sint32 *nch, Sint32 *sfreq)
{
    SFSEE_AUD *hd;

    hd = sfadxt_GetHd(sfd);
    if (hd == NULL) {
        return -1;
    }
    *nch = hd->nch;
    *sfreq = hd->sfreq;
    return 0;
}

static void sfadxt_ChkPrepFlg(SFD sfd)
{
    SFTRN_OBJ *trn;
    Sint32 ibuf;
    Sint32 obuf;

    trn = &sfd->trn[SFTRN_AD];
    obuf = trn->obuf[0];
    ibuf = trn->ibuf;
    if (SFBUF_GetPrepFlg(sfd, obuf) == 1) {
        return;
    }
    if (SFBUF_GetPrepFlg(sfd, ibuf) != 1) {
        return;
    }
    if (sfadxt_IsPrepEnd(sfd) == 0) {
        return;
    }
    SFBUF_SetPrepFlg(sfd, obuf, 1);
}

static Sint32 sfadxt_IsPrepEnd(SFD sfd)
{
    SFADXT_OBJ *work;

    work = sfd->trn[SFTRN_AD].work.adr;
    return ADXT_GetStat(work->adxt) == ADXT_STAT_PLAYING;
}

static void sfadxt_ChkTermFlg(SFD sfd, Sint32 nbyte)
{
    SFADXT_OBJ *work;
    ADXT adxt;
    SFTST_OBJ *tst;
    Sint32 stat;
    Sint32 ercode;

    tst = &sfd->tst;
    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    stat = ADXT_GetStat(adxt);
    ercode = ADXT_GetErrCode(adxt);
    if (ercode != 0) {
        sfadxt_ercode = ercode;
    }
    if (SFSET_GetCond(sfd, SFD_COND_ADXT_ERRCHK) == 0) {
        ercode = 0;
    }
    switch (ercode) {
    case 0:
        break;
    case -1:
        SFLIB_SetErr(sfd, SFD_ERR_ADXT_SHRTBUF);
        break;
    case -2:
        SFLIB_SetErr(sfd, SFD_ERR_ADXT_SNDBLK);
        break;
    default:
        SFLIB_SetErr(sfd, SFD_ERR_ADXT_DEC);
        break;
    }
    if (stat == ADXT_STAT_DECEND || stat == ADXT_STAT_PLAYEND) {
        SFTST_SetAdjFlg(tst, 0);
    }
    if (stat == ADXT_STAT_PLAYEND || ercode != 0) {
        sfadxt_SetTermDst(sfd, 1);
    }
    if (sfadxt_GetTermSrc(sfd) == 1 && nbyte == 0 && work->total == 0) {
        sfadxt_SetTermDst(sfd, 1);
    }
}

static Sint32 sfadxt_RingGetRead(SFD sfd, Sint8 **adr, Sint32 *len)
{
    SFBUF_RINGCK rck;
    Sint32 ecode;

    ecode = SFBUF_RingGetRead(sfd, sfd->trn[SFTRN_AD].ibuf, &rck);
    *adr = rck.ck[0].data;
    *len = rck.ck[0].len;
    return ecode;
}

static Sint32 sfadxt_RingAddRead(SFD sfd, Sint32 nbyte)
{
    Sint32 ecode;

    ecode = SFBUF_RingAddRead(sfd, sfd->trn[SFTRN_AD].ibuf, nbyte);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

static Sint32 sfadxt_GetTermSrc(SFD sfd)
{
    return SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_AD].ibuf);
}

static Sint32 sfadxt_GetTermDst(SFD sfd)
{
    return SFBUF_GetTermFlg(sfd, sfd->trn[SFTRN_AD].obuf[0]);
}

static void sfadxt_SetTermDst(SFD sfd, Sint32 flg)
{
    SFBUF_SetTermFlg(sfd, sfd->trn[SFTRN_AD].obuf[0], flg);
}

/* fills in the seek header from the ADX header, once */
static void sfadxt_SetAdxtHd(SFD sfd)
{
    SFSEE_AUD *hd;
    ADXT adxt;

    hd = sfadxt_GetHd(sfd);
    if (hd == NULL) {
        return;
    }
    if (hd->flg != 0) {
        return;
    }
    adxt = ((SFADXT_OBJ *)sfd->trn[SFTRN_AD].work.adr)->adxt;
    if (sfadxt_IsEndDecinfo(adxt) == 0) {
        return;
    }
    hd->sfreq = ADXT_GetSfreq(adxt);
    hd->nsmpl = ADXT_GetNumSmpl(adxt);
    hd->nch = ADXT_GetNumChan(adxt);
    hd->brate = hd->sfreq * hd->nch * 9 / 16; /* 18 bytes a 32 samples */
    hd->unit = 1;
    hd->flg = 1;
}

static Sint32 sfadxt_IsEndDecinfo(ADXT adxt)
{
    Sint32 stat;

    stat = ADXT_GetStat(adxt);
    if (stat == ADXT_STAT_STOP || stat == ADXT_STAT_DECINFO) {
        return 0;
    }
    return 1;
}

static void sfadxt_SetSvrFreq(SFD sfd)
{
    SFADXT_OBJ *work;
    ADXT adxt;
    Sint32 freq;

    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    freq = SFSET_GetCond(sfd, SFD_COND_ADXT_SVRFREQ);
    if (work->svrfreq != freq) {
        work->svrfreq = freq;
        ADXT_SetSvrFreq(adxt, freq);
    }
}

/* starts the handle's ADXT paused, and fills in the automatic audio output's controls */
static Sint32 SFADXT_Create(SFD sfd)
{
    SFADXT_OBJ *work;
    SFD_ADXTPARA *para;
    SFAOAP_OBJ *ao;
    ADXT adxt;
    SJ sj;
    Sint32 ecode;

    work = &sfd->adxt;
    para = &work->para;
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return 0;
    }
    sfd->trn[SFTRN_AD].work.adr = work;
    ecode = sfadxt_InitInf(sfd, work);
    if (ecode != 0) {
        return ecode;
    }
    adxt = sfadxt_CreateEx(para);
    if (adxt == NULL) {
        return SFLIB_SetErr(sfd, SFD_ERR_ADXT_CREATE);
    }
    sj = SJRBF_Create(para->buf, para->bsize, para->xsize);
    if (sj == NULL) {
        return SFLIB_SetErr(sfd, SFD_ERR_ADXT_SJ);
    }
    work->sj = sj;
    work->adxt = adxt;
    ao = &sfd->ao;
    sfd->trn[SFTRN_AO].work.adr = ao;
    ao->rna = adxt->rna;
    ao->setoutpan = SFADXT_SetOutPan;
    ao->getoutpan = SFADXT_GetOutPan;
    ao->setoutvol = SFADXT_SetOutVol;
    ao->getoutvol = SFADXT_GetOutVol;
    ao->setspeed = SFADXT_SetSpeed;
    ADXT_StartSj(adxt, sj);
    sfadxt_WaitStart(sfd, 1);
    sfadxt_SetTimeFn(sfd);
    return 0;
}

static Sint32 sfadxt_InitInf(SFD sfd, SFADXT_OBJ *work)
{
    SFTST_OBJ *tst;
    SFTST_TIME tolerance;
    SFTST_TIME excess;
    SFTST_TIME adjstart;
    SFTST_TIME adjpoff;

    if (sfadxt_para.buf == NULL || sfadxt_para.work == NULL) {
        return SFLIB_SetErr(sfd, SFD_ERR_ADXT_PARA);
    }
    work->para = sfadxt_para;
    work->adxt = NULL;
    work->sj = NULL;
    work->time = -1;
    work->tunit = 1;
    work->stby = 0;
    work->discard = 0;
    work->seek = 0;
    work->adjsmpl = 0;
    work->copyfn = sfadxt_CopyData;
    work->concat = 0;
    work->svrfreq = -1;
    work->total = 0;
    tst = &sfd->tst;
    tolerance.time = SFSET_GetCond(sfd, SFD_COND_TST_TOLERANCE);
    tolerance.tunit = 1000000;
    excess.time = SFSET_GetCond(sfd, SFD_COND_TST_EXCESS);
    excess.tunit = 1000000;
    adjstart.time = SFSET_GetCond(sfd, SFD_COND_TST_ADJSTART);
    adjstart.tunit = 1000000;
    adjpoff.time = SFSET_GetCond(sfd, SFD_COND_TST_ADJPOFF);
    adjpoff.tunit = 1000000;
    SFTST_Create(tst);
    SFTST_SetTstFlg(tst, SFSET_GetCond(sfd, SFD_COND_TST));
    SFTST_SetTolerance(tst, &tolerance);
    SFTST_SetExcessErr(tst, &excess);
    SFTST_SetAdjStart(tst, &adjstart);
    SFTST_SetAdjPoff(tst, &adjpoff);
    SFTST_SetMovaveRange(tst, SFSET_GetCond(sfd, SFD_COND_TST_MOVAVE));
    UTY_InitTmr(SFSET_GetCond(sfd, SFD_COND_TMR_CH));
    return 0;
}

/* a new ADXT handle, or the one kept over a reset */
static ADXT sfadxt_CreateEx(SFD_ADXTPARA *para)
{
    ADXT adxt;

    if (SFPLY_GetResetFlg() != 1) {
        adxt = ADXT_Create(para->maxnch, para->work, para->wksize);
    } else {
        adxt = sfadxt_RestoreAdxtHn();
    }
    if (adxt == NULL) {
        return NULL;
    }
    ADXT_SetAutoRcvr(adxt, 0);
    return adxt;
}

static ADXT sfadxt_RestoreAdxtHn(void)
{
    return (ADXT)SFLIB_libwork.reset_para[1];
}

static void sfadxt_SetTimeFn(SFD sfd)
{
    SFTIM_SetTimeFn(sfd, sfadxt_GetTime, SFTIM_TMODE_AUDIO);
    SFSET_SetCond(sfd, SFD_COND_TMODE, SFTIM_TMODE_AUDIO);
}

/* the audio time mode's time: the audio's timer while playing, never going back */
static Sint32 sfadxt_GetTime(SFD sfd, Sint32 *time, Sint32 *tunit)
{
    SFADXT_OBJ *work;
    ADXT adxt;
    SFTST_OBJ *tst;
    Sint32 t;
    Sint32 tu;

    tst = &sfd->tst;
    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    if (SFTIM_ChkRegularTime(sfd, time, tunit) == 0) {
        return 0;
    }
    if (sfd->stat == SFD_STAT_PLAYING) {
        sfadxt_GetTimeTst(tst, adxt, &t, &tu);
        if (work->time < t) {
            work->time = t;
            work->tunit = tu;
        }
    }
    *time = work->time;
    *tunit = work->tunit;
    return 0;
}

/* the audio's timer: ADXT's time, smoothed by the CPU's timer */
static void sfadxt_GetTimeTst(SFTST_OBJ *tst, ADXT adxt, Sint32 *time, Sint32 *tunit)
{
    SFTST_TIME mt;
    SFTST_TIME ht;
    SFTST_TIME ot;
    Sint32 ncount;
    Sint32 tscale;

    sfadxt_stat = ADXT_GetStat(adxt);
    ADXT_GetTime(adxt, &ncount, &tscale);
    mt.time = ncount;
    mt.tunit = tscale;
    ht.time = UTY_GetTmr();
    ht.tunit = UTY_GetTmrUnit();
    SFTST_Calc(tst, &mt, &ht, &ot);
    *time = ot.time;
    *tunit = ot.tunit;
}

/* keeps the ADXT handle for the new handle over a reset */
static Sint32 SFADXT_Destroy(SFD sfd)
{
    SFADXT_OBJ *work;
    ADXT adxt;
    SJ sj;
    Sint32 ret;

    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    sj = work->sj;
    if (adxt == NULL) {
        return 0;
    }
    sfadxt_para = work->para;
    if (SFPLY_GetResetFlg() != 1) {
        ret = sfadxt_DestroySub(adxt);
    } else {
        SFADXT_Stop(sfd);
        ret = sfadxt_SaveAdxtHn(adxt);
    }
    sj->vtbl->Destroy(sj);
    UTY_FinishTmr();
    return ret;
}

static Sint32 sfadxt_DestroySub(ADXT adxt)
{
    ADXT_Destroy(adxt);
    return 0;
}

static Sint32 sfadxt_SaveAdxtHn(ADXT adxt)
{
    SFLIB_libwork.reset_para[1] = (Sint32)adxt;
    return 0;
}

static Sint32 SFADXT_Standby(void)
{
    return 0;
}

static Sint32 SFADXT_Start(SFD sfd)
{
    sfadxt_WaitStart(sfd, 0);
    return 0;
}

static Sint32 SFADXT_Stop(SFD sfd)
{
    SFADXT_OBJ *work;

    work = sfd->trn[SFTRN_AD].work.adr;
    ADXT_Stop(work->adxt);
    return 0;
}

/* 1 pauses, 0 resumes, 2 steps a video frame's samples */
static Sint32 SFADXT_Pause(SFD sfd, Uint32 sw)
{
    SFADXT_OBJ *work;
    ADXT adxt;
    SFTST_TIME t;
    Sint32 sfreq;
    Sint32 nsmpl;
    Sint32 n;

    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    switch (sw) {
    case 0:
        work->discard = 0;
        sfadxt_DoPause(sfd, 0);
        break;
    case 1:
        sfadxt_DoPause(sfd, 1);
        break;
    case 2:
        if (sfadxt_IsEndDecinfo(adxt) == 0) {
            break;
        }
        sfreq = ADXT_GetSfreq(adxt);
        sfadxt_GetTimeOneFrmAudio(sfd, &nsmpl, sfreq);
        n = nsmpl + work->discard;
        n -= ADXT_DiscardSmpl(adxt, n);
        t.time = nsmpl;
        t.tunit = sfreq;
        work->discard = n;
        SFTST_GoNextFrame(&sfd->tst, &t);
        break;
    }
    return 0;
}

static void sfadxt_WaitStart(SFD sfd, Sint32 flg)
{
    SFADXT_OBJ *work;
    ADXT adxt;
    SFTST_OBJ *tst;

    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    tst = &sfd->tst;
    work->stby = flg;
    if (flg == 0 && sfd->pause == 1) {
        return;
    }
    sfadxt_WtPause(adxt, tst, flg);
}

static void sfadxt_DoPause(SFD sfd, Sint32 sw)
{
    SFADXT_OBJ *work;
    ADXT adxt;
    SFTST_OBJ *tst;

    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    tst = &sfd->tst;
    if (sw == 0 && work->stby == 1) {
        return;
    }
    sfadxt_WtPause(adxt, tst, sw);
}

static void sfadxt_WtPause(ADXT adxt, SFTST_OBJ *tst, Sint32 sw)
{
    ADXT_Pause(adxt, sw);
    SFTST_Pause(tst, sw);
}

/* a video frame's samples */
static void sfadxt_GetTimeOneFrmAudio(SFD sfd, Sint32 *nsmpl, Sint32 sfreq)
{
    Sint32 time;
    Sint32 tunit;

    SFTIM_GetTimeOneFrmVideo(sfd, &time, &tunit);
    *nsmpl = UTY_MulDiv(sfreq, time, tunit);
}

static Sint32 SFADXT_GetWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_ADXT_NORW);
}

static Sint32 SFADXT_AddWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_ADXT_NORW);
}

static Sint32 SFADXT_GetRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_ADXT_NORW);
}

static Sint32 SFADXT_AddRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_ADXT_NORW);
}

/* after a seek, gives ADXT the header the stream no longer starts with */
static Sint32 SFADXT_Seek(SFD sfd)
{
    SFSEE_AUD *hd;
    SFADXT_OBJ *work;
    ADXT adxt;

    hd = sfadxt_GetHd(sfd);
    if (hd == NULL) {
        return 0;
    }
    work = sfd->trn[SFTRN_AD].work.adr;
    adxt = work->adxt;
    if (work->seek != 0) {
        return 0;
    }
    if (hd->flg == 0) {
        return 0;
    }
    ADXT_InsertHdrSfa(adxt, hd->nch, hd->sfreq, hd->nsmpl);
    ADXT_SetTimeOfst(adxt, 0);
    work->seek = 1;
    work->copyfn = sfadxt_ExcludeSilence;
    return 0;
}

/* the seek information's audio header, while the first file plays */
static SFSEE_AUD *sfadxt_GetHd(SFD sfd)
{
    SFADXT_OBJ *work;
    SFSEE_SEEKINF *seekinf;

    seekinf = sfd->see.seekinf;
    work = sfd->trn[SFTRN_AD].work.adr;
    if (seekinf == NULL) {
        return NULL;
    }
    if (work->concat > 0) {
        return NULL;
    }
    return &seekinf->aud;
}
