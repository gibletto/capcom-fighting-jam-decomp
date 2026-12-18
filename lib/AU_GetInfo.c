/* CRI ADXB's Sun AU reader: .snd files of big-endian 16-bit, 8-bit or u-law PCM */
#include "cri_adxt.h"
#include "stddef.h"
#include "string.h"

/* a file's ID as it reads little-endian */
#define AU_ID(a, b, c, d) ((a) | (b) << 8 | (c) << 16 | (d) << 24)

/* reading the file's numbers a byte at a time, little-endian, and turning them round */
#define AU_GET32(p) ((p)[0] | (p)[1] << 8 | (p)[2] << 16 | (p)[3] << 24)
#define AU_SWAP32(v) ((Uint32)(v) >> 24 | ((v) >> 8 & 0xFF00) | ((v) << 8 & 0xFF0000) | (v) << 24)

/* the header's encodings */
#define AU_ENC_ULAW 1
#define AU_ENC_PCM8 2
#define AU_ENC_PCM16 3

/* AU's sample types, in adxb->pcmtype */
#define AU_PCM16 0
#define AU_PCM8 1
#define AU_ULAW 2

/* u-law's 16-bit samples */
Sint16 ulaw_exp_table[256] = {
    -32124, -31100, -30076, -29052, -28028, -27004, -25980, -24956, -23932, -22908, -21884, -20860, -19836, -18812, -17788, -16764,
    -15996, -15484, -14972, -14460, -13948, -13436, -12924, -12412, -11900, -11388, -10876, -10364, -9852, -9340, -8828, -8316,
    -7932, -7676, -7420, -7164, -6908, -6652, -6396, -6140, -5884, -5628, -5372, -5116, -4860, -4604, -4348, -4092,
    -3900, -3772, -3644, -3516, -3388, -3260, -3132, -3004, -2876, -2748, -2620, -2492, -2364, -2236, -2108, -1980,
    -1884, -1820, -1756, -1692, -1628, -1564, -1500, -1436, -1372, -1308, -1244, -1180, -1116, -1052, -988, -924,
    -876, -844, -812, -780, -748, -716, -684, -652, -620, -588, -556, -524, -492, -460, -428, -396,
    -372, -356, -340, -324, -308, -292, -276, -260, -244, -228, -212, -196, -180, -164, -148, -132,
    -120, -112, -104, -96, -88, -80, -72, -64, -56, -48, -40, -32, -24, -16, -8, 0,
    32124, 31100, 30076, 29052, 28028, 27004, 25980, 24956, 23932, 22908, 21884, 20860, 19836, 18812, 17788, 16764,
    15996, 15484, 14972, 14460, 13948, 13436, 12924, 12412, 11900, 11388, 10876, 10364, 9852, 9340, 8828, 8316,
    7932, 7676, 7420, 7164, 6908, 6652, 6396, 6140, 5884, 5628, 5372, 5116, 4860, 4604, 4348, 4092,
    3900, 3772, 3644, 3516, 3388, 3260, 3132, 3004, 2876, 2748, 2620, 2492, 2364, 2236, 2108, 1980,
    1884, 1820, 1756, 1692, 1628, 1564, 1500, 1436, 1372, 1308, 1244, 1180, 1116, 1052, 988, 924,
    876, 844, 812, 780, 748, 716, 684, 652, 620, 588, 556, 524, 492, 460, 428, 396,
    372, 356, 340, 324, 308, 292, 276, 260, 244, 228, 212, 196, 180, 164, 148, 132,
    120, 112, 104, 96, 88, 80, 72, 64, 56, 48, 40, 32, 24, 16, 8, 0,
};

/* Reads the header: the sample rate, channels, bits, samples and sample type. Gives where the samples start, or
   NULL if buf isn't an AU file of a type it takes. */
Uint8 *AU_GetInfo(Uint8 *buf, Sint32 bsize, Sint32 *sfreq, Sint32 *nch, Sint32 *nbits, Sint32 *nsmpl, Sint32 *pcmtype)
{
    Uint8 *p;
    Sint32 id;
    Uint32 hdrlen;
    Uint32 len;
    Uint32 enc;

    /* the header's numbers are big-endian and unsigned */
    p = buf;
    id = AU_GET32(p);
    p += 4;
    if (id != AU_ID('.', 's', 'd', 0) && id != AU_ID('.', 's', 'n', 'd')) {
        return NULL;
    }
    hdrlen = AU_GET32(p);
    hdrlen = AU_SWAP32(hdrlen);
    p += 4;
    if (bsize < (Sint32)hdrlen) {
        return NULL;
    }
    len = AU_GET32(p);
    len = AU_SWAP32(len);
    p += 4;
    enc = AU_GET32(p);
    enc = AU_SWAP32(enc);
    p += 4;
    switch (enc) {
    case AU_ENC_ULAW:
        *pcmtype = AU_ULAW;
        *nbits = 8;
        break;
    case AU_ENC_PCM8:
        *pcmtype = AU_PCM8;
        *nbits = 8;
        break;
    case AU_ENC_PCM16:
        *pcmtype = AU_PCM16;
        *nbits = 16;
        break;
    default:
        return NULL;
    }
    *sfreq = AU_GET32(p);
    *sfreq = AU_SWAP32(*sfreq);
    p += 4;
    *nch = AU_GET32(p);
    *nch = AU_SWAP32(*nch);
    if (*pcmtype == AU_ULAW) {
        *nsmpl = (Sint32)len / *nch;
    } else if (*pcmtype == AU_PCM8) {
        *nsmpl = (Sint32)len / *nch;
    } else if (*pcmtype == AU_PCM16) {
        *nsmpl = (Sint32)len / 2 / *nch;
    } else {
        *nsmpl = 0x7FFF0000;
    }
    return buf + hdrlen;
}

Sint32 ADXB_CheckAu(Uint8 *buf)
{
    if (memcmp(buf, ".snd", 4) == 0 || memcmp(buf, ".sd", 4) == 0) {
        return 1;
    }
    return 0;
}

/* The header's fields, as ADX_DecodeInfo gives an ADX header's. The sample type goes in pcmtype. */
Sint32 ADX_DecodeInfoAu(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                        Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl, Sint32 *pcmtype)
{
    Sint32 rate;
    Sint32 chans;
    Sint32 bits;
    Sint32 smpls;
    Uint8 *data;

    if (bsize < 8) {
        *hdrlen = 0;
        return -1;
    }
    data = AU_GetInfo(buf, bsize, &rate, &chans, &bits, &smpls, pcmtype);
    if (data == NULL) {
        return -1;
    }
    *hdrlen = data - buf;
    if (*hdrlen <= 0) {
        return -1;
    }
    *sfreq = rate;
    *nch = chans;
    *nbits = bits;
    *nsmpl = smpls;
    *fmt = -1;
    *blklen = *nch * *nbits / 8;
    *blksmpl = 1;
    return 0;
}

/* Gives the header's length, or 0 if it can't be read. */
Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Uint8 *buf, Sint32 bsize)
{
    Sint16 hdrlen;
    Sint32 pcmtype;

    adxb->hdrdec = 1;
    if (ADX_DecodeInfoAu(buf, bsize, &hdrlen, &adxb->enctype, &adxb->nbits, &adxb->blklen, &adxb->nch, &adxb->sfreq,
                         &adxb->nsmpl, &adxb->blksmpl, &pcmtype) < 0) {
        return 0;
    }
    adxb->lpeofst = 0;
    adxb->lpepos = 0;
    adxb->lpsofst = 0;
    adxb->lpspos = 0;
    adxb->lpinsnsmpl = 0;
    adxb->cof = 0;
    adxb->lptype = 0;
    adxb->nloop = 0;
    adxb->ent.nch = adxb->nch;
    adxb->ent.blklen = adxb->blklen;
    adxb->ent.blksmpl = adxb->blksmpl;
    adxb->ent.pcmbuf = adxb->pcmbuf;
    adxb->format = ADXB_FMT_AU;
    adxb->ent.pcmbsize = adxb->pcmbsize;
    adxb->ent.pcmbdist = adxb->pcmbdist;
    adxb->wpos = 0;
    adxb->ndecsmpl = 0;
    adxb->pcmtype = pcmtype;
    return hdrlen;
}

/* Copies the 16-bit samples entered, as far as there is room, turned round and split between the channels */
void ADXB_ExecOneAu16(ADXB adxb)
{
    struct _adxb_ent *ent;
    Uint16 *src;
    Sint16 *dst_l;
    Sint16 *dst_r;
    Sint32 nsmpl;
    Sint32 i;
    Uint16 smpl;

    ent = &adxb->ent;
    src = (Uint16 *)ent->data;
    if (adxb->stat == ADXB_STAT_START && ADXPD_GetStat(adxb->xpd) == 0) {
        adxb->get_wr(adxb->get_wr_obj, &ent->wpos, &ent->nroom, &ent->nreq);
        nsmpl = ent->pcmbsize - ent->wpos;
        if (ent->nroom < nsmpl) {
            nsmpl = ent->nroom;
        }
        if (ent->nblk < nsmpl) {
            nsmpl = ent->nblk;
        }
        dst_l = &ent->pcmbuf[ent->wpos];
        if (adxb->nch == 2) {
            dst_r = &ent->pcmbuf[ent->pcmbdist + ent->wpos];
            for (i = 0; i < nsmpl; i++) {
                smpl = src[i * 2];
                dst_l[i] = (smpl >> 8 & 0xFF) | smpl << 8;
                smpl = src[i * 2 + 1];
                dst_r[i] = (smpl >> 8 & 0xFF) | smpl << 8;
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                smpl = src[i];
                dst_l[i] = (smpl >> 8 & 0xFF) | smpl << 8;
            }
        }
        adxb->stat = ADXB_STAT_EXEC;
        adxb->decnsmpl = nsmpl;
        adxb->decdtlen = nsmpl * adxb->nch * 2;
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_wr_obj, adxb->decdtlen, adxb->decnsmpl);
        adxb->stat = ADXB_STAT_DECEND;
    }
}

/* The same for signed 8-bit samples, made 16-bit */
void ADXB_ExecOneAu8(ADXB adxb)
{
    struct _adxb_ent *ent;
    Uint8 *src;
    Sint16 *dst_l;
    Sint16 *dst_r;
    Sint32 nsmpl;
    Sint32 i;

    ent = &adxb->ent;
    src = (Uint8 *)ent->data;
    if (adxb->stat == ADXB_STAT_START && ADXPD_GetStat(adxb->xpd) == 0) {
        adxb->get_wr(adxb->get_wr_obj, &ent->wpos, &ent->nroom, &ent->nreq);
        nsmpl = ent->pcmbsize - ent->wpos;
        if (ent->nroom < nsmpl) {
            nsmpl = ent->nroom;
        }
        if (ent->nblk < nsmpl) {
            nsmpl = ent->nblk;
        }
        dst_l = &ent->pcmbuf[ent->wpos];
        if (adxb->nch == 2) {
            dst_r = &ent->pcmbuf[ent->pcmbdist + ent->wpos];
            for (i = 0; i < nsmpl; i++) {
                dst_l[i] = src[i * 2] << 8;
                dst_r[i] = src[i * 2 + 1] << 8;
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dst_l[i] = src[i] << 8;
            }
        }
        adxb->stat = ADXB_STAT_EXEC;
        adxb->decnsmpl = nsmpl;
        adxb->decdtlen = nsmpl * adxb->nch;
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_wr_obj, adxb->decdtlen, adxb->decnsmpl);
        adxb->stat = ADXB_STAT_DECEND;
    }
}

/* The same for u-law samples */
void ADXB_ExecOneAuUlaw(ADXB adxb)
{
    struct _adxb_ent *ent;
    Uint8 *src;
    Sint16 *dst_l;
    Sint16 *dst_r;
    Sint32 nsmpl;
    Sint32 i;

    ent = &adxb->ent;
    src = (Uint8 *)ent->data;
    if (adxb->stat == ADXB_STAT_START && ADXPD_GetStat(adxb->xpd) == 0) {
        adxb->get_wr(adxb->get_wr_obj, &ent->wpos, &ent->nroom, &ent->nreq);
        nsmpl = ent->pcmbsize - ent->wpos;
        if (ent->nroom < nsmpl) {
            nsmpl = ent->nroom;
        }
        if (ent->nblk < nsmpl) {
            nsmpl = ent->nblk;
        }
        dst_l = &ent->pcmbuf[ent->wpos];
        if (adxb->nch == 2) {
            dst_r = &ent->pcmbuf[ent->pcmbdist + ent->wpos];
            for (i = 0; i < nsmpl; i++) {
                dst_l[i] = ulaw_exp_table[src[i * 2]];
                dst_r[i] = ulaw_exp_table[src[i * 2 + 1]];
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dst_l[i] = ulaw_exp_table[src[i]];
            }
        }
        adxb->stat = ADXB_STAT_EXEC;
        adxb->decnsmpl = nsmpl;
        adxb->decdtlen = nsmpl * adxb->nch;
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_wr_obj, adxb->decdtlen, adxb->decnsmpl);
        adxb->stat = ADXB_STAT_DECEND;
    }
}

void ADXB_ExecOneAu(ADXB adxb)
{
    if (adxb->pcmtype == AU_ULAW) {
        ADXB_ExecOneAuUlaw(adxb);
    } else if (adxb->pcmtype == AU_PCM8) {
        ADXB_ExecOneAu8(adxb);
    } else {
        ADXB_ExecOneAu16(adxb);
    }
}
