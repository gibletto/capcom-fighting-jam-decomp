/* CRI SFD's look at a stream's start before a handle is created: its kind, decoders, picture and sound */
#include "cri_sfd.h"
#include "cri_mem.h"
#include "cri_mps.h"
#include "cri_mpv.h"
#include "string.h"
#include "stddef.h"

/* an MPEG audio frame's header */
typedef struct {
    Uint8 layer; /* 1 for layer III, 3 for layer I */
    Uint8 protect;
    Uint8 brate; /* the bit rate's index */
    Uint8 sfreq; /* the sampling frequency's index */
    Uint8 padding;
    Uint8 priv;
    Uint8 mode;
    Uint8 modeext;
    Uint8 copyright;
    Uint8 original;
    Uint8 emphasis;
} SFCRE_AAUHDR;

static void sfcre_AnalyCreInf(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
static void sfcre_SetDflCreInf(SFD_CREINF *inf);
static Sint32 sfcre_AnalyMps(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
static Sint32 sfcre_AnalyPackSiz(Uint8 *buf, Sint32 len, Sint32 *muxrate);
static void sfcre_AnalyMuxRate(Uint8 *buf, Sint32 len, Sint32 *muxrate);
static void sfcre_AnalySfh(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
static void sfcre_ProcessHdr(Uint8 *buf, Sint32 len, SFHDS_FHD *fhd);
static void sfcre_AnalyAudio(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
static Uint8 *sfcre_SearchMpsDelim(Uint8 *buf, Sint32 len, Sint32 delim);
static Uint8 *sfcre_GetPketData(Uint8 *pket, Sint32 len);
static Sint32 sfcre_AnalyAdx(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
static Sint32 sfcre_AnalyAdxAlign4(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
static Sint32 sfcre_AnalyMpa(Uint8 *buf, Sint32 len, SFD_CREINF *inf);
static Uint8 *sfcre_SerachMpaAau(SFCRE_AAUHDR *hdr, Uint8 *buf, Sint32 len);
static void sfcre_ReadAauHdr(SFCRE_AAUHDR *hdr, Uint8 *buf);
static Sint32 sfcre_AnalyMpv(Uint8 *buf, Sint32 len, SFD_CREINF *inf);

/* the picture rates by MPEG video's code, in pictures in 1000 seconds */
static const Sint32 sfcre_mpv_picrate[9] = {0, 23976, 24000, 25000, 29970, 30000, 50000, 59940, 60000};
/* MPEG audio's channels by mode, sampling frequencies by index and bit rates (kbit/s) by layer and index */
static const Sint32 sfcre_aau_ch[4] = {2, 2, 2, 1};
static const Sint32 sfcre_aau_freq[4] = {44100, 48000, 32000, 0};
static const Sint32 sfcre_aau_bitrate[4][16] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, -1},
    {-1, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, -1},
    {-1, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, -1},
};
/* the samples in a frame by layer */
static const Sint32 sfcre_aau_const_siz[4] = {-1, 1152, 1152, 384};

/* the last MPEG audio frame header found */
SFCRE_AAUHDR sfcre_aauhdr = {0};

static Uint8 sfcre_tmpbuf[0x800];
static SFHDS_FHD sfcre_fhd;

/* the most macroblocks a picture may have: 720x576's */
#define SFCRE_MPV_MAXMB 1620

void SFD_AnalyCreInf(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    SFLIB_CS cs;

    SFLIB_LockCs(&cs);
    sfcre_AnalyCreInf(buf, len, inf);
    if (inf->trvd != NULL || inf->trad != NULL || inf->packsiz == -1) {
        inf->sfd = 1;
    }
    if (inf->trvd == SFD_tr_vd_mpv && (inf->width + 15) / 16 * ((inf->height + 15) / 16) > SFCRE_MPV_MAXMB) {
        inf->trvd = NULL;
    }
    if (inf->trvd != NULL || inf->trad != NULL) {
        inf->playable = 1;
    }
    SFLIB_UnlockCs(&cs);
}

static void sfcre_AnalyCreInf(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    sfcre_SetDflCreInf(inf);
    if (sfcre_AnalyMps(buf, len, inf) != 0) {
        return;
    }
    if (sfcre_AnalyMpv(buf, len, inf) != 0) {
        return;
    }
    if (sfcre_AnalyAdx(buf, len, inf) != 0) {
        return;
    }
    if (sfcre_AnalyMpa(buf, len, inf) != 0) {
        return;
    }
}

static void sfcre_SetDflCreInf(SFD_CREINF *inf)
{
    memset(inf, 0, sizeof(SFD_CREINF));
    inf->sfd = 0;
    inf->playable = 0;
    inf->trsd = NULL;
    inf->trvd = NULL;
    inf->trad = NULL;
    inf->packsiz = 0;
    inf->width = 0;
    inf->height = 0;
    inf->brate = 0;
    inf->picrate = 0;
    inf->vbvsiz = 0;
    inf->nch = 0;
    inf->sfreq = 0;
}

/* a system stream: its packs, then its header, audio and video */
static Sint32 sfcre_AnalyMps(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    Sint32 muxrate;
    Sint32 packsiz;

    packsiz = sfcre_AnalyPackSiz(buf, len, &muxrate);
    if (packsiz == 0) {
        return 0;
    }
    inf->packsiz = packsiz;
    if (packsiz == -1) {
        return 1;
    }
    if (muxrate > 0) {
        /* in 50 bytes a second */
        inf->brate = muxrate * 50;
    }
    inf->trsd = SFD_tr_sd_mps;
    sfcre_AnalySfh(buf, len, inf);
    sfcre_AnalyAudio(buf, len, inf);
    sfcre_AnalyMpv(buf, len, inf);
    return 1;
}

/* the distance between the first three packs, which must be the same and divide the first's offset */
static Sint32 sfcre_AnalyPackSiz(Uint8 *buf, Sint32 len, Sint32 *muxrate)
{
    Uint8 *pack1;
    Uint8 *pack2;
    Uint8 *pack3;
    Sint32 ofst;
    Sint32 rest;
    Sint32 size;

    *muxrate = 0;
    pack1 = sfcre_SearchMpsDelim(buf, len, MPS_DLM_PACK);
    ofst = pack1 - buf;
    rest = len - ofst;
    if (pack1 == NULL) {
        return 0;
    }
    pack2 = sfcre_SearchMpsDelim(pack1 + 1, rest - 1, MPS_DLM_PACK);
    if (pack2 == NULL) {
        return 0;
    }
    pack3 = sfcre_SearchMpsDelim(pack2 + 1, len - (pack2 - buf) - 1, MPS_DLM_PACK);
    if (pack3 == NULL) {
        return 0;
    }
    size = pack2 - pack1;
    if (size != pack3 - pack2) {
        return -1;
    }
    if (ofst % size != 0) {
        return -1;
    }
    sfcre_AnalyMuxRate(pack1, rest, muxrate);
    return size;
}

static void sfcre_AnalyMuxRate(Uint8 *buf, Sint32 len, Sint32 *muxrate)
{
    MPS mps;
    MPS_PACKHD pack;
    Sint32 nbyte;
    MPS_DLM delim;

    mps = MPS_Create();
    if (mps == NULL) {
        return;
    }
    MPS_DecHd(mps, buf, len, &nbyte, &delim);
    if (delim & MPS_DLM_PACK) {
        MPS_GetPackHd(mps, &pack);
        MPS_Destroy(mps);
        *muxrate = pack.mux_rate;
    }
}

/* the Sofdec header, at the start of one of the first four packs */
static void sfcre_AnalySfh(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    SFHDS_FHD *fhd;
    Sint32 packsiz;
    Sint32 i;

    packsiz = inf->packsiz;
    i = 0;
    while (SFHDS_IsSfdHeader(buf, len) == 0) {
        len -= packsiz;
        buf += packsiz;
        if (i >= 3 || len <= 0) {
            return;
        }
        i++;
    }
    fhd = &sfcre_fhd;
    sfcre_ProcessHdr(buf, len, fhd);
    if (fhd->flg != 0 && fhd->brate > 0) {
        inf->brate = fhd->brate;
    }
}

static void sfcre_ProcessHdr(Uint8 *buf, Sint32 len, SFHDS_FHD *fhd)
{
    Sint32 size;

    size = (len > SFD_HDR_SIZE) ? SFD_HDR_SIZE : len;
    MEM_Copy(fhd->hdr, buf, size);
    fhd->size = size;
    SFHDS_ProcessHdr(fhd);
}

/* the first audio packet's data as ADX or MPEG audio */
static void sfcre_AnalyAudio(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    Uint8 *end;
    Uint8 *pket;
    Uint8 *data;
    Sint32 packsiz;
    Sint32 size;
    Sint32 ofst;

    end = buf + len;
    packsiz = inf->packsiz;
    while (len > 0) {
        pket = sfcre_SearchMpsDelim(buf, len, MPS_DLM_PKET);
        if (pket == NULL) {
            break;
        }
        if (pket[3] >= 0xC0 && pket[3] <= 0xDF) {
            data = sfcre_GetPketData(pket, end - pket);
            size = packsiz;
            if (end - data < size) {
                size = end - data;
            }
            if (sfcre_AnalyAdx(data, size, inf) != 0) {
                break;
            }
            if (sfcre_AnalyMpa(data, size, inf) != 0) {
                break;
            }
        }
        ofst = pket - buf + 1;
        buf += ofst;
        len -= ofst;
    }
}

static Uint8 *sfcre_SearchMpsDelim(Uint8 *buf, Sint32 len, Sint32 delim)
{
    for (; len >= 4; len--, buf++) {
        if (MPS_CheckDelim(buf) == delim) {
            return buf;
        }
    }
    return NULL;
}

/* a packet's data, past its header */
static Uint8 *sfcre_GetPketData(Uint8 *pket, Sint32 len)
{
    MPS mps;
    Sint32 nbyte;
    MPS_DLM delim;

    mps = MPS_Create();
    if (mps == NULL) {
        /* past the start code and length */
        return pket + ((len > 6) ? 6 : len);
    }
    MPS_DecHd(mps, pket, len, &nbyte, &delim);
    MPS_Destroy(mps);
    return pket + nbyte;
}

/* an ADX header at any of the four byte alignments */
static Sint32 sfcre_AnalyAdx(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    if (sfcre_AnalyAdxAlign4(buf, len, inf) != 0) {
        return 1;
    }
    if (sfcre_AnalyAdxAlign4(buf + 2, len - 2, inf) != 0) {
        return 1;
    }
    if (sfcre_AnalyAdxAlign4(buf + 1, len - 1, inf) != 0) {
        return 1;
    }
    return sfcre_AnalyAdxAlign4(buf + 3, len - 3, inf) != 0;
}

/* an ADX header at a multiple of 4 bytes in */
static Sint32 sfcre_AnalyAdxAlign4(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    Uint8 *adr;
    Sint32 hdrlen;

    if (len > 0x800) {
        len = 0x800;
    }
    memcpy(sfcre_tmpbuf, buf, len);
    adr = sfcre_tmpbuf;
    while (len > 0) {
        if (SFADXT_IsHeader(adr, len, &hdrlen) != 0) {
            inf->trad = SFD_tr_ad_adxt;
            inf->nch = adr[7];
            inf->sfreq = (adr[8] << 24) | (adr[9] << 16) | (adr[10] << 8) | adr[11];
            return 1;
        }
        len -= 4;
        adr += 4;
    }
    return 0;
}

Sint32 SFCRE_AnalyMpaBitrate(Uint8 *buf, Sint32 len)
{
    SFCRE_AAUHDR hdr;
    Sint32 brate;

    if (sfcre_SerachMpaAau(&hdr, buf, len) == NULL) {
        return -1;
    }
    brate = sfcre_aau_bitrate[hdr.layer][hdr.brate];
    if (brate == -1) {
        return -1;
    }
    return brate * 1000;
}

/* an MPEG audio frame's bytes */
Sint32 SFCRE_AnalyAauSiz(Uint8 *buf, Sint32 len)
{
    SFCRE_AAUHDR hdr;
    Sint32 brate;

    if (sfcre_SerachMpaAau(&hdr, buf, len) == NULL) {
        return -1;
    }
    brate = sfcre_aau_bitrate[hdr.layer][hdr.brate];
    if (brate == -1) {
        return -1;
    }
    return sfcre_aau_const_siz[hdr.layer] * brate * 1000 / (sfcre_aau_freq[hdr.sfreq] * 8);
}

/* MPEG audio: channels and sampling frequency are kept for layer II at 44.1 kHz */
static Sint32 sfcre_AnalyMpa(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    SFCRE_AAUHDR hdr;

    if (sfcre_SerachMpaAau(&hdr, buf, len) == NULL) {
        return 0;
    }
    if (hdr.layer == 2 && hdr.brate != 0 && hdr.sfreq == 0) {
        inf->nch = sfcre_aau_ch[hdr.mode];
        inf->sfreq = sfcre_aau_freq[hdr.sfreq];
    }
    sfcre_aauhdr = hdr;
    return 1;
}

/* the first frame header with a valid layer, bit rate and sampling frequency */
static Uint8 *sfcre_SerachMpaAau(SFCRE_AAUHDR *hdr, Uint8 *buf, Sint32 len)
{
    for (; len >= 4; len--, buf++) {
        if (buf[0] != 0xFF || (buf[1] & 0xF8) != 0xF8) {
            continue;
        }
        sfcre_ReadAauHdr(hdr, buf);
        if (hdr->layer != 0 && hdr->brate != 15 && hdr->sfreq != 3) {
            return buf;
        }
    }
    return NULL;
}

static void sfcre_ReadAauHdr(SFCRE_AAUHDR *hdr, Uint8 *buf)
{
    Uint8 b1;
    Uint8 b2;
    Uint8 b3;

    b1 = buf[1];
    b2 = buf[2];
    b3 = buf[3];
    hdr->layer = (b1 >> 1) & 3;
    hdr->protect = b1 & 1;
    hdr->brate = b2 >> 4;
    hdr->sfreq = (b2 >> 2) & 3;
    hdr->padding = (b2 >> 1) & 1;
    hdr->priv = b2 & 1;
    hdr->mode = b3 >> 6;
    hdr->modeext = (b3 >> 4) & 3;
    hdr->copyright = (b3 >> 3) & 1;
    hdr->original = (b3 >> 2) & 1;
    hdr->emphasis = b3 & 3;
}

/* the first valid sequence header: picture size and rate, bit rate and VBV buffer */
static Sint32 sfcre_AnalyMpv(Uint8 *buf, Sint32 len, SFD_CREINF *inf)
{
    Uint8 *shc;
    Sint32 ofst;
    Uint8 b4;
    Uint8 b5;
    Uint8 b6;
    Uint8 b8;
    Uint8 b9;
    Uint8 b10;
    Uint8 b11;
    Uint8 aspect;
    Uint8 rate;
    Sint32 brate;

    while (len > 0) {
        shc = (Uint8 *)MPV_SearchDelim((Sint8 *)buf, len, MPV_DLM_SHC);
        if (shc == NULL) {
            return 0;
        }
        /* the next search starts a byte into this header */
        ofst = shc - buf;
        ofst++;
        len -= ofst;
        buf += ofst;
        b4 = shc[4];
        b5 = shc[5];
        b6 = shc[6];
        rate = shc[7];
        b8 = shc[8];
        b9 = shc[9];
        b10 = shc[10];
        b11 = shc[11];
        /* byte 7 holds the aspect ratio's code over the picture rate's */
        aspect = rate >> 4;
        rate &= 0xF;
        if (aspect != 0 && (rate >= 1 && rate <= 8) && ((b10 >> 5) & 1) != 0) {
            inf->width = (b4 << 4) | (b5 >> 4);
            inf->height = ((b5 & 0xF) << 8) | b6;
            if (inf->brate == 0) {
                /* in 400 bits a second */
                brate = (b8 << 10) | (b9 << 2) | (b10 >> 6);
                inf->brate = brate * 50;
            }
            inf->picrate = sfcre_mpv_picrate[rate];
            inf->trvd = SFD_tr_vd_mpv;
            /* in 16 kbit */
            inf->vbvsiz = (((b10 & 0x1F) << 5) | (b11 >> 3)) << 11;
            break;
        }
    }
    return 1;
}
