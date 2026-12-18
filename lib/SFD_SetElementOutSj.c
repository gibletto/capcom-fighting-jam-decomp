/* CRI SFD's system decoder: it reads the MPEG program stream from the input's ring with MPS, and copies each
   packet's data to the video, audio or user data buffer, or to the joint SFD_SetElementOutSj gave its stream id. */
#include "cri_sfd.h"
#include "cri_mem.h"
#include "stddef.h"

/* MPS's work: its head and a handle for each SFD handle */
#define SFMPS_LIBWORK_SIZE (16 + SFD_NHN * sizeof(MPS_OBJ))

/* the packets' types, as MPS_PKETHD gives them */
#define SFMPS_PKET_NUM 4

/* what a packet's copy routine gives */
#define SFMPS_COPY_WAIT 0 /* no room for it yet */
#define SFMPS_COPY_DONE 1

typedef Sint32 (*SFMPS_COPYFN)(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len, Sint32 pts);

static Sint32 SFMPS_Init(void);
static Sint32 sfmps_ChkFatal(void);
static Sint32 SFMPS_Finish(void);
static Sint32 SFMPS_ExecServer(SFD sfd);
static Sint32 sfmps_ExecServerSub(SFD sfd);
static Sint32 sfmps_DecodeSomeUnit(SFD sfd);
static Sint32 sfmps_RingGetRead(SFD sfd, Sint8 **adr, Sint32 *len, Sint32 unit, Sint32 *tot);
static Sint32 sfmps_RingAddRead(SFD sfd, Sint32 nbyte);
static Sint32 sfmps_DecodeOneUnit(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte, Sint32 tot);
static void sfmps_SkipNext(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte);
static Sint32 sfmps_IsZero(Sint8 *adr, Sint32 len);
static Sint32 sfmps_IsEndOfRingBuf(SFD sfd, Sint8 *adr);
static SFBUF_SUPSJ *sfmps_GetSupSj(SFD sfd);
static Sint32 sfmps_CopyPketData(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte, Sint32 *stat);
static Sint32 sfmps_CopyElemOutSj(SJ sj, SFMPS_ELEMFN fn, void *obj, Sint32 id, Sint8 *adr, Sint32 len);
static Sint32 sfmps_CopyAudio(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len, Sint32 pts);
static Sint32 sfmps_CopyVideo(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len, Sint32 pts);
static Sint32 sfmps_AutoVchPlay(SFD sfd, Sint32 ch);
static Sint32 sfmps_CopyPrvate(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len, Sint32 pts);
static Sint32 sfmps_CopyUsrSj(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len);
static Sint32 sfmps_CopySj(SJ sj, Sint8 *adr, Sint32 len);
static Sint32 sfmps_ExecCopySj(SJ sj, Sint8 *adr, Sint32 len);
static Sint32 sfmps_CopyPadding(void);
static Sint32 sfmps_CopyDstBuft(SFD sfd, Sint32 bufno, Sint8 *adr, Sint32 len, Sint32 pts);
static void sfmps_SetTermDst(SFD sfd, Sint32 flg, Sint32 endcode);
static Sint32 sfmps_GetTermDst(SFD sfd);
static void sfmps_Concat(SFD sfd);
static Sint32 sfmps_ChkSupply(SFD sfd, Sint8 *adr, Sint32 len, Sint32 tot);
static Sint32 sfmps_IsEffectiveEndcode(SFD sfd, Sint32 delim);
static void sfmps_ProcPrep(SFD sfd);
static void sfmps_ChkPrepFlg(SFD sfd);
static Sint32 sfmps_GetPrepDst(SFD sfd);
static void sfmps_SetPrepDst(SFD sfd, Sint32 flg);
static Sint32 sfmps_IsPrepEnd(SFD sfd, Sint32 bufno);
static void sfmps_AdjustAvPlay(SFD sfd);
static void sfmps_GetStmNum(SFD sfd, Sint32 *naud, Sint32 *nvid);
static void sfmps_SetMvInf(SFD sfd);
static void sfmps_SetMpsHd(SFD sfd);
static void sfmps_SetMpsRaw(SFD sfd, MPS mps, Sint8 *adr, Sint32 len);
static Sint32 SFMPS_Create(SFD sfd);
static void sfmps_InitInf(SFMPS_OBJ *work);
static void sfmps_ErrFn(void *obj, Sint32 ecode);
static Sint32 SFMPS_Destroy(SFD sfd);
static Sint32 sfmps_DestroySub(MPS mps);
static Sint32 SFMPS_Standby(void);
static Sint32 SFMPS_Start(void);
static Sint32 SFMPS_Stop(void);
static Sint32 SFMPS_Pause(void);
static Sint32 SFMPS_GetWrite(SFD sfd);
static Sint32 SFMPS_AddWrite(SFD sfd);
static Sint32 SFMPS_GetRead(SFD sfd);
static Sint32 SFMPS_AddRead(SFD sfd);
static Sint32 SFMPS_Seek(SFD sfd);
static void sfmps_SetCustomPketLen(SFD sfd);
static Sint32 sfmps_ReprocessHdr(SFD sfd, SFMPS_OBJ *work, SFSEE_MPS *hd);
static SFSEE_MPS *sfmps_GetHd(SFD sfd);

const SFTRN_FN SFD_tr_sd_mps[SFTRN_FN_NUM] = {
    SFMPS_Init,  SFMPS_Finish,   SFMPS_ExecServer, SFMPS_Create,  SFMPS_Destroy, SFMPS_Standby, SFMPS_Start,
    SFMPS_Stop,  SFMPS_Pause,    SFMPS_GetWrite,   SFMPS_AddWrite, SFMPS_GetRead, SFMPS_AddRead, SFMPS_Seek,
};

/* by the packet's type: audio, video, private, padding */
static const SFMPS_COPYFN sfmps_CopyPketFn[SFMPS_PKET_NUM] = {
    sfmps_CopyAudio,
    sfmps_CopyVideo,
    sfmps_CopyPrvate,
    (SFMPS_COPYFN)sfmps_CopyPadding,
};

/* the copies to an element joint that came short */
Sint32 copy_sj_error = 0;

static Sint32 sfmps_libwork[SFMPS_LIBWORK_SIZE / 4];

Sint32 SFD_SetElementOutSj(SFD sfd, Sint32 id, SJ sj, SFMPS_ELEMFN fn, void *obj)
{
    SFMPS_OBJ *work;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETELEMENTOUTSJ);
    }
    if (id >= SFMPS_ELEM_ID && id < SFMPS_ELEM_ID + SFMPS_ELEM_NUM) {
        work = sfd->trn[SFTRN_SD].work.adr;
        work->elemsj[id - SFMPS_ELEM_ID] = sj;
        work->elemobj = obj;
        work->elemfn = fn;
    }
    return 0;
}

static Sint32 SFMPS_Init(void)
{
    if (sfmps_ChkFatal() != 0) {
        while (1) {
        }
    }
    if (MPS_Init(SFD_NHN, sfmps_libwork) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_MPS_INIT);
    }
    copy_sj_error = 0;
    return 0;
}

static Sint32 sfmps_ChkFatal(void)
{
    return 0;
}

static Sint32 SFMPS_Finish(void)
{
    MPS_Finish();
    return 0;
}

static Sint32 SFMPS_ExecServer(SFD sfd)
{
    return sfmps_ExecServerSub(sfd);
}

static Sint32 sfmps_ExecServerSub(SFD sfd)
{
    Sint32 ecode;

    if (sfmps_GetTermDst(sfd) == 1) {
        return 0;
    }
    ecode = sfmps_DecodeSomeUnit(sfd);
    if (sfd->stat == SFD_STAT_PREP) {
        sfmps_ProcPrep(sfd);
    }
    return ecode;
}

/* decodes the input's units while they come whole */
static Sint32 sfmps_DecodeSomeUnit(SFD sfd)
{
    Sint8 *adr;
    Sint32 len;
    Sint32 tot;
    Sint32 nbyte;
    Sint32 ecode;
    Sint32 sum;
    Sint32 unit;

    ecode = 0;
    sum = 0;
    unit = sfd->cprm.rdunit;
    while (sum < 0x7FFFFFFF) {
        ecode = sfmps_RingGetRead(sfd, &adr, &len, unit, &tot);
        if (ecode != 0) {
            break;
        }
        ecode = sfmps_DecodeOneUnit(sfd, adr, len, &nbyte, tot);
        if (ecode != 0) {
            break;
        }
        if (nbyte == 0) {
            break;
        }
        ecode = sfmps_RingAddRead(sfd, nbyte);
        if (ecode != 0) {
            break;
        }
        sum += nbyte;
    }
    return ecode;
}

/* the input's data: its first piece, and the whole */
static Sint32 sfmps_RingGetRead(SFD sfd, Sint8 **adr, Sint32 *len, Sint32 unit, Sint32 *tot)
{
    SFBUF_RINGCK rck;
    Sint32 ecode;

    ecode = SFBUF_RingGetRead(sfd, sfd->trn[SFTRN_SD].ibuf, &rck);
    if (ecode != 0) {
        return ecode;
    }
    *len = rck.ck[0].len;
    *adr = rck.ck[0].data;
    *tot = rck.ck[0].len + rck.ck[1].len;
    return 0;
}

static Sint32 sfmps_RingAddRead(SFD sfd, Sint32 nbyte)
{
    Sint32 ecode;

    ecode = SFBUF_RingAddRead(sfd, sfd->trn[SFTRN_SD].ibuf, nbyte);
    if (ecode != 0) {
        return ecode;
    }
    return 0;
}

/* decodes the header at adr and copies its packet; nbyte is what was used, 0 to wait for more */
static Sint32 sfmps_DecodeOneUnit(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte, Sint32 tot)
{
    SFMPS_OBJ *work;
    MPS mps;
    Sint32 hdlen;
    MPS_DLM delim;
    Sint32 skip;
    Sint32 cplen;
    Sint32 stat;
    Sint32 ecode;

    *nbyte = 0;
    ecode = 0;
    work = sfd->trn[SFTRN_SD].work.adr;
    mps = work->mps;
    if (sfmps_ChkSupply(sfd, adr, len, tot) == 0) {
        return 0;
    }
    if (MPS_DecHd(mps, (Uint8 *)adr, len, &hdlen, &delim) != 0) {
        ecode = SFLIB_SetErr(sfd, SFD_ERR_MPS_DECHD);
    }
    if (delim & MPS_DLM_SYS) {
        sfmps_SetMpsRaw(sfd, mps, adr, len);
    }
    if (delim == MPS_DLM_END && SFCON_IsEndcodeSkip(sfd) != 0) {
        sfmps_Concat(sfd);
        *nbyte = 4;
    } else if (delim == MPS_DLM_END && SFCON_IsSystemEndcodeSkip(sfd) != 0) {
        *nbyte = 4;
    } else if (delim == 0) {
        sfmps_SkipNext(sfd, adr, len, &skip);
        *nbyte = skip;
    } else if ((delim & MPS_DLM_PKET) == 0) {
        ecode = SFLIB_SetErr(sfd, SFD_ERR_MPS_DELIM);
    } else {
        ecode = sfmps_CopyPketData(sfd, adr + hdlen, len - hdlen, &cplen, &stat);
        if (stat == SFMPS_COPY_DONE) {
            *nbyte = hdlen + cplen;
        }
    }
    return ecode;
}

/* the bytes up to the next start code: a whole unit of zeros, or up to the ring's end */
static void sfmps_SkipNext(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte)
{
    Sint32 unit;
    Sint32 n;

    *nbyte = 0;
    unit = sfd->cprm.rdunit;
    if (len >= unit + 3 && sfmps_IsZero(adr, unit) != 0) {
        *nbyte = unit;
        return;
    }
    n = 0;
    while (len >= 4) {
        if (MPS_CheckDelim((Uint8 *)adr++) & (MPS_DLM_PACK | MPS_DLM_PKET | MPS_DLM_END)) {
            *nbyte = n;
            return;
        }
        len--;
        n++;
    }
    if (len > 0 && len < 4 && sfmps_IsEndOfRingBuf(sfd, adr + len) != 0) {
        n += len;
    }
    *nbyte = n;
}

static Sint32 sfmps_IsZero(Sint8 *adr, Sint32 len)
{
    Sint32 i;

    for (i = 0; i < len; i++) {
        if (*adr++ != 0) {
            return 0;
        }
    }
    return 1;
}

/* whether adr is the end of the input's memory, past which nothing more comes */
static Sint32 sfmps_IsEndOfRingBuf(SFD sfd, Sint8 *adr)
{
    SFBUF_SUPSJ *sup;

    sup = sfmps_GetSupSj(sfd);
    if (sup->type == SFBUF_SUPSJ_RBF && (sup->xsize != 0 || sup->unused != 0)) {
        return 0;
    }
    return adr == sup->buf + sup->bsize;
}

static SFBUF_SUPSJ *sfmps_GetSupSj(SFD sfd)
{
    return &sfd->buf[sfd->trn[SFTRN_SD].ibuf].u.ring.sup;
}

/* copies the packet's data at adr, by its stream id's joint or its type */
static Sint32 sfmps_CopyPketData(SFD sfd, Sint8 *adr, Sint32 len, Sint32 *nbyte, Sint32 *stat)
{
    MPS_PKETHD pket;
    SFMPS_OBJ *work;
    SJ sj;
    Sint32 id;
    Sint32 type;
    Sint32 ch;
    Sint32 pts;
    Sint32 dlen;
    Sint32 ecode;

    ecode = 0;
    *nbyte = 0;
    *stat = SFMPS_COPY_WAIT;
    work = sfd->trn[SFTRN_SD].work.adr;
    if (MPS_GetPketHd(work->mps, &pket) != 0) {
        ecode = SFLIB_SetErr(sfd, SFD_ERR_MPS_GETPKETHD);
    }
    id = pket.stream_id;
    type = pket.type;
    ch = pket.ch;
    pts = pket.pts;
    dlen = pket.data_length;
    if (dlen < 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPS_PKETLEN);
    }
    if (dlen == 0) {
        *nbyte = 0;
        *stat = SFMPS_COPY_DONE;
        return 0;
    }
    if (len < dlen) {
        return 0;
    }
    sj = work->elemsj[id - SFMPS_ELEM_ID];
    if (sj != NULL) {
        *stat = sfmps_CopyElemOutSj(sj, work->elemfn, work->elemobj, id, adr, dlen);
    } else {
        *stat = sfmps_CopyPketFn[type](sfd, ch, adr, dlen, pts);
    }
    if (*stat != SFMPS_COPY_WAIT) {
        if (*stat == SFMPS_COPY_DONE) {
            *nbyte = dlen;
        } else {
            ecode = *stat;
        }
    }
    return ecode;
}

static Sint32 sfmps_CopyElemOutSj(SJ sj, SFMPS_ELEMFN fn, void *obj, Sint32 id, Sint8 *adr, Sint32 len)
{
    Sint32 ret;

    ret = sfmps_CopySj(sj, adr, len);
    if (ret == SFMPS_COPY_DONE && fn != NULL) {
        fn(obj, id);
    }
    return ret;
}

/* the audio channel played: the first one's, until SFD_COND_AUDIOCH changes it */
static Sint32 sfmps_CopyAudio(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len, Sint32 pts)
{
    SFTRN_OBJ *trn;
    SFMPS_OBJ *work;
    Sint32 sel;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 0) {
        return SFMPS_COPY_DONE;
    }
    trn = &sfd->trn[SFTRN_SD];
    work = trn->work.adr;
    if (work->ach == -1) {
        work->ach = ch;
    }
    if (work->ach_first == -1) {
        work->ach_first = ch;
    }
    sel = SFSET_GetCond(sfd, SFD_COND_AUDIOCH);
    if (sel != -1 && (SFSET_GetCond(sfd, SFD_COND_CH_BY_ORDER) != 0 ? ch < work->ach_last : ch == work->ach_first)) {
        work->ach = sel;
    }
    work->ach_last = ch;
    if (work->ach != ch) {
        return SFMPS_COPY_DONE;
    }
    if (pts >= 0) {
        work->pts = (pts < work->pts) ? pts : work->pts;
        work->apts = (pts < work->apts) ? pts : work->apts;
        pts -= work->pts;
    }
    return sfmps_CopyDstBuft(sfd, trn->obuf[SFTRN_OBUF_A], adr, len, pts);
}

/* the video channel played changes only at a sequence or GOP header */
static Sint32 sfmps_CopyVideo(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len, Sint32 pts)
{
    SFTRN_OBJ *trn;
    SFMPS_OBJ *work;
    Sint32 sel;
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 0) {
        return SFMPS_COPY_DONE;
    }
    trn = &sfd->trn[SFTRN_SD];
    work = trn->work.adr;
    if (work->vch == -1) {
        work->vch = sfmps_AutoVchPlay(sfd, ch);
    }
    if (work->vch_first == -1) {
        work->vch_first = ch;
    }
    sel = SFSET_GetCond(sfd, SFD_COND_VIDEOCH);
    if (sel != -1 && (SFSET_GetCond(sfd, SFD_COND_CH_BY_ORDER) != 0 ? ch < work->vch_last : ch == work->vch_first) &&
        work->vch != sel && len >= 4 && adr[0] == 0 && adr[1] == 0 && (Uint8)adr[2] == 1 &&
        ((Uint8)adr[3] == 0xB3 || (Uint8)adr[3] == 0xB8)) {
        work->vch = sel;
    }
    work->vch_last = ch;
    if (work->vch != ch) {
        return SFMPS_COPY_DONE;
    }
    len = SFMPVP_Put(sfd, adr, len);
    if (len <= 0) {
        return SFMPS_COPY_WAIT;
    }
    ret = sfmps_CopyDstBuft(sfd, trn->obuf[SFTRN_OBUF_V], adr, len, pts);
    if (ret != SFMPS_COPY_DONE) {
        SFMPVP_Unput(sfd, len);
    } else {
        SFMPVP_SearchPsc(sfd, adr, len);
    }
    return ret;
}

static Sint32 sfmps_AutoVchPlay(SFD sfd, Sint32 ch)
{
    Sint32 naud;
    Sint32 nvid;
    Sint32 mode;

    mode = SFSET_GetCond(sfd, SFD_COND_AUTO_VCH);
    switch (mode) {
    case 0:
        break;
    case 1:
        return ch;
    case 2:
        sfmps_GetStmNum(sfd, &naud, &nvid);
        if (nvid >= 2) {
            return 2;
        }
        return ch;
    }
    return ch;
}

/* a private stream: the Sofdec header, and the user data */
static Sint32 sfmps_CopyPrvate(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len, Sint32 pts)
{
    Sint32 set;

    if (SFHDS_SetHdr(sfd, ch, (Uint8 *)adr, len, &set) != 0) {
        sfmps_SetCustomPketLen(sfd);
        if (set != 0) {
            sfmps_CopyUsrSj(sfd, 0, adr - 18, len + 18);
        }
        return SFMPS_COPY_DONE;
    }
    return sfmps_CopyUsrSj(sfd, ch, adr, len);
}

static Sint32 sfmps_CopyUsrSj(SFD sfd, Sint32 ch, Sint8 *adr, Sint32 len)
{
    SFUO_CH uoch;
    SFD_UOFN fn;
    SFD_SYSUOFN sysfn;
    void *sysobj;
    Sint32 bufno;
    Sint32 ret;

    bufno = sfd->trn[SFTRN_SD].obuf[SFTRN_OBUF_U];
    if (bufno == SFBUF_NUM) {
        return SFMPS_COPY_DONE;
    }
    SFBUF_GetUoch(sfd, bufno, ch, &uoch);
    fn = uoch.fn;
    sysfn = uoch.sysfn;
    sysobj = uoch.sysobj;
    if (uoch.sj == NULL) {
        return SFMPS_COPY_DONE;
    }
    ret = sfmps_CopySj(uoch.sj, adr, len);
    if (ret == SFMPS_COPY_DONE) {
        if (fn != NULL) {
            fn(sfd, ch);
        }
        if (sysfn != NULL) {
            sysfn(sysobj, ch);
        }
    }
    return ret;
}

/* all of it, or nothing while the joint lacks room */
static Sint32 sfmps_CopySj(SJ sj, Sint8 *adr, Sint32 len)
{
    Sint32 n;

    if (sj->vtbl->GetNumData(sj, SJ_LIN_FREE) < len) {
        return SFMPS_COPY_WAIT;
    }
    n = sfmps_ExecCopySj(sj, adr, len);
    if (n == 0) {
        return SFMPS_COPY_WAIT;
    }
    len -= n;
    adr += n;
    if (len > 0 && sfmps_ExecCopySj(sj, adr, len) != len) {
        copy_sj_error++;
    }
    return SFMPS_COPY_DONE;
}

static Sint32 sfmps_ExecCopySj(SJ sj, Sint8 *adr, Sint32 len)
{
    SJCK ck;

    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, len, &ck);
    MEM_Copy(ck.data, adr, ck.len);
    sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
    return ck.len;
}

static Sint32 sfmps_CopyPadding(void)
{
    return SFMPS_COPY_DONE;
}

/* copies into the ring bufno, with the time stamp's place */
static Sint32 sfmps_CopyDstBuft(SFD sfd, Sint32 bufno, Sint8 *adr, Sint32 len, Sint32 pts)
{
    SFBUF_RINGCK rck;
    SFPTS_ENT ent;
    Sint8 *dst1;
    Sint8 *dst2;
    Sint32 len1;
    Sint32 tag;
    Sint32 ecode;

    ecode = SFBUF_RingGetWrite(sfd, bufno, &rck);
    if (ecode != 0) {
        return ecode;
    }
    dst1 = rck.ck[0].data;
    len1 = rck.ck[0].len;
    dst2 = rck.ck[1].data;
    tag = rck.unused2[0];
    if (len1 + rck.ck[1].len < len) {
        return SFMPS_COPY_WAIT;
    }
    if (len1 >= len) {
        MEM_Copy(dst1, adr, len);
    } else {
        MEM_Copy(dst1, adr, len1);
        MEM_Copy(dst2, adr + len1, len - len1);
    }
    ecode = SFBUF_RingAddWrite(sfd, bufno, len, tag);
    if (ecode != 0) {
        return ecode;
    }
    if (pts >= 0) {
        ent.pts = pts;
        ent.adr = dst1;
        ent.len = len;
        ecode = SFPTS_WritePtsQue(sfd, bufno, &ent);
        if (ecode != 0) {
            return ecode;
        }
    }
    return SFMPS_COPY_DONE;
}

static void sfmps_SetTermDst(SFD sfd, Sint32 flg, Sint32 endcode)
{
    SFTRN_OBJ *trn;

    trn = &sfd->trn[SFTRN_SD];
    SFBUF_SetTermFlg(sfd, trn->obuf[SFTRN_OBUF_A], flg);
    SFBUF_SetTermFlg(sfd, trn->obuf[SFTRN_OBUF_V], flg);
    SFBUF_SetTermFlg(sfd, trn->obuf[SFTRN_OBUF_U], flg);
    SFMPVP_Flush(sfd, endcode);
}

static Sint32 sfmps_GetTermDst(SFD sfd)
{
    SFTRN_OBJ *trn;
    Sint32 aflg;
    Sint32 vflg;

    trn = &sfd->trn[SFTRN_SD];
    aflg = SFBUF_GetTermFlg(sfd, trn->obuf[SFTRN_OBUF_A]);
    vflg = SFBUF_GetTermFlg(sfd, trn->obuf[SFTRN_OBUF_V]);
    return aflg & vflg & SFBUF_GetTermFlg(sfd, trn->obuf[SFTRN_OBUF_U]);
}

static void sfmps_Concat(SFD sfd)
{
    SFMPS_OBJ *work;

    work = sfd->trn[SFTRN_SD].work.adr;
    work->concat++;
}

/* whether to decode at adr: not past the input's end, and not a pack header that may not have come whole */
static Sint32 sfmps_ChkSupply(SFD sfd, Sint8 *adr, Sint32 len, Sint32 tot)
{
    SFTRN_OBJ *trn;
    SFMPS_OBJ *work;
    Sint32 bufno;
    Sint32 unit;
    Sint32 delim;

    trn = &sfd->trn[SFTRN_SD];
    work = trn->work.adr;
    bufno = trn->ibuf;
    unit = sfd->cprm.rdunit;
    if (len >= 4) {
        delim = MPS_CheckDelim((Uint8 *)adr);
        if (delim == MPS_DLM_END) {
            if (trn->rtot < 0) {
                trn->rtot = SFBUF_GetRTot(sfd, bufno) + 4;
            }
            work->endcode = 1;
        } else if (delim != 0) {
            work->endcode = 0;
        }
    } else {
        delim = 0;
    }
    if (sfmps_IsEffectiveEndcode(sfd, delim) != 0) {
        sfmps_SetTermDst(sfd, 1, 1);
        return 0;
    }
    if (tot < 4 && SFBUF_GetTermFlg(sfd, bufno) == 1) {
        sfmps_SetTermDst(sfd, 1, work->endcode);
        return 0;
    }
    if (len < unit) {
        return delim != MPS_DLM_PACK;
    }
    return 1;
}

/* an end code that ends the play, where concatenated play doesn't skip it */
static Sint32 sfmps_IsEffectiveEndcode(SFD sfd, Sint32 delim)
{
    if (delim != MPS_DLM_END) {
        return 0;
    }
    if (SFCON_IsEndcodeSkip(sfd) != 0 || SFCON_IsSystemEndcodeSkip(sfd) != 0) {
        return 0;
    }
    return 1;
}

static void sfmps_ProcPrep(SFD sfd)
{
    Sint32 naud;
    Sint32 nvid;

    sfmps_GetStmNum(sfd, &naud, &nvid);
    sfmps_ChkPrepFlg(sfd);
    sfmps_SetMvInf(sfd);
    sfmps_AdjustAvPlay(sfd);
    sfmps_SetMpsHd(sfd);
}

static void sfmps_ChkPrepFlg(SFD sfd)
{
    Sint32 bufno;

    if (sfmps_GetPrepDst(sfd) == 1) {
        return;
    }
    bufno = sfd->trn[SFTRN_SD].ibuf;
    if (SFBUF_GetPrepFlg(sfd, bufno) != 1) {
        return;
    }
    if (sfmps_IsPrepEnd(sfd, bufno) == 0) {
        return;
    }
    sfmps_SetPrepDst(sfd, 1);
}

static Sint32 sfmps_GetPrepDst(SFD sfd)
{
    SFTRN_OBJ *trn;
    Sint32 aflg;
    Sint32 vflg;

    trn = &sfd->trn[SFTRN_SD];
    aflg = SFBUF_GetPrepFlg(sfd, trn->obuf[SFTRN_OBUF_A]);
    vflg = SFBUF_GetPrepFlg(sfd, trn->obuf[SFTRN_OBUF_V]);
    return aflg | vflg | SFBUF_GetPrepFlg(sfd, trn->obuf[SFTRN_OBUF_U]);
}

static void sfmps_SetPrepDst(SFD sfd, Sint32 flg)
{
    SFTRN_OBJ *trn;

    trn = &sfd->trn[SFTRN_SD];
    SFBUF_SetPrepFlg(sfd, trn->obuf[SFTRN_OBUF_A], flg);
    SFBUF_SetPrepFlg(sfd, trn->obuf[SFTRN_OBUF_V], flg);
    SFBUF_SetPrepFlg(sfd, trn->obuf[SFTRN_OBUF_U], flg);
}

/* the input has as much as its buffer holds, or SFD_COND_PREP_SIZE if less */
static Sint32 sfmps_IsPrepEnd(SFD sfd, Sint32 bufno)
{
    SFBUF_SUPSJ *sup;
    Sint32 *cond;
    Sint32 size;
    Sint32 prep;
    Sint32 n;

    cond = sfd->cond;
    sup = sfmps_GetSupSj(sfd);
    size = sfd->cprm.bsize[0];
    prep = cond[SFD_COND_PREP_SIZE];
    if (size <= 0) {
        size = sup->bsize;
    }
    if (size <= 0) {
        size = prep;
    }
    n = (size < prep) ? size : prep;
    if (SFBUF_GetWTot(sfd, 0) >= n) {
        return 1;
    }
    return 0;
}

/* plays without audio or video where the system headers allow none, once the other output is ready */
static void sfmps_AdjustAvPlay(SFD sfd)
{
    SFMPS_OBJ *work;

    work = sfd->trn[SFTRN_SD].work.adr;
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO) == 1 && work->naud == 0 && SFTRN_GetPrepFlg(sfd, SFTRN_VO) != 0) {
        SFSET_SetCond(sfd, SFD_COND_AUDIO, 0);
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO) == 1 && work->nvid == 0 && SFTRN_GetPrepFlg(sfd, SFTRN_AO) != 0) {
        SFSET_SetCond(sfd, SFD_COND_VIDEO, 0);
    }
}

/* the most streams of each kind any system header allows */
static void sfmps_GetStmNum(SFD sfd, Sint32 *naud, Sint32 *nvid)
{
    MPS_SYSHD sys;
    SFMPS_OBJ *work;
    MPS mps;
    Sint32 i;
    Sint32 nv;
    Sint32 na;

    na = 0;
    nv = 0;
    work = sfd->trn[SFTRN_SD].work.adr;
    mps = work->mps;
    for (i = 0; i < MPS_SYS_NUM; i++) {
        MPS_GetSysHd(mps, &sys, i);
        if (sys.audio_bound >= na) {
            na = sys.audio_bound;
        }
        if (sys.video_bound >= nv) {
            nv = sys.video_bound;
        }
    }
    work->nvid = nv;
    work->naud = na;
    *naud = na;
    *nvid = work->nvid;
}

static void sfmps_SetMvInf(SFD sfd)
{
    MPS_PACKHD pack;
    MPS_SYSHD sys;
    SFD_MVINF *mvinf;
    SFMPS_OBJ *work;
    MPS mps;

    mvinf = &sfd->mvinf;
    work = sfd->trn[SFTRN_SD].work.adr;
    mps = work->mps;
    MPS_GetPackHd(mps, &pack);
    if (pack.mux_rate > 0) {
        mvinf->mux_rate = pack.mux_rate;
    }
    MPS_GetSysHd(mps, &sys, MPS_SYS_VIDEO);
    if (sys.fixed_flag != -1) {
        mvinf->fixed_flag = sys.fixed_flag;
    }
    if (mvinf->naud == -1) {
        mvinf->naud = work->naud;
    }
    if (mvinf->nvid == -1) {
        mvinf->nvid = work->nvid;
    }
}

/* the seek's header: the audio's start, and what the preparation found */
static void sfmps_SetMpsHd(SFD sfd)
{
    SFSEE_MPS *hd;
    SFMPS_OBJ *work;
    SFD_MVINF *mvinf;
    SFTIM_OBJ *tim;

    hd = sfmps_GetHd(sfd);
    if (hd == NULL) {
        return;
    }
    work = sfd->trn[SFTRN_SD].work.adr;
    mvinf = &sfd->mvinf;
    tim = &sfd->tim;
    if (work->apts == 0x7FFFFFFF) {
        return;
    }
    tim->apts = work->apts - hd->pts;
    if (hd->flg != 0) {
        return;
    }
    hd->brate = mvinf->mux_rate * 50;
    hd->unit = mvinf->fixed_flag;
    hd->nvid = work->nvid;
    hd->naud = work->naud;
    hd->vpts = tim->vpts;
    hd->pts = work->pts;
    hd->vch = work->vch_first;
    hd->ach = work->ach_first;
}

/* keeps the system header at adr for the seek's header, until the analysis has run */
static void sfmps_SetMpsRaw(SFD sfd, MPS mps, Sint8 *adr, Sint32 len)
{
    MPS_SYSHD sys;
    SFSEE_MPS *hd;
    SFSEE_RAW *raw;
    Uint8 *dst;
    Sint32 n;

    hd = sfmps_GetHd(sfd);
    if (hd == NULL) {
        return;
    }
    if (hd->flg != 0) {
        return;
    }
    MPS_GetLastSysHd(mps, &sys);
    n = (len > SFSEE_SYS_SIZE) ? SFSEE_SYS_SIZE : len;
    raw = &hd->raw;
    if (sys.video_bound > 0) {
        raw->vsys_len = n;
        dst = raw->vsys;
    } else if (sys.audio_bound > 0) {
        raw->asys_len = n;
        dst = raw->asys;
    } else {
        return;
    }
    MEM_Copy(dst, adr, n);
}

static Sint32 SFMPS_Create(SFD sfd)
{
    SFMPS_OBJ *work;
    MPS mps;

    work = &sfd->mps;
    sfd->trn[SFTRN_SD].work.adr = work;
    sfmps_InitInf(work);
    mps = MPS_Create();
    if (mps == NULL) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPS_CREATE);
    }
    if (MPS_SetErrFn(mps, sfmps_ErrFn, sfd) != 0) {
        sfmps_DestroySub(mps);
        return SFLIB_SetErr(sfd, SFD_ERR_MPS_SETERRFN);
    }
    work->mps = mps;
    return 0;
}

static void sfmps_InitInf(SFMPS_OBJ *work)
{
    Sint32 i;

    work->mps = NULL;
    work->nvid = 0;
    work->naud = 0;
    work->pts = 0x7FFFFFFF;
    work->apts = 0x7FFFFFFF;
    work->concat = 0;
    work->vch_last = 0x7FFFFFFF;
    work->ach_last = 0x7FFFFFFF;
    work->vch_first = -1;
    work->ach_first = -1;
    work->vch = -1;
    work->ach = -1;
    work->endcode = 0;
    for (i = SFMPS_ELEM_NUM - 1; i >= 0; i--) {
        work->elemsj[i] = NULL;
    }
    work->elemfn = NULL;
    work->elemobj = NULL;
}

static void sfmps_ErrFn(void *obj, Sint32 ecode)
{
    SFLIB_SetErr(obj, ecode);
}

static Sint32 SFMPS_Destroy(SFD sfd)
{
    SFMPS_OBJ *work;

    work = sfd->trn[SFTRN_SD].work.adr;
    if (sfmps_DestroySub(work->mps) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPS_DESTROY);
    }
    return 0;
}

static Sint32 sfmps_DestroySub(MPS mps)
{
    return MPS_Destroy(mps);
}

static Sint32 SFMPS_Standby(void)
{
    return 0;
}

static Sint32 SFMPS_Start(void)
{
    return 0;
}

static Sint32 SFMPS_Stop(void)
{
    return 0;
}

static Sint32 SFMPS_Pause(void)
{
    return 0;
}

static Sint32 SFMPS_GetWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_MPS_NORW);
}

static Sint32 SFMPS_AddWrite(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_MPS_NORW);
}

static Sint32 SFMPS_GetRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_MPS_NORW);
}

static Sint32 SFMPS_AddRead(SFD sfd)
{
    return SFLIB_SetErr(sfd, SFD_ERR_MPS_NORW);
}

/* a seek starts at a packet, after the headers: reads them again and puts back what the preparation found */
static Sint32 SFMPS_Seek(SFD sfd)
{
    SFSEE_MPS *hd;
    SFMPS_OBJ *work;
    SFTIM_OBJ *tim;
    Sint32 ecode;

    hd = sfmps_GetHd(sfd);
    if (hd == NULL) {
        return 0;
    }
    if (hd->flg == 0) {
        return 0;
    }
    work = sfd->trn[SFTRN_SD].work.adr;
    SFHDS_ReprocessHdr(sfd);
    sfmps_SetCustomPketLen(sfd);
    tim = &sfd->tim;
    ecode = sfmps_ReprocessHdr(sfd, work, hd);
    if (ecode != 0) {
        return ecode;
    }
    work->vch_first = hd->vch;
    work->ach_first = hd->ach;
    tim->vpts = hd->vpts;
    work->pts = hd->pts;
    return 0;
}

static void sfmps_SetCustomPketLen(SFD sfd)
{
}

static Sint32 sfmps_ReprocessHdr(SFD sfd, SFMPS_OBJ *work, SFSEE_MPS *hd)
{
    MPS mps;
    SFSEE_RAW *raw;
    Sint32 hdlen;
    MPS_DLM delim;
    Sint32 vecode;
    Sint32 aecode;

    mps = work->mps;
    raw = &hd->raw;
    vecode = MPS_DecHd(mps, raw->vsys, raw->vsys_len, &hdlen, &delim);
    aecode = MPS_DecHd(mps, raw->asys, raw->asys_len, &hdlen, &delim);
    if (vecode != 0 || aecode != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_MPS_REPROCESS);
    }
    return 0;
}

/* the seek information's header, while the first file plays */
static SFSEE_MPS *sfmps_GetHd(SFD sfd)
{
    if (sfd->see.seekinf == NULL) {
        return NULL;
    }
    if (SFMPS_GetConcatCnt(sfd) > 0) {
        return NULL;
    }
    return &sfd->see.seekinf->mps;
}

Sint32 SFMPS_GetConcatCnt(SFD sfd)
{
    SFMPS_OBJ *work;

    work = sfd->trn[SFTRN_SD].work.adr;
    return work->concat;
}
