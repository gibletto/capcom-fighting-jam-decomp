/* CRI ADXB's WAV reader: RIFF WAVE files of 16-bit, 8-bit or 4-bit PCM */
#include "cri_adxt.h"
#include "string.h"

#define WAV_FMT_PCM 1

/* WAV's sample types, in adxb->pcmtype */
#define WAV_PCM16 0
#define WAV_PCM8 1
#define WAV_PCM4 2

/* a RIFF chunk's header */
typedef struct {
    Char8 id[4];
    Sint32 len;
} WAV_CK;

/* the "fmt " chunk */
typedef struct {
    Sint16 fmttag;
    Sint16 nch;
    Sint32 sfreq;
    Sint32 bytesps;
    Sint16 blklen;
    Sint16 nbits;
} WAV_FMT;

/* The header's fields, as ADX_DecodeInfo gives an ADX header's: the "fmt " chunk's, and the "data" chunk's length.
   The sample type goes in pcmtype; 4-bit samples are given as 16-bit ones, 4 a block. */
Sint32 ADX_DecodeInfoWav(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                         Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl, Sint16 *pcmtype)
{
    static Char8 *fmt_id = "fmt ";
    static Char8 *data_id = "data";
    WAV_FMT *fmtck;
    Sint32 len;
    Sint32 i;

    for (i = 0; i < bsize; i++) {
        if (memcmp(&buf[i], fmt_id, 4) == 0) {
            break;
        }
    }
    if (i == bsize) {
        return -1;
    }
    if ((i & 3) != 0) { /* chunks are word-aligned */
        return -1;
    }
    fmtck = (WAV_FMT *)&buf[i + sizeof(WAV_CK)];
    if (fmtck->fmttag > WAV_FMT_PCM) {
        return -1;
    }
    for (i = 0; i < bsize; i++) {
        if (memcmp(&buf[i], data_id, 4) == 0) {
            break;
        }
    }
    if (i == bsize) {
        return -1;
    }
    *hdrlen = i + sizeof(WAV_CK);
    len = ((WAV_CK *)&buf[i])->len;
    *fmt = -1;
    *sfreq = fmtck->sfreq;
    *nch = fmtck->nch;
    *nbits = fmtck->nbits;
    *blklen = fmtck->blklen;
    *nsmpl = len / *blklen;
    *blksmpl = 1;
    if (*nbits == 16) {
        *pcmtype = WAV_PCM16;
    } else if (*nbits == 8) {
        *pcmtype = WAV_PCM8;
    } else if (*nbits == 4) {
        *blklen = *nch * 2;
        *blksmpl = 4;
        *nsmpl = len / 2 / *nch;
        *nbits = 16;
        *pcmtype = WAV_PCM4;
    }
    if (*nbits == 0) {
        return -1;
    }
    if (*blklen == 0) {
        return -1;
    }
    if (*nch != 1 && *nch != 2) {
        return -1;
    }
    if (*sfreq == 0) {
        return -1;
    }
    return 0;
}

/* Gives the header's length, or 0 if it can't be read */
Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Uint8 *buf, Sint32 bsize)
{
    Sint16 hdrlen;

    adxb->hdrdec = 1;
    if (ADX_DecodeInfoWav(buf, bsize, &hdrlen, &adxb->enctype, &adxb->nbits, &adxb->blklen, &adxb->nch, &adxb->sfreq,
                          &adxb->nsmpl, &adxb->blksmpl, &adxb->pcmtype) < 0) {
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
    adxb->format = ADXB_FMT_WAV;
    adxb->ent.blksmpl = adxb->blksmpl;
    adxb->ent.pcmbuf = adxb->pcmbuf;
    adxb->ent.pcmbsize = adxb->pcmbsize;
    adxb->ent.pcmbdist = adxb->pcmbdist;
    adxb->ndecsmpl = 0;
    adxb->wpos = 0;
    return hdrlen;
}

/* Copies the 16-bit samples entered, as far as there is room, splitting stereo ones between the channels */
void ADXB_ExecOneWav16(ADXB adxb)
{
    struct _adxb_ent *ent;
    Sint16 *src;
    Sint16 *dst_l;
    Sint16 *dst_r;
    Sint32 nsmpl;
    Sint32 i;

    ent = &adxb->ent;
    src = (Sint16 *)ent->data;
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
                dst_l[i] = src[i * 2];
                dst_r[i] = src[i * 2 + 1];
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dst_l[i] = src[i];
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

/* The same for unsigned 8-bit samples, made 16-bit */
void ADXB_ExecOneWav8(ADXB adxb)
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
                dst_l[i] = (src[i * 2] - 0x80) << 8;
                dst_r[i] = (src[i * 2 + 1] - 0x80) << 8;
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dst_l[i] = (src[i] - 0x80) << 8;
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

/* The same for the 4-bit data, which ADX_DecodeInfoWav gives as 16-bit samples read a byte at a time */
void ADXB_ExecOneWav4(ADXB adxb)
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
                dst_l[i] = src[i * 4] | src[i * 4 + 2] << 8;
                dst_r[i] = src[i * 4 + 1] | src[i * 4 + 3] << 8;
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dst_l[i] = src[i * 2] | src[i * 2 + 1] << 8;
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

Sint32 ADXB_CheckWav(Uint8 *buf)
{
    if (memcmp(buf, "RIFF", 4) == 0 && memcmp(&buf[8], "WAVE", 4) == 0) {
        return 1;
    }
    return 0;
}

void ADXB_ExecOneWav(ADXB adxb)
{
    if (adxb->pcmtype == WAV_PCM4) {
        ADXB_ExecOneWav4(adxb);
    } else if (adxb->pcmtype == WAV_PCM8) {
        ADXB_ExecOneWav8(adxb);
    } else if (adxb->pcmtype == WAV_PCM16) {
        ADXB_ExecOneWav16(adxb);
    }
}
