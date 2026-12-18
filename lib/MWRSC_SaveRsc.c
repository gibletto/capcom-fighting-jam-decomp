/* CRI MWRSC: the scratchpad, which the game and the decoder share. The decoder's copy is swapped in while it
   runs, through DMA. */
#include "cri_adxm.h"
#include "cri_mwsfd.h"
#include "libdma.h"
#include "stddef.h"

#define MWRSC_SPR_SIZE 0x4000 /* the scratchpad's bytes */

#define MWDMA_FROMSPR 8 /* the DMA channels from and to the scratchpad */
#define MWDMA_TOSPR 9

/* who has the scratchpad: 0 the game, 1 the decoder */
Sint32 mwrsc_owner = 0;
Uint8 mwrsc_usrrsc[MWRSC_SPR_SIZE];
Uint8 mwrsc_sfdrsc[MWRSC_SPR_SIZE];

static void mwrsc_WaitSprDmaEnd(void);

void MWRSC_SaveRsc(void)
{
    if (mwrsc_owner != 1) {
        mwrsc_WaitSprDmaEnd();
        MWSPR_SaveSprMem(NULL, MWRSC_SPR_SIZE, mwrsc_usrrsc);
        MWDMA_WaitEnd(MWDMA_FROMSPR);
        MWSPR_RestoreSprMem(mwrsc_sfdrsc, MWRSC_SPR_SIZE, NULL);
        MWDMA_WaitEnd(MWDMA_TOSPR);
        mwrsc_owner = 1;
    }
}

void MWRSC_RestoreRsc(void)
{
    if (mwrsc_owner != 0) {
        mwrsc_WaitSprDmaEnd();
        MWSPR_SaveSprMem(NULL, MWRSC_SPR_SIZE, mwrsc_sfdrsc);
        MWDMA_WaitEnd(MWDMA_FROMSPR);
        MWSPR_RestoreSprMem(mwrsc_usrrsc, MWRSC_SPR_SIZE, NULL);
        MWDMA_WaitEnd(MWDMA_TOSPR);
        mwrsc_owner = 0;
    }
}

static void mwrsc_WaitSprDmaEnd(void)
{
    MWDMA_WaitEnd(MWDMA_FROMSPR);
    MWDMA_WaitEnd(MWDMA_TOSPR);
}

Sint32 MWSPR_SaveSprMem(void *spr, Sint32 size, void *mem)
{
    sceDmaChan *d;

    d = sceDmaGetChan(MWDMA_FROMSPR);
    d->sadr = spr;
    sceDmaRecvN(d, mem, size / 16);
    return 0;
}

Sint32 MWSPR_RestoreSprMem(void *mem, Sint32 size, void *spr)
{
    sceDmaChan *d;

    d = sceDmaGetChan(MWDMA_TOSPR);
    d->sadr = spr;
    sceDmaSendN(d, mem, size / 16);
    return 0;
}

void MWDMA_WaitEnd(Sint32 ch)
{
    sceDmaChan *d;

    d = sceDmaGetChan(ch);
    while (sceDmaSync(d, 1, 30) != 0) {
    }
}

void MWDMA_GetStat(Sint32 ch, Sint32 *stat)
{
    *stat = sceDmaSync(sceDmaGetChan(ch), 1, 30);
}

void mwPlySwitchToIdle(void)
{
    mwPlySaveRsc();
    ADXM_WaitVsync();
    mwPlyRestoreRsc();
}

void mwPlySaveRsc(void)
{
    MWRSC_SaveRsc();
}

void mwPlyRestoreRsc(void)
{
    MWRSC_RestoreRsc();
}
