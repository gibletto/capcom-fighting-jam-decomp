/* CRI ADXT: an SFA header put before a talk's input, made by running the encoder on no samples. */
#include "cri_adxt.h"
#include "cri_sj.h"
#include "string.h"

#define ADXT_HDBUF_LEN 0x400 /* room for the header */
#define ADXT_DMYBUF_LEN 32   /* a channel's samples: none are read */
#define ADXT_SFA_NCH 2

Sint8 adxt_hdbuf[ADXT_HDBUF_LEN] = {0};
Sint8 adxt_dmybuf[ADXT_SFA_NCH * ADXT_DMYBUF_LEN] = {0};

void ADXT_InsertHdrSfa(ADXT adxt, Sint32 nch, Sint32 sfreq, Sint32 nsmpl)
{
    SJ sjhd;
    SJ sjdmy[ADXT_SFA_NCH];
    SJ sji;
    ADXSJE sje;
    SJCK hd;
    SJCK ck;

    ADXSJE_Init();
    sjhd = SJRBF_Create(adxt_hdbuf, ADXT_HDBUF_LEN, 0);
    sjdmy[0] = SJMEM_Create(adxt_dmybuf, ADXT_DMYBUF_LEN);
    sjdmy[1] = SJMEM_Create(adxt_dmybuf + ADXT_DMYBUF_LEN, ADXT_DMYBUF_LEN);
    sji = adxt->sji;
    sje = ADXSJE_Create(ADXT_SFA_NCH, sjdmy, sjhd);
    ADXSJE_SetConfigSfa(sje, nch, sfreq, nsmpl);
    ADXSJE_Start(sje);
    ADXSJE_ExecServer();
    sjhd->vtbl->GetChunk(sjhd, SJ_LIN_DATA, ADXT_HDBUF_LEN, &hd);
    if (hd.len == 0) {
        for (;;) {
        }
    }
    sji->vtbl->GetChunk(sji, SJ_LIN_FREE, hd.len, &ck);
    if (ck.len < hd.len) {
        for (;;) {
        }
    }
    memcpy(ck.data, hd.data, hd.len);
    sjhd->vtbl->PutChunk(sjhd, SJ_LIN_FREE, &hd);
    sji->vtbl->PutChunk(sji, SJ_LIN_DATA, &ck);
    ADXSJE_Stop(sje);
    ADXSJE_Destroy(sje);
    sjhd->vtbl->Destroy(sjhd);
    sjdmy[1]->vtbl->Destroy(sjdmy[1]);
    sjdmy[0]->vtbl->Destroy(sjdmy[0]);
    ADXSJE_Finish();
}
