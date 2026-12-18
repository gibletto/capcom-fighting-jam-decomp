/* libgraph's image transfer: a packet sceGsSetDefLoadImage set up, then the image, over DMA channel 2. */
#include "eekernel.h"
#include "eeregs.h"
#include "libgraph.h"

#define SYNC_TIMEOUT 0x1000000 /* polls before the channel is taken to be stuck */

/* the scratchpad's addresses, and the DMA address flag for it */
#define IS_SPR(p) (((unsigned int)(p) & 0x70000000) == 0x70000000)
#define DMA_PHYS(p) ((unsigned int)(p) & 0x0FFFFFFF)
#define D_MADR_SPR 0x80000000

/* sends lp's packet, then the image at srcaddr: 0, or -1 if channel 2 does not finish */
int sceGsExecLoadImage(sceGsLoadImage *lp, long128 *srcaddr)
{
    unsigned int count = 0;

    while (*D2_CHCR & D_CHCR_STR_M) {
        if (count++ > SYNC_TIMEOUT) {
            scePrintf("sceGsExecLoadImage: DMA Ch.2 does not terminate\r\n");
            return -1;
        }
    }
    *D2_QWC = sizeof(sceGsLoadImage) / sizeof(long128);
    if (IS_SPR(lp)) {
        *D2_MADR = DMA_PHYS(lp) | D_MADR_SPR;
    } else {
        *D2_MADR = DMA_PHYS(lp);
    }
    *D2_CHCR = D_CHCR_DIR_M | D_CHCR_STR_M;
    while (*D2_CHCR & D_CHCR_STR_M) {
        if (count++ > SYNC_TIMEOUT) {
            scePrintf("sceGsExecLoadImage: DMA Ch.2 does not terminate\r\n");
            return -1;
        }
    }
    *D2_QWC = lp->giftag1.NLOOP;
    if (IS_SPR(srcaddr)) {
        *D2_MADR = DMA_PHYS(srcaddr) | D_MADR_SPR;
    } else {
        *D2_MADR = DMA_PHYS(srcaddr);
    }
    *D2_CHCR = D_CHCR_DIR_M | D_CHCR_STR_M;
    return 0;
}
