/* CRI MPV's check for an empty B picture: one slice whose macroblocks are all skipped. */
#include "cri_mpv.h"

/* The bit reader. p walks the stream four bytes at a time, big-endian; cur holds the bits still to read at its
   top, nxt the next four bytes, and pos how many bits of the word cur came from are used up. */
#define BS_LOAD(w)                                      \
    w = *p++;                                           \
    w <<= 8;                                            \
    w |= (Uint8)*p++;                                   \
    w <<= 8;                                            \
    w |= (Uint8)*p++;                                   \
    w <<= 8;                                            \
    w |= (Uint8)*p++

/* reading from buf */
#define BS_INIT(buf)                                    \
    p = (Sint8 *)((Uint32)(buf) & ~3);                  \
    pos = ((buf) - p) * 8;                              \
    BS_LOAD(cur);                                       \
    BS_LOAD(nxt)

/* the 32-bit start code */
#define BS_GETCODE(dst)                                 \
    cur <<= pos;                                        \
    if (pos != 0) {                                     \
        dst = cur | (nxt >> (32 - pos));                \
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

/* macroblock_address_increment's codes, each the code's bits over its length; then macroblock_stuffing and
   macroblock_escape */
static Sint16 mpvemp_mbai[36] = {
    0x0000, 0x0101, 0x0303, 0x0203, 0x0304, 0x0204, 0x0305, 0x0205, 0x0707, 0x0607, 0x0B08, 0x0A08,
    0x0908, 0x0808, 0x0708, 0x0608, 0x170A, 0x160A, 0x150A, 0x140A, 0x130A, 0x120A, 0x230B, 0x220B,
    0x210B, 0x200B, 0x1F0B, 0x1E0B, 0x1D0B, 0x1C0B, 0x1B0B, 0x1A0B, 0x190B, 0x180B, 0x0F0B, 0x080B,
};

/* whether len bytes at adr are a slice of a B picture of nmb macroblocks in which only the first and the last are
   coded, both with the motion vectors of the one before and no blocks */
Sint32 MPV_IsEmptyBpic(Sint8 *adr, Sint32 len, Sint32 nmb)
{
    Sint8 *p;
    Uint32 cur;
    Uint32 nxt;
    Sint32 pos;
    Uint32 val;
    Sint32 inc;
    Sint16 vlc;
    Sint8 *end;

    BS_INIT(adr);
    /* the first slice */
    BS_GETCODE(val);
    if (val != 0x101) {
        return 0;
    }
    /* quantiser_scale_code, no extra_bit_slice and the increment 1 */
    BS_GET(val, 5);
    BS_GET1(val);
    if (val != 0) {
        return 0;
    }
    BS_GET1(val);
    if (val == 0) {
        return 0;
    }
    /* a backward or forward macroblock without blocks, both motion codes 0 */
    BS_PEEK(val, 6);
    switch (val) {
    case 22:
    case 23:
        BS_SKIP(5);
        break;
    case 11:
        BS_SKIP(6);
        break;
    default:
        return 0;
    }
    /* the increment to the last macroblock */
    inc = nmb - 1;
    for (;;) {
        BS_PEEK(val, 11);
        if (val == 8) {
            BS_SKIP(11);
            inc -= 33;
            if (inc >= 34) {
                continue;
            }
        }
        break;
    }
    if (inc < 1 || inc > 33) {
        return 0;
    }
    vlc = mpvemp_mbai[inc];
    BS_GET(val, vlc & 0xFF);
    if (val != (vlc >> 8)) {
        return 0;
    }
    BS_PEEK(val, 6);
    switch (val) {
    case 22:
    case 23:
        BS_SKIP(5);
        break;
    case 11:
        BS_SKIP(6);
        break;
    default:
        return 0;
    }
    end = p - 8 + ((pos + 7) >> 3);
    if (end - adr > len) {
        return 0;
    }
    return 1;
}
