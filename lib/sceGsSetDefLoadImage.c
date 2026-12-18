/* libgraph's image transfer packet: the GIF tags and registers for sending an image to the GS's memory. */
#include "eekernel.h"
#include "eestruct.h"
#include "libgraph.h"

/* sets lp up to send a w by h image in dpsm to (x, y) of the buffer at dbp, dbw wide: the packet's quadwords
   before the image, or 0 when the image is too big for one GIF tag */
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w, short h)
{
    int qwc = 0;

    switch (dpsm) {
    case SCE_GS_PSMCT32:
    case SCE_GS_PSMZ32:
        qwc = w * h >> 2;
        break;
    case SCE_GS_PSMCT24:
    case SCE_GS_PSMZ24:
        qwc = w * h * 3 >> 4;
        break;
    case SCE_GS_PSMCT16:
    case SCE_GS_PSMCT16S:
    case SCE_GS_PSMZ16:
    case SCE_GS_PSMZ16S:
        qwc = w * h >> 3;
        break;
    case SCE_GS_PSMT8:
    case SCE_GS_PSMT8H:
        qwc = w * h >> 4;
        break;
    case SCE_GS_PSMT4:
    case SCE_GS_PSMT4HL:
    case SCE_GS_PSMT4HH:
        qwc = w * h >> 5;
        break;
    }
    if (qwc > 0x7FFF) {
        scePrintf("sceGsSetDefLoadImage: too big size\r\n");
        return 0;
    }
    *(long128 *)&lp->giftag0 = 0;
    lp->giftag0.NLOOP = 4;
    lp->giftag0.NREG = 1;
    lp->giftag0.REGS0 = SCE_GIF_PACKED_AD;
    *(unsigned long *)&lp->bitbltbuf = SCE_GS_SET_BITBLTBUF(0, 0, 0, dbp, dbw, dpsm);
    lp->bitbltbufaddr = SCE_GS_BITBLTBUF;
    *(unsigned long *)&lp->trxpos = SCE_GS_SET_TRXPOS(0, 0, x, y, 0);
    lp->trxposaddr = SCE_GS_TRXPOS;
    *(unsigned long *)&lp->trxreg = SCE_GS_SET_TRXREG(w, h);
    lp->trxregaddr = SCE_GS_TRXREG;
    lp->trxdiraddr = SCE_GS_TRXDIR;
    *(unsigned long *)&lp->trxdir = SCE_GS_SET_TRXDIR(0);
    *(long128 *)&lp->giftag1 = 0;
    lp->giftag1.NLOOP = qwc;
    lp->giftag1.EOP = 1;
    lp->giftag1.FLG = SCE_GIF_IMAGE;
    __asm__ volatile("sync.l");
    return 6;
}
