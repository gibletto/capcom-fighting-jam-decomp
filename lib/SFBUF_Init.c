/* CRI SFD's buffers between a handle's transfers: rings over stream joints for the streams, sample rings for
   decoded audio, the video frames and the user data output's channels */
#include "cri_sfd.h"
#include "cri_sj.h"
#include "stddef.h"

static void sfbuf_MakeBufPtr(Sint8 **ptrs, Sint32 *bsize, Sint8 *buf);
static Sint32 sfbuf_InitRingSj(SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno, Sint32 xsize);
static SJ sfbuf_CreateSj(SFBUF_SUPSJ *sup, Sint8 *buf, Sint32 bsize, Sint32 xsize);
static void sfbuf_DestroySjSub(SFD sfd, Sint32 bufno);
static void sfbuf_InitVfrmBuf(SFD sfd, SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno);
static void sfbuf_InitAringBuf(SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno);
static void sfbuf_InitUoSjBuf(SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno);
static void sfbuf_InitBufData(SFBUF_OBJ *buf, Sint32 type, Sint32 setup);
static void sfbuf_InitUoSj(SFUO_CH *uoch);
static Sint32 sfbuf_ChkSupSj(SFBUF_SUPSJ *sup);
static Sint32 sfbuf_SetSupplySjSub(SFD sfd, SFBUF_SUPSJ *sup, Sint32 bufno);
static void sfbuf_SetSupSj(SFBUF_RING *ring, SFBUF_SUPSJ *sup, SFBUF_OBJ *buf, Sint32 setup);
static void sfbuf_InitConti(SFBUF_CONTI *conti);
static Sint32 sfbuf_RingGetSub(SFD sfd, Sint32 bufno, SFBUF_RINGCK *rck, Sint32 lin);
static Sint32 sfbuf_RingAddSub(SFD sfd, Sint32 bufno, Sint32 nbyte, Sint32 lin);
static void sfbuf_ResetConti(SFBUF_RING *ring);
static Sint32 sfbuf_PeekChunk(SJ sj, Sint32 lin, SJCK *ck1, SJCK *ck2);
static Sint32 sfbuf_MoveChunk(SJ sj, Sint32 lin, Sint32 nbyte);

void SFBUF_Init(Sint32 *buf)
{
}

void SFBUF_Finish(Sint32 *buf)
{
}

/* lays the handle's buffers out in the memory cprm gives, one after another */
Sint32 SFBUF_InitHn(SFD sfd, SFBUF_OBJ *bufs, SFD_CREPRM *cprm)
{
    Sint8 *ptrs[SFBUF_NUM];
    Sint32 ecode1;
    Sint32 ecode2;
    Sint32 ecode3;

    sfbuf_MakeBufPtr(ptrs, cprm->bsize, cprm->buf);
    ecode1 = sfbuf_InitRingSj(bufs, ptrs, cprm->bsize, SFBUF_SYS, cprm->bsize[SFBUF_SYS] % cprm->rdunit);
    ecode2 = sfbuf_InitRingSj(bufs, ptrs, cprm->bsize, SFBUF_VSTM, 0x800);
    ecode3 = sfbuf_InitRingSj(bufs, ptrs, cprm->bsize, SFBUF_ASTM, 0);
    if (ecode1 != 0 || ecode2 != 0 || ecode3 != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_BUF_CREATE);
    }
    sfbuf_InitVfrmBuf(sfd, bufs, ptrs, cprm->bsize, SFBUF_VFRM);
    sfbuf_InitAringBuf(bufs, ptrs, cprm->bsize, SFBUF_APCM);
    sfbuf_InitVfrmBuf(sfd, bufs, ptrs, cprm->bsize, SFBUF_VFRM2);
    sfbuf_InitAringBuf(bufs, ptrs, cprm->bsize, SFBUF_APCM2);
    sfbuf_InitUoSjBuf(bufs, ptrs, cprm->bsize, SFBUF_USR);
    return 0;
}

static void sfbuf_MakeBufPtr(Sint8 **ptrs, Sint32 *bsize, Sint8 *buf)
{
    Sint32 i;

    for (i = 0; i < SFBUF_NUM; i++) {
        ptrs[i] = buf;
        buf += bsize[i];
    }
}

/* a stream's ring: over its own SJRBF, or without memory until SFD_SetSupplySj gives it a joint */
static Sint32 sfbuf_InitRingSj(SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno, Sint32 xsize)
{
    SFBUF_SUPSJ sup;
    SFBUF_OBJ *buf;
    SFBUF_RING *ring;
    Sint32 type;
    Sint32 setup;
    Sint8 **ptr;
    Sint32 *size;

    buf = &bufs[bufno];
    ring = &buf->u.ring;
    ptr = &ptrs[bufno];
    size = &bsize[bufno];
    if (*size == 0) {
        setup = 0;
        type = SFBUF_TYPE_SUPSJ;
    } else {
        setup = 1;
        type = SFBUF_TYPE_RING;
        if (sfbuf_CreateSj(&sup, *ptr, *size, xsize) == NULL) {
            return -1;
        }
        sfbuf_SetSupSj(ring, &sup, buf, 1);
    }
    sfbuf_InitBufData(buf, type, setup);
    return 0;
}

static SJ sfbuf_CreateSj(SFBUF_SUPSJ *sup, Sint8 *buf, Sint32 bsize, Sint32 xsize)
{
    sup->type = SFBUF_SUPSJ_RBF;
    sup->buf = buf;
    sup->bsize = bsize - xsize;
    if (sup->bsize <= 0) {
        return NULL;
    }
    sup->xsize = xsize;
    sup->unused = 0;
    sup->sj = SJRBF_Create(buf, bsize - xsize, xsize);
    return sup->sj;
}

/* the rings' own joints */
void SFBUF_DestroySj(SFD sfd)
{
    sfbuf_DestroySjSub(sfd, SFBUF_SYS);
    sfbuf_DestroySjSub(sfd, SFBUF_VSTM);
    sfbuf_DestroySjSub(sfd, SFBUF_ASTM);
}

static void sfbuf_DestroySjSub(SFD sfd, Sint32 bufno)
{
    SFBUF_OBJ *buf;
    SFBUF_RING *ring;
    SFBUF_OBJ *bufs;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    ring = &buf->u.ring;
    if (buf->type == SFBUF_TYPE_RING && ring->sup.sj != NULL) {
        ring->sup.sj->vtbl->Destroy(ring->sup.sj);
        ring->sup.sj = NULL;
    }
}

static void sfbuf_InitVfrmBuf(SFD sfd, SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno)
{
    SFBUF_OBJ *buf;
    SFBUF_VFRMBUF *vfrm;
    Sint8 **ptr;
    Sint32 *size;
    Sint32 i;

    buf = &bufs[bufno];
    ptr = &ptrs[bufno];
    size = &bsize[bufno];
    vfrm = &buf->u.vfrm;
    sfbuf_InitBufData(buf, SFBUF_TYPE_VFRM, *size != 0);
    vfrm->buf = *ptr;
    vfrm->bsize = *size;
    vfrm->unused[0] = 0;
    vfrm->unused[1] = 0;
    vfrm->vfrm = sfd->vfrm;
    for (i = SFD_VFRM_NUM - 1; i >= 0; i--) {
        sfd->vfrm[i].set = 0;
    }
}

static void sfbuf_InitAringBuf(SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno)
{
    SFBUF_OBJ *buf;
    SFBUF_ARING *aring;
    Sint8 **ptr;
    Sint32 *size;

    buf = &bufs[bufno];
    ptr = &ptrs[bufno];
    size = &bsize[bufno];
    aring = &buf->u.aring;
    sfbuf_InitBufData(buf, SFBUF_TYPE_ARING, *size != 0);
    aring->buf = *ptr;
    aring->bsize = *size;
    aring->info = 0;
    aring->nbit = 0;
    aring->nch = 0;
    aring->ch[0] = NULL;
    aring->ch[1] = NULL;
    aring->len = 0;
    aring->widx = 0;
    aring->ridx = 0;
    aring->wtot = 0;
    aring->rtot = 0;
}

/* the decoded audio's format, which splits the memory between the channels */
void SFBUF_FixAringBuf(SFD sfd, Sint32 bufno, Sint32 nbit, Sint32 nch, Sint32 info)
{
    SFBUF_ARING *aring;
    Sint32 nbyte;
    Sint32 size;
    Sint8 *top;

    aring = &sfd->buf[bufno].u.aring;
    size = aring->bsize;
    top = aring->buf;
    if (nch >= 2) {
        size = size / nch;
    }
    nbyte = (nbit + 7) / 8;
    aring->nbit = nbit;
    aring->nch = nch;
    aring->info = info;
    aring->ch[0] = top;
    aring->ch[1] = top + size;
    aring->len = size / nbyte;
}

static void sfbuf_InitUoSjBuf(SFBUF_OBJ *bufs, Sint8 **ptrs, Sint32 *bsize, Sint32 bufno)
{
    SFBUF_OBJ *buf;
    SFUO_CH *uoch;

    buf = &bufs[bufno];
    uoch = buf->u.uoch;
    sfbuf_InitBufData(buf, SFBUF_TYPE_UOCH, 1);
    sfbuf_InitUoSj(uoch);
}

static void sfbuf_InitBufData(SFBUF_OBJ *buf, Sint32 type, Sint32 setup)
{
    buf->type = type;
    buf->setup = setup;
    buf->prep_flg = 0;
    buf->term_flg = 0;
    buf->wtrn = SFTRN_NUM;
    buf->rtrn = SFTRN_NUM;
}

static void sfbuf_InitUoSj(SFUO_CH *uoch)
{
    Sint32 i;

    for (i = 0; i < SFUO_CH_NUM; i++, uoch++) {
        uoch->sj = NULL;
        uoch->fn = NULL;
        uoch->sysfn = NULL;
        uoch->sysobj = NULL;
    }
}

/* the joint for the stream the handle's first decoder reads */
Sint32 SFBUF_SetSupplySj(SFD sfd, SFBUF_SUPSJ *sup)
{
    Sint32 bufno;

    if (sfbuf_ChkSupSj(sup) != 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_SUPSJ_TYPE);
    }
    if (SFTRN_IsSetup(sfd, SFTRN_SD) != 0) {
        bufno = SFBUF_SYS;
    } else if (SFTRN_IsSetup(sfd, SFTRN_VD) != 0) {
        bufno = SFBUF_VSTM;
    } else if (SFTRN_IsSetup(sfd, SFTRN_AD) != 0) {
        bufno = SFBUF_ASTM;
    } else {
        bufno = SFBUF_SYS;
    }
    return sfbuf_SetSupplySjSub(sfd, sup, bufno);
}

/* an SJRBF's needs its memory */
static Sint32 sfbuf_ChkSupSj(SFBUF_SUPSJ *sup)
{
    if (sup->sj == NULL) {
        return -1;
    }
    if (sup->type == SFBUF_SUPSJ_RBF) {
        if (sup->buf == NULL) {
            return -1;
        }
        if (sup->bsize <= 0) {
            return -1;
        }
        if (sup->unused > 0) {
            return -1;
        }
    }
    return 0;
}

static Sint32 sfbuf_SetSupplySjSub(SFD sfd, SFBUF_SUPSJ *sup, Sint32 bufno)
{
    SFBUF_OBJ *buf;
    SFBUF_RING *ring;
    SFBUF_OBJ *bufs;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    ring = &buf->u.ring;
    if (buf->type != SFBUF_TYPE_SUPSJ) {
        return SFLIB_SetErr(sfd, SFD_ERR_SUPSJ_HASBUF);
    }
    sfbuf_SetSupSj(ring, sup, buf, sup->sj != NULL);
    return 0;
}

static void sfbuf_SetSupSj(SFBUF_RING *ring, SFBUF_SUPSJ *sup, SFBUF_OBJ *buf, Sint32 setup)
{
    SFLIB_CS cs;

    SFLIB_LockCs(&cs);
    buf->setup = setup;
    ring->sup = *sup;
    sfbuf_InitConti(&ring->conti);
    ring->wtot = 0;
    ring->rtot = 0;
    SFPTS_InitPtsQue(&ring->ptsque);
    SFLIB_UnlockCs(&cs);
}

static void sfbuf_InitConti(SFBUF_CONTI *conti)
{
    conti->adr = NULL;
    conti->end = NULL;
}

void SFBUF_SetUoch(SFD sfd, Sint32 bufno, Sint32 ch, SFUO_CH *uoch)
{
    SFUO_CH *uo;

    uo = sfd->buf[bufno].u.uoch;
    uo += ch;
    *uo = *uoch;
}

void SFBUF_GetUoch(SFD sfd, Sint32 bufno, Sint32 ch, SFUO_CH *uoch)
{
    SFUO_CH *uo;

    uo = sfd->buf[bufno].u.uoch;
    uo += ch;
    *uoch = *uo;
}

void SFBUF_GetRingSj(SFD sfd, Sint32 bufno, SJ *sj)
{
    SFBUF_RING *ring;

    ring = &sfd->buf[bufno].u.ring;
    *sj = ring->sup.sj;
}

Sint32 SFBUF_RingGetWrite(SFD sfd, Sint32 bufno, SFBUF_RINGCK *rck)
{
    return sfbuf_RingGetSub(sfd, bufno, rck, SJ_LIN_FREE);
}

Sint32 SFBUF_RingGetRead(SFD sfd, Sint32 bufno, SFBUF_RINGCK *rck)
{
    return sfbuf_RingGetSub(sfd, bufno, rck, SJ_LIN_DATA);
}

/* a line of the ring, without taking it */
static Sint32 sfbuf_RingGetSub(SFD sfd, Sint32 bufno, SFBUF_RINGCK *rck, Sint32 lin)
{
    SFLIB_CS cs;
    SJCK ck1;
    SJCK ck2;
    SFBUF_OBJ *buf;
    SFBUF_RING *ring;
    SJ sj;
    SFBUF_OBJ *bufs;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    ring = &buf->u.ring;
    rck->ck[0].data = NULL;
    rck->ck[0].len = 0;
    rck->ck[1].data = NULL;
    rck->ck[1].len = 0;
    rck->unused1 = NULL;
    rck->unused2[0] = 0;
    rck->unused2[1] = 0;
    sj = ring->sup.sj;
    if (buf->setup == 0 || sj == NULL) {
        return 0;
    }
    SFLIB_LockCs(&cs);
    sfbuf_PeekChunk(sj, lin, &ck1, &ck2);
    rck->ck[0].data = ck1.data;
    rck->ck[0].len = ck1.len;
    rck->ck[1].data = ck2.data;
    rck->ck[1].len = ck2.len;
    SFLIB_UnlockCs(&cs);
    return 0;
}

Sint32 SFBUF_RingAddWrite(SFD sfd, Sint32 bufno, Sint32 nbyte, Sint32 unused)
{
    return sfbuf_RingAddSub(sfd, bufno, nbyte, SJ_LIN_FREE);
}

Sint32 SFBUF_RingAddRead(SFD sfd, Sint32 bufno, Sint32 nbyte)
{
    return sfbuf_RingAddSub(sfd, bufno, nbyte, SJ_LIN_DATA);
}

/* moves nbyte of the line to the other, in up to two chunks (the second from the ring's top) */
static Sint32 sfbuf_RingAddSub(SFD sfd, Sint32 bufno, Sint32 nbyte, Sint32 lin)
{
    SFLIB_CS cs;
    SFBUF_OBJ *buf;
    SFBUF_RING *ring;
    SJ sj;
    Sint32 n;
    Sint32 rest;
    Sint32 ecode;
    SFBUF_OBJ *bufs;

    ecode = 0;
    bufs = sfd->buf;
    buf = &bufs[bufno];
    ring = &buf->u.ring;
    sj = ring->sup.sj;
    if (nbyte == 0) {
        return 0;
    }
    if (buf->setup == 0 || sj == NULL) {
        return 0;
    }
    SFLIB_LockCs(&cs);
    n = sfbuf_MoveChunk(sj, lin, nbyte);
    if (n < nbyte) {
        rest = nbyte - n;
        if (sfbuf_MoveChunk(sj, lin, rest) < rest) {
            ecode = SFLIB_SetErr(sfd, SFD_ERR_RING_MOVE);
        }
    }
    if (lin == SJ_LIN_DATA) {
        if (bufno == SFBUF_VSTM) {
            sfbuf_ResetConti(ring);
        }
        if (ring->rtot >= 0) {
            ring->rtot += nbyte;
        }
    } else {
        if (ring->wtot >= 0) {
            ring->wtot += nbyte;
        }
    }
    sfd->run_flg = 1;
    SFLIB_UnlockCs(&cs);
    return ecode;
}

/* drops the delimiter once the data it was found in is read */
static void sfbuf_ResetConti(SFBUF_RING *ring)
{
    SJCK ck1;
    SJCK ck2;
    SFBUF_CONTI *conti;

    conti = &ring->conti;
    sfbuf_PeekChunk(ring->sup.sj, SJ_LIN_DATA, &ck1, &ck2);
    if (conti->adr >= ck1.data && conti->adr < ck1.data + ck1.len) {
        return;
    }
    if (conti->adr >= ck2.data && conti->adr < ck2.data + ck2.len) {
        return;
    }
    conti->adr = NULL;
    conti->end = NULL;
}

/* all of a line, in up to two chunks, put back; returns its bytes */
static Sint32 sfbuf_PeekChunk(SJ sj, Sint32 lin, SJCK *ck1, SJCK *ck2)
{
    Sint32 n;

    n = sj->vtbl->GetNumData(sj, lin);
    sj->vtbl->GetChunk(sj, lin, SJCK_LEN_MAX, ck1);
    if (ck1->len < n) {
        sj->vtbl->GetChunk(sj, lin, SJCK_LEN_MAX, ck2);
        sj->vtbl->UngetChunk(sj, lin, ck2);
    } else {
        ck2->data = NULL;
        ck2->len = 0;
    }
    sj->vtbl->UngetChunk(sj, lin, ck1);
    return n;
}

static Sint32 sfbuf_MoveChunk(SJ sj, Sint32 lin, Sint32 nbyte)
{
    SJCK ck;
    Sint32 olin;

    olin = (lin == SJ_LIN_FREE) ? SJ_LIN_DATA : SJ_LIN_FREE;
    sj->vtbl->GetChunk(sj, lin, nbyte, &ck);
    sj->vtbl->PutChunk(sj, olin, &ck);
    return ck.len;
}

void SFBUF_RingGetDlm(SFD sfd, Sint32 bufno, Sint8 **adr, Sint8 **end)
{
    SFLIB_CS cs;
    SFBUF_CONTI *conti;

    conti = &sfd->buf[bufno].u.ring.conti;
    SFLIB_LockCs(&cs);
    *adr = conti->adr;
    *end = conti->end;
    SFLIB_UnlockCs(&cs);
}

void SFBUF_RingSetDlm(SFD sfd, Sint32 bufno, Sint8 *adr, Sint8 *end)
{
    SFLIB_CS cs;
    SFBUF_CONTI *conti;

    conti = &sfd->buf[bufno].u.ring.conti;
    SFLIB_LockCs(&cs);
    conti->adr = adr;
    conti->end = end;
    SFLIB_UnlockCs(&cs);
}

Sint32 SFBUF_GetRingBufSiz(SFD sfd, Sint32 bufno)
{
    SFBUF_RING *ring;

    ring = &sfd->buf[bufno].u.ring;
    return ring->sup.bsize;
}

Sint32 SFBUF_GetRTot(SFD sfd, Sint32 bufno)
{
    SFBUF_RING *ring;

    ring = &sfd->buf[bufno].u.ring;
    return ring->rtot;
}

/* a supplied joint's writes aren't counted: the bytes read and those still in it */
Sint32 SFBUF_GetWTot(SFD sfd, Sint32 bufno)
{
    SFLIB_CS cs;
    SFBUF_RING *ring;
    Sint32 wtot;
    Sint32 rtot;

    ring = &sfd->buf[bufno].u.ring;
    SFLIB_LockCs(&cs);
    wtot = ring->wtot;
    rtot = ring->rtot;
    if (wtot == 0 && rtot != 0) {
        wtot = rtot + ring->sup.sj->vtbl->GetNumData(ring->sup.sj, SJ_LIN_DATA);
    }
    if (wtot < 0) {
        wtot = 0x7FFFFFFF;
    }
    SFLIB_UnlockCs(&cs);
    return wtot;
}

Sint32 SFBUF_RingGetSj(SFD sfd, Sint32 bufno, SJ *sj)
{
    SFBUF_OBJ *bufs;
    SFBUF_OBJ *buf;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    *sj = NULL;
    if (buf->setup == 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_BUF_NOBUF);
    }
    *sj = buf->u.ring.sup.sj;
    return 0;
}

/* bytes read from the joint directly */
void SFBUF_AddRtotSj(SFD sfd, Sint32 bufno, Sint32 nbyte)
{
    SFBUF_RING *ring;

    ring = &sfd->buf[bufno].u.ring;
    if (ring->rtot >= 0) {
        ring->rtot += nbyte;
    }
}

Sint32 SFBUF_AringGetWrite(SFD sfd, Sint32 bufno, SFBUF_ARINGCK *ack)
{
    SFLIB_CS cs;
    SFBUF_OBJ *bufs;
    SFBUF_OBJ *buf;
    SFBUF_ARING *aring;
    Sint32 info;
    Sint32 nbit;
    Sint32 nch;
    Sint8 *ch0;
    Sint8 *ch1;
    Sint32 len;
    Sint32 widx;
    Sint32 ridx;
    Sint32 wtot;
    Sint32 rtot;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    if (buf->setup == 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_BUF_NOBUF);
    }
    aring = &buf->u.aring;
    SFLIB_LockCs(&cs);
    info = aring->info;
    nbit = aring->nbit;
    nch = aring->nch;
    ch0 = aring->ch[0];
    ch1 = aring->ch[1];
    len = aring->len;
    widx = aring->widx;
    ridx = aring->ridx;
    wtot = aring->wtot;
    rtot = aring->rtot;
    SFLIB_UnlockCs(&cs);
    ack->info = info;
    ack->nbit = nbit;
    ack->nch = nch;
    ack->wtot = wtot;
    ack->rtot = rtot;
    if (wtot >= rtot + len) {
        ack->len[0] = 0;
        ack->adr[0][0] = NULL;
        ack->adr[0][1] = NULL;
        ack->len[1] = 0;
        ack->adr[1][0] = NULL;
        ack->adr[1][1] = NULL;
    } else if (widx < ridx) {
        ack->len[0] = ridx - widx;
        ack->adr[0][0] = (nbit <= 8) ? ch0 + widx : ch0 + widx * 2;
        ack->adr[0][1] = (nbit <= 8) ? ch1 + widx : ch1 + widx * 2;
        ack->len[1] = 0;
        ack->adr[1][0] = NULL;
        ack->adr[1][1] = NULL;
    } else {
        ack->len[0] = len - widx;
        ack->adr[0][0] = (nbit <= 8) ? ch0 + widx : ch0 + widx * 2;
        ack->adr[0][1] = (nbit <= 8) ? ch1 + widx : ch1 + widx * 2;
        ack->len[1] = ridx;
        ack->adr[1][0] = ch0;
        ack->adr[1][1] = ch1;
    }
    return 0;
}

Sint32 SFBUF_AringAddWrite(SFD sfd, Sint32 bufno, Sint32 nsmpl)
{
    SFLIB_CS cs;
    SFBUF_OBJ *bufs;
    SFBUF_OBJ *buf;
    SFBUF_ARING *aring;
    Sint32 ecode;

    ecode = 0;
    bufs = sfd->buf;
    buf = &bufs[bufno];
    if (nsmpl == 0) {
        return 0;
    }
    if (buf->setup == 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_BUF_NOBUF);
    }
    aring = &buf->u.aring;
    SFLIB_LockCs(&cs);
    aring->widx += nsmpl;
    if (aring->widx >= aring->len) {
        aring->widx -= aring->len;
    }
    aring->wtot += nsmpl;
    if (aring->wtot > aring->rtot + aring->len) {
        ecode = SFLIB_SetErr(sfd, SFD_ERR_ARING_WRITE);
    }
    sfd->run_flg = 1;
    SFLIB_UnlockCs(&cs);
    return ecode;
}

Sint32 SFBUF_AringGetRead(SFD sfd, Sint32 bufno, SFBUF_ARINGCK *ack)
{
    SFLIB_CS cs;
    SFBUF_OBJ *bufs;
    SFBUF_OBJ *buf;
    SFBUF_ARING *aring;
    Sint32 info;
    Sint32 nbit;
    Sint32 nch;
    Sint8 *ch0;
    Sint8 *ch1;
    Sint32 len;
    Sint32 widx;
    Sint32 ridx;
    Sint32 wtot;
    Sint32 rtot;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    if (buf->setup == 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_BUF_NOBUF);
    }
    aring = &buf->u.aring;
    SFLIB_LockCs(&cs);
    info = aring->info;
    nbit = aring->nbit;
    nch = aring->nch;
    ch0 = aring->ch[0];
    ch1 = aring->ch[1];
    len = aring->len;
    widx = aring->widx;
    ridx = aring->ridx;
    wtot = aring->wtot;
    rtot = aring->rtot;
    SFLIB_UnlockCs(&cs);
    ack->info = info;
    ack->nbit = nbit;
    ack->nch = nch;
    ack->wtot = wtot;
    ack->rtot = rtot;
    if (rtot >= wtot) {
        ack->len[0] = 0;
        ack->adr[0][0] = NULL;
        ack->adr[0][1] = NULL;
        ack->len[1] = 0;
        ack->adr[1][0] = NULL;
        ack->adr[1][1] = NULL;
    } else if (ridx < widx) {
        ack->len[0] = widx - ridx;
        ack->adr[0][0] = (nbit <= 8) ? ch0 + ridx : ch0 + ridx * 2;
        ack->adr[0][1] = (nbit <= 8) ? ch1 + ridx : ch1 + ridx * 2;
        ack->len[1] = 0;
        ack->adr[1][0] = NULL;
        ack->adr[1][1] = NULL;
    } else {
        ack->len[0] = len - ridx;
        ack->adr[0][0] = (nbit <= 8) ? ch0 + ridx : ch0 + ridx * 2;
        ack->adr[0][1] = (nbit <= 8) ? ch1 + ridx : ch1 + ridx * 2;
        ack->len[1] = widx;
        ack->adr[1][0] = ch0;
        ack->adr[1][1] = ch1;
    }
    return 0;
}

Sint32 SFBUF_AringAddRead(SFD sfd, Sint32 bufno, Sint32 nsmpl)
{
    SFLIB_CS cs;
    SFBUF_OBJ *bufs;
    SFBUF_OBJ *buf;
    SFBUF_ARING *aring;
    Sint32 ecode;

    ecode = 0;
    bufs = sfd->buf;
    buf = &bufs[bufno];
    if (nsmpl == 0) {
        return 0;
    }
    if (buf->setup == 0) {
        return SFLIB_SetErr(sfd, SFD_ERR_BUF_NOBUF);
    }
    aring = &buf->u.aring;
    SFLIB_LockCs(&cs);
    aring->ridx += nsmpl;
    if (aring->ridx >= aring->len) {
        aring->ridx -= aring->len;
    }
    aring->rtot += nsmpl;
    if (aring->rtot > aring->wtot) {
        ecode = SFLIB_SetErr(sfd, SFD_ERR_ARING_READ);
    }
    sfd->run_flg = 1;
    SFLIB_UnlockCs(&cs);
    return ecode;
}

Sint32 SFBUF_VfrmGetWrite(SFD sfd, Sint32 bufno, void **frm)
{
    return 0;
}

Sint32 SFBUF_VfrmAddWrite(SFD sfd, Sint32 bufno, void *frm)
{
    sfd->run_flg = 1;
    return 0;
}

/* frames come from the transfer writing the buffer */
Sint32 SFBUF_VfrmGetRead(SFD sfd, Sint32 bufno, void **frm)
{
    SFBUF_OBJ *bufs;
    SFBUF_OBJ *buf;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    if (buf->setup == 0) {
        return SFTRN_CallTrtTrif(sfd, buf->wtrn, SFTRN_FN_GETFRM, (Sint32)frm, 0);
    }
    return 0;
}

Sint32 SFBUF_VfrmAddRead(SFD sfd, Sint32 bufno, void *frm)
{
    SFBUF_OBJ *bufs;
    SFBUF_OBJ *buf;
    Sint32 ecode;

    bufs = sfd->buf;
    buf = &bufs[bufno];
    ecode = 0;
    if (buf->setup == 0) {
        ecode = SFTRN_CallTrtTrif(sfd, buf->wtrn, SFTRN_FN_RELFRM, (Sint32)frm, 0);
    }
    sfd->run_flg = 1;
    return ecode;
}

void SFBUF_SetPrepFlg(SFD sfd, Sint32 bufno, Sint32 flg)
{
    SFBUF_OBJ *buf;

    buf = &sfd->buf[bufno];
    buf->prep_flg = flg;
}

Sint32 SFBUF_GetPrepFlg(SFD sfd, Sint32 bufno)
{
    SFBUF_OBJ *buf;

    buf = &sfd->buf[bufno];
    return buf->prep_flg;
}

void SFBUF_SetTermFlg(SFD sfd, Sint32 bufno, Sint32 flg)
{
    SFBUF_OBJ *buf;

    buf = &sfd->buf[bufno];
    buf->term_flg = flg;
}

Sint32 SFBUF_GetTermFlg(SFD sfd, Sint32 bufno)
{
    SFBUF_OBJ *buf;

    buf = &sfd->buf[bufno];
    return buf->term_flg;
}

Sint32 SFBUF_RingGetDataSiz(SFD sfd, Sint32 bufno)
{
    SFBUF_RINGCK rck;

    SFBUF_RingGetRead(sfd, bufno, &rck);
    return rck.ck[0].len + rck.ck[1].len;
}

Sint32 SFBUF_RingGetFreeSiz(SFD sfd, Sint32 bufno)
{
    SFBUF_RINGCK rck;

    SFBUF_RingGetWrite(sfd, bufno, &rck);
    return rck.ck[0].len + rck.ck[1].len;
}
