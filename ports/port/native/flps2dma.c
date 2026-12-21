/* The native renderer's copy of the decomp's acrsdk/ps2/flps2dma.c (NATIVE.md):
   what differs from it is the native path's. The native queue's commands (native.h) are given a marker before each
   packet queued after them, before the frame's send and before flPS2DmaTerminate looks at the queues, and the
   queue's list starts again once the frame is sent. Image loads go through the queue (flPS2NativeLoadImage). */
/* The foundation library's DMA: tags, image packets, and the two queues of packets sent to VIF1. */
/* Portions adapted from third-party AGPL-3.0 code; see NOTICE.md. */
#include "eekernel.h"
#include "eeregs.h"
#include "eestruct.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "foundaps2.h"
#include "libdma.h"
#include "libgraph.h"
#include "native.h"

#define FL_LOAD_IMAGE_MAX 0x70000 /* the most bytes one image packet carries */

/* the packet loading one piece of an image into the GS */
typedef struct {
    QWORD dmatag0; /* cnt: the six quadwords after it */
    QWORD giftag0;
    QWORD bitbltbuf;
    QWORD trxpos;
    QWORD trxreg;
    QWORD trxdir;
    QWORD giftag1; /* the image's GIF tag */
    QWORD dmatag1; /* ref or refe: the image's data */
} FLPS2LoadImage;

/* the packet ending a run of image loads: it flushes the GS's texture cache */
typedef struct {
    QWORD dmatag0;
    QWORD directhl0;
    QWORD giftag0;
    QWORD texflush0;
} FLPS2LoadEnd;

/* the packet reading an image back from the GS */
typedef struct {
    QWORD dmatag0;
    QWORD vifcode0;
    QWORD giftag0;
    QWORD bitbltbuf;
    QWORD trxpos;
    QWORD trxreg;
    QWORD finish;
    QWORD trxdir;
    QWORD data; /* where the image goes and its length in quadwords */
} FLPS2StoreImage;

unsigned long flPs2StoreImageOldIMR;
static unsigned int flPs2StoreImageSize; /* quadwords still to read back */
static unsigned int flPs2StoreImageAdrs;
static QWORD vif1_fifo = { SCE_VIF1_SET_MSKPATH3(0, 0) }; /* unmasks PATH3 after a read back */
static volatile unsigned int *dma_chcr_adrs[10] = {
    D0_CHCR, D1_CHCR, D2_CHCR, D3_CHCR, D4_CHCR, D5_CHCR, D6_CHCR, D7_CHCR, D8_CHCR, D9_CHCR,
};

#pragma auto_inline on
/* A cnt tag at tag for the qwc quadwords after it: the address after the tag (inlined into
   flPS2VIF1MakeLoadImage). */
unsigned int flPS2DmaAddCntTag(unsigned int tag, int qwc, int irq)
{
    QWORD *wk_ptr = (QWORD *)tag;

    QWORD_CLEAR(wk_ptr->UI128);
    wk_ptr->UI32[0] = qwc + DMA_TAG_CNT;
    if (irq == 1) {
        wk_ptr->UI32[0] |= DMA_TAG_IRQ;
    }
    return tag + sizeof(QWORD);
}

#pragma auto_inline reset

/* A next tag at tag for the qwc quadwords after it, going on to the tag at data_adrs: the address after the tag. */
unsigned int flPS2DmaAddNextTag(unsigned int tag, int qwc, unsigned int data_adrs, int irq)
{
    QWORD *wk_ptr = (QWORD *)tag;
    unsigned int addr;
    unsigned int spr_flag;

    addr = data_adrs & 0x0FFFFFFF;
    spr_flag = 0;
    if ((data_adrs & FL_SPR_ADRS) == FL_SPR_ADRS) {
        spr_flag = DMA_TAG_SPR;
    }
    QWORD_CLEAR(wk_ptr->UI128);
    wk_ptr->UI32[0] = qwc + DMA_TAG_NEXT;
    wk_ptr->UI32[1] = addr | spr_flag;
    if (irq == 1) {
        wk_ptr->UI32[0] |= DMA_TAG_IRQ;
    }
    return tag + sizeof(QWORD);
}

/* A refe tag at tag sending the qwc quadwords at data_adrs and stopping: the address after the tag. */
static inline unsigned int flPS2DmaAddRefeTag(unsigned int tag, int qwc, unsigned int data_adrs, int irq)
{
    QWORD *wk_ptr = (QWORD *)tag;
    unsigned int addr;
    unsigned int spr_flag;

    addr = data_adrs & 0x0FFFFFFF;
    spr_flag = 0;
    if ((data_adrs & FL_SPR_ADRS) == FL_SPR_ADRS) {
        spr_flag = DMA_TAG_SPR;
    }
    QWORD_CLEAR(wk_ptr->UI128);
    wk_ptr->UI32[0] = qwc + DMA_TAG_REFE;
    wk_ptr->UI32[1] = addr | spr_flag;
    if (irq == 1) {
        wk_ptr->UI32[0] |= DMA_TAG_IRQ;
    }
    return tag + sizeof(QWORD);
}

/* A ref tag at tag sending the qwc quadwords at data_adrs: the address after the tag. */
static inline unsigned int flPS2DmaAddRefTag(unsigned int tag, int qwc, unsigned int data_adrs, int irq)
{
    QWORD *wk_ptr = (QWORD *)tag;
    unsigned int addr;
    unsigned int spr_flag;

    addr = data_adrs & 0x0FFFFFFF;
    spr_flag = 0;
    if ((data_adrs & FL_SPR_ADRS) == FL_SPR_ADRS) {
        spr_flag = DMA_TAG_SPR;
    }
    QWORD_CLEAR(wk_ptr->UI128);
    wk_ptr->UI32[0] = qwc + DMA_TAG_REF;
    wk_ptr->UI32[1] = addr | spr_flag;
    if (irq == 1) {
        wk_ptr->UI32[0] |= DMA_TAG_IRQ;
    }
    return tag + sizeof(QWORD);
}

/* A call tag at tag for the qwc quadwords after it, going on to the tag at next_tag and back after its ret: the
   address after the tag. */
unsigned int flPS2DmaAddCallTag(unsigned int tag, int qwc, unsigned int next_tag, int irq)
{
    QWORD *wk_ptr = (QWORD *)tag;
    unsigned int addr;
    unsigned int spr_flag;

    addr = next_tag & 0x0FFFFFFF;
    spr_flag = 0;
    if ((next_tag & FL_SPR_ADRS) == FL_SPR_ADRS) {
        spr_flag = DMA_TAG_SPR;
    }
    QWORD_CLEAR(wk_ptr->UI128);
    wk_ptr->UI32[0] = qwc + DMA_TAG_CALL;
    wk_ptr->UI32[1] = addr | spr_flag;
    if (irq == 1) {
        wk_ptr->UI32[0] |= DMA_TAG_IRQ;
    }
    return tag + sizeof(QWORD);
}

/* A ret tag at tag for the qwc quadwords after it: the address after the tag. */
unsigned int flPS2DmaAddRetTag(unsigned int tag, int qwc, int irq)
{
    QWORD *wk_ptr = (QWORD *)tag;

    QWORD_CLEAR(wk_ptr->UI128);
    wk_ptr->UI32[0] = qwc + DMA_TAG_RET;
    if (irq == 1) {
        wk_ptr->UI32[0] |= DMA_TAG_IRQ;
    }
    return tag + sizeof(QWORD);
}

#pragma auto_inline on
/* An end tag at tag for the qwc quadwords after it: the address after the tag (inlined into
   flPS2VIF1MakeEndLoadImage and flPS2StoreImageB). */
unsigned int flPS2DmaAddEndTag(unsigned int tag, int qwc, int irq)
{
    QWORD *wk_ptr = (QWORD *)tag;

    QWORD_CLEAR(wk_ptr->UI128);
    wk_ptr->UI32[0] = qwc + DMA_TAG_END;
    if (irq == 1) {
        wk_ptr->UI32[0] |= DMA_TAG_IRQ;
    }
    return tag + sizeof(QWORD);
}

#pragma auto_inline reset

/* A quadword at tag starting VU1's program where it stopped: the address after it. */
unsigned int flPS2VIF1CodeAddMscnt(unsigned int tag)
{
    QWORD *pkt = (QWORD *)tag;

    pkt->UI32[0] = SCE_VIF1_SET_MSCNT(0);
    pkt->UI32[1] = 0;
    pkt->UI32[2] = 0;
    pkt->UI32[3] = 0;
    return tag + sizeof(QWORD);
}

/* A quadword at tag unpacking the qwc quadwords after it to VU1's adrs, past the double buffer's base: the address
   after it. */
unsigned int flPS2VIF1CodeAddUnpackr(unsigned int tag, int qwc, unsigned int adrs)
{
    QWORD *pkt = (QWORD *)tag;

    pkt->UI32[0] = 0;
    pkt->UI32[1] = 0;
    pkt->UI32[2] = SCE_VIF1_SET_STCYCL(4, 4, 0);
    pkt->UI32[3] = SCE_VIF1_SET_UNPACKR(adrs, qwc, SCE_VIF_V4_32, 0);
    return tag + sizeof(QWORD);
}

/* A quadword at tag sending the qwc quadwords after it to the GIF: the address after it. */
static inline unsigned int flPS2VIF1CodeAddDirectHL(unsigned int tag, int qwc)
{
    QWORD *pkt = (QWORD *)tag;

    pkt->UI32[0] = 0;
    pkt->UI32[1] = 0;
    pkt->UI32[2] = 0;
    pkt->UI32[3] = SCE_VIF1_SET_DIRECTHL(qwc, 0);
    return tag + sizeof(QWORD);
}

/* The bytes flPS2VIF1MakeLoadImage needs to load size bytes. */
unsigned int flPS2VIF1CalcLoadImageSize(unsigned int size)
{
    unsigned int count;

    count = size / FL_LOAD_IMAGE_MAX;
    if (size % FL_LOAD_IMAGE_MAX) {
        count++;
    }
    return count * sizeof(FLPS2LoadImage);
}

/* The bytes flPS2VIF1MakeEndLoadImage needs. */
unsigned int flPS2VIF1CalcEndLoadImageSize(void)
{
    return sizeof(FLPS2LoadEnd);
}

/* Builds at buff_ptr the packets loading the w by h image at data_ptr, size bytes, to (x, y) of the GS's buffer at dbp,
   a piece of at most FL_LOAD_IMAGE_MAX bytes each: the address of the last piece's tag. */
unsigned int flPS2VIF1MakeLoadImage(unsigned int buff_ptr, unsigned int irq, unsigned int data_ptr, unsigned int size,
                                    short dbp, short dbw, short dpsm, short x, short y, short w, short h)
{
    unsigned long *work_ptr;
    unsigned int lp0;
    unsigned int count;
    unsigned int trans_size;
    short wk_h;
    FLPS2LoadImage *load_image;
    unsigned int last_tag;

    last_tag = 0;
    count = size / FL_LOAD_IMAGE_MAX;
    if (size % FL_LOAD_IMAGE_MAX) {
        count++;
    }
    if (count == 1) {
        wk_h = h;
    } else {
        switch (dpsm) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            wk_h = FL_LOAD_IMAGE_MAX / (w * 4);
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            wk_h = FL_LOAD_IMAGE_MAX / (w * 2);
            break;
        case SCE_GS_PSMT8:
            wk_h = FL_LOAD_IMAGE_MAX / w;
            break;
        case SCE_GS_PSMT4:
            wk_h = FL_LOAD_IMAGE_MAX / (w >> 1);
            break;
        }
    }
    if (dbw == 0) {
        dbw = 1;
    }
    work_ptr = (unsigned long *)buff_ptr;
    for (lp0 = 0; lp0 < count; lp0++) {
        switch (dpsm) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            trans_size = w * wk_h * 4;
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            trans_size = w * wk_h * 2;
            break;
        case SCE_GS_PSMT8:
            trans_size = w * wk_h;
            break;
        case SCE_GS_PSMT4:
            trans_size = w * wk_h / 2;
            break;
        }
        load_image = (FLPS2LoadImage *)work_ptr;
        flPS2DmaAddCntTag((unsigned int)load_image, 6, 0);
        load_image->dmatag0.UI32[2] = SCE_VIF1_SET_FLUSHA(0);
        load_image->dmatag0.UI32[3] = SCE_VIF1_SET_DIRECTHL(6, 0);
        load_image->giftag0.UI64[0] = SCE_GIF_SET_TAG(4, 0, 0, 0, SCE_GIF_PACKED, 1);
        load_image->giftag0.UI64[1] = SCE_GIF_PACKED_AD;
        load_image->bitbltbuf.UI64[0] = SCE_GS_SET_BITBLTBUF(0, 0, 0, dbp, dbw, dpsm);
        load_image->bitbltbuf.UI64[1] = SCE_GS_BITBLTBUF;
        load_image->trxpos.UI64[0] = SCE_GS_SET_TRXPOS(0, 0, x, y, 0);
        load_image->trxpos.UI64[1] = SCE_GS_TRXPOS;
        load_image->trxreg.UI64[0] = SCE_GS_SET_TRXREG(w, wk_h);
        load_image->trxreg.UI64[1] = SCE_GS_TRXREG;
        load_image->trxdir.UI64[0] = SCE_GS_SET_TRXDIR(0);
        load_image->trxdir.UI64[1] = SCE_GS_TRXDIR;
        if (lp0 >= count - 1) {
            load_image->giftag1.UI64[0] = SCE_GIF_SET_TAG(size / sizeof(QWORD), 1, 0, 0, SCE_GIF_IMAGE, 0);
            load_image->giftag1.UI64[1] = 0;
            flPS2DmaAddRefeTag((unsigned int)&load_image->dmatag1, size / sizeof(QWORD), data_ptr, irq);
            load_image->dmatag1.UI32[2] = 0;
            load_image->dmatag1.UI32[3] = SCE_VIF1_SET_DIRECTHL(size / sizeof(QWORD), 0);
            last_tag = (unsigned int)&load_image->dmatag1;
        } else {
            load_image->giftag1.UI64[0] = SCE_GIF_SET_TAG(FL_LOAD_IMAGE_MAX / sizeof(QWORD), 1, 0, 0, SCE_GIF_IMAGE, 0);
            load_image->giftag1.UI64[1] = 0;
            flPS2DmaAddRefTag((unsigned int)&load_image->dmatag1, FL_LOAD_IMAGE_MAX / sizeof(QWORD), data_ptr, 0);
            load_image->dmatag1.UI32[2] = 0;
            load_image->dmatag1.UI32[3] = SCE_VIF1_SET_DIRECTHL(FL_LOAD_IMAGE_MAX / sizeof(QWORD), 0);
            work_ptr = (unsigned long *)(load_image + 1);
            data_ptr += trans_size;
            y += wk_h;
            if (h < y + wk_h) {
                wk_h = h - y;
            }
            size -= trans_size;
        }
    }
    return last_tag;
}

/* flPS2VIF1MakeLoadImage's transfers, a piece of at most FL_LOAD_IMAGE_MAX bytes at a time, through the native
   queue: each piece's registers, and its data where it lies, named by key (0: none) */
void flPS2NativeLoadImage(unsigned int data_ptr, unsigned int size, short dbp, short dbw, short dpsm, short x, short y,
                          short w, short h, native_u64 key)
{
    unsigned int lp0;
    unsigned int count;
    unsigned int trans_size;
    short wk_h;

    count = size / FL_LOAD_IMAGE_MAX;
    if (size % FL_LOAD_IMAGE_MAX) {
        count++;
    }
    if (count == 1) {
        wk_h = h;
    } else {
        switch (dpsm) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            wk_h = FL_LOAD_IMAGE_MAX / (w * 4);
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            wk_h = FL_LOAD_IMAGE_MAX / (w * 2);
            break;
        case SCE_GS_PSMT8:
            wk_h = FL_LOAD_IMAGE_MAX / w;
            break;
        case SCE_GS_PSMT4:
            wk_h = FL_LOAD_IMAGE_MAX / (w >> 1);
            break;
        }
    }
    if (dbw == 0) {
        dbw = 1;
    }
    for (lp0 = 0; lp0 < count; lp0++) {
        switch (dpsm) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            trans_size = w * wk_h * 4;
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            trans_size = w * wk_h * 2;
            break;
        case SCE_GS_PSMT8:
            trans_size = w * wk_h;
            break;
        case SCE_GS_PSMT4:
            trans_size = w * wk_h / 2;
            break;
        }
        if (lp0 >= count - 1) {
            native_load_image_ref_key(dbp, dbw, dpsm, x, y, w, wk_h, (const void *)data_ptr, size / sizeof(QWORD), key);
        } else {
            native_load_image_ref_key(dbp, dbw, dpsm, x, y, w, wk_h, (const void *)data_ptr,
                                      FL_LOAD_IMAGE_MAX / sizeof(QWORD), key);
            data_ptr += trans_size;
            y += wk_h;
            if (h < y + wk_h) {
                wk_h = h - y;
            }
            size -= trans_size;
        }
    }
}

/* Builds at buff_ptr the packet ending a run of image loads. */
void flPS2VIF1MakeEndLoadImage(unsigned int buff_ptr, unsigned int irq)
{
    FLPS2LoadEnd *load_end = (FLPS2LoadEnd *)buff_ptr;

    flPS2DmaAddEndTag((unsigned int)load_end, 3, irq);
    flPS2VIF1CodeAddDirectHL((unsigned int)&load_end->directhl0, 2);
    load_end->giftag0.UI64[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_PACKED, 1);
    load_end->giftag0.UI64[1] = SCE_GIF_PACKED_AD;
    load_end->texflush0.UI64[0] = 0;
    load_end->texflush0.UI64[1] = SCE_GS_TEXFLUSH;
}

/* Reads the w by h image at (x, y) of the GS's buffer at dbp, size bytes, back to load_ptr a piece at a time,
   waiting on each. */
void flPS2StoreImageB(unsigned int load_ptr, unsigned int size, short dbp, short dbw, short dpsm, short x, short y, short w,
                      short h)
{
    sceDmaChan *dma_channel;
    unsigned int lp0;
    unsigned int count;
    unsigned int trans_size;
    short wk_h;
    FLPS2StoreImage *store_image;

    flPS2DmaWait();
    count = size / FL_LOAD_IMAGE_MAX;
    if (size % FL_LOAD_IMAGE_MAX) {
        count++;
    }
    if (count == 1) {
        wk_h = h;
    } else {
        switch (dpsm) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            wk_h = FL_LOAD_IMAGE_MAX / (w * 4);
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            wk_h = FL_LOAD_IMAGE_MAX / (w * 2);
            break;
        case SCE_GS_PSMT8:
            wk_h = FL_LOAD_IMAGE_MAX / w;
            break;
        case SCE_GS_PSMT4:
            wk_h = FL_LOAD_IMAGE_MAX / (w >> 1);
            break;
        }
    }
    if (dbw == 0) {
        dbw = 1;
    }
    dma_channel = flPs2State.DmaChan[flPs2VIF1Control.channel_id];
    for (lp0 = 0; lp0 < count; lp0++) {
        switch (dpsm) {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMCT24:
            trans_size = w * wk_h * 4;
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            trans_size = w * wk_h * 2;
            break;
        case SCE_GS_PSMT8:
            trans_size = w * wk_h;
            break;
        case SCE_GS_PSMT4:
            trans_size = w * wk_h / 2;
            break;
        }
        store_image = (FLPS2StoreImage *)flPS2GetSystemTmpBuff(sizeof(FLPS2StoreImage), 16);
        flPS2DmaAddEndTag((unsigned int)store_image, 7, 0);
        store_image->dmatag0.UI32[2] = 0;
        store_image->dmatag0.UI32[3] = 0;
        store_image->vifcode0.UI32[0] = 0;
        store_image->vifcode0.UI32[1] = SCE_VIF1_SET_MSKPATH3(0x8000, 0);
        store_image->vifcode0.UI32[2] = SCE_VIF1_SET_FLUSHA(0);
        store_image->vifcode0.UI32[3] = SCE_VIF1_SET_DIRECT(6, 0);
        store_image->giftag0.UI64[0] = SCE_GIF_SET_TAG(5, 1, 0, 0, SCE_GIF_PACKED, 1);
        store_image->giftag0.UI64[1] = SCE_GIF_PACKED_AD;
        store_image->bitbltbuf.UI64[0] = SCE_GS_SET_BITBLTBUF(dbp, dbw, dpsm, 0, 0, 0);
        store_image->bitbltbuf.UI64[1] = SCE_GS_BITBLTBUF;
        store_image->trxpos.UI64[0] = SCE_GS_SET_TRXPOS(x, y, 0, 0, 0);
        store_image->trxpos.UI64[1] = SCE_GS_TRXPOS;
        store_image->trxreg.UI64[0] = SCE_GS_SET_TRXREG(w, wk_h);
        store_image->trxreg.UI64[1] = SCE_GS_TRXREG;
        store_image->finish.UI64[0] = 0;
        store_image->finish.UI64[1] = SCE_GS_FINISH;
        store_image->trxdir.UI64[0] = SCE_GS_SET_TRXDIR(1);
        store_image->trxdir.UI64[1] = SCE_GS_TRXDIR;
        flPs2StoreImageAdrs = load_ptr;
        flPs2StoreImageSize = trans_size / sizeof(QWORD);
        *GS_CSR = GS_CSR_FINISH;
        flPs2StoreImageOldIMR = *GS_IMR;
        *GS_IMR = ~GS_IMR_FINISHMSK;
        EnableIntc(INTC_GS);
        dma_channel->chcr.TTE = 0;
        dma_channel->chcr.TIE = 0;
        FlushCache(WRITEBACK_DCACHE);
        sceDmaSend(dma_channel, store_image);
        sceGsSyncPath(0, 0);
        /* the handler clears the size, but it isn't volatile: this reads it once */
        while (flPs2StoreImageSize != 0) {
        }
        sceGsSyncPath(0, 0);
        *VIF1_STAT = 0;
        *GS_BUSDIR = 0;
        *GS_IMR = flPs2StoreImageOldIMR;
        *VIF1_FIFO = vif1_fifo.I128;
        load_ptr += trans_size;
        y += wk_h;
        if (h < y + wk_h) {
            wk_h = h - y;
        }
    }
}

/* The GS's FINISH interrupt: once the GS has the read-back packet, turns VIF1 round and reads the image. */
static int IntGsStoreImageHandler(void)
{
    sceDmaChan *dma_channel;

    if (flPs2StoreImageSize != 0) {
        dma_channel = flPs2State.DmaChan[SCE_DMA_VIF1];
        *VIF1_STAT = VIF1_STAT_FDR;
        *GS_BUSDIR = 1;
        iDisableIntc(INTC_GS);
        dma_channel->chcr.TTE = 1;
        dma_channel->chcr.TIE = 0;
        sceDmaRecvN(dma_channel, (void *)flPs2StoreImageAdrs, flPs2StoreImageSize);
        flPs2StoreImageAdrs = 0;
        flPs2StoreImageSize = 0;
    }
    ExitHandler();
    return 0;
}

/* Sets up dma_ptr's two queues of queue_size packets, its channel's handler, and the GS's read-back handler. */
void flPS2DmaInitControl(FLPS2DmaControl *dma_ptr, unsigned int queue_size, void *handler)
{
    int lp0;

    dma_ptr->queue_size = queue_size;
    for (lp0 = 0; lp0 < 2; lp0++) {
        dma_ptr->dma_queue_handle[lp0] = flPS2GetSystemMemoryHandle(queue_size * sizeof(unsigned int), 1);
        dma_ptr->queue_ctr[lp0] = 0;
        dma_ptr->queue_ptr0[lp0] = 0;
        dma_ptr->queue_ptr1[lp0] = 0;
    }
    dma_ptr->handleID = AddDmacHandler(dma_ptr->channel_id, handler, 0);
    dma_ptr->dma_normal_mode_status = 0;
    EnableDmac(dma_ptr->channel_id);
    flPs2GsHandler = AddIntcHandler(INTC_GS, (int (*)(int))IntGsStoreImageHandler, 0);
}

/* Queues the packet at data_adrs on this frame's queue: 0, or -1 when the queue is full. */
/* the native queue's commands recorded since the last marker: a marker queued for them. It's chained on to the
   packet queued before, unless that's an image load, whose chain goes on to the quadword after it */
static void native_mark(void)
{
    unsigned int tag;

    if (!native_queue_open()) {
        return;
    }
    tag = native_queue_close();
    flPS2DmaAddQueue2(FL_QUEUE_TYPE(flPs2VIF1Control.old_queue_data) == FL_QUEUE_LOAD_IMAGE ? 2 : 0,
                      FL_QUEUE_ADRS(tag), tag, &flPs2VIF1Control);
}

/* the end of the last packet flPS2DmaAddQueue queued (the movie's frame), whose last ref tag goes on to the
   quadword after it: in the decomp the next packet allocated, which the native modules no longer make. It's a tag
   there, sent on to the next packet queued, as the decomp's was, or ending the chain if there's none */
static unsigned int *native_follow_tag;

static void native_follow(unsigned int data_adrs)
{
    if (native_follow_tag != 0) {
        native_follow_tag[0] = DMA_TAG_NEXT;
        native_follow_tag[1] = FL_QUEUE_ADRS(data_adrs);
        native_follow_tag = 0;
    }
}

int flPS2DmaAddQueue(unsigned int data_adrs, FLPS2DmaControl *dma_ptr)
{
    unsigned int *dma_queue;
    int dma_index = flPs2State.SystemIndex;

    native_mark();
    native_follow(data_adrs);
    if (dma_ptr->queue_ctr[dma_index] <= dma_ptr->queue_size - 1) {
        dma_queue = flPS2GetSystemBuffAdrs(dma_ptr->dma_queue_handle[dma_index]);
        dma_ptr->queue_ctr[dma_index]++;
        dma_queue[dma_ptr->queue_ptr0[dma_index]++] = data_adrs;
        if (dma_ptr->queue_ptr0[dma_index] == dma_ptr->queue_size) {
            dma_ptr->queue_ptr0[dma_index] = 0;
        }
        dma_ptr->old_queue_data = 0;
        dma_ptr->old_endtag = 0;
        native_follow_tag = (unsigned int *)flPS2GetSystemTmpBuff(sizeof(QWORD), 16);
        flPS2DmaAddEndTag((unsigned int)native_follow_tag, 0, 1);
        return 0;
    }
    return -1;
}

/* Queues the packet at data_adrs, whose last tag is at endtag_adrs. Unless type is 2, a packet following one queued
   the same way is chained on to it by its last tag instead; type 1 ends the chain there. 0, or -1 when the queue is
   full. */
int flPS2DmaAddQueue2(int type, unsigned int data_adrs, unsigned int endtag_adrs, FLPS2DmaControl *dma_ptr)
{
    unsigned int *dma_queue;
    int dma_index;
    unsigned int *old_tag;

    native_mark();
    native_follow(data_adrs);
    if (type == 2) {
    add_queue:
        dma_index = flPs2State.SystemIndex;
        if (dma_ptr->queue_ctr[dma_index] > dma_ptr->queue_size - 1) {
            goto queue_full;
        }
        dma_queue = flPS2GetSystemBuffAdrs(dma_ptr->dma_queue_handle[dma_index]);
        dma_ptr->queue_ctr[dma_index]++;
        dma_queue[dma_ptr->queue_ptr0[dma_index]++] = data_adrs;
        if (dma_ptr->queue_ptr0[dma_index] == dma_ptr->queue_size) {
            dma_ptr->queue_ptr0[dma_index] = 0;
        }
        dma_ptr->old_queue_data = data_adrs;
        dma_ptr->old_endtag = endtag_adrs;
        return 0;
    }
    if (dma_ptr->old_queue_data == 0) {
        goto add_queue;
    }
    if (dma_ptr->old_endtag == 0) {
        goto add_queue;
    }
    old_tag = (unsigned int *)dma_ptr->old_endtag;
    switch (FL_QUEUE_TYPE(dma_ptr->old_queue_data)) {
    case FL_QUEUE_PACKET:
    case 3:
    case FL_QUEUE_PRIMITIVE:
    case FL_QUEUE_CLAY:
        switch (old_tag[0] & DMA_TAG_ID) {
        case DMA_TAG_END:
            old_tag[0] = (old_tag[0] & 0xFFFF) + DMA_TAG_NEXT;
            old_tag[1] = data_adrs & 0x0FFFFFFF;
            break;
        default:
            goto add_queue;
        }
        break;
    case FL_QUEUE_LOAD_IMAGE:
        switch (old_tag[0] & DMA_TAG_ID) {
        case DMA_TAG_REFE:
            old_tag[0] = (old_tag[0] & 0xFFFF) + DMA_TAG_REF;
            break;
        default:
            goto add_queue;
        }
        break;
    case FL_QUEUE_STORE_IMAGE:
    default:
        goto add_queue;
    }
    if (type == 1) {
        dma_ptr->old_queue_data = 0;
        dma_ptr->old_endtag = 0;
    } else {
        dma_ptr->old_queue_data = data_adrs;
        dma_ptr->old_endtag = endtag_adrs;
    }
    return 0;

queue_full:
    dma_ptr->old_queue_data = 0;
    dma_ptr->old_endtag = 0;
    return -1;
}

/* VIF1's DMA interrupt: when the packet sent is done, sends the next one queued for the frame being drawn. */
int flPS2DmaInterrupt(int ch)
{
    FLPS2DmaControl *dma_ptr;
    unsigned int dma_adrs;
    unsigned int dma_chcr;
    unsigned int type;
    unsigned int *dma_queue;
    int dma_index;
    FLPS2StoreImage *store_image;

    dma_ptr = &flPs2VIF1Control;
    switch (ch) {
    case DMAC_VIF1:
        dma_chcr = *dma_chcr_adrs[dma_ptr->channel_id];
        if (dma_chcr & D_CHCR_STR_M) {
            break;
        }
        if ((dma_chcr & D_CHCR_MOD_M) == D_CHCR_MOD_CHAIN) {
            if (!((dma_chcr & D_CHCR_TIE_M) && (dma_chcr & DMA_TAG_IRQ))) {
                break;
            }
        } else if ((dma_chcr & D_CHCR_MOD_M) != D_CHCR_MOD_NORMAL) {
            break;
        } else if (!(dma_ptr->dma_normal_mode_status & 1)) {
            break;
        }
        dma_index = flPs2State.SystemIndex ^ 1;
        dma_queue = flPS2GetSystemBuffAdrs(dma_ptr->dma_queue_handle[dma_index]);
        dma_ptr->queue_ctr[dma_index]--;
        dma_adrs = dma_queue[dma_ptr->queue_ptr1[dma_index]++];
        if (dma_ptr->queue_ptr1[dma_index] == dma_ptr->queue_size) {
            dma_ptr->queue_ptr1[dma_index] = 0;
        }
        type = FL_QUEUE_TYPE(dma_adrs);
        switch (type) {
        case FL_QUEUE_STORE_IMAGE:
            dma_ptr->dma_normal_mode_status = 0;
            *VIF1_STAT = 0;
            *GS_BUSDIR = 0;
            *GS_IMR = flPs2StoreImageOldIMR;
            *VIF1_FIFO = vif1_fifo.I128;
            break;
        }
        if (dma_ptr->queue_ptr0[dma_index] == dma_ptr->queue_ptr1[dma_index]) {
            break;
        }
        dma_adrs = dma_queue[dma_ptr->queue_ptr1[dma_index]];
        dma_ptr->now_adrs = dma_adrs;
        type = FL_QUEUE_TYPE(dma_adrs);
        dma_adrs = FL_QUEUE_ADRS(dma_adrs);
        if (dma_adrs == 0) {
            break;
        }
        switch (type) {
        case FL_QUEUE_PACKET:
        case FL_QUEUE_LOAD_IMAGE:
        case 3:
        case FL_QUEUE_PRIMITIVE:
        case FL_QUEUE_CLAY:
            flPs2State.DmaChan[dma_ptr->channel_id]->chcr.TTE = 1;
            flPs2State.DmaChan[dma_ptr->channel_id]->chcr.TIE = 1;
            sceDmaSend(flPs2State.DmaChan[dma_ptr->channel_id], (void *)dma_adrs);
            break;
        case FL_QUEUE_STORE_IMAGE:
            store_image = (FLPS2StoreImage *)dma_adrs;
            flPs2StoreImageAdrs = store_image->data.UI32[0];
            flPs2StoreImageSize = store_image->data.UI32[1];
            *GS_CSR = GS_CSR_FINISH;
            flPs2StoreImageOldIMR = *GS_IMR;
            *GS_IMR = ~GS_IMR_FINISHMSK;
            iEnableIntc(INTC_GS);
            dma_ptr->dma_normal_mode_status |= 1;
            flPs2State.DmaChan[dma_ptr->channel_id]->chcr.TTE = 0;
            flPs2State.DmaChan[dma_ptr->channel_id]->chcr.TIE = 0;
            sceDmaSend(flPs2State.DmaChan[dma_ptr->channel_id], (void *)dma_adrs);
            break;
        }
        break;
    }
    ExitHandler();
    return 0;
}

/* Swaps the queues and sends the first packet queued for the frame just built. */
void flPS2DmaSend(void)
{
    FLPS2DmaControl *dma_ptr;
    unsigned int *dma_queue;
    unsigned int data_adrs;
    int dma_index;
    sceDmaChan *dma_channel;
    FLPS2StoreImage *store_image;

    native_mark();
    dma_ptr = &flPs2VIF1Control;
    dma_index = flPs2State.SystemIndex;
    flPs2State.SystemIndex = dma_index ^ 1;
    dma_ptr->old_queue_data = 0;
    dma_ptr->old_endtag = 0;
    if (dma_ptr->queue_ctr[dma_index] != 0) {
        dma_channel = flPs2State.DmaChan[dma_ptr->channel_id];
        dma_queue = flPS2GetSystemBuffAdrs(dma_ptr->dma_queue_handle[dma_index]);
        data_adrs = dma_queue[dma_ptr->queue_ptr1[dma_index]];
        dma_ptr->now_adrs = data_adrs;
        switch (FL_QUEUE_TYPE(data_adrs)) {
        case FL_QUEUE_PACKET:
        case FL_QUEUE_LOAD_IMAGE:
        case 3:
        case FL_QUEUE_PRIMITIVE:
        case FL_QUEUE_CLAY:
            dma_channel->chcr.TTE = 1;
            dma_channel->chcr.TIE = 1;
            FlushCache(WRITEBACK_DCACHE);
            sceDmaSend(dma_channel, (void *)FL_QUEUE_ADRS(data_adrs));
            break;
        case FL_QUEUE_STORE_IMAGE:
            store_image = (FLPS2StoreImage *)FL_QUEUE_ADRS(data_adrs);
            flPs2StoreImageAdrs = store_image->data.UI32[0];
            flPs2StoreImageSize = store_image->data.UI32[1];
            *GS_CSR = GS_CSR_FINISH;
            flPs2StoreImageOldIMR = *GS_IMR;
            *GS_IMR = ~GS_IMR_FINISHMSK;
            EnableIntc(INTC_GS);
            dma_ptr->dma_normal_mode_status |= 1;
            dma_channel->chcr.TTE = 0;
            dma_channel->chcr.TIE = 0;
            FlushCache(WRITEBACK_DCACHE);
            sceDmaSend(dma_channel, store_image);
            break;
        }
    }
    native_queue_sent();
    native_follow_tag = 0;
}

/* Waits for the packets queued for the frame being drawn, and for VIF1's channel to stop. */
#pragma auto_inline on
/* inlined into flPS2StoreImageB and flPS2DmaTerminate */
int flPS2DmaWait(void)
{
    int dma_index = flPs2State.SystemIndex ^ 1;

    while (flPs2VIF1Control.queue_ctr[dma_index]) {
    }
    while (sceDmaSync(flPs2State.DmaChan[SCE_DMA_VIF1], 1, 0)) {
    }
    return 1;
}
#pragma auto_inline reset

/* Sends whatever is queued and waits for all of it: 0 when nothing was queued, 1 otherwise. */
int flPS2DmaTerminate(void)
{
    native_mark();
    if (flPs2VIF1Control.queue_ctr[0] == 0 && flPs2VIF1Control.queue_ctr[1] == 0) {
        return 0;
    }
    flPS2DmaWait();
    if (flPs2VIF1Control.queue_ctr[flPs2State.SystemIndex] == 0) {
        return 0;
    }
    flPS2DmaSend();
    flPS2DmaWait();
    flPS2SystemTmpBuffFlush();
    flPS2FlipCancelFlag = 2;
    return 1;
}
