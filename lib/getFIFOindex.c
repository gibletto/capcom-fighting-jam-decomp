/* CRI Sofdec's SFMPVP: the video decoded by SCE's libmpeg, which reads it through the IPU from a ring of 2048-byte
   elements (the video input buffer of SCE's streaming sample) */
#include "cri_sfd.h"
#include "cri_uty.h"
#include "eekernel.h"
#include "eeregs.h"
#include "stddef.h"
#include "string.h"

/* the ring's elements and time stamps */
#define SFMPVP_VIBUF_NELM 256
#define SFMPVP_VIBUF_NTS 512

/* an address rounded up to 64 bytes */
#define SFMPVP_ALIGN64(adr) ((Sint8 *)(((Sint32)(adr) + 63) & ~63))

/* whether i is one of the len elements of a ring of n from start on */
#define IsInRegion(i, start, len, n) (0 <= ((i) + (n) - (start)) % (n) && ((i) + (n) - (start)) % (n) < (len))

static int getFIFOindex(ViBuf *f, void *addr);
static void setD3_CHCR(unsigned int val);
static void setD4_CHCR(unsigned int val);
static void scTag2(long128 *q, void *addr, unsigned int id, unsigned int qwc);
static int viBufCreate(ViBuf *f, long128 *data, long128 *tag, int size, TimeStamp *ts, int n_ts);
static int viBufReset(ViBuf *f);
static void viBufBeginPut(ViBuf *f, unsigned char **ptr0, int *len0, unsigned char **ptr1, int *len1);
static void viBufEndPut(ViBuf *f, int size);
static int viBufUnput(ViBuf *f, int size);
static int viBufAddDMA(ViBuf *f);
static int viBufStopDMA(ViBuf *f);
static int viBufRestartDMA(ViBuf *f);
static int viBufDelete(ViBuf *f);
static void viBufFlush(ViBuf *f);
static int mpegError(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);
static Sint32 sfmpvp_PutVibuf(ViBuf *f, const Sint8 *adr, Sint32 len);
static int mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);
static int mpegStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);
static int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);
static void sfmpvp_SaveMpvp(SFD sfd);
static void sfmpvp_RestoreMpvp(SFD sfd);
static int copy2area(unsigned char *pd0, int d0, unsigned char *pd1, int d1, const unsigned char *ps0, int s0,
                     const unsigned char *ps1, int s1);
static void sfmpvp_ConsumePsc(SFD sfd);

static Sint32 sfmpvp_scempeg_useflag = 1;

/* four sequence end codes, which end a picture libmpeg has no more data for */
static const Uint8 sfmpvp_abort_data[16] = {0, 0, 1, 0xB7, 0, 0, 1, 0xB7, 0, 0, 1, 0xB7, 0, 0, 1, 0xB7};

static sceMpeg sfmpvp_bkup_buf; /* the decoder kept over a reset */
static Sint32 sfmpvp_cb_error;
static sceMpegCbDataError sfmpvp_dataerror;

/* the element at a DMA address, or 0 for the address past the tag that closes the ring */
static int getFIFOindex(ViBuf *f, void *addr)
{
    if (addr == DmaAddr(f->n * 16 + (unsigned int)f->tag + 16)) {
        return 0;
    }
    return ((char *)addr - (char *)f->data) / VIBUF_ELM_SIZE;
}

static void setD3_CHCR(unsigned int val)
{
    DIntr();
    *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
    *D3_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
    EIntr();
}

static void setD4_CHCR(unsigned int val)
{
    DIntr();
    *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
    *D4_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
    EIntr();
}

/* writes a DMA tag */
static void scTag2(long128 *q, void *addr, unsigned int id, unsigned int qwc)
{
    *(unsigned long *)q = (unsigned long)(unsigned int)addr << 32 | (unsigned long)id << 28 | (unsigned long)qwc;
}

static int viBufCreate(ViBuf *f, long128 *data, long128 *tag, int size, TimeStamp *ts, int n_ts)
{
    struct SemaParam param;

    f->data = data;
    f->tag = UncAddr(tag);
    f->n = size;
    f->buffSize = size * VIBUF_ELM_SIZE;
    f->ts = ts;
    f->n_ts = n_ts;
    param.initCount = 1;
    param.maxCount = 1;
    f->sema = CreateSema(&param);
    viBufReset(f);
    f->totalBytes = 0;
    return 1;
}

/* empties the ring: every tag refers to its element, and the last leads back to the first */
static int viBufReset(ViBuf *f)
{
    int i;

    f->dmaStart = 0;
    f->dmaN = 0;
    f->readBytes = 0;
    f->isActive = 1;
    f->count_ts = 0;
    f->wt_ts = 0;
    for (i = 0; i < f->n_ts; i++) {
        f->ts[i].pts = -1;
        f->ts[i].dts = -1;
        f->ts[i].pos = 0;
        f->ts[i].len = 0;
    }
    for (i = 0; i < f->n; i++) {
        scTag2(f->tag + i, DmaAddr(VIBUF_ELM_SIZE * i + (unsigned int)f->data), DMA_ID_REF, VIBUF_ELM_SIZE / 16);
    }
    scTag2(f->tag + i, DmaAddr(f->tag), DMA_ID_NEXT, 0);
    *D4_QWC = 0;
    *D4_MADR = (unsigned int)DmaAddr(f->data);
    *D4_TADR = (unsigned int)DmaAddr(f->tag);
    setD4_CHCR(0 << 8 | 1 << 2 | 1);
    return 1;
}

/* the space to put data in, in two pieces where it wraps; two elements are always left free */
static void viBufBeginPut(ViBuf *f, unsigned char **ptr0, int *len0, unsigned char **ptr1, int *len1)
{
    int pos;
    int room;
    int space;
    int rest;

    WaitSema(f->sema);
    pos = (f->dmaStart + f->dmaN) * VIBUF_ELM_SIZE + f->readBytes;
    room = (f->n - f->dmaN - 2) * VIBUF_ELM_SIZE;
    space = room - f->readBytes;
    pos %= f->buffSize;
    rest = f->buffSize - pos;
    if (rest >= space) {
        *ptr0 = (unsigned char *)f->data + pos;
        *len0 = space;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = (unsigned char *)f->data + pos;
        *len0 = rest;
        *ptr1 = (unsigned char *)f->data;
        *len1 = space - (f->buffSize - pos);
    }
    SignalSema(f->sema);
}

static void viBufEndPut(ViBuf *f, int size)
{
    WaitSema(f->sema);
    f->readBytes += size;
    f->totalBytes += size;
    SignalSema(f->sema);
}

static int viBufUnput(ViBuf *f, int size)
{
    WaitSema(f->sema);
    f->readBytes -= size;
    f->totalBytes -= size;
    if (f->readBytes < 0) {
        for (;;) {
        }
    }
    SignalSema(f->sema);
    return size;
}

/* gives the DMA the whole elements put since the last call, after taking back those it has read */
static int viBufAddDMA(ViBuf *f)
{
    int i;
    int index;
    int id;
    int last;
    unsigned int d4chcr;
    int isNewData;
    int consume;
    int read_start;
    int read_n;

    isNewData = 0;
    WaitSema(f->sema);
    if (!f->isActive) {
        SignalSema(f->sema);
        return 0;
    }
    setD4_CHCR(0 << 8 | 1 << 2 | 1);
    d4chcr = *D4_CHCR;
    index = getFIFOindex(f, (void *)*D4_MADR);
    consume = (index + f->n - f->dmaStart) % f->n;
    f->dmaStart = (f->dmaStart + consume) % f->n;
    f->dmaN -= consume;
    read_start = (f->dmaStart + f->dmaN) % f->n;
    read_n = f->readBytes / VIBUF_ELM_SIZE;
    f->readBytes %= VIBUF_ELM_SIZE;
    if (read_n > 0) {
        last = (f->dmaStart + f->dmaN + f->n - 1) % f->n;
        scTag2(f->tag + last, (char *)f->data + VIBUF_ELM_SIZE * last, DMA_ID_REF, VIBUF_ELM_SIZE / 16);
        isNewData = 1;
    }
    index = read_start;
    for (i = 0; i < read_n; i++) {
        id = i == read_n - 1 ? DMA_ID_REFE : DMA_ID_REF;
        scTag2(f->tag + index, (char *)f->data + VIBUF_ELM_SIZE * index, id, VIBUF_ELM_SIZE / 16);
        index = (index + 1) % f->n;
    }
    f->dmaN += read_n;
    if (f->dmaN) {
        if (isNewData) {
            d4chcr = (d4chcr & 0x0FFFFFFF) | DMA_ID_REF << 28;
        }
        setD4_CHCR(d4chcr | 0x100);
    }
    SignalSema(f->sema);
    return 1;
}

/* stops the DMA to the IPU and from it, keeping their registers */
static int viBufStopDMA(ViBuf *f)
{
    WaitSema(f->sema);
    f->isActive = 0;
    setD4_CHCR(0 << 8 | 1 << 2 | 1);
    f->env.d4madr = *D4_MADR;
    f->env.d4tadr = *D4_TADR;
    f->env.d4qwc = *D4_QWC;
    f->env.d4chcr = *D4_CHCR;
    while (*IPU_CTRL & 0xF0) {
    }
    setD3_CHCR(0 << 8 | 0);
    f->env.d3madr = *D3_MADR;
    f->env.d3qwc = *D3_QWC;
    f->env.d3chcr = *D3_CHCR;
    f->env.ipubp = *IPU_BP;
    f->env.ipuctrl = *IPU_CTRL;
    SignalSema(f->sema);
    return 1;
}

/* restarts both from the kept registers, with the data the IPU had taken in but not decoded sent again */
static int viBufRestartDMA(ViBuf *f)
{
    int bp;
    int fp;
    int ifc;
    unsigned int d4madr_next;
    unsigned int d4qwc_next;
    unsigned int d4tadr_next;
    unsigned int d4chcr_next;
    int index;
    int index_next;
    int id;

    WaitSema(f->sema);
    bp = f->env.ipubp & 0x7F;
    fp = (f->env.ipubp >> 16) & 3;
    ifc = (f->env.ipubp >> 8) & 0xF;
    d4madr_next = f->env.d4madr - ((fp + ifc) << 4);
    d4qwc_next = f->env.d4qwc + (fp + ifc);
    d4tadr_next = f->env.d4tadr;
    d4chcr_next = f->env.d4chcr | 0x100;
    if (d4madr_next < (unsigned int)f->data) {
        d4qwc_next = ((unsigned int)f->data - d4madr_next) >> 4;
        d4madr_next += f->n * VIBUF_ELM_SIZE;
        d4tadr_next = (unsigned int)DmaAddr(f->tag);
        id = f->env.d4madr == (unsigned int)f->data ||
             f->env.d4madr == (unsigned int)f->data + f->n * VIBUF_ELM_SIZE ? DMA_ID_REFE : DMA_ID_REF;
        d4chcr_next = (f->env.d4chcr & 0x0FFFFFFF) | id << 28 | 0x100;
        if (!IsInRegion(0, f->dmaStart, f->dmaN, f->n)) {
            f->dmaStart = f->n - 1;
            f->dmaN++;
        }
    } else {
        index = getFIFOindex(f, (void *)f->env.d4madr);
        index_next = getFIFOindex(f, (void *)d4madr_next);
        if (index != index_next) {
            d4qwc_next = ((unsigned int)f->data + VIBUF_ELM_SIZE * index - d4madr_next) >> 4;
            d4tadr_next = (unsigned int)DmaAddr(index * 16 + (unsigned int)f->tag);
            id = (unsigned int)f->data + (f->env.d4madr - (unsigned int)f->data) % (f->n * VIBUF_ELM_SIZE) ==
                 (unsigned int)f->data + (f->dmaStart + f->dmaN) % f->n * VIBUF_ELM_SIZE ? DMA_ID_REFE : DMA_ID_REF;
            d4chcr_next = (f->env.d4chcr & 0x0FFFFFFF) | id << 28 | 0x100;
            if (!IsInRegion(index_next, f->dmaStart, f->dmaN, f->n)) {
                f->dmaStart = index_next;
                f->dmaN++;
            }
        }
    }
    if (f->env.d3madr && f->env.d3qwc) {
        *D3_MADR = f->env.d3madr;
        *D3_QWC = f->env.d3qwc;
        setD3_CHCR(f->env.d3chcr | 0x100);
    }
    while (sceIpuIsBusy()) {
    }
    sceIpuBCLR(bp);
    while (sceIpuIsBusy()) {
    }
    *D4_MADR = d4madr_next;
    *D4_TADR = d4tadr_next;
    *D4_QWC = d4qwc_next;
    if (f->dmaN) {
        setD4_CHCR(d4chcr_next);
    }
    *IPU_CTRL = f->env.ipuctrl;
    f->isActive = 1;
    SignalSema(f->sema);
    return 1;
}

static int viBufDelete(ViBuf *f)
{
    setD4_CHCR(0 << 8 | 1 << 2 | 1);
    *D4_QWC = 0;
    *D4_MADR = 0;
    *D4_TADR = 0;
    DeleteSema(f->sema);
    return 1;
}

/* rounds the data put up to whole elements, with four bytes more */
static void viBufFlush(ViBuf *f)
{
    WaitSema(f->sema);
    f->readBytes = (f->readBytes + 4 + VIBUF_ELM_SIZE - 1) / VIBUF_ELM_SIZE * VIBUF_ELM_SIZE;
    SignalSema(f->sema);
}

void SFD_SetSceMpeg(Sint32 sw)
{
    sfmpvp_scempeg_useflag = sw;
}

Sint32 SFMPVP_IsSceMpegUsed(SFD sfd)
{
    SFMPV_OBJ *work;

    work = sfd->trn[SFTRN_VD].work.adr;
    return work->mpvp.used != 0;
}

void SFMPVP_Init(void)
{
    if (sfmpvp_scempeg_useflag != 0) {
        sceMpegInit();
        UTY_MemsetByte(&sfmpvp_bkup_buf, 0, sizeof(sfmpvp_bkup_buf));
    }
}

void SFMPVP_GetViBufInf(SFD sfd, Sint32 *bufsize, Sint32 *wpos, Sint32 *dmapos, Sint32 *datasize)
{
    SFMPV_OBJ *work;
    ViBuf *f;

    work = sfd->trn[SFTRN_VD].work.adr;
    f = &work->mpvp.vibuf;
    *bufsize = f->buffSize;
    *dmapos = f->dmaStart * VIBUF_ELM_SIZE;
    *wpos = ((f->dmaStart + f->dmaN) * VIBUF_ELM_SIZE + f->readBytes) % f->buffSize;
    *datasize = f->dmaN * VIBUF_ELM_SIZE + f->readBytes;
}

/* libmpeg's work (three 4:2:0 frames and 10240 bytes), then the ring's elements, its tags and its time stamps, go in
   the reference frames' memory, each on 64 bytes */
void SFMPVP_Create(SFD sfd)
{
    SFMPV_OBJ *work;
    SFD_MPVPARA *para;
    SFMPVP_OBJ *mpvp;
    sceMpeg *mp;
    sceMpegCbDataError *err;
    Sint32 size;
    Sint8 *mpwork;
    Sint8 *data;
    Sint8 *tag;
    Sint8 *ts;
    Sint8 *buf;

    work = sfd->trn[SFTRN_VD].work.adr;
    para = &work->para;
    mpvp = &work->mpvp;
    mp = &mpvp->mp;
    err = &mpvp->err;
    if (sfmpvp_scempeg_useflag == 0) {
        mpvp->used = 0;
        return;
    }
    size = para->max_width * para->max_height * 9 / 2 + 0x2800;
    if (work->rfb[0] == NULL) {
        work->rfb[0] = SFMPVP_ALIGN64(para->rfb);
        buf = SFMPVP_ALIGN64(work->rfb[0] + size);
        work->rfb[1] = buf;
    } else {
        work->rfb[0] = SFMPVP_ALIGN64(work->rfb[0]);
        buf = SFMPVP_ALIGN64(work->rfb[1]);
        work->rfb[1] = buf;
    }
    data = work->rfb[1];
    mpwork = work->rfb[0];
    tag = SFMPVP_ALIGN64(data + SFMPVP_VIBUF_NELM * VIBUF_ELM_SIZE);
    ts = SFMPVP_ALIGN64(tag + (SFMPVP_VIBUF_NELM + 1) * sizeof(long128));
    if (SFPLY_GetResetFlg() != 1) {
        sceMpegCreate(mp, (unsigned char *)mpwork, size);
        sceMpegAddCallback(mp, sceMpegCbError, mpegError, sfd);
        sceMpegAddCallback(mp, sceMpegCbNodata, mpegNodata, sfd);
        sceMpegAddCallback(mp, sceMpegCbStopDMA, mpegStopDMA, sfd);
        sceMpegAddCallback(mp, sceMpegCbRestartDMA, mpegRestartDMA, sfd);
    } else {
        sfmpvp_RestoreMpvp(sfd);
    }
    viBufCreate(&mpvp->vibuf, (long128 *)data, (long128 *)tag, SFMPVP_VIBUF_NELM, (TimeStamp *)ts, SFMPVP_VIBUF_NTS);
    viBufAddDMA(&mpvp->vibuf);
    viBufStopDMA(&mpvp->vibuf);
    mpvp->used = 1;
    mpvp->npsc_last = 0;
    mpvp->npsc_new = 0;
    mpvp->npsc = 0;
    mpvp->tail[0] = 0;
    mpvp->tail[1] = 0;
    mpvp->tail[2] = 0;
    mpvp->decoding = 0;
    mpvp->abort = 0;
    mpvp->flush = 0;
    mpvp->endcode = 0;
    err->type = -1;
    err->errMessage = NULL;
}

Char8 *SFD_GetSceErrMessage(SFD sfd)
{
    SFMPV_OBJ *work;

    work = sfd->trn[SFTRN_VD].work.adr;
    return work->mpvp.err.errMessage;
}

static int mpegError(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    SFD sfd;
    SFMPV_OBJ *work;

    sfd = anyData;
    sfmpvp_cb_error = 1;
    sfmpvp_dataerror = cbdata->error;
    work = sfd->trn[SFTRN_VD].work.adr;
    work->mpvp.err = cbdata->error;
    SFLIB_SetErr(sfd, 0xFF000F40);
    return 1;
}

static Sint32 sfmpvp_PutVibuf(ViBuf *f, const Sint8 *adr, Sint32 len)
{
    unsigned char *pd0;
    int d0;
    unsigned char *pd1;
    int d1;
    Sint32 n;

    viBufBeginPut(f, &pd0, &d0, &pd1, &d1);
    n = copy2area(UncAddr(pd0), d0, UncAddr(pd1), d1, adr, len, NULL, 0);
    viBufEndPut(f, n);
    return n;
}

/* libmpeg wants more: gives the DMA what has been put, or ends the picture if there is nothing */
static int mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    SFD sfd;
    SFMPV_OBJ *work;
    ViBuf *f;
    SFMPVP_OBJ *mpvp;

    sfd = anyData;
    work = sfd->trn[SFTRN_VD].work.adr;
    f = &work->mpvp.vibuf;
    mpvp = &work->mpvp;
    viBufAddDMA(f);
    if (mpvp->decoding != 0 && f->dmaN == 0) {
        mpvp->abort = 1;
        sfmpvp_PutVibuf(f, sfmpvp_abort_data, sizeof(sfmpvp_abort_data));
        f->readBytes = f->buffSize;
        viBufAddDMA(f);
    }
    return 1;
}

static int mpegStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    SFD sfd;
    SFMPV_OBJ *work;

    sfd = anyData;
    work = sfd->trn[SFTRN_VD].work.adr;
    viBufStopDMA(&work->mpvp.vibuf);
    return 1;
}

static int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    SFD sfd;
    SFMPV_OBJ *work;

    sfd = anyData;
    work = sfd->trn[SFTRN_VD].work.adr;
    viBufRestartDMA(&work->mpvp.vibuf);
    return 1;
}

void SFMPVP_Destroy(SFD sfd)
{
    SFMPV_OBJ *work;

    if (SFMPVP_IsSceMpegUsed(sfd) != 0) {
        work = sfd->trn[SFTRN_VD].work.adr;
        viBufDelete(&work->mpvp.vibuf);
        if (SFPLY_GetResetFlg() != 1) {
            sceMpegDelete(&work->mpvp.mp);
        } else {
            sceMpegReset(&work->mpvp.mp);
            sfmpvp_SaveMpvp(sfd);
        }
    }
}

static void sfmpvp_SaveMpvp(SFD sfd)
{
    SFMPV_OBJ *work;

    work = sfd->trn[SFTRN_VD].work.adr;
    UTY_MemcpyByte(&sfmpvp_bkup_buf, &work->mpvp.mp, sizeof(sfmpvp_bkup_buf));
}

static void sfmpvp_RestoreMpvp(SFD sfd)
{
    SFMPV_OBJ *work;

    work = sfd->trn[SFTRN_VD].work.adr;
    UTY_MemcpyByte(&work->mpvp.mp, &sfmpvp_bkup_buf, sizeof(sfmpvp_bkup_buf));
}

/* the bytes taken, which is all or none */
Sint32 SFMPVP_Put(SFD sfd, Sint8 *adr, Sint32 len)
{
    SFMPV_OBJ *work;

    if (SFMPVP_IsSceMpegUsed(sfd) == 0) {
        return len;
    }
    work = sfd->trn[SFTRN_VD].work.adr;
    return sfmpvp_PutVibuf(&work->mpvp.vibuf, adr, len);
}

Sint32 SFMPVP_Unput(SFD sfd, Sint32 nbyte)
{
    SFMPV_OBJ *work;

    if (SFMPVP_IsSceMpegUsed(sfd) == 0) {
        return nbyte;
    }
    work = sfd->trn[SFTRN_VD].work.adr;
    return viBufUnput(&work->mpvp.vibuf, nbyte);
}

void SFMPVP_Flush(SFD sfd, Sint32 endcode)
{
    SFMPV_OBJ *work;
    SFMPVP_OBJ *mpvp;

    work = sfd->trn[SFTRN_VD].work.adr;
    viBufFlush(&work->mpvp.vibuf);
    mpvp = &work->mpvp;
    mpvp->endcode = endcode;
    mpvp->flush = 1;
}

/* copies two source pieces into two destination pieces, if they fit; the bytes copied */
static int copy2area(unsigned char *pd0, int d0, unsigned char *pd1, int d1, const unsigned char *ps0, int s0,
                     const unsigned char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        return 0;
    }
    if (s0 >= d0) {
        memcpy(pd0, ps0, d0);
        memcpy(pd1, ps0 + d0, s0 - d0);
        memcpy(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, d0 - s0);
            memcpy(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
        } else {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, s1);
        }
    }
    return s0 + s1;
}

/* with libmpeg, the picture is skipped in sj and decoded from the ring */
Sint32 SFMPVP_DecodeFrmSj(MPV mpv, SJ sj, SFMPV_DECFRM *dfrm, SFD sfd)
{
    SFMPV_OBJ *work;
    ViBuf *f;
    SFMPVP_OBJ *mpvp;
    SFD_MPVPARA *para;
    Sint32 ret;
    Sint32 nmb;
    Sint32 buffmt;

    if (SFMPVP_IsSceMpegUsed(sfd) == 0) {
        return MPV_DecodeFrmSj(mpv, sj, dfrm);
    }
    work = sfd->trn[SFTRN_VD].work.adr;
    ret = MPV_SkipFrmSj(mpv, sj);
    f = &work->mpvp.vibuf;
    mpvp = &work->mpvp;
    para = &work->para;
    viBufRestartDMA(f);
    viBufAddDMA(f);
    buffmt = sfd->cprm.buffmt;
    mpvp->decoding = 1;
    nmb = para->max_width / 16 * (para->max_height / 16);
    if (buffmt == SFD_BUFFMT_ARGB8888) {
        sceMpegGetPicture(&work->mpvp.mp, dfrm->buf, nmb);
    } else {
        sceMpegGetPictureRAW8(&work->mpvp.mp, dfrm->buf, nmb);
    }
    mpvp->decoding = 0;
    viBufStopDMA(&mpvp->vibuf);
    sfmpvp_ConsumePsc(sfd);
    if (mpvp->abort != 0) {
        ret = -3;
    }
    return ret;
}

Sint32 SFMPVP_GetFrameCount(SFD sfd)
{
    SFMPV_OBJ *work;

    work = sfd->trn[SFTRN_VD].work.adr;
    return work->mpvp.mp.frameCount;
}

/* counts the picture start codes in the data just put, with one that began in the data before it */
void SFMPVP_SearchPsc(SFD sfd, Sint8 *adr, Sint32 len)
{
    SFMPV_OBJ *work;
    SFMPVP_OBJ *mpvp;
    Uint8 buf[6];
    Sint32 i;
    Sint8 *p;

    work = sfd->trn[SFTRN_VD].work.adr;
    mpvp = &work->mpvp;
    mpvp->npsc += mpvp->npsc_last;
    mpvp->npsc_last = mpvp->npsc_new;
    mpvp->npsc_new = 0;
    buf[0] = mpvp->tail[0];
    buf[1] = mpvp->tail[1];
    buf[2] = mpvp->tail[2];
    buf[3] = adr[0];
    buf[4] = adr[1];
    buf[5] = adr[2];
    for (i = 0; i < (len < 4 ? len : 3); i++) {
        if (buf[i] == 0 && buf[i + 1] == 0 && buf[i + 2] == 1 && buf[i + 3] == 0) {
            mpvp->npsc_new++;
            break;
        }
    }
    if (len < 3) {
        mpvp->tail[0] = buf[len];
        mpvp->tail[1] = buf[len + 1];
        mpvp->tail[2] = buf[len + 2];
    } else {
        mpvp->tail[0] = adr[len - 3];
        mpvp->tail[1] = adr[len - 2];
        mpvp->tail[2] = adr[len - 1];
    }
    while (len >= 4) {
        p = MPV_SearchDelim(adr, len, 4);
        if (p == NULL) {
            break;
        }
        p += 4;
        len -= p - adr;
        adr = p;
        mpvp->npsc_new++;
    }
}

static void sfmpvp_ConsumePsc(SFD sfd)
{
    SFMPV_OBJ *work;
    SFMPVP_OBJ *mpvp;

    work = sfd->trn[SFTRN_VD].work.adr;
    mpvp = &work->mpvp;
    mpvp->npsc--;
}

/* 1 once three pictures' start codes are in the ring, or the stream has ended */
Sint32 SFMPVP_IsPscEnough(SFD sfd)
{
    SFMPV_OBJ *work;
    SFMPVP_OBJ *mpvp;

    if (SFMPVP_IsSceMpegUsed(sfd) == 0) {
        return 1;
    }
    work = sfd->trn[SFTRN_VD].work.adr;
    mpvp = &work->mpvp;
    if (mpvp->endcode == 1) {
        return 1;
    }
    if (mpvp->npsc >= 3) {
        return 1;
    }
    return 0;
}

Sint32 SFMPVP_GetSizeSceMpegHn(void)
{
    return sizeof(sceMpeg);
}
