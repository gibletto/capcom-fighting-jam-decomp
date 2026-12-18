/* CRI MPS's header decoder: it reads the pack, system and packet headers at a start code into the handle. */
#include "cri_mps.h"
#include "stddef.h"

/* The bit reader. p walks the stream four bytes at a time, big-endian; cur holds the bits still to read at its
   top, nxt the next four bytes, and pos how many bits of the word cur came from are used up. */
#define BS_LOAD(w)                          \
    w = *p++;                               \
    w <<= 8;                                \
    w |= (Uint8)*p++;                       \
    w <<= 8;                                \
    w |= (Uint8)*p++;                       \
    w <<= 8;                                \
    w |= (Uint8)*p++

/* reading from n bytes past buf */
#define BS_INIT(buf, n)                                 \
    p = (Sint8 *)((Uint32)((buf) + (n)) & ~3);          \
    pos = ((Sint8 *)(buf) - p + (n)) << 3;              \
    BS_LOAD(cur);                                       \
    cur <<= pos;                                        \
    BS_LOAD(nxt)

/* the next 32 bits */
#define BS_GET32(dst)                                   \
    if (pos != 0) {                                     \
        dst = cur | nxt >> (32 - pos);                  \
        cur = nxt << pos;                               \
    } else {                                            \
        dst = cur;                                      \
        cur = nxt;                                      \
    }                                                   \
    BS_LOAD(nxt)

/* the next n bits, left to read */
#define BS_PEEK(dst, n)                                 \
    dst = cur >> (32 - (n));                            \
    if (pos > 32 - (n)) {                               \
        dst |= nxt >> (64 - (n) - pos);                 \
    }

/* the next n bits, n under 32 */
#define BS_GET(dst, n)                                  \
    if (pos >= 32 - (n)) {                              \
        pos -= 32 - (n);                                \
        if (pos != 0) {                                 \
            cur |= nxt >> ((n) - pos);                  \
            dst = cur >> (32 - (n));                    \
            cur = nxt << pos;                           \
        } else {                                        \
            dst = cur >> (32 - (n));                    \
            cur = nxt;                                  \
        }                                               \
        BS_LOAD(nxt);                                   \
    } else {                                            \
        dst = cur >> (32 - (n));                        \
        pos += (n);                                     \
        cur <<= (n);                                    \
    }

/* the next two bits, of which nxt can only hold the second */
#define BS_GET2(dst)                                    \
    if (pos >= 30) {                                    \
        pos -= 30;                                      \
        if (pos != 0) {                                 \
            cur |= nxt >> 1;                            \
            dst = cur >> 30;                            \
            cur = nxt << 1;                             \
        } else {                                        \
            dst = cur >> 30;                            \
            cur = nxt;                                  \
        }                                               \
        BS_LOAD(nxt);                                   \
    } else {                                            \
        dst = cur >> 30;                                \
        pos += 2;                                       \
        cur <<= 2;                                      \
    }

/* the next bit */
#define BS_GET1(dst)                                    \
    dst = cur >> 31;                                    \
    if (pos == 31) {                                    \
        pos = 0;                                        \
        cur = nxt;                                      \
        BS_LOAD(nxt);                                   \
    } else {                                            \
        pos++;                                          \
        cur <<= 1;                                      \
    }

/* past n bits */
#define BS_SKIP(n)                                      \
    pos += (n);                                         \
    if (pos >= 32) {                                    \
        pos -= 32;                                      \
        cur = nxt << pos;                               \
        BS_LOAD(nxt);                                   \
    } else {                                            \
        cur <<= (n);                                    \
    }

/* a time stamp's three parts: three bits, fifteen and fifteen, a marker bit after each */
#define BS_GETTIME(hi, mid, lo)                         \
    BS_GET(hi, 3);                                      \
    BS_SKIP(1);                                         \
    BS_GET(mid, 15);                                    \
    BS_SKIP(1);                                         \
    BS_GET(lo, 15);                                     \
    BS_SKIP(1)

/* the 33-bit time stamp over 4 */
#define MPS_TIME(hi, mid, lo) ((hi) << 28 | (mid) << 13 | (lo) >> 2)

/* the stream ids that are not an audio or a video stream's */
#define MPS_ID_PRIVATE1 0xBD
#define MPS_ID_PADDING 0xBE
#define MPS_ID_PRIVATE2 0xBF

static Sint32 mpsdec_DecOneHd(MPS mps, Uint8 *buf, Sint32 len, Sint32 *nbyte, MPS_DLM *delim);
static void mpsdec_DecPackHd(MPS_PACKHD *pack, Uint8 *buf, Sint32 *nbyte);
static void mpsdec_DecSysHd(MPS_SYSHD *sys, Uint8 *buf, Sint32 *nbyte);
static void mpsdec_DecPketHd(MPS_PKETHD *pket, Uint8 *buf, Sint32 *nbyte, Sint32 pketlen);

void MPSDEC_Init(void)
{
}

void MPSDEC_Finish(void)
{
}

/* the bytes of a packet's length field: 2, or 4 */
Sint32 MPS_SetPketLenField(MPS mps, Sint32 pketlen)
{
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, MPS_ERR_SETPKETLENFIELD);
    }
    mps->pketlen = pketlen;
    return 0;
}

/* decodes the headers at buf up to a packet's, which it decodes too; nbyte gets their bytes and delim the start
   codes met */
Sint32 MPS_DecHd(MPS mps, Uint8 *buf, Sint32 len, Sint32 *nbyte, MPS_DLM *delim)
{
    Sint32 n;
    MPS_DLM dlm;
    Sint32 more;
    MPS_SYSHD *sys;
    Sint32 by;

    *nbyte = 0;
    *delim = 0;
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, MPS_ERR_DECHD);
    }
    while (len >= 4) {
        more = mpsdec_DecOneHd(mps, buf, len, &n, &dlm);
        buf += n;
        len -= n;
        *delim |= dlm;
        *nbyte += n;
        if (more == 0) {
            break;
        }
    }
    if (*delim & MPS_DLM_SYS) {
        sys = &mps->sys;
        if (sys->audio_bound != 0) {
            by = MPS_SYS_AUDIO;
        } else if (sys->video_bound != 0) {
            by = MPS_SYS_VIDEO;
        } else {
            by = MPS_SYS_OTHER;
        }
        mps->sys_by[by] = *sys;
    }
    return 0;
}

/* 1 after a pack or system header, which another header follows */
static Sint32 mpsdec_DecOneHd(MPS mps, Uint8 *buf, Sint32 len, Sint32 *nbyte, MPS_DLM *delim)
{
    Sint32 more;

    *nbyte = 0;
    *delim = MPSDEL_CheckDelim(buf);
    more = 0;
    switch (*delim) {
    case MPS_DLM_PACK:
        mpsdec_DecPackHd(&mps->pack, buf, nbyte);
        more = 1;
        break;
    case MPS_DLM_SYS:
        mpsdec_DecSysHd(&mps->sys, buf, nbyte);
        more = 1;
        break;
    case MPS_DLM_PKET:
        mpsdec_DecPketHd(&mps->pket, buf, nbyte, mps->pketlen);
        break;
    }
    return more;
}

/* an MPEG-1 pack header, 12 bytes */
static void mpsdec_DecPackHd(MPS_PACKHD *pack, Uint8 *buf, Sint32 *nbyte)
{
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 id;
    Uint32 hi;
    Uint32 mid;
    Uint32 lo;
    Uint32 mux;

    BS_INIT(buf, 4);
    BS_GET2(id);
    BS_SKIP(2);
    BS_GETTIME(hi, mid, lo);
    BS_SKIP(1);
    BS_GET(mux, 22);
    pack->mpeg1 = id == 0;
    pack->scr = MPS_TIME(hi, mid, lo);
    pack->mux_rate = mux;
    *nbyte = 12;
}

/* a system header, up to the stream entries' end; a packet's start code may come a byte late */
static void mpsdec_DecSysHd(MPS_SYSHD *sys, Uint8 *buf, Sint32 *nbyte)
{
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Sint8 *end;

    BS_INIT(buf, 4);
    BS_GET(sys->header_length, 16);
    BS_SKIP(1);
    BS_GET(sys->rate_bound, 22);
    BS_SKIP(1);
    BS_GET(sys->audio_bound, 6);
    BS_GET1(sys->fixed_flag);
    BS_GET1(sys->csps_flag);
    BS_GET1(sys->system_audio_lock_flag);
    BS_GET1(sys->system_video_lock_flag);
    BS_SKIP(1);
    BS_GET(sys->video_bound, 5);
    BS_SKIP(8);
    while (cur >> 31) {
        BS_SKIP(24);
    }
    end = p - 8 + ((pos + 7) >> 3);
    *nbyte = end - (Sint8 *)buf;
    if (MPSDEL_CheckDelim((Uint8 *)end) == 0) {
        if (MPSDEL_CheckDelim((Uint8 *)end + 1) == MPS_DLM_PKET) {
            (*nbyte)++;
        }
    }
}

/* a packet's header: its stream, its length, and for an audio or video stream its buffer size and time stamps */
static void mpsdec_DecPketHd(MPS_PKETHD *pket, Uint8 *buf, Sint32 *nbyte, Sint32 pketlen)
{
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 val;
    Sint32 id;
    Sint32 type;
    Sint32 ch;
    Sint32 hdlen;
    Uint32 scale;
    Uint32 size;
    Uint32 hi;
    Uint32 mid;
    Uint32 lo;
    Sint32 len;
    Sint8 *end;

    BS_INIT(buf, 3);
    BS_GET(id, 8);
    pket->stream_id = id;
    if ((Uint32)(id - 0xE0) < 0x10) {
        type = MPS_PKET_VIDEO;
        ch = id - 0xE0;
    } else if ((Uint32)(id - 0xC0) < 0x20) {
        type = MPS_PKET_AUDIO;
        ch = id - 0xC0;
    } else if (id == MPS_ID_PRIVATE1) {
        type = MPS_PKET_PRIVATE;
        ch = 1;
    } else if (id == MPS_ID_PRIVATE2) {
        type = MPS_PKET_PRIVATE;
        ch = 2;
    } else if (id == MPS_ID_PADDING) {
        type = MPS_PKET_PADDING;
        ch = 0;
    } else {
        type = MPS_PKET_OTHER;
        ch = 0;
    }
    pket->type = type;
    pket->ch = ch;
    if (pketlen == 2) {
        BS_GET(pket->packet_length, 16);
        hdlen = 6;
    } else {
        BS_GET32(pket->packet_length);
        hdlen = 8;
    }
    /* these two have no more header */
    if (id == MPS_ID_PADDING || id == MPS_ID_PRIVATE2) {
        *nbyte = hdlen;
        pket->data_length = pket->packet_length;
        return;
    }
    for (;;) {
        BS_PEEK(val, 8);
        if (val != 0xFF) {
            break;
        }
        BS_SKIP(8);
    }
    BS_PEEK(val, 2);
    if (val == 1) {
        BS_SKIP(2);
        BS_GET1(scale);
        BS_GET(size, 13);
        size *= 128;
        if (scale != 0) {
            size *= 8;
        }
        pket->std_buffer_size = size;
    }
    BS_PEEK(val, 4);
    if (val == 2) {
        BS_SKIP(4);
        BS_GETTIME(hi, mid, lo);
        pket->pts = MPS_TIME(hi, mid, lo);
        pket->dts = -1;
    } else if (val == 3) {
        BS_SKIP(4);
        BS_GETTIME(hi, mid, lo);
        pket->pts = MPS_TIME(hi, mid, lo);
        BS_SKIP(4);
        BS_GETTIME(hi, mid, lo);
        pket->dts = MPS_TIME(hi, mid, lo);
    } else {
        BS_SKIP(8);
        pket->pts = -1;
        pket->dts = -1;
    }
    end = p - 8 + ((pos + 7) >> 3);
    len = end - (Sint8 *)buf;
    *nbyte = len;
    pket->data_length = pket->packet_length + hdlen - len;
}
