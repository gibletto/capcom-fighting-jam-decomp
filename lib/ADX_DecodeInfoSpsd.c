/* CRI ADXB's SPSD reader: SPSD is a raw PCM format with a little-endian header, 16 bytes a line */
#include "cri_adxt.h"
#include "string.h"

/* an SPSD header's sample types */
#define SPSD_PCM16 0
#define SPSD_PCM8 1
#define SPSD_ADPCM 2
#define SPSD_ADPCM2 3

/* The header's fields, as ADX_DecodeInfo gives an ADX header's. Its sample type goes in pcmtype. */
Sint32 ADX_DecodeInfoSpsd(Uint8 *buf, Sint32 bsize, Sint16 *hdrlen, Sint8 *fmt, Sint8 *nbits, Sint8 *blklen, Sint8 *nch,
                          Sint32 *sfreq, Sint32 *nsmpl, Sint32 *blksmpl, Sint16 *pcmtype)
{
    *hdrlen = buf[7] * 16;
    *nch = (buf[9] & 3) + 1;
    *sfreq = *(Uint16 *)&buf[42];
    switch (buf[8]) {
    case SPSD_PCM16:
        *nbits = 16;
        *blklen = *nch * *nbits >> 3; /* a block's bytes: a sample from each channel */
        *blksmpl = 1;
        *pcmtype = SPSD_PCM16;
        *nsmpl = *(Sint32 *)&buf[12] / 2;
        break;
    case SPSD_PCM8:
        *nbits = 8;
        *blklen = *nch * *nbits >> 3;
        *blksmpl = 1;
        *pcmtype = SPSD_PCM8;
        *nsmpl = *(Sint32 *)&buf[12];
        break;
    case SPSD_ADPCM:
    case SPSD_ADPCM2:
        *nbits = 4;
        *blklen = *nch * *nbits * 2 >> 3; /* a block is 2 samples */
        *blksmpl = 2;
        *pcmtype = SPSD_ADPCM;
        *nsmpl = *(Sint32 *)&buf[12] * 2;
        break;
    }
    /* whatever the type, the data is then taken as 16-bit */
    *blklen = 2;
    *blksmpl = 1;
    *nsmpl = *(Sint32 *)&buf[12] / 2;
    *nbits = 16;
    *fmt = -1;
    return 0;
}

/* Gives the header's length, or 0 if it can't be read */
Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Uint8 *buf, Sint32 bsize)
{
    Sint16 hdrlen;

    adxb->hdrdec = 1;
    if (ADX_DecodeInfoSpsd(buf, bsize, &hdrlen, &adxb->enctype, &adxb->nbits, &adxb->blklen, &adxb->nch, &adxb->sfreq,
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
    adxb->format = ADXB_FMT_SPSD;
    adxb->ent.blksmpl = adxb->blksmpl;
    adxb->ent.pcmbuf = adxb->pcmbuf;
    adxb->ent.pcmbsize = adxb->pcmbsize;
    adxb->ent.pcmbdist = adxb->pcmbdist;
    adxb->ndecsmpl = 0;
    adxb->wpos = 0;
    return hdrlen;
}

/* Copies the 16-bit samples entered, as far as there is room, splitting stereo ones between the channels */
void ADXB_ExecOneSpsd(ADXB adxb)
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

Sint32 ADXB_CheckSpsd(Uint8 *buf)
{
    return memcmp(buf, "SPSD", 4) == 0;
}
