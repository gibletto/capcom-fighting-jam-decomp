/* CRI ADXSJE: the ADX encoder. It takes each channel's 16-bit samples from its own SJ and puts ADX data, header
   first, out on another. A block's samples go through the predictor the decoder will use; what it misses is scaled
   to the block's peak and coded in 4 bits a sample. */
#include "cri_adxt.h"
#include "cri_skg.h"
#include "stddef.h"
#include "string.h"

#define ADX_BLKSMPL 32 /* an ADX block's samples */
#define ADX_BLKLEN 18  /* and its bytes: the scale, then the codes */
#define ADX_SCTLEN 0x800
#define ADX_GAIN_FULL 32767.0 /* a residual at the peak scales to this */
#define ADX_CODE_STEP 4681 /* a code's step: the peak over 7 */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLIP16(a) ((a) > 0x7FFF ? 0x7FFF : ((a) < -0x8000 ? -0x8000 : (a))) /* a held to 16 bits */

#define ADXSJE_STAT_STOP 0
#define ADXSJE_STAT_PREP 1
#define ADXSJE_STAT_EXEC 2
#define ADXSJE_STAT_END 3

Char8 *adxenc_build = "\nADXENC/PS2EE Ver.1.08 Build:Sep 18 2003 09:59:58\n";
Sint32 AdxGainDataMax = 0x1000; /* the largest scale */

Sint32 ADXSJE_GetVersion(void)
{
    return 0x100;
}

Char8 *ADXSJE_GetVerStr(void)
{
    return "ADXENC.DLL Ver.1.08 Sep 18 2003";
}

/* where the block holding sample nsmpl starts in the data */
Sint32 adxsje_nsmpl_to_ofst(Sint32 nch, Sint32 hdrlen, Sint32 nsmpl)
{
    return (nsmpl + ADX_BLKSMPL - 1) / ADX_BLKSMPL * nch * ADX_BLKLEN + hdrlen + 4;
}

/* A loop's figures: the samples put in front so that the loop starts on a block of every channel, and a header
   long enough that the loop's start falls on a sector. */
void ADXSJE_CalcLpInfo(Sint32 nch, Sint32 lpspos, Sint32 lpepos, Sint32 *hdrlen, Sint32 *lpinsnsmpl, Sint32 *lpsofst,
                       Sint32 *lpeofst)
{
    Sint32 align;
    Sint32 infolen;
    Sint32 ofst;
    Sint32 pad;

    align = (nch == 1) ? ADX_BLKSMPL * 2 : ADX_BLKSMPL;
    *lpinsnsmpl = (align - lpspos % align) % align;
    ofst = (lpspos + *lpinsnsmpl) / ADX_BLKSMPL * nch * ADX_BLKLEN;
    infolen = ADX_CalcHdrInfoLen(1, 0, 4, 4);
    ofst += infolen + 4;
    pad = (ADX_SCTLEN - ofst % ADX_SCTLEN) % ADX_SCTLEN;
    *hdrlen = infolen + pad;
    *lpsofst = adxsje_nsmpl_to_ofst(nch, *hdrlen, lpspos + *lpinsnsmpl);
    *lpeofst = adxsje_nsmpl_to_ofst(nch, *hdrlen, lpepos + *lpinsnsmpl);
}

/* the figures from an ADX header in buf; gives ADX_DecodeInfo's result */
Sint32 ADXSJE_GetInfo(Uint8 *buf, Sint32 bsize, Sint32 *nbits, Sint32 *nch, Sint32 *sfreq, Sint32 *nsmpl)
{
    Sint16 hdrlen;
    Sint8 fmt;
    Sint8 bits;
    Sint8 blklen;
    Sint8 chans;
    Sint32 blksmpl;
    Sint32 ret;

    ret = ADX_DecodeInfo(buf, bsize, &hdrlen, &fmt, &bits, &blklen, &chans, sfreq, nsmpl, &blksmpl);
    *nch = chans;
    *nbits = bits;
    return ret;
}

/* Puts n numbers of size bytes on sj, big-endian (as a 68000 has them); gives n, or 0 if there's no room */
Sint32 adxsje_write68(void *buf, Sint32 size, Sint32 n, SJ sj)
{
    SJCK ck;
    Sint32 len;
    Sint32 i;
    Sint32 *src32;
    Sint32 *dst32;
    Sint16 *src16;
    Sint16 *dst16;
    Sint32 v;

    len = size * n;
    sj->vtbl->GetChunk(sj, SJ_LIN_FREE, len, &ck);
    if (ck.len < len) {
        sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &ck);
        return 0;
    }
    if (size == 4) {
        src32 = (Sint32 *)buf;
        dst32 = (Sint32 *)ck.data;
        for (i = 0; i < n; i++) {
            v = *src32++;
            *dst32++ = ((v >> 24 & 0xFF) | v << 24) | ((v << 8 & 0xFF0000) | (v >> 8 & 0xFF00));
        }
    } else if (size == 2) {
        src16 = (Sint16 *)buf;
        dst16 = (Sint16 *)ck.data;
        for (i = 0; i < n; i++) {
            *dst16++ = (*src16 >> 8 & 0xFF) | (*src16 << 8 & 0xFF00);
            src16++;
        }
    } else if (size == 1) {
        memcpy(ck.data, buf, (Uint16)n);
    } else {
        for (;;) {
        }
    }
    sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
    return n;
}

void iirflt_init(void)
{
    memset(adxsje_iirflt_obj, 0, sizeof(adxsje_iirflt_obj));
}

/* a free predictor, or NULL */
IIRFLT iirflt_create(void)
{
    IIRFLT flt;
    Sint32 i;

    for (i = 0; i < IIRFLT_MAX_OBJ; i++) {
        flt = &adxsje_iirflt_obj[i];
        if (flt->used == 0) {
            break;
        }
    }
    if (i >= IIRFLT_MAX_OBJ) {
        return NULL;
    }
    return flt;
}

void iirflt_destroy(IIRFLT flt)
{
    if (flt != NULL) {
        flt->used = 0;
        memset(flt, 0, sizeof(IIRFLT_OBJ));
    }
}

void iirflt_set_coef(IIRFLT flt, Sint16 k0, Sint16 k1)
{
    flt->k0 = k0;
    flt->k1 = k1;
}

void iirflt_set_delay(IIRFLT flt, Sint16 d0, Sint16 d1)
{
    flt->d0 = d0;
    flt->d1 = d1;
}

void iirflt_get_delay(IIRFLT flt, Sint16 *d0, Sint16 *d1)
{
    *d0 = flt->d0;
    *d1 = flt->d1;
}

/* the sample the decoder makes of a residual sig */
Sint16 iirflt_put_sig(IIRFLT flt, Sint16 sig)
{
    Sint32 v;
    Sint16 smpl;

    if (flt != NULL) {
        v = (flt->k0 * flt->d0 + flt->k1 * flt->d1 >> 12) + sig;
        smpl = MIN(MAX(v, -0x8000), 0x7FFF);
        flt->d1 = flt->d0;
        flt->d0 = smpl;
        return smpl;
    }
    return sig;
}

/* a free residual filter for blocks of nsmpl samples, or NULL */
PFLT pflt_create(Sint32 nsmpl)
{
    IIRFLT iir;
    PFLT flt;
    Sint32 i;

    iir = iirflt_create();
    if (iir == NULL) {
        return NULL;
    }
    for (i = 0; i < PFLT_MAX_OBJ; i++) {
        flt = &adxsje_prdflt_obj[i];
        if (flt->used == 0) {
            break;
        }
    }
    flt->nsmpl = nsmpl;
    flt->iir = iir;
    if (i < PFLT_MAX_OBJ) {
        flt->used = 1;
        return flt;
    }
    return NULL;
}

void pflt_destroy(PFLT flt)
{
    if (flt != NULL) {
        flt->used = 0;
        memset(flt, 0, sizeof(PFLT_OBJ));
    }
}

void pflt_set_coef(PFLT flt, Sint16 k0, Sint16 k1)
{
    flt->k0 = k0;
    flt->k1 = k1;
}

/* the coefficients for a cutoff frequency cof at sampling rate sfreq, for both predictors. The header holds cof
   in 16 bits. */
void pflt_calc_coef(PFLT flt, Sint32 cof, Sint32 sfreq)
{
    Sint16 k0;
    Sint16 k1;

    ADX_GetCoefficient((Sint16)cof, sfreq, &k0, &k1);
    pflt_set_coef(flt, k0, k1);
    iirflt_set_coef(flt->iir, k0, k1);
}

void pflt_set_delay(PFLT flt, Sint16 d0, Sint16 d1)
{
    flt->d0 = d0;
    flt->d1 = d1;
}

/* Sample i of a block: keeps its residual and the block's peak. The block starts afresh at sample 0. */
void pflt_put_sig(PFLT flt, Sint32 i, Sint16 sig)
{
    Sint32 j;
    Sint16 r;
    Sint32 a;

    if (i == 0) {
        for (j = 0; j < flt->nsmpl; j++) {
            flt->rsig[j] = 0;
        }
        flt->peak = 0;
    }
    if (flt == NULL) {
        return;
    }
    /* what the predictor misses; the macro works its argument out in each of its tests */
    r = *(flt->rsig + i) = CLIP16(sig - ((flt->k0 * flt->d0) >> 12) - ((flt->k1 * flt->d1) >> 12));
    a = (r < 0) ? -r : r;
    if (flt->peak < a) {
        flt->peak = a;
    }
    flt->d1 = flt->d0;
    flt->d0 = sig;
}

/* the block's scale (a code's step) and the gain that brings its residual to full scale */
void pflt_calc_gain(PFLT flt)
{
    Sint32 scale;

    scale = MAX(MIN((flt->peak - 1) / 7 + 1, AdxGainDataMax), 1);
    flt->scale = scale;
    if (flt->peak == 0) {
        flt->gain = ADX_GAIN_FULL;
    } else {
        flt->gain = ADX_GAIN_FULL / flt->peak;
    }
}

Sint16 pflt_get_rsig(PFLT flt, Sint32 i)
{
    if (flt == NULL) {
        return 0;
    }
    return flt->rsig[i];
}

Sint8 pflt_get_rsig_q(PFLT flt, Sint32 i)
{
    if (flt == NULL) {
        return 0;
    }
    return flt->rsig_q[i];
}

void pflt_set_rsig_q(PFLT flt, Sint32 i, Sint8 q)
{
    flt->rsig_q[i] = q;
}

/* here, after the filters (which see their objects through cri_adxt.h), so "(c)CRI" follows pflt_calc_gain's
   constants */
Char8 *cri_str = "(c)CRI"; /* the header ends with it */
ADXSJE_OBJ adxsje_obj[ADXSJE_MAX_OBJ] = {0};
IIRFLT_OBJ adxsje_iirflt_obj[IIRFLT_MAX_OBJ] = {0};
PFLT_OBJ adxsje_prdflt_obj[PFLT_MAX_OBJ] = {0};

/* Takes nsmpl samples a channel into pcm, if every channel has them; gives the samples taken, or 0 */
Sint32 adxsje_get_pcm_data(ADXSJE sje, Sint32 pos, Sint32 nsmpl, Sint16 **pcm)
{
    SJCK ck;
    Sint32 ch;
    Sint32 n;
    SJ *sji;

    sji = sje->sji;
    n = 0;
    for (ch = 0; ch < sje->nch; ch++) {
        n = sji[ch]->vtbl->GetNumData(sji[ch], SJ_LIN_DATA) / sizeof(Sint16);
        if (n < nsmpl) {
            return 0;
        }
    }
    for (ch = 0; ch < sje->nch; ch++) {
        for (n = 0; n < nsmpl;) {
            sji[ch]->vtbl->GetChunk(sji[ch], SJ_LIN_DATA, nsmpl * sizeof(Sint16), &ck);
            memcpy(&pcm[ch][n], ck.data, ck.len);
            n += (Sint16)(ck.len / sizeof(Sint16)); /* counted in 16 bits */
            sji[ch]->vtbl->PutChunk(sji[ch], SJ_LIN_FREE, &ck);
        }
    }
    return n;
}

/* Codes channel ch's block: the residual's gain first, then each sample through the decoder's own predictor, so
   that the residual is taken from what the decoder will make. */
Sint32 adxsje_calc_rsig(ADXSJE sje, Sint32 ch)
{
    PFLT flt;
    IIRFLT iir;
    Sint16 d0;
    Sint16 d1;
    Sint32 i;
    Sint16 sig;
    Sint32 v;
    Sint32 r;

    flt = sje->pflt[ch];
    iir = flt->iir;
    pflt_set_delay(flt, sje->dly0[ch], sje->dly1[ch]);
    for (i = 0; i < sje->blksmpl; i++) {
        pflt_put_sig(flt, i, *(sje->sbuf[ch] + i));
    }
    pflt_calc_gain(flt);
    iirflt_set_delay(flt->iir, sje->dly0[ch], sje->dly1[ch]);
    for (i = 0; i < sje->blksmpl; i++) {
        sig = *(sje->sbuf[ch] + i);
        iirflt_get_delay(iir, &d0, &d1);
        pflt_set_delay(flt, d0, d1);
        pflt_put_sig(flt, i, sig);
        v = pflt_get_rsig(flt, i) * flt->gain;
        v = (Sint16)((v > 0x7FFF) ? 0x7FFF : (v < -0x8000) ? -0x8000 : v);
        v = ((v < 0) ? v - ADX_CODE_STEP / 2 : v + ADX_CODE_STEP / 2) / ADX_CODE_STEP;
        v = (v < 7) ? ((v < -8) ? -8 : v) : 7;
        pflt_set_rsig_q(flt, i, v);
        v = v * flt->scale;
        r = (Sint16)((v > 0x7FFF) ? 0x7FFF : (v < -0x8000) ? -0x8000 : v);
        iirflt_put_sig(flt->iir, r);
    }
    return 0;
}

/* Keeps channel ch's residual as it is, at full scale and as its codes give it back, and packs the codes. */
void adxsje_set_rsig(ADXSJE sje, Sint32 ch)
{
    Sint32 b;
    Sint32 n;
    PFLT flt;
    Sint16 *res;
    Sint16 *sres;
    Sint16 *qres;
    Uint8 *adpcm;
    Sint32 spb;
    Sint32 i;
    Sint32 q;
    Sint32 v;

    n = 0;
    b = -1;
    spb = 8 / sje->outbps;
    res = sje->res[ch];
    sres = sje->sres[ch];
    qres = sje->qres[ch];
    adpcm = sje->adpcm[ch];
    flt = sje->pflt[ch];
    for (i = 0; i < sje->blksmpl; i++) {
        res[i] = pflt_get_rsig(flt, i);
        v = res[i] * flt->gain;
        v = (v > 0x7FFF) ? 0x7FFF : (v < -0x8000) ? -0x8000 : v;
        sres[i] = v;
        v = ((sres[i] < 0) ? v - ADX_CODE_STEP / 2 : v + ADX_CODE_STEP / 2) / ADX_CODE_STEP;
        q = (v < 7) ? ((v < -8) ? -8 : v) : 7;
        v = q * flt->scale * flt->gain;
        if (v <= 0x7FFF) {
            if (v < -0x8000) {
                v = -0x8000;
            }
        } else {
            v = 0x7FFF;
        }
        qres[i] = v;
        if (i % spb == 0) {
            b++;
            n = 1;
            adpcm[b] = 0;
        }
        q = (q << (8 - sje->outbps) & 0xFF) >> (8 - sje->outbps);
        adpcm[b] |= q << (spb - n) * sje->outbps;
        n++;
    }
}

/* Codes a block of every channel; gives its samples, or 0 if they haven't all come in */
Sint32 adxsje_encode_blk(ADXSJE sje)
{
    Sint16 *pcm[ADXT_MAX_NCH];
    Sint16 d0;
    Sint16 d1;
    Sint32 nsmpl;
    Sint32 i;
    Sint32 ch;
    PFLT flt;
    IIRFLT iir;

    pcm[0] = sje->sbuf[0];
    pcm[1] = sje->sbuf[1];
    nsmpl = sje->endpos - sje->encpos;
    if (nsmpl > sje->blksmpl) {
        nsmpl = sje->blksmpl;
    }
    if (adxsje_get_pcm_data(sje, sje->encpos, nsmpl, pcm) == 0) {
        return 0;
    }
    if (nsmpl < sje->blksmpl) {
        for (i = 0; i < sje->nch; i++) {
            if (pcm[i] != NULL) {
                memset(&pcm[i][nsmpl], 0, (sje->blksmpl - nsmpl) * sizeof(Sint16));
            }
        }
    }
    sje->encpos += sje->blksmpl;
    for (ch = 0; ch < sje->nch; ch++) {
        adxsje_calc_rsig(sje, ch);
        flt = sje->pflt[ch];
        iir = flt->iir;
        sje->scale[ch] = flt->scale;
        sje->gain[ch] = flt->gain;
        iirflt_get_delay(iir, &d0, &d1);
        sje->dly0[ch] = d0;
        sje->dly1[ch] = d1;
        adxsje_set_rsig(sje, ch);
    }
    return sje->blksmpl;
}

/* Puts each channel's block out: its scale, scrambled with the key (0 for a silent block), then its codes */
Sint32 adxsje_output_sdata(ADXSJE sje)
{
    SJ sjo;
    Sint32 len;
    Sint32 ch;
    Sint32 *code;
    Sint16 sc;
    Sint8 b;

    sjo = sje->sjo;
    len = 0;
    for (ch = 0; ch < sje->nch; ch++) {
        sc = (sje->scale[ch] - 1) ^ sje->k0;
        sje->k0 = (sje->k0 * sje->km + sje->ka) & 0x7FFF;
        code = (Sint32 *)sje->adpcm[ch];
        if (code[0] == 0 && code[1] == 0 && code[2] == 0 && code[3] == 0) {
            sc = 0;
        }
        b = sc >> 8;
        adxsje_write68(&b, 1, 1, sjo);
        b = sc;
        adxsje_write68(&b, 1, 1, sjo);
        adxsje_write68(code, 1, 16, sjo);
        len += ADX_BLKLEN;
    }
    return len;
}

/* Codes blocks as long as there are samples and room for them; gives the bytes put out */
Sint32 adxsje_encode_data(ADXSJE sje)
{
    SJ sjo;
    Sint32 len;

    sjo = sje->sjo;
    len = 0;
    do {
        if (sjo->vtbl->GetNumData(sjo, SJ_LIN_FREE) / ADX_BLKLEN / sje->nch <= 0) {
            break;
        }
        if (adxsje_encode_blk(sje) == 0) {
            break;
        }
        len += adxsje_output_sdata(sje);
    } while (sje->encpos < sje->endpos);
    return len;
}

/* Puts the footer out; with a loop it fills the sector. Gives its length, or 0 if there's no room. */
Sint32 adxsje_write_end_code(ADXSJE sje)
{
    SJ sjo;
    Sint32 len;
    Sint32 i;
    Uint16 code;
    Sint8 zero;
    Sint32 dtlen;
    Sint32 n;

    sjo = sje->sjo;
    dtlen = sje->encdtlen;
    if (sje->nloop <= 0) {
        len = sje->blklen;
    } else {
        len = (dtlen + sje->blklen + ADX_SCTLEN - 1) / ADX_SCTLEN * ADX_SCTLEN - dtlen;
    }
    n = len - 4;
    if (sjo->vtbl->GetNumData(sjo, SJ_LIN_FREE) < len) {
        return 0;
    }
    code = 0x8001;
    adxsje_write68(&code, 2, 1, sjo);
    code = n;
    adxsje_write68(&code, 2, 1, sjo);
    zero = 0;
    for (i = 0; i < n; i++) {
        adxsje_write68(&zero, 1, 1, sjo);
    }
    return len;
}

/* writes n items of size bytes, else leaves the header unfinished */
#define ADXSJE_WRITE(p, size, n)                        \
    if (adxsje_write68((p), (size), (n), sjo) != (n)) { \
        goto err;                                       \
    }

/* Puts the header out: its fields, the loops, the AINF chunk, then zeros up to the copyright that ends it. Gives
   its length, or 0 if there's no room. */
Sint32 adxsje_output_header(ADXSJE sje, SJ sjo)
{
    SJCK ck;
    Sint32 w;
    Uint16 id;
    Sint16 h;
    Sint16 ofst;
    Sint8 b;
    Sint32 padend;
    Sint32 crilen;
    Sint32 room;
    Sint32 len;
    Sint32 i;

    crilen = strlen(cri_str);
    sjo->vtbl->GetChunk(sjo, SJ_LIN_FREE, 0x7FFFFFFF, &ck);
    room = ck.len;
    sjo->vtbl->UngetChunk(sjo, SJ_LIN_FREE, &ck);
    if (room < sje->hdinfolen + 4) {
        return 0;
    }
    id = ADX_HEADER_ID;
    ADXSJE_WRITE(&id, 2, 1);
    ofst = sje->hdinfolen;
    ADXSJE_WRITE(&ofst, 2, 1);
    len = 0; /* counts what follows these two */
    b = sje->fmt;
    ADXSJE_WRITE(&b, 1, 1);
    len++;
    b = sje->blklen;
    ADXSJE_WRITE(&b, 1, 1);
    len++;
    b = sje->outbps;
    ADXSJE_WRITE(&b, 1, 1);
    len++;
    b = sje->nch;
    ADXSJE_WRITE(&b, 1, 1);
    len++;
    w = sje->sfreq;
    ADXSJE_WRITE(&w, 4, 1);
    len += 4;
    w = sje->totalnsmpl;
    ADXSJE_WRITE(&w, 4, 1);
    len += 4;
    h = sje->cof;
    ADXSJE_WRITE(&h, 2, 1);
    len += 2;
    b = 4; /* the version */
    ADXSJE_WRITE(&b, 1, 1);
    len++;
    if (sje->k0 == 0) {
        b = 0;
    } else {
        b = 8; /* the data is scrambled */
    }
    ADXSJE_WRITE(&b, 1, 1);
    len++;
    w = 0;
    ADXSJE_WRITE(&w, 4, 1);
    len += 4;
    h = sje->idly0[0];
    ADXSJE_WRITE(&h, 2, 1);
    len += 2;
    h = sje->idly1[0];
    ADXSJE_WRITE(&h, 2, 1);
    len += 2;
    h = sje->idly0[1];
    ADXSJE_WRITE(&h, 2, 1);
    len += 2;
    h = sje->idly1[1];
    ADXSJE_WRITE(&h, 2, 1);
    len += 2;
    if (sje->nloop > 0) {
        h = sje->lpinsnsmpl;
        ADXSJE_WRITE(&h, 2, 1);
        len += 2;
        h = sje->nloop;
        ADXSJE_WRITE(&h, 2, 1);
        len += 2;
        for (i = 0; i < sje->nloop; i++) {
            h = i;
            ADXSJE_WRITE(&h, 2, 1);
            len += 2;
            h = 1; /* the loop's type */
            ADXSJE_WRITE(&h, 2, 1);
            len += 2;
            w = sje->lpspos;
            ADXSJE_WRITE(&w, 4, 1);
            len += 4;
            w = sje->lpsofst;
            ADXSJE_WRITE(&w, 4, 1);
            len += 4;
            w = sje->lpepos;
            ADXSJE_WRITE(&w, 4, 1);
            len += 4;
            w = sje->lpeofst;
            ADXSJE_WRITE(&w, 4, 1);
            len += 4;
        }
    }
    if (sje->ainf == 1) {
        if (sje->nloop == 0) {
            w = 0;
            ADXSJE_WRITE(&w, 4, 1);
            len += 4;
        }
        w = 0x41494E46; /* "AINF" */
        ADXSJE_WRITE(&w, 4, 1);
        len += 4;
        w = 0x18;
        ADXSJE_WRITE(&w, 4, 1);
        len += 4;
        ADXSJE_WRITE(sje->dataid, 1, 16);
        len += 16;
        h = sje->defoutvol;
        ADXSJE_WRITE(&h, 2, 1);
        len += 2;
        h = 0;
        ADXSJE_WRITE(&h, 2, 1);
        len += 2;
        h = sje->defpan[0];
        ADXSJE_WRITE(&h, 2, 1);
        len += 2;
        h = sje->defpan[1];
        ADXSJE_WRITE(&h, 2, 1);
        len += 2;
    }
    b = 0;
    padend = sje->hdinfolen - crilen;
    while (len < padend) {
        ADXSJE_WRITE(&b, 1, 1);
        len++;
    }
    ADXSJE_WRITE(cri_str, 1, crilen);
    len += crilen;
    return len + 4;
err:
    return 0;
}

void ADXSJE_Init(void)
{
    SKG_Init();
    memset(adxsje_obj, 0, sizeof(adxsje_obj));
}

void ADXSJE_Finish(void)
{
    SKG_Finish();
    memset(adxsje_obj, 0, sizeof(adxsje_obj));
}

/* An encoder of nch channels from sji to sjo, set for 44.1 kHz 4-bit ADX of unknown length, or NULL. */
ADXSJE ADXSJE_Create(Sint32 nch, SJ *sji, SJ sjo)
{
    ADXSJE sje;
    Sint32 i;
    Sint32 ch;

    for (i = 0; i < ADXSJE_MAX_OBJ; i++) {
        if (adxsje_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXSJE_MAX_OBJ) {
        return NULL;
    }
    sje = &adxsje_obj[i];
    sje->maxnch = nch;
    for (ch = 0; ch < nch; ch++) {
        sje->sji[ch] = sji[ch];
    }
    sje->sjo = sjo;
    sje->stat = ADXSJE_STAT_STOP;
    sje->encnsmpl = 0;
    sje->encdtlen = 0;
    sje->encpos = 0;
    sje->maxencsmpl = 0x7FFF0000;
    sje->hdinfolen = ADX_CalcHdrInfoLen(0, 0, 4, 4);
    sje->fmt = 3;
    sje->sfreq = 44100;
    sje->blklen = ADX_BLKLEN;
    sje->outbps = 4;
    sje->nch = nch;
    sje->blksmpl = (ADX_BLKLEN - 2) * 8 / sje->outbps;
    sje->cof = 500;
    sje->totalnsmpl = 0x7FFF0000;
    sje->lpinsnsmpl = 0;
    sje->nloop = 0;
    sje->lpspos = 0;
    sje->lpsofst = 0;
    sje->lpepos = 0;
    sje->lpeofst = 0;
    sje->rsv2 = 0;
    sje->endpos = 0;
    sje->rsv3 = ((sje->totalnsmpl - 1) / sje->blksmpl + 1) * sje->blksmpl; /* the total in whole blocks */
    sje->pflt[0] = pflt_create(sje->blksmpl);
    sje->pflt[1] = pflt_create(sje->blksmpl);
    sje->idly1[0] = 0;
    sje->idly0[0] = 0;
    sje->idly1[1] = 0;
    sje->idly0[1] = 0;
    sje->ainf = 0;
    sje->defoutvol = 0;
    sje->defpan[0] = -128;
    sje->defpan[1] = -128;
    memset(sje->dataid, 0, sizeof(sje->dataid));
    sje->used = 1;
    return sje;
}

void ADXSJE_Destroy(ADXSJE sje)
{
    if (sje == NULL) {
        return;
    }
    ADXCRS_Lock();
    if (sje->pflt[0] != NULL) {
        pflt_destroy(sje->pflt[0]);
    }
    if (sje->pflt[1] != NULL) {
        pflt_destroy(sje->pflt[1]);
    }
    *(Sint32 *)sje = 0; /* used, stat, maxnch and eos in one store */
    ADXCRS_Unlock();
}

Sint32 ADXSJE_GetStat(ADXSJE sje)
{
    return sje->stat;
}

/* Starts encoding. The samples put in front of a loop go into each input as silence. */
void ADXSJE_Start(ADXSJE sje)
{
    SJCK ck;
    Sint32 ch;
    Sint32 len;

    for (ch = 0; ch < sje->nch; ch++) {
        len = sje->lpinsnsmpl * 2;
        if (len > 0) {
            sje->sji[ch]->vtbl->GetChunk(sje->sji[ch], SJ_LIN_FREE, len, &ck);
            if (ck.len != len) {
                sje->sji[ch]->vtbl->UngetChunk(sje->sji[ch], SJ_LIN_FREE, &ck);
                for (;;) {
                }
            }
            memset(ck.data, 0, ck.len);
            sje->sji[ch]->vtbl->PutChunk(sje->sji[ch], SJ_LIN_DATA, &ck);
        }
    }
    sje->encnsmpl = 0;
    sje->encdtlen = 0;
    sje->encpos = 0;
    sje->eos = 0;
    sje->stat = ADXSJE_STAT_PREP;
}

void ADXSJE_Stop(ADXSJE sje)
{
    sje->eos = 1;
}

void ADXSJE_SetSfreq(ADXSJE sje, Sint32 sfreq)
{
    sje->sfreq = sfreq;
}

void ADXSJE_SetHdInfoSize(ADXSJE sje, Sint32 size)
{
    sje->hdinfolen = size;
}

void ADXSJE_SetNumChan(ADXSJE sje, Sint32 nch)
{
    sje->nch = nch;
}

void ADXSJE_SetOutBps(ADXSJE sje, Sint32 bps)
{
    sje->outbps = bps;
}

void ADXSJE_SetBlkSmpl(ADXSJE sje, Sint32 nsmpl)
{
    sje->blksmpl = nsmpl;
    if (sje->pflt[0] != NULL) {
        pflt_destroy(sje->pflt[0]);
    }
    sje->pflt[0] = pflt_create(sje->blksmpl);
    if (sje->pflt[1] != NULL) {
        pflt_destroy(sje->pflt[1]);
    }
    sje->pflt[1] = pflt_create(sje->blksmpl);
}

void ADXSJE_SetBlkLen(ADXSJE sje, Sint32 len)
{
    sje->blklen = len;
}

void ADXSJE_SetTotalNumSmpl(ADXSJE sje, Sint32 nsmpl)
{
    sje->endpos = nsmpl;
    sje->totalnsmpl = nsmpl;
}

void ADXSJE_SetCof(ADXSJE sje, Sint32 cof)
{
    sje->cof = cof;
}

void ADXSJE_SetNumLoop(ADXSJE sje, Sint32 nloop)
{
    sje->nloop = nloop;
}

void ADXSJE_SetLpInsNsmpl(ADXSJE sje, Sint32 nsmpl)
{
    sje->lpinsnsmpl = nsmpl;
}

void ADXSJE_SetLpStartPos(ADXSJE sje, Sint32 pos)
{
    sje->lpspos = pos;
}

void ADXSJE_SetLpStartOfst(ADXSJE sje, Sint32 ofst)
{
    sje->lpsofst = ofst;
}

void ADXSJE_SetLpEndPos(ADXSJE sje, Sint32 pos)
{
    sje->lpepos = pos;
}

void ADXSJE_SetLpEndOfst(ADXSJE sje, Sint32 ofst)
{
    sje->lpeofst = ofst;
}

/* the AINF chunk's fields: setting any of them adds the chunk to the header */
void ADXSJE_SetAinfOutputVol(ADXSJE sje, Sint32 vol)
{
    if (sje->ainf != 1) {
        sje->ainf = 1;
        sje->hdinfolen += 0x24;
    }
    sje->defoutvol = vol;
}

void ADXSJE_SetAinfOutputPan(ADXSJE sje, Sint32 ch, Sint32 pan)
{
    if (sje->ainf != 1) {
        sje->ainf = 1;
        sje->hdinfolen += 0x24;
    }
    sje->defpan[ch] = pan;
}

void ADXSJE_SetAinfDataId(ADXSJE sje, Char8 *dataid)
{
    if (sje->ainf != 1) {
        sje->ainf = 1;
        sje->hdinfolen += 0x24;
    }
    memset(sje->dataid, 0, sizeof(sje->dataid));
    strncpy(sje->dataid, dataid, sizeof(sje->dataid));
}

void ADXSJE_ClearAinf(ADXSJE sje)
{
    if (sje->ainf == 1) {
        sje->ainf = 0;
        sje->hdinfolen += 0x24;
    }
    sje->defoutvol = 0;
    sje->defpan[0] = -128;
    sje->defpan[1] = -128;
    memset(sje->dataid, 0, sizeof(sje->dataid));
}

/* the figures for an SFA stream's header */
void ADXSJE_SetConfigSfa(ADXSJE sje, Sint32 nch, Sint32 sfreq, Sint32 nsmpl)
{
    ADXSJE_SetNumChan(sje, nch);
    ADXSJE_SetSfreq(sje, sfreq);
    ADXSJE_SetTotalNumSmpl(sje, nsmpl);
    ADXSJE_SetHdInfoSize(sje, 0x11C);
}

/* the key from a string */
void ADXSJE_SetExtString(ADXSJE sje, Char8 *str)
{
    Sint16 k0;
    Sint16 km;
    Sint16 ka;

    SKG_GenerateKey(str, strlen(str), &k0, &km, &ka);
    sje->k0 = k0;
    sje->km = km;
    sje->ka = ka;
}

Sint32 ADXSJE_GetEncDtLen(ADXSJE sje)
{
    return sje->encdtlen;
}

Sint32 ADXSJE_GetEncNumSmpl(ADXSJE sje)
{
    return sje->encpos;
}

void ADXSJE_SetEncPos(ADXSJE sje, Sint32 pos)
{
    sje->encpos = pos;
}

Sint32 ADXSJE_GetEncPos(ADXSJE sje)
{
    return sje->encpos;
}

void ADXSJE_SetInSj(ADXSJE sje, Sint32 ch, SJ sji)
{
    if (ch >= 0 && ch < ADXT_MAX_NCH) {
        sje->sji[ch] = sji;
    }
}

void ADXSJE_SetOutSj(ADXSJE sje, SJ sjo)
{
    sje->sjo = sjo;
}

/* Waits for every channel's first sample, which starts its history, then puts the header out */
void adxsje_encode_prep(ADXSJE sje)
{
    SJCK ck;
    SJ sjo;
    Sint32 ch;
    Sint32 len;

    sjo = sje->sjo;
    for (ch = 0; ch < sje->nch; ch++) {
        sje->sji[ch]->vtbl->GetChunk(sje->sji[ch], SJ_LIN_DATA, sizeof(Sint16), &ck);
        if (ck.len == 0) {
            break;
        }
        sje->idly0[ch] = sje->idly1[ch] = *(Sint16 *)ck.data;
        sje->sji[ch]->vtbl->UngetChunk(sje->sji[ch], SJ_LIN_DATA, &ck);
    }
    if (ch < sje->nch) {
        return;
    }
    for (ch = 0; ch < sje->nch; ch++) {
        sje->dly0[ch] = sje->idly0[ch];
        sje->dly1[ch] = sje->idly1[ch];
    }
    len = adxsje_output_header(sje, sjo);
    if (len == 0) {
        return;
    }
    sje->encdtlen += len;
    for (ch = 0; ch < sje->nch; ch++) {
        pflt_calc_coef(sje->pflt[ch], sje->cof, sje->sfreq);
    }
    sje->stat = ADXSJE_STAT_EXEC;
}

/* Codes what has come in; once the samples have ended, the footer */
void adxsje_encode_exec(ADXSJE sje)
{
    Sint32 len;

    /* a loop made with goto: gcc would copy a while's test to the bottom, which the arcade doesn't */
again:
    if (sje->eos == 0) {
        while ((len = adxsje_encode_data(sje)) != 0) {
            sje->encdtlen += len;
            if (sje->encpos >= sje->endpos) {
                sje->eos = 1;
                goto again;
            }
        }
        return;
    }
    if (adxsje_write_end_code(sje) > 0) {
        sje->stat = ADXSJE_STAT_END;
    }
}

void ADXSJE_ExecHndl(ADXSJE sje)
{
    if (sje->stat == ADXSJE_STAT_PREP) {
        adxsje_encode_prep(sje);
    } else if (sje->stat == ADXSJE_STAT_EXEC) {
        adxsje_encode_exec(sje);
    }
}

void ADXSJE_ExecServer(void)
{
    Sint32 i;

    for (i = 0; i < ADXSJE_MAX_OBJ; i++) {
        if (adxsje_obj[i].used == 1) {
            ADXSJE_ExecHndl(&adxsje_obj[i]);
        }
    }
}
