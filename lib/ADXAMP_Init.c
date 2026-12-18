/* CRI ADXAMP: the amplitude meter. A frame at a time it takes each channel's samples from its SJ and puts the
   frame's peak out on another, so that the level can be shown in step with the sound. */
#include "cri_adxt.h"
#include "stddef.h"
#include "string.h"

#define ADXAMP_MAX_OBJ 16

#define ADXAMP_DEF_SFREQ 44100
#define ADXAMP_DEF_FRMLEN 0.1f /* seconds */
#define ADXAMP_FRM_LEN 16        /* bytes in a frame's record */

Sint32 adxsmp_init_cnt = 0;
ADXAMP_OBJ adxamp_obj[ADXAMP_MAX_OBJ] = {0};

void ADXAMP_Init(void)
{
    if (adxsmp_init_cnt == 0) {
        memset(adxamp_obj, 0, sizeof(adxamp_obj));
    }
    adxsmp_init_cnt++;
}

void ADXAMP_Finish(void)
{
    if (--adxsmp_init_cnt == 0) {
        memset(adxamp_obj, 0, sizeof(adxamp_obj));
    }
}

ADXAMP ADXAMP_Create(Sint32 nch, SJ *sji, SJ *sjo)
{
    ADXAMP amp;
    Sint32 i;
    Sint32 ch;

    for (i = 0; i < ADXAMP_MAX_OBJ; i++) {
        if (adxamp_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXAMP_MAX_OBJ) {
        return NULL;
    }
    ADXCRS_Lock();
    amp = &adxamp_obj[i];
    amp->maxnch = nch;
    for (ch = 0; ch < nch; ch++) {
        amp->sji[ch] = sji[ch];
        amp->sjo[ch] = sjo[ch];
        amp->nextr[ch] = 0;
    }
    amp->sfreq = ADXAMP_DEF_SFREQ;
    amp->nch = nch;
    amp->stat = ADXAMP_STAT_STOP;
    amp->nfrm = 0;
    amp->frmlen = ADXAMP_DEF_FRMLEN;
    amp->frmprd = ADXAMP_DEF_FRMLEN;
    amp->used = 1;
    ADXCRS_Unlock();
    return amp;
}

void ADXAMP_Destroy(ADXAMP amp)
{
    if (amp != NULL) {
        ADXCRS_Lock();
        memset(amp, 0, sizeof(ADXAMP_OBJ));
        ADXCRS_Unlock();
    }
}

Sint32 ADXAMP_GetStat(ADXAMP amp)
{
    return amp->stat;
}

/* starts again with every joint emptied and cleared */
void ADXAMP_Start(ADXAMP amp)
{
    SJ sj;
    SJCK ck;
    Sint32 i;

    for (i = 0; i < amp->maxnch; i++) {
        amp->nextr[i] = 0;
    }
    amp->nfrm = 0;
    for (i = 0; i < amp->maxnch; i++) {
        sj = amp->sji[i];
        sj->vtbl->Reset(sj);
        sj->vtbl->GetChunk(sj, SJ_LIN_FREE, sj->vtbl->GetNumData(sj, SJ_LIN_FREE), &ck);
        memset(ck.data, 0, ck.len);
        sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &ck);
    }
    for (i = 0; i < amp->maxnch; i++) {
        sj = amp->sjo[i];
        sj->vtbl->Reset(sj);
        sj->vtbl->GetChunk(sj, SJ_LIN_FREE, sj->vtbl->GetNumData(sj, SJ_LIN_FREE), &ck);
        memset(ck.data, 0, ck.len);
        sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &ck);
    }
    amp->stat = ADXAMP_STAT_EXEC;
}

void ADXAMP_Stop(ADXAMP amp)
{
    amp->stat = ADXAMP_STAT_STOP;
}

/* Measures every whole frame there is samples for and room to put out. With no room after all it stops here. */
void adxamp_extract(ADXAMP amp)
{
    SJCK ck;
    SJCK ock;
    ADXAMP_FRM *frm;
    Sint32 ch;
    Sint32 frmsmpl;
    Sint32 nfrm;
    Sint32 nroom;
    Sint32 n;
    Sint32 i;
    Sint32 j;
    Sint32 nsmpl;
    Sint16 *smpl;
    Sint32 peak;
    Sint32 lvl;

    frmsmpl = amp->sfreq * amp->frmlen;
    for (ch = 0; ch < amp->nch; ch++) {
        nfrm = amp->sji[ch]->vtbl->GetNumData(amp->sji[ch], SJ_LIN_DATA) / 2 / frmsmpl;
        nroom = amp->sjo[ch]->vtbl->GetNumData(amp->sjo[ch], SJ_LIN_FREE) / ADXAMP_FRM_LEN;
        if (nfrm < nroom) {
            nroom = nfrm; /* the frames to measure */
        }
        for (i = 0; i < nroom; i++) {
            peak = 0;
            for (n = 0; n < frmsmpl; n += nsmpl) {
                amp->sji[ch]->vtbl->GetChunk(amp->sji[ch], SJ_LIN_DATA, (frmsmpl - n) * 2, &ck);
                nsmpl = ck.len / 2;
                smpl = (Sint16 *)ck.data;
                for (j = 0; j < nsmpl; j++) {
                    lvl = *smpl++;
                    if (lvl < 0) {
                        lvl = -lvl;
                    }
                    if (peak < lvl) {
                        peak = lvl;
                    }
                }
                amp->sji[ch]->vtbl->PutChunk(amp->sji[ch], SJ_LIN_FREE, &ck);
            }
            amp->sjo[ch]->vtbl->GetChunk(amp->sjo[ch], SJ_LIN_FREE, ADXAMP_FRM_LEN, &ock);
            if (ock.len == 0) {
                for (;;) {
                }
            }
            frm = (ADXAMP_FRM *)ock.data;
            frm->peak = peak;
            frm->pos = amp->nextr[ch];
            frm->sfreq = amp->sfreq;
            frm->nsmpl = frmsmpl;
            amp->sjo[ch]->vtbl->PutChunk(amp->sjo[ch], SJ_LIN_DATA, &ock);
            amp->nextr[ch] += frmsmpl;
            amp->nfrm++;
        }
    }
}

void ADXAMP_ExecHndl(ADXAMP amp)
{
    if (amp->stat == ADXAMP_STAT_EXEC) {
        adxamp_extract(amp);
    }
}

void ADXAMP_ExecServer(void)
{
    Sint32 i;

    for (i = 0; i < ADXAMP_MAX_OBJ; i++) {
        if (adxamp_obj[i].used == 1) {
            ADXAMP_ExecHndl(&adxamp_obj[i]);
        }
    }
}

Sint32 ADXAMP_GetExtractNumSmpl(ADXAMP amp)
{
    return amp->nextr[0];
}

void ADXAMP_SetSfreq(ADXAMP amp, Sint32 sfreq)
{
    amp->sfreq = sfreq;
}

Sint32 ADXAMP_GetSfreq(ADXAMP amp)
{
    return amp->sfreq;
}

void ADXAMP_SetFrmLen(ADXAMP amp, Float32 frmlen)
{
    amp->frmlen = frmlen;
}

Float32 ADXAMP_GetFrmLen(ADXAMP amp)
{
    return amp->frmlen;
}

void ADXAMP_SetFrmPrd(ADXAMP amp, Float32 frmprd)
{
    amp->frmprd = frmprd;
}

Float32 ADXAMP_GetFrmPrd(ADXAMP amp)
{
    return amp->frmprd;
}
