/* SCE's libmpeg: a decoded picture's colour conversion by the IPU, into the caller's image. */
#include "eekernel.h"
#include "eeregs.h"
#include "libipu.h"
#include "libmpeg.h"
#include "mpegsys.h"

#define CSC_MBS 0x3FF  /* the macroblocks one CSC command converts, at most */
#define DMA_QWC 0xFFFF /* the quadwords one transfer takes, at most */

/* a conversion in several commands, as channel 3's handler starts them */
typedef struct {
    volatile int count;
    int error;
    int mbs;
    unsigned int addr;
    int total;
} CscDma;

/* what is left of a picture's transfer to the IPU, as channel 4's handler goes on with it */
typedef struct {
    unsigned int qwc;
    unsigned int addr;
} RefDma;

/* converts mbs macroblocks into image with one command */
static void _doCSC(MpegSys *sys, void *image, int mbs)
{
    sceMpegCbData cbdata;
    int qwc = mbs * (sizeof(sceIpuRGB32) / 16);
    int intr;

    while (sceIpuIsBusy()) {
    }
    intr = DIntr();
    *D3_MADR = (unsigned int)image & 0x0FFFFFFF;
    *D3_QWC = qwc;
    *D3_CHCR = D_CHCR_STR_M;
    if (intr) {
        EIntr();
    }
    _sendIpuCommand(sys, SCE_IPU_CSC | mbs);
    cbdata.type = sceMpegCbBackground;
    _dispatchMpegCallback(sys->mp, &cbdata);
    while ((*D3_CHCR >> 8) & 1) {
    }
    while (sceIpuIsBusy()) {
    }
}

/* channel 3's end: the next command of a conversion */
static int _ch3dmaCSC(int channel, void *arg, void *addr)
{
    CscDma *dma = arg;

    *D_STAT = D_STAT_CIS3_M;
    dma->count++;
    if (*D3_QWC != 0 || (*D3_CHCR & D_CHCR_STR_M)) {
        dma->error = 1;
        ExitHandler();
        return 0;
    }
    if (dma->count < dma->total - 1) {
        *D3_MADR = dma->addr;
        *D3_QWC = CSC_MBS * (sizeof(sceIpuRGB32) / 16);
        *D3_CHCR = D_CHCR_STR_M;
        *IPU_CMD = SCE_IPU_CSC | CSC_MBS;
        dma->addr = (dma->addr + CSC_MBS * sizeof(sceIpuRGB32)) & 0x0FFFFFFF;
    } else if (dma->count == dma->total - 1) {
        dma->mbs -= dma->count * CSC_MBS;
        *D3_MADR = dma->addr;
        *D3_QWC = dma->mbs * (sizeof(sceIpuRGB32) / 16);
        *D3_CHCR = D_CHCR_STR_M;
        *IPU_CMD = dma->mbs | SCE_IPU_CSC;
    }
    ExitHandler();
    return 0;
}

/* converts mbs macroblocks into image, CSC_MBS a command */
static void _doCSC2(MpegSys *sys, void *image, int mbs)
{
    sceMpegCbData cbdata;
    CscDma dma;
    int qwc = CSC_MBS * (sizeof(sceIpuRGB32) / 16);
    int hid;
    int intr;

    dma.total = mbs / CSC_MBS + 1;
    dma.mbs = mbs;
    dma.addr = ((unsigned int)image + CSC_MBS * sizeof(sceIpuRGB32)) & 0x0FFFFFFF;
    dma.error = 0;
    dma.count = 0;
    while (sceIpuIsBusy()) {
    }
    hid = AddDmacHandler2(DMAC_FROM_IPU, _ch3dmaCSC, 0, &dma);
    *D_STAT = D_STAT_CIS3_M;
    EnableDmac(DMAC_FROM_IPU);
    intr = DIntr();
    *D3_MADR = (unsigned int)image & 0x0FFFFFFF;
    *D3_QWC = qwc;
    *D3_CHCR = D_CHCR_STR_M;
    if (intr) {
        EIntr();
    }
    *IPU_CMD = SCE_IPU_CSC | CSC_MBS;
    cbdata.type = sceMpegCbBackground;
    _dispatchMpegCallback(sys->mp, &cbdata);
    while (dma.count < dma.total) {
    }
    if (dma.error) {
        _Error(sys, "CSC handler error\n");
    }
    while (sceIpuIsBusy()) {
    }
    DisableDmac(DMAC_FROM_IPU);
    RemoveDmacHandler(DMAC_FROM_IPU, hid);
}

/* channel 4's end: the next part of a picture */
static int _ch4dma(int channel, void *arg, void *addr)
{
    RefDma *dma = arg;

    *D_STAT = D_STAT_CIS4_M;
    if (dma->qwc == 0) {
        ExitHandler();
        return 1;
    }
    if (dma->qwc > DMA_QWC) {
        *D4_MADR = dma->addr;
        *D4_QWC = DMA_QWC;
        *D4_CHCR = D_CHCR_STR_M | D_CHCR_DIR_M;
        dma->addr = (dma->addr + DMA_QWC * 16) & 0x0FFFFFFF;
        dma->qwc -= DMA_QWC;
    } else {
        *D4_MADR = dma->addr;
        *D4_QWC = dma->qwc;
        *D4_CHCR = D_CHCR_STR_M | D_CHCR_DIR_M;
        dma->qwc = 0;
    }
    ExitHandler();
    return 0;
}

/* converts a decoded picture into the caller's image: the picture goes to the IPU as a bit stream would */
void _csc_storeRefImage(MpegSys *sys, RefImage *image)
{
    sceMpegCbData cbdata;
    RefDma dma;
    int mbs = image->mbWidth * image->mbHeight;
    int hid;
    int intr;

    cbdata.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(sys->mp, &cbdata);
    if (*IPU_CTRL & IPU_CTRL_ECD_M) {
        *IPU_CTRL = IPU_CTRL_RST_M;
    }
    while (sceIpuIsBusy()) {
    }
    _sendIpuCommand(sys, SCE_IPU_BCLR);
    while (sceIpuIsBusy()) {
    }
    dma.addr = (unsigned int)image->data & 0x0FFFFFFF;
    dma.qwc = mbs * (sizeof(sceIpuRAW8) / 16);
    if (dma.qwc > DMA_QWC) {
        hid = AddDmacHandler2(DMAC_TO_IPU, _ch4dma, 0, &dma);
        *D_STAT = D_STAT_CIS4_M;
        EnableDmac(DMAC_TO_IPU);
        intr = DIntr();
        *D4_MADR = dma.addr;
        *D4_QWC = DMA_QWC;
        *D4_CHCR = D_CHCR_STR_M | D_CHCR_DIR_M;
        if (intr) {
            EIntr();
        }
        dma.addr = (dma.addr + DMA_QWC * 16) & 0x0FFFFFFF;
        dma.qwc -= DMA_QWC;
        if (mbs <= CSC_MBS) {
            _doCSC(sys, sys->image, mbs);
        } else {
            _doCSC2(sys, sys->image, mbs);
        }
        DisableDmac(DMAC_TO_IPU);
        RemoveDmacHandler(DMAC_TO_IPU, hid);
    } else {
        intr = DIntr();
        *D4_MADR = (unsigned int)image->data & 0x0FFFFFFF;
        *D4_QWC = dma.qwc;
        *D4_CHCR = D_CHCR_STR_M | D_CHCR_DIR_M;
        if (intr) {
            EIntr();
        }
        dma.qwc = 0;
        if (mbs <= CSC_MBS) {
            _doCSC(sys, sys->image, mbs);
        } else {
            _doCSC2(sys, sys->image, mbs);
        }
    }
    cbdata.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(sys->mp, &cbdata);
}
