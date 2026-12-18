/* CRI DTR: each transfer takes what the source joint has ready and the destination joint has room for, in whole
   units, and sends it to the IOP by SIF DMA. The chunks go back to the joints once the DMA is done. */
#include "cri_dtr.h"
#include "cri_dtx.h"
#include "eekernel.h"
#include "sif.h"
#include "stddef.h"
#include "string.h"

#define DTR_MAX_OBJ 32
#define DTR_UNIT 64 /* SIF DMA moves whole quadword lines: every chunk is a multiple of this, and aligned to it */
#define DTR_ALIGN_MASK (DTR_UNIT - 1)
#define DTR_MAX_LEN 0x7FFFFFFF
#define DTR_PADDR_MASK 0x0FFFFFFF /* the physical address of an EE pointer */

struct _dtr_obj {
    Sint8 used;
    Sint8 stat;
    Sint8 dmaing; /* a DMA is under way */
    SJ sjs;
    SJ sjd;
    SJCK cks; /* the chunks being sent */
    SJCK ckd;
    sceSifDmaData dma;
    Uint32 dmaid;
    Sint32 unused1;
    Sint32 unused2;
    Sint32 unit;
    Sint32 total; /* bytes sent since DTR_Start */
};

typedef struct _dtr_obj DTR_OBJ;

Char8 *dtr_build = "\nDTR Ver.1.03 Build:Sep 18 2003 10:00:10\n";
Sint32 dtr_init_cnt = 0;
DTR_OBJ dtr_obj[DTR_MAX_OBJ] = { { 0 } };

void DTR_ExecHndl(DTR dtr)
{
    SJCK cks;
    SJCK cks2;
    SJCK ckd;
    SJCK ckd2;
    Sint32 len;

    if (dtr->stat != DTR_STAT_EXEC) {
        return;
    }
    if (dtr->dmaing == 1 && sceSifDmaStat(dtr->dmaid) < 0) {
        dtr->sjs->vtbl->PutChunk(dtr->sjs, SJ_LIN_FREE, &dtr->cks);
        dtr->cks.data = NULL;
        dtr->cks.len = 0;
        dtr->sjd->vtbl->PutChunk(dtr->sjd, SJ_LIN_DATA, &dtr->ckd);
        dtr->ckd.data = NULL;
        dtr->ckd.len = 0;
        dtr->dmaing = 0;
        dtr->total += dtr->cks.len;
        if (dtr->cks.len != 0) {
            scePrintf("DTR_ExecHndl: Internal Error\n");
            for (;;) {
            }
        }
    }
    if (dtr->dmaing != 0) {
        return;
    }
    dtr->sjs->vtbl->GetChunk(dtr->sjs, SJ_LIN_DATA, DTR_MAX_LEN, &cks);
    dtr->sjd->vtbl->GetChunk(dtr->sjd, SJ_LIN_FREE, DTR_MAX_LEN, &ckd);
    len = (cks.len < ckd.len) ? cks.len : ckd.len;
    len = len / dtr->unit * dtr->unit;
    SJ_SplitChunk(&cks, len, &cks, &cks2);
    dtr->sjs->vtbl->UngetChunk(dtr->sjs, SJ_LIN_DATA, &cks2);
    SJ_SplitChunk(&ckd, len, &ckd, &ckd2);
    dtr->sjd->vtbl->UngetChunk(dtr->sjd, SJ_LIN_FREE, &ckd2);
    if (len <= 0) {
        return;
    }
    if (cks.len & DTR_ALIGN_MASK) {
        scePrintf("DTR_ExecHndl: Internal Error len\n");
        scePrintf("cks.data=%08x, ckd.data=%08x, cks.len=%d\n", cks.data, ckd.data, cks.len);
        for (;;) {
        }
    }
    if ((Uint32)cks.data & DTR_ALIGN_MASK) {
        scePrintf("DTR_ExecHndl: Internal Error cks.data\n");
        scePrintf("cks.data=%08x, ckd.data=%08x, cks.len=%d\n", cks.data, ckd.data, cks.len);
        for (;;) {
        }
    }
    if ((Uint32)ckd.data & DTR_ALIGN_MASK) {
        scePrintf("DTR_ExecHndl: Internal Error ckd.data\n");
        scePrintf("cks.data=%08x, ckd.data=%08x, cks.len=%d\n", cks.data, ckd.data, cks.len);
        for (;;) {
        }
    }
    SyncDCache(cks.data, cks.data + cks.len - 1);
    dtr->dma.data = (Uint32)cks.data & DTR_PADDR_MASK;
    dtr->dma.addr = (Uint32)ckd.data;
    dtr->dma.size = cks.len;
    dtr->dma.mode = 0;
    dtr->dmaid = sceSifSetDma(&dtr->dma, 1);
    if (dtr->dmaid == 0) {
        scePrintf("E0101701 DTR_ExecHndl: can't use DMA\n");
        dtr->sjs->vtbl->UngetChunk(dtr->sjs, SJ_LIN_DATA, &cks);
        dtr->sjd->vtbl->UngetChunk(dtr->sjd, SJ_LIN_FREE, &ckd);
        return;
    }
    dtr->cks = cks;
    dtr->ckd = ckd;
    dtr->dmaing = 1;
}

Sint32 DTR_GetStat(DTR dtr)
{
    return dtr->stat;
}

void DTR_ExecServer(void)
{
    Sint32 i;

    for (i = 0; i < DTR_MAX_OBJ; i++) {
        if (dtr_obj[i].used == 1) {
            DTR_ExecHndl(&dtr_obj[i]);
        }
    }
    DTX_ExecServer();
}

void DTR_Init(void)
{
    scePrintf("DTR_Init: in (%d)\n", dtr_init_cnt);
    if (dtr_init_cnt == 0) {
        memset(dtr_obj, 0, sizeof(dtr_obj));
    }
    dtr_init_cnt++;
    scePrintf("DTR_Init: out\n");
}

void DTR_Finish(void)
{
    dtr_init_cnt--;
}

DTR DTR_Create(SJ sjs, SJ sjd)
{
    DTR dtr;
    Sint32 i;

    SJCRS_Lock();
    for (i = 0; i < DTR_MAX_OBJ; i++) {
        dtr = &dtr_obj[i];
        if (dtr->used == 0) {
            break;
        }
    }
    if (i == DTR_MAX_OBJ) {
        scePrintf("i:%d DTR_MAX_OBJ:%d\n", i, DTR_MAX_OBJ);
        dtr = NULL;
    } else {
        memset(dtr, 0, sizeof(DTR_OBJ));
        dtr->stat = DTR_STAT_STOP;
        dtr->unit = DTR_UNIT;
        dtr->sjs = sjs;
        dtr->sjd = sjd;
        dtr->dmaing = 0;
        dtr->unused1 = 1;
        dtr->used = 1;
        dtr->unused2 = 0;
    }
    SJCRS_Unlock();
    return dtr;
}

void DTR_Destroy(DTR dtr)
{
    SJCRS_Lock();
    dtr->used = 0;
    SJCRS_Unlock();
}

void DTR_Start(DTR dtr)
{
    dtr->total = 0;
    dtr->stat = DTR_STAT_EXEC;
}

/* waits out the DMA under way, then gives its chunks back */
void DTR_Stop(DTR dtr)
{
    dtr->stat = DTR_STAT_STOP;
    if (dtr->dmaing == 1) {
        while (sceSifDmaStat(dtr->dmaid) >= 0) {
        }
        dtr->sjs->vtbl->PutChunk(dtr->sjs, SJ_LIN_FREE, &dtr->cks);
        dtr->cks.data = NULL;
        dtr->cks.len = 0;
        dtr->sjd->vtbl->PutChunk(dtr->sjd, SJ_LIN_DATA, &dtr->ckd);
        dtr->ckd.data = NULL;
        dtr->ckd.len = 0;
        dtr->total += dtr->cks.len;
        dtr->dmaing = 0;
    }
}
