/* CRI ADXB's AIFF reader: AIFF files of big-endian 16-bit or 8-bit PCM */
#include "cri_adxt.h"
#include "stddef.h"
#include "string.h"

/* a chunk ID as it reads little-endian */
#define AIFF_ID(a, b, c, d) ((a) | (b) << 8 | (c) << 16 | (d) << 24)

/* reading the file's numbers a byte at a time, little-endian, and turning them round */
#define AIFF_GET16(p) ((p)[0] | (p)[1] << 8)
#define AIFF_GET32(p) ((p)[0] | (p)[1] << 8 | (p)[2] << 16 | (p)[3] << 24)
#define AIFF_SWAP16(v) ((Uint32)(v) >> 8 | ((v) << 8 & 0xFF00))
#define AIFF_SWAP32(v) (((v) >> 24 & 0xFF) | ((v) >> 8 & 0xFF00) | ((v) << 8 & 0xFF0000) | (v) << 24)

/* AIFF's sample types, in adxb->pcmtype */
#define AIFF_PCM16 0
#define AIFF_PCM8 1

/* Reads the FORM chunk's COMM and SSND chunks: the sample rate, channels, bits and samples. Gives where the samples
   start, or NULL if buf isn't an AIFF file. */
Uint8 *AIFF_GetInfo(Uint8 *buf, Sint32 *sfreq, Sint32 *nch, Sint32 *nbits, Sint32 *nsmpl)
{
    Uint8 *p;
    Uint8 *end;
    Uint8 *data;
    Sint32 id;
    Sint32 len;
    Sint32 form;
    Sint32 ssnd;
    Sint32 comm;
    Uint32 ofst;
    Uint16 exp;
    Uint16 mant;

    p = buf;
    id = AIFF_GET32(p);
    p += 4;
    len = AIFF_GET32(p);
    len = AIFF_SWAP32(len);
    p += 4;
    form = AIFF_GET32(p);
    p += 4;
    data = NULL;
    ssnd = 0;
    comm = 0;
    if (id != AIFF_ID('F', 'O', 'R', 'M')) {
        return NULL;
    }
    if (form != AIFF_ID('A', 'I', 'F', 'F')) {
        return NULL;
    }
    end = p + len - 4;
    while (p < end) {
        id = AIFF_GET32(p);
        p += 4;
        len = AIFF_GET32(p);
        len = AIFF_SWAP32(len);
        p += 4;
        switch (id) {
        case AIFF_ID('C', 'O', 'M', 'M'):
            if (comm == 0) {
                if (len < 18) {
                    return NULL;
                }
                *nch = AIFF_GET16(p);
                *nch = AIFF_SWAP16(*nch);
                p += 2;
                comm = 1;
                *nsmpl = AIFF_GET32(p);
                *nsmpl = AIFF_SWAP32(*nsmpl);
                p += 4;
                *nbits = AIFF_GET16(p);
                *nbits = AIFF_SWAP16(*nbits);
                p += 2;
                /* the rate is an 80-bit float: its exponent, then the top of its mantissa */
                exp = AIFF_GET16(p);
                exp = AIFF_SWAP16(exp);
                p += 2;
                mant = AIFF_GET16(p);
                mant = AIFF_SWAP16(mant);
                p += 8; /* past the rest of the mantissa */
                *sfreq = mant >> (0x400E - exp); /* 0x400E: the exponent of a 16-bit whole number */
                if (ssnd != 0) {
                    return data;
                }
            }
            break;
        case AIFF_ID('S', 'S', 'N', 'D'):
            if (ssnd == 0) {
                ssnd = 1;
                ofst = AIFF_GET32(p);
                ofst = AIFF_SWAP32(ofst);
                p += 4;
                data = p + ofst;
                if (comm != 0) {
                    return data;
                }
            }
            break;
        default:
            p += (len + 1) & ~1; /* a chunk is padded to an even length */
            break;
        }
    }
    return data;
}

Sint32 ADXB_CheckAiff(Uint8 *buf)
{
    if (memcmp(buf, "FORM", 4) == 0 && memcmp(&buf[8], "AIFF", 4) == 0) {
        return 1;
    }
    return 0;
}

/* The header's fields, as ADX_DecodeInfo gives an ADX header's. It wants 4KB of the file at least. */
Sint32 ADX_DecodeInfoAiff(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                          Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl)
{
    Sint32 rate;
    Sint32 chans;
    Sint32 bits;
    Sint32 smpls;
    Uint8 *data;

    if (bsize < 0x1000) {
        *hdrlen = 0;
        return -1;
    }
    data = AIFF_GetInfo(buf, &rate, &chans, &bits, &smpls);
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

/* Gives the header's length, or 0 if it can't be read */
Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Uint8 *buf, Sint32 bsize)
{
    Sint16 hdrlen;

    adxb->hdrdec = 1;
    if (ADX_DecodeInfoAiff(buf, bsize, &hdrlen, &adxb->enctype, &adxb->nbits, &adxb->blklen, &adxb->nch, &adxb->sfreq,
                           &adxb->nsmpl, &adxb->blksmpl) < 0) {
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
    adxb->format = ADXB_FMT_AIFF;
    adxb->ent.pcmbsize = adxb->pcmbsize;
    adxb->ent.pcmbdist = adxb->pcmbdist;
    adxb->wpos = 0;
    adxb->ndecsmpl = 0;
    if (adxb->nbits == 8) {
        adxb->pcmtype = AIFF_PCM8;
    } else {
        adxb->pcmtype = AIFF_PCM16;
    }
    return hdrlen;
}

/* Copies the 16-bit samples entered, as far as there is room, turned round and split between the channels */
void ADXB_ExecOneAiff16(ADXB adxb)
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
void ADXB_ExecOneAiff8(ADXB adxb)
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

void ADXB_ExecOneAiff(ADXB adxb)
{
    if (adxb->pcmtype == AIFF_PCM8) {
        ADXB_ExecOneAiff8(adxb);
    } else {
        ADXB_ExecOneAiff16(adxb);
    }
}
