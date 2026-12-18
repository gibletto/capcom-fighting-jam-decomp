/* CRI MPV's header decoder: it reads the sequence, GOP and picture headers, their extensions and user data off a
   stream joint into the handle, and hands MPEG-2 streams to M2V. */
#include "cri_mpv.h"
#include "stddef.h"
#include "stdlib.h"
#include "string.h"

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

/* reading from buf */
#define BS_INIT(buf)                                    \
    p = (Sint8 *)((Uint32)(buf) & ~3);                  \
    pos = ((buf) - p) * 8;                              \
    BS_LOAD(cur);                                       \
    BS_LOAD(nxt);                                       \
    if (pos >= 32) {                                    \
        pos -= 32;                                      \
        cur = nxt;                                      \
        BS_LOAD(nxt);                                   \
    }

/* the 32-bit start code */
#define BS_GETCODE(dst)                                 \
    cur <<= pos;                                        \
    if (pos != 0) {                                     \
        cur |= nxt >> (32 - pos);                       \
        dst = cur;                                      \
        cur = nxt << pos;                               \
    } else {                                            \
        dst = cur;                                      \
        cur = nxt;                                      \
    }                                                   \
    BS_LOAD(nxt)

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

static Sint32 mpvhdec_GetCurDelim(SJ sj);
static Sint32 mpvhdec_GetCodec(MPV mpv, SJCK *ck);
static Sint32 mpvhdec_DecShcSj(MPV mpv, SJ sj);
static Sint32 mpvhdec_DecGscSj(MPV mpv, SJ sj);
static Sint32 mpvhdec_DecPscSj(MPV mpv, SJ sj);
static Sint32 mpvhdec_DecEscSj(MPV mpv, SJ sj, Sint32 level);
static Sint32 mpvhdec_DecUdscSj(MPV mpv, SJ sj, Sint32 level);
static Sint32 mpvhdec_AnalyUd(MPV mpv, Sint8 *buf, Sint32 size);
static Sint32 mpvhdec_DecSeqUdsc(MPV mpv, Sint8 *buf, Sint32 size);
static Sint32 mpvhdec_RecoverSj(MPV mpv, Sint32 mask, SJ sj);

void MPVHDEC_Init(void)
{
}

/* where the user data after a header of the level goes */
void MPV_SetUsrSj(MPV mpv, Sint32 level, SJ sj, MPV_UDFN func, void *obj)
{
    MPV_USRSJ *usrsj;

    usrsj = &mpv->usrsj[level];
    usrsj->sj = sj;
    usrsj->func = func;
    usrsj->obj = obj;
}

void MPV_SetPicUsrBuf(MPV mpv, Sint8 *buf, Sint32 bsize)
{
    MPV_PICUSR *picusr;

    picusr = &mpv->picusr;
    picusr->buf = buf;
    picusr->bsize = bsize;
    picusr->len = 0;
}

void MPV_GetPicUsr(MPV mpv, Sint8 **adr, Sint32 *len)
{
    MPV_PICUSR *picusr;

    picusr = &mpv->picusr;
    if (adr != NULL) {
        *adr = picusr->buf;
    }
    if (len != NULL) {
        *len = picusr->len;
    }
}

/* the headers up to the next picture's data: MPEG-2 streams go to M2V */
Sint32 MPV_DecodePicAtrSj(MPV mpv, SJ sj)
{
    SJCK ck;
    SJCK ck2;
    Sint32 level;
    Uint32 delim;
    Sint32 ecode;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, MPV_ERR_PICATR);
    }
    mpv->picusr.len = 0;
    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck);
    ck2.data = ck.data;
    ck2.len = ck.len;
    if (mpvhdec_GetCodec(mpv, &ck2) == MPV_CODEC_MPEG2) {
        return MPVM2V_DecodePicAtr(mpv, sj);
    }
    level = 0;
    for (;;) {
        ecode = mpvhdec_RecoverSj(mpv, -1, sj);
        if (ecode != 0) {
            return MPVERR_SetCode(mpv, ecode);
        }
        delim = mpvhdec_GetCurDelim(sj);
        if (delim == 0 || (delim & (MPV_DLM_SSC | MPV_DLM_SSC1)) != 0) {
            break;
        }
        switch (delim) {
        case MPV_DLM_SHC:
            level = MPV_DLM_SHC;
            mpvhdec_DecShcSj(mpv, sj);
            break;
        case MPV_DLM_GSC:
            level = MPV_DLM_GSC;
            mpvhdec_DecGscSj(mpv, sj);
            break;
        case MPV_DLM_PSC:
            level = MPV_DLM_PSC;
            mpvhdec_DecPscSj(mpv, sj);
            break;
        case MPV_DLM_ESC:
            mpvhdec_DecEscSj(mpv, sj, level);
            break;
        case MPV_DLM_UDSC:
            mpvhdec_DecUdscSj(mpv, sj, level);
            break;
        }
    }
    return 0;
}

/* the start code sj's data begins with, 0 for none */
static Sint32 mpvhdec_GetCurDelim(SJ sj)
{
    SJCK ck;

    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck);
    if (ck.len < 4) {
        return 0;
    }
    return MPV_CheckDelim(ck.data);
}

Sint32 MPV_DecodePicAtr(MPV mpv, SJCK *ck, Sint32 *rbyte)
{
    SJ sj;
    Sint32 ret;

    sj = SJMEM_Create(ck->data, ck->len);
    if (sj == NULL) {
        return -1;
    }
    ret = MPV_DecodePicAtrSj(mpv, sj);
    *rbyte = ck->len - sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
    sj->vtbl->Destroy(sj);
    return ret;
}

/* MPEG-2 when the sequence header is followed by an extension, else MPEG-1; 0 until a sequence header shows */
static Sint32 mpvhdec_GetCodec(MPV mpv, SJCK *ck)
{
    Sint8 *p;
    Sint32 delim;

    if (mpv->codec != 0) {
        return mpv->codec;
    }
    p = MPV_SearchDelim(ck->data, ck->len, MPV_DLM_SHC);
    if (p == NULL) {
        return mpv->codec;
    }
    p += 4;
    p = MPV_SearchDelim(p, ck->len - (p - ck->data), -1);
    if (p == NULL) {
        return mpv->codec;
    }
    delim = MPV_CheckDelim(p);
    if (delim & MPV_DLM_ESC) {
        mpv->codec = MPV_CODEC_MPEG2;
    } else if (delim != 0) {
        mpv->codec = MPV_CODEC_MPEG1;
    }
    return mpv->codec;
}

/* the sequence header: the picture's size, the frame rate, the bit rate and the VBV buffer's size; its
   quantiser matrices are passed over */
static Sint32 mpvhdec_DecShcSj(MPV mpv, SJ sj)
{
    MPV_PICATR *picatr;
    SJCK *ck;
    SJCK ck2;
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 code;
    Sint32 flag;
    Sint32 q;
    Sint32 i;
    Sint32 bitpos;
    Sint8 *end;

    picatr = &mpv->picatr;
    ck = &mpv->ck;
    mpv->level = MPV_LEVEL_SEQ;
    picatr->seq_count++;
    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, ck);
    BS_INIT(ck->data);
    BS_GETCODE(code);
    BS_GET(picatr->width, 12);
    BS_GET(picatr->height, 12);
    BS_GET(mpv->aspect_ratio_information, 4);
    BS_GET(q, 4);
    picatr->frame_rate_code = q;
    BS_GET(mpv->bit_rate, 18);
    BS_SKIP(1);
    BS_GET(mpv->vbv_buffer_size, 10);
    BS_GET1(mpv->constrained_parameters_flag);
    BS_GET1(flag);
    if (flag != 0) {
        for (i = 0; i < 64; i++) {
            BS_GET(q, 8);
        }
    }
    BS_GET1(flag);
    if (flag != 0) {
        for (i = 0; i < 64; i++) {
            BS_GET(q, 8);
        }
    }
    picatr->mb_width = (picatr->width + 15) >> 4;
    picatr->mb_height = (picatr->height + 15) >> 4;
    mpv->last_mb = picatr->mb_height * picatr->mb_width - 1;
    bitpos = pos & 7;
    mpv->bitpos = bitpos;
    end = p - 8 + ((pos - bitpos + 7) >> 3);
    SJ_SplitChunk(ck, end - mpv->ck.data, ck, &ck2);
    sj->vtbl->PutChunk(sj, SJ_LIN_FREE, ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
    return 0;
}

/* the GOP header: the time code and the two link flags */
static Sint32 mpvhdec_DecGscSj(MPV mpv, SJ sj)
{
    MPV_PICATR *picatr;
    SJCK *ck;
    SJCK ck2;
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 code;
    Uint32 tc;
    Sint32 bitpos;
    Sint8 *end;

    picatr = &mpv->picatr;
    ck = &mpv->ck;
    mpv->level = MPV_LEVEL_GOP;
    picatr->gop_count++;
    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, ck);
    BS_INIT(ck->data);
    BS_GETCODE(code);
    BS_GET(tc, 25);
    picatr->time_code_pictures = tc & 0x3F;
    tc >>= 6;
    picatr->time_code_seconds = tc & 0x3F;
    tc >>= 7;
    picatr->time_code_minutes = tc & 0x3F;
    tc >>= 6;
    picatr->time_code_hours = tc & 0x1F;
    picatr->drop_frame_flag = tc >> 5;
    BS_GET1(mpv->closed_gop);
    BS_GET1(mpv->broken_link);
    bitpos = pos & 7;
    mpv->bitpos = bitpos;
    end = p - 8 + ((pos - bitpos + 7) >> 3);
    SJ_SplitChunk(ck, end - mpv->ck.data, ck, &ck2);
    sj->vtbl->PutChunk(sj, SJ_LIN_FREE, ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
    return 0;
}

/* the picture header: the coding type and the motion vector ranges; -3 when the stream ends inside it */
static Sint32 mpvhdec_DecPscSj(MPV mpv, SJ sj)
{
    MPV_PICATR *picatr;
    MPV_MVINF *mv;
    SJCK *ck;
    SJCK ck2;
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 code;
    Sint32 val;
    Sint32 type;
    Sint32 bitpos;
    Sint8 *end;
    Sint8 *ptr;

    picatr = &mpv->picatr;
    ck = &mpv->ck;
    mpv->level = MPV_LEVEL_PIC;
    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, ck);
    BS_INIT(ck->data);
    BS_GETCODE(code);
    BS_GET(picatr->temporal_reference, 10);
    BS_GET(val, 3);
    picatr->picture_coding_type = val;
    BS_GET(mpv->vbv_delay, 16);
    type = picatr->picture_coding_type;
    if (type == MPV_PTYPE_P || type == MPV_PTYPE_B) {
        mv = &mpv->fwd;
        BS_GET1(mv->full_pel);
        BS_GET(val, 3);
        val--;
        mv->r_size = val;
        mv->shift = 27 - val;
        mv->f = 1 << val;
    }
    if (type == MPV_PTYPE_B) {
        mv = &mpv->bwd;
        BS_GET1(mv->full_pel);
        BS_GET(val, 3);
        val--;
        mv->r_size = val;
        mv->shift = 27 - val;
        mv->f = 1 << val;
    }
    mpv->pic_reset = mpv->pic_reset_val;
    for (;;) {
        if ((cur >> 31) == 0) {
            BS_SKIP(1);
            break;
        }
        BS_SKIP(9);
        ptr = p - 8 + ((pos + 7) >> 3);
        if (ptr - mpv->ck.data >= mpv->ck.len) {
            return -3;
        }
    }
    bitpos = pos & 7;
    mpv->bitpos = bitpos;
    end = p - 8 + ((pos - bitpos + 7) >> 3);
    SJ_SplitChunk(ck, end - mpv->ck.data, ck, &ck2);
    sj->vtbl->PutChunk(sj, SJ_LIN_FREE, ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
    return 0;
}

/* an extension: passed over to the next start code */
static Sint32 mpvhdec_DecEscSj(MPV mpv, SJ sj, Sint32 level)
{
    SJCK *ck;
    SJCK ck2;
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 code;
    Sint32 bitpos;
    Sint8 *end;

    ck = &mpv->ck;
    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, ck);
    BS_INIT(ck->data);
    BS_GETCODE(code);
    bitpos = pos & 7;
    mpv->bitpos = bitpos;
    end = p - 8 + ((pos - bitpos + 7) >> 3);
    SJ_SplitChunk(ck, end - mpv->ck.data, ck, &ck2);
    sj->vtbl->PutChunk(sj, SJ_LIN_FREE, ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
    MPV_GoNextDelimSj(sj);
    return 0;
}

/* user data: mpvhdec_AnalyUd takes it up to the next start code */
static Sint32 mpvhdec_DecUdscSj(MPV mpv, SJ sj, Sint32 level)
{
    SJCK *ck;
    SJCK ck2;
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 code;
    Sint32 bitpos;
    Sint8 *end;
    Sint32 ret;

    ck = &mpv->ck;
    sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, ck);
    BS_INIT(ck->data);
    ret = mpvhdec_AnalyUd(mpv, ck->data, mpv->ck.len);
    BS_GETCODE(code);
    bitpos = pos & 7;
    mpv->bitpos = bitpos;
    end = p - 8 + ((pos - bitpos + 7) >> 3);
    SJ_SplitChunk(ck, end - mpv->ck.data, ck, &ck2);
    sj->vtbl->PutChunk(sj, SJ_LIN_FREE, ck);
    sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
    MPV_GoNextDelimSj(sj);
    return ret;
}

/* user data of size bytes at buf, up to the next start code: the sequence's is read for its figures, and it goes to
   the level's joint and, for a picture's, to the picture user data buffer; -1 when no start code ends it */
static Sint32 mpvhdec_AnalyUd(MPV mpv, Sint8 *buf, Sint32 size)
{
    Sint32 level;
    Sint32 len;
    Sint32 ret;
    Sint32 ecode;
    SJ sj;
    SJCK ck;
    SJCK ck2;
    Sint32 n;

    level = mpv->level;
    ecode = 0;
    for (len = 4; len < size - 3; len++) {
        if (MPV_CheckDelim(buf + len) != 0) {
            break;
        }
    }
    ret = (len == size - 3) ? -1 : 0;
    if (level == MPV_LEVEL_SEQ) {
        ecode = mpvhdec_DecSeqUdsc(mpv, buf, len);
    }
    sj = mpv->usrsj[level].sj;
    if (sj != NULL) {
        sj->vtbl->GetChunk(sj, SJ_LIN_FREE, len, &ck);
        memcpy(ck.data, buf, ck.len);
        sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
        if (ck.len < len) {
            sj->vtbl->GetChunk(sj, SJ_LIN_FREE, len - ck.len, &ck2);
            memcpy(ck2.data, buf + ck.len, ck2.len);
            sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck2);
        }
        if (mpv->usrsj[level].func != NULL) {
            mpv->usrsj[level].func(mpv->usrsj[level].obj, level);
        }
    }
    if (level == MPV_LEVEL_PIC && mpv->picusr.buf != NULL) {
        n = mpv->picusr.bsize;
        if (len < n) {
            n = len;
        }
        mpv->picusr.len = n;
        memcpy(mpv->picusr.buf, buf, n);
    }
    if (ecode != 0) {
        return ecode;
    }
    return ret;
}

/* the sequence user data's figures: "IDCPREC" and "STCCODE" strings, each figure 8 bytes on from the last */
static Sint32 mpvhdec_DecSeqUdsc(MPV mpv, Sint8 *buf, Sint32 size)
{
    Sint8 *p;
    Sint32 i;

    buf += 4;
    for (i = 0; i < size - 4; i++) {
        p = buf + i;
        if (strncmp(p, "IDCPREC", 7) == 0) {
            mpv->idct_prec = (atoi(p + 16) != 0) ? 3 : 0;
        }
        if (strncmp(p, "STCCODE", 7) == 0) {
            mpv->stc_code[0] = atoi(p + 16);
            mpv->stc_code[1] = atoi(p + 24);
            mpv->stc_code[2] = atoi(p + 32);
        }
        if (MPV_CheckDelim(p) != 0) {
            break;
        }
    }
    return 0;
}

/* past the next start code in buf, or to its end: n counts the bytes passed */
Sint32 MPVHDEC_GoNextDelim(Sint8 **buf, Sint32 *len, Sint32 *n)
{
    Sint8 *p;
    Sint32 delim;
    Sint32 d;

    p = MPV_SearchDelim(*buf, *len, -1);
    delim = 0;
    if (p == NULL) {
        d = *len;
    } else {
        delim = MPV_CheckDelim(p);
        d = p - *buf;
    }
    *len -= d;
    *buf += d;
    *n += d;
    return delim;
}

/* sj's data is read up to the next start code, which is given back; all but its last 3 bytes when there is none */
Sint32 MPV_GoNextDelimSj(SJ sj)
{
    SJCK ck;
    SJCK ck2;
    Sint8 *p;
    Sint32 delim;

    for (;;) {
        sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
        if (ck.len < 4) {
            sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck);
            delim = 0;
            break;
        }
        p = MPV_SearchDelim(ck.data, ck.len, -1);
        if (p == NULL) {
            SJ_SplitChunk(&ck, ck.len - 3, &ck, &ck2);
            sj->vtbl->PutChunk(sj, SJ_LIN_FREE, &ck);
            sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
            continue;
        }
        delim = MPV_CheckDelim(p);
        SJ_SplitChunk(&ck, p - ck.data, &ck, &ck2);
        sj->vtbl->PutChunk(sj, SJ_LIN_FREE, &ck);
        sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
        break;
    }
    return delim;
}

/* after a decoding error, the stream is read up to the next start code of mask: -2 when the handle doesn't
   recover, -3 when there is none */
static Sint32 mpvhdec_RecoverSj(MPV mpv, Sint32 mask, SJ sj)
{
    MPV_ERRINF *errinf;
    Sint32 recover;
    Sint32 ret;
    Sint32 delim;

    errinf = &mpv->errinf;
    recover = mpv->cond[MPV_COND_RECOVER];
    if (mpv->err_flag != 0) {
        mpv->err_flag = 0;
        mpv->err_count++;
        errinf->nerr++;
        if (recover == 0) {
            return -2;
        }
        errinf->nrcvr++;
    }
    ret = (recover == 0) ? -2 : -3;
    for (;;) {
        delim = MPV_GoNextDelimSj(sj);
        if (delim == 0) {
            break;
        }
        if (delim & mask) {
            ret = 0;
            break;
        }
        if (MPV_MoveChunk(sj, SJ_LIN_DATA, 4) != 4) {
            break;
        }
    }
    return ret;
}

/* nbyte bytes of sj's line id move to the other line; the bytes moved */
Sint32 MPV_MoveChunk(SJ sj, Sint32 id, Sint32 nbyte)
{
    SJCK ck;
    Sint32 lin;

    lin = (id == SJ_LIN_FREE) ? SJ_LIN_DATA : SJ_LIN_FREE;
    sj->vtbl->GetChunk(sj, id, nbyte, &ck);
    sj->vtbl->PutChunk(sj, lin, &ck);
    return ck.len;
}
