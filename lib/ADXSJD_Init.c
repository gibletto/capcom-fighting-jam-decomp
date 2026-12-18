/* CRI ADXSJD: an ADXB decoder between SJs. It takes the header and the data from the input joint and puts each
   channel's samples on its own output joint, a ring buffer the decoder writes into directly. */
#include "cri_adxt.h"
#include "stddef.h"
#include "string.h"

#define ADXSJD_MAX_OBJ 16

/* the big-endian halfword at p: the first byte moved up, the second byte under it */
#define ADXSJD_GET_BE16(p) ((Uint16)(*(Uint16 *)(p) << 8 | ((Uint8 *)(p))[1]))

void (*pl2setsfreqfunc)(ADXB adxb, Sint32 sfreq) = NULL;
ADXSJD_OBJ adxsjd_obj[ADXSJD_MAX_OBJ] = {0};

Sint16 *adxsjd_get_wr(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *nreq);

void ADXSJD_Init(void)
{
    ADXB_Init();
    memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
}

void ADXSJD_Finish(void)
{
    memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
}

void adxsjd_clear(ADXSJD sjd)
{
    sjd->trapnsmpl = -1;
    sjd->maxdecsmpl = 0x7FFFFFFF;
    sjd->hdrlen = 0;
    sjd->decnsmpl = 0;
    sjd->decdtlen = 0;
    sjd->decpos = 0;
    sjd->trapcnt = 0;
    sjd->trapdtlen = 0;
    sjd->tilleos = 0;
}

/* the ADXB decodes into sjo[0]'s ring buffer, its channels as far apart as sjo[1]'s buffer is from it */
ADXSJD ADXSJD_Create(SJ sji, Sint32 maxnch, SJ *sjo)
{
    ADXSJD sjd;
    SJ sj0;
    void *buf;
    Sint32 bsize;
    Sint32 xsize;
    Sint32 i;
    Sint32 ch;

    sj0 = sjo[0];
    for (i = 0; i < ADXSJD_MAX_OBJ; i++) {
        if (adxsjd_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXSJD_MAX_OBJ) {
        return NULL;
    }
    sjd = &adxsjd_obj[i];
    buf = SJRBF_GetBufPtr(sj0);
    bsize = SJRBF_GetBufSize(sj0) / 2;
    xsize = SJRBF_GetXtrSize(sj0) / 2;
    sjd->adxb = ADXB_Create(maxnch, buf, bsize, bsize + xsize);
    if (sjd->adxb == NULL) {
        return NULL;
    }
    ADXB_EntryGetWrFunc(sjd->adxb, adxsjd_get_wr, sjd);
    sjd->sji = sji;
    sjd->maxnch = maxnch;
    for (ch = 0; ch < maxnch; ch++) {
        sjd->sjo[ch] = sjo[ch];
    }
    sjd->stat = ADXSJD_STAT_STOP;
    adxsjd_clear(sjd);
    sjd->trapfunc = NULL;
    sjd->trapobj = NULL;
    sjd->fltfunc = NULL;
    sjd->fltobj = NULL;
    sjd->used = 1;
    return sjd;
}

void ADXSJD_Destroy(ADXSJD sjd)
{
    ADXB adxb;

    if (sjd == NULL) {
        return;
    }
    adxb = sjd->adxb;
    if (adxb != NULL) {
        sjd->adxb = NULL;
        ADXB_Destroy(adxb);
    }
    ADXCRS_Lock();
    memset(sjd, 0, sizeof(ADXSJD_OBJ));
    ADXCRS_Unlock();
}

Sint32 ADXSJD_GetStat(ADXSJD sjd)
{
    return sjd->stat;
}

void ADXSJD_SetInSj(ADXSJD sjd, SJ sji)
{
    sjd->sji = sji;
    ADXB_SetAhxInSj(sjd->adxb, sji);
    ADXB_SetAc3InSj(sjd->adxb, sji);
}

void ADXSJD_SetOutSj(ADXSJD sjd, Sint32 ch, SJ sjo)
{
    sjd->sjo[ch] = sjo;
}

void ADXSJD_SetMaxDecSmpl(ADXSJD sjd, Sint32 nsmpl)
{
    sjd->maxdecsmpl = nsmpl;
    ADXB_SetAhxDecSmpl(sjd->adxb, nsmpl);
    ADXB_SetAc3DecSmpl(sjd->adxb, nsmpl);
}

void ADXSJD_TermSupply(ADXSJD sjd)
{
    ADXB_AhxTermSupply(sjd->adxb);
    ADXB_Ac3TermSupply(sjd->adxb);
}

void ADXSJD_Start(ADXSJD sjd)
{
    adxsjd_clear(sjd);
    sjd->stat = ADXSJD_STAT_DECINFO;
}

void ADXSJD_Stop(ADXSJD sjd)
{
    ADXB_Stop(sjd->adxb);
    sjd->stat = ADXSJD_STAT_STOP;
}

/* Skips the zeros before the header and decodes it. ADX data goes on without its header; the formats whose
   decoders read the input joint themselves get it back whole. */
void adxsjd_decode_prep(ADXSJD sjd)
{
    SJ sji;
    ADXB adxb;
    SJCK ck;
    SJCK ck2;
    Sint32 i;
    Sint32 hdrlen;
    Sint32 fmt;

    sji = sjd->sji;
    adxb = sjd->adxb;
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, 0x1000, &ck);
    for (i = 0; i < ck.len; i++) {
        if (ck.data[i] != 0) {
            break;
        }
    }
    SJ_SplitChunk(&ck, i, &ck2, &ck);
    sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck2);
    if (ck.len < 16) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck);
        return;
    }
    hdrlen = ADXB_DecodeHeader(adxb, ck.data, ck.len);
    if (hdrlen == 0 || ck.len < hdrlen) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck);
        return;
    }
    if (hdrlen < 0) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck);
        ADXERR_CallErrFunc2("E03010901 ADXB_DecodeHeader: ", "Can not decode this file format.");
        sjd->stat = ADXSJD_STAT_ERROR;
        return;
    }
    sjd->hdrlen = hdrlen;
    if (ADXB_GetFormat(adxb) == ADXB_FMT_AU) {
        sjd->tilleos = 1;
    }
    if (ADXB_GetFormat(adxb) == ADXB_FMT_SPSD) {
        memcpy(sjd->spsdinfo, ck.data, ck.len > ADXSJD_SPSDINFO_LEN ? ADXSJD_SPSDINFO_LEN : ck.len);
    }
    fmt = ADXB_GetFormat(adxb);
    /* 11 and 20 are formats this build has no decoder for */
    if (fmt == ADXB_FMT_AHX || fmt == 11 || fmt == 20 || fmt == ADXB_FMT_AC3) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck);
    } else {
        SJ_SplitChunk(&ck, hdrlen, &ck, &ck2);
        sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck);
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck2);
    }
    if (adxb->pl2 != 0 && pl2setsfreqfunc != NULL) {
        pl2setsfreqfunc(adxb, adxb->sfreq);
    }
    sjd->stat = ADXSJD_STAT_DECODE;
}

/* the ADXB's get_wr: the output joints' free space */
Sint16 *adxsjd_get_wr(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *nreq)
{
    ADXSJD sjd;
    SJ sj0;
    Sint32 ch;
    Sint32 n;

    sjd = obj;
    sj0 = sjd->sjo[0];
    for (ch = 0; ch < ADXB_GetNumChan(sjd->adxb); ch++) {
        sjd->sjo[ch]->vtbl->GetChunk(sjd->sjo[ch], SJ_LIN_FREE, 0x4000, &sjd->ock[ch]);
    }
    *wpos = (sjd->ock[0].data - SJRBF_GetBufPtr(sj0)) / 2;
    n = sjd->ock[0].len / 2;
    *nroom = n < sjd->maxdecsmpl ? n : sjd->maxdecsmpl;
    if (sjd->trapnsmpl >= 0) {
        *nreq = sjd->trapnsmpl - sjd->trapcnt;
    } else {
        *nreq = 0x1FFFFFFF;
    }
    return ADXB_GetPcmBuf(sjd->adxb);
}

/* Starts decoding what's in the input. At ADX's footer the data has ended: with lnksw on, the zeros after it are
   skipped so that the next ADX data's header comes next. */
void adxsjd_decexec_start(ADXSJD sjd)
{
    ADXB adxb;
    SJ sji;
    SJCK ck;
    Sint16 ftlen;
    Sint32 i;
    Sint32 len;
    Sint32 blksmpl;

    adxb = sjd->adxb;
    sji = sjd->sji;
    if (sjd->trapnsmpl >= 0 && sjd->trapcnt >= sjd->trapnsmpl && sjd->trapfunc != NULL) {
        sjd->trapfunc(sjd->trapobj);
    }
    if (sjd->tilleos == 1 && sji->vtbl->GetNumData(sji, SJ_LIN_DATA) == 0) {
        sjd->stat = ADXSJD_STAT_DECEND;
        return;
    }
    sji->vtbl->GetChunk(sji, SJ_LIN_DATA, SJCK_LEN_MAX, &sjd->ick);
    if (ADXB_GetFormat(adxb) == ADXB_FMT_ADX && sjd->ick.len >= 4 &&
        ADXSJD_GET_BE16(sjd->ick.data) == ADX_FOOTER_ID) {
        sjd->stat = ADXSJD_STAT_DECEND;
        if (ADX_DecodeFooter(sjd->ick.data, sjd->ick.len, &ftlen) == 0) {
            if (sjd->ick.len < ftlen) {
                sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &sjd->ick);
                return;
            }
            SJ_SplitChunk(&sjd->ick, ftlen, &sjd->ick, &ck);
            sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &sjd->ick);
            sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck);
        }
        if (sjd->lnksw == 0) {
            return;
        }
        while (sji->vtbl->GetChunk(sji, SJ_LIN_DATA, SJCK_LEN_MAX, &sjd->ick), (len = sjd->ick.len) != 0) {
            /* the zeros at its start go back as free space */
            for (i = 0; i < sjd->ick.len; i++) {
                if (sjd->ick.data[i] != 0) {
                    break;
                }
            }
            SJ_SplitChunk(&sjd->ick, i, &sjd->ick, &ck);
            sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &sjd->ick);
            sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck);
            if (i < len) {
                return;
            }
        }
        return;
    }
    if (ADXSJD_GetTotalNumSmpl(sjd) <= sjd->decpos) {
        sjd->stat = ADXSJD_STAT_DECEND;
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &sjd->ick);
        return;
    }
    blksmpl = ADXSJD_GetBlkSmpl(sjd);
    if (sjd->sjo[0]->vtbl->GetNumData(sjd->sjo[0], SJ_LIN_FREE) / 2 < blksmpl) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &sjd->ick);
        return;
    }
    /* AHX and AC-3 read the input joint themselves */
    if (ADXB_GetFormat(adxb) == ADXB_FMT_AHX) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &sjd->ick);
    }
    if (ADXB_GetFormat(adxb) == ADXB_FMT_AC3) {
        sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &sjd->ick);
    }
    ADXB_EntryData(adxb, sjd->ick.data, sjd->ick.len);
    ADXB_Start(adxb);
}

/* the decode is done: the data it used goes back to the input's free line, the samples onto the outputs */
void adxsjd_decexec_end(ADXSJD sjd)
{
    ADXB adxb;
    SJ sji;
    SJCK ck;
    SJCK ck2;
    Sint32 nsmpl;
    Sint32 dtlen;
    Sint32 rest;
    Sint32 ch;

    adxb = sjd->adxb;
    sji = sjd->sji;
    rest = ADXB_GetTotalNumSmpl(adxb);
    dtlen = ADXB_GetDecDtLen(adxb);
    nsmpl = ADXB_GetDecNumSmpl(adxb);
    rest -= sjd->decpos;
    if (nsmpl >= rest) {
        nsmpl = rest;
    }
    SJ_SplitChunk(&sjd->ick, dtlen, &ck, &ck2);
    sji->vtbl->PutChunk(sji, SJ_LIN_FREE, &ck);
    sji->vtbl->UngetChunk(sji, SJ_LIN_DATA, &ck2);
    for (ch = 0; ch < ADXB_GetNumChan(sjd->adxb); ch++) {
        SJ_SplitChunk(&sjd->ock[ch], nsmpl * 2, &ck, &ck2);
        if (sjd->fltfunc != NULL) {
            sjd->fltfunc(sjd->fltobj, ch, ck.data, ck.len);
        }
        sjd->sjo[ch]->vtbl->PutChunk(sjd->sjo[ch], SJ_LIN_DATA, &ck);
        sjd->sjo[ch]->vtbl->UngetChunk(sjd->sjo[ch], SJ_LIN_FREE, &ck2);
    }
    sjd->decnsmpl += nsmpl;
    sjd->decdtlen += dtlen;
    sjd->decpos += nsmpl;
    sjd->trapcnt += nsmpl;
    sjd->trapdtlen += dtlen;
    ADXB_Reset(adxb);
}

/* the formats that put out their samples themselves: only the counts */
void adxsjd_decexec_extra(ADXSJD sjd)
{
    ADXB adxb;
    Sint32 nsmpl;
    Sint32 dtlen;
    Sint32 rest;

    adxb = sjd->adxb;
    rest = ADXB_GetTotalNumSmpl(adxb);
    dtlen = ADXB_GetDecDtLen(adxb);
    nsmpl = ADXB_GetDecNumSmpl(adxb);
    rest -= sjd->decpos;
    if (nsmpl < rest) {
        rest = nsmpl;
    }
    sjd->decnsmpl += rest;
    sjd->decdtlen += dtlen;
    sjd->decpos += rest;
}

void adxsjd_decode_exec(ADXSJD sjd)
{
    ADXB adxb;
    Sint32 fmt;

    adxb = sjd->adxb;
    if (ADXB_GetStat(adxb) == ADXB_STAT_STOP) {
        adxsjd_decexec_start(sjd);
    }
    ADXB_ExecHndl(adxb);
    if (ADXB_GetStat(adxb) == ADXB_STAT_DECEND) {
        adxsjd_decexec_end(sjd);
    }
    fmt = adxb->format;
    if (fmt == ADXB_FMT_AHX || fmt == 20 || fmt == 11 || fmt == ADXB_FMT_AC3) {
        adxsjd_decexec_extra(sjd);
    }
}

void ADXSJD_ExecHndl(ADXSJD sjd)
{
    if (sjd->stat == ADXSJD_STAT_DECODE) {
        adxsjd_decode_exec(sjd);
    } else if (sjd->stat == ADXSJD_STAT_DECINFO) {
        adxsjd_decode_prep(sjd);
    }
}

void ADXSJD_ExecServer(void)
{
    Sint32 i;

    for (i = 0; i < ADXSJD_MAX_OBJ; i++) {
        if (adxsjd_obj[i].used == 1) {
            ADXSJD_ExecHndl(&adxsjd_obj[i]);
        }
    }
}

Sint32 ADXSJD_GetDecDtLen(ADXSJD sjd)
{
    return sjd->decdtlen;
}

Sint32 ADXSJD_GetDecNumSmpl(ADXSJD sjd)
{
    return sjd->decnsmpl;
}

void ADXSJD_SetDecPos(ADXSJD sjd, Sint32 pos)
{
    sjd->decpos = pos;
}

Sint32 ADXSJD_GetDecPos(ADXSJD sjd)
{
    return sjd->decpos;
}

void ADXSJD_SetLnkSw(ADXSJD sjd, Sint32 sw)
{
    sjd->lnksw = sw;
}

Sint32 ADXSJD_GetLnkSw(ADXSJD sjd)
{
    return sjd->lnksw;
}

void ADXSJD_SetExtString(ADXSJD sjd, Char8 *str)
{
    ADXB_SetExtString(sjd->adxb, str);
}

void ADXSJD_SetDefExtString(Char8 *str)
{
    ADXB_SetDefExtString(str);
}

void ADXSJD_EntryFltFunc(ADXSJD sjd, void *func, void *obj)
{
    sjd->fltfunc = func;
    sjd->fltobj = obj;
}

void ADXSJD_EntryTrapFunc(ADXSJD sjd, void (*func)(void *obj), void *obj)
{
    sjd->trapfunc = func;
    sjd->trapobj = obj;
}

void ADXSJD_SetTrapNumSmpl(ADXSJD sjd, Sint32 nsmpl)
{
    sjd->trapnsmpl = nsmpl;
}

Sint32 ADXSJD_GetTrapNumSmpl(ADXSJD sjd)
{
    return sjd->trapnsmpl;
}

void ADXSJD_SetTrapCnt(ADXSJD sjd, Sint32 cnt)
{
    sjd->trapcnt = cnt;
}

Sint32 ADXSJD_GetTrapCnt(ADXSJD sjd)
{
    return sjd->trapcnt;
}

void ADXSJD_SetTrapDtLen(ADXSJD sjd, Sint32 len)
{
    sjd->trapdtlen = len;
}

Sint32 ADXSJD_GetTrapDtLen(ADXSJD sjd)
{
    return sjd->trapdtlen;
}

Sint32 ADXSJD_GetFormat(ADXSJD sjd)
{
    return ADXB_GetFormat(sjd->adxb);
}

Sint32 ADXSJD_GetSfreq(ADXSJD sjd)
{
    return ADXB_GetSfreq(sjd->adxb);
}

Sint32 ADXSJD_GetNumChan(ADXSJD sjd)
{
    return ADXB_GetNumChan(sjd->adxb);
}

Sint32 ADXSJD_GetOutBps(ADXSJD sjd)
{
    return ADXB_GetOutBps(sjd->adxb);
}

Sint32 ADXSJD_GetBlkSmpl(ADXSJD sjd)
{
    return ADXB_GetBlkSmpl(sjd->adxb);
}

Sint32 ADXSJD_GetBlkLen(ADXSJD sjd)
{
    return ADXB_GetBlkLen(sjd->adxb);
}

Sint32 ADXSJD_GetTotalNumSmpl(ADXSJD sjd)
{
    return ADXB_GetTotalNumSmpl(sjd->adxb);
}

Sint32 ADXSJD_GetCof(ADXSJD sjd)
{
    return ADXB_GetCof(sjd->adxb);
}

Sint32 ADXSJD_GetNumLoop(ADXSJD sjd)
{
    return ADXB_GetNumLoop(sjd->adxb);
}

Sint32 ADXSJD_GetLpInsNsmpl(ADXSJD sjd)
{
    return ADXB_GetLpInsNsmpl(sjd->adxb);
}

Sint32 ADXSJD_GetLpStartPos(ADXSJD sjd)
{
    return ADXB_GetLpStartPos(sjd->adxb);
}

Sint32 ADXSJD_GetLpStartOfst(ADXSJD sjd)
{
    if (sjd == NULL) {
        return 0;
    }
    return ADXB_GetLpStartOfst(sjd->adxb);
}

Sint32 ADXSJD_GetLpEndPos(ADXSJD sjd)
{
    return ADXB_GetLpEndPos(sjd->adxb);
}

Sint32 ADXSJD_GetLpEndOfst(ADXSJD sjd)
{
    return ADXB_GetLpEndOfst(sjd->adxb);
}

Sint32 ADXSJD_GetAinfLen(ADXSJD sjd)
{
    return ADXB_GetAinfLen(sjd->adxb);
}

/* the AINF chunk's values, once the header is decoded */
Sint16 ADXSJD_GetDefOutVol(ADXSJD sjd)
{
    if (ADXB_GetAinfLen(sjd->adxb) > 0 && (sjd->stat == ADXSJD_STAT_DECODE || sjd->stat == ADXSJD_STAT_DECEND)) {
        return ADXB_GetDefOutVol(sjd->adxb);
    }
    return 0;
}

Sint16 ADXSJD_GetDefPan(ADXSJD sjd, Sint32 ch)
{
    if (ADXB_GetAinfLen(sjd->adxb) > 0 && (sjd->stat == ADXSJD_STAT_DECODE || sjd->stat == ADXSJD_STAT_DECEND)) {
        return ADXB_GetDefPan(sjd->adxb, ch);
    }
    return -128; /* none */
}

Uint8 *ADXSJD_GetDataId(ADXSJD sjd)
{
    if (ADXB_GetAinfLen(sjd->adxb) > 0 && (sjd->stat == ADXSJD_STAT_DECODE || sjd->stat == ADXSJD_STAT_DECEND)) {
        return ADXB_GetDataId(sjd->adxb);
    }
    return NULL;
}

Sint32 ADXSJD_GetHdrLen(ADXSJD sjd)
{
    return sjd->hdrlen;
}

Sint32 ADXSJD_GetFmtBps(ADXSJD sjd)
{
    return ADXB_GetFmtBps(sjd->adxb);
}

void *ADXSJD_GetSpsdInfo(ADXSJD sjd)
{
    return sjd->spsdinfo;
}

void ADXSJD_TakeSnapshot(ADXSJD sjd)
{
    ADXB_TakeSnapshot(sjd->adxb);
}

void ADXSJD_RestoreSnapshot(ADXSJD sjd)
{
    ADXB_RestoreSnapshot(sjd->adxb);
}
