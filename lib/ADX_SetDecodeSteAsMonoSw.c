/* CRI ADX's float decoders: ADX's 4-bit blocks expanded with float arithmetic, stereo either kept or mixed to mono */
#include "cri_adxt.h"

/* a byte's two samples as floats: its high nibble's value, and its low nibble's */
extern const Float32 AdxQtblFloat0[256];
extern const Float32 AdxQtblFloat1[256];

/* a block: its scale, big-endian, then 32 samples of 4 bits */
#define ADX_BLKLEN 18

/* a block's scale; its top bit set means the data has ended */
#define ADX_SCALE(p) ((*(Uint16 *)(p) << 8 & 0xFF00) | (p)[1])

Sint32 adx_decode_output_mono_flag = 0;

void ADX_SetDecodeSteAsMonoSw(Sint32 sw)
{
    adx_decode_output_mono_flag = sw;
}

/* Expand nblk blocks of ibuf to obuf with the history in dly (kept up to date) and the coefficients k0 and k1; give
   the blocks done, or the block whose scale is bad. The samples are worked on as floats 65536 times their value. */
Sint32 ADX_DecodeMonoFloat(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *dly, Sint16 k0, Sint16 k1)
{
    Uint8 *p;
    Float32 fk0;
    Float32 fk1;
    Float32 d0;
    Float32 d1;
    Float32 scale;
    Float32 smpl;
    Float32 q;
    Sint16 sc;
    Sint32 i;
    Sint32 j;
    Uint8 b;

    d0 = (Float32)(dly[0] << 16);
    d1 = (Float32)(dly[1] << 16);
    fk0 = (Float32)(k0 << 4) / 65536.0f;
    fk1 = (Float32)(k1 << 4) / 65536.0f;
    p = ibuf;
    for (i = 0; i < nblk; i++) {
        sc = ADX_SCALE(p);
        if (sc & 0x8000) {
            return i;
        }
        scale = (Float32)((sc & 0x1FFF) + 1);
        p += 2;
        for (j = 0; j < 32; j += 2) {
            b = *p++;
            q = AdxQtblFloat0[b];
            smpl = fk0 * d0 + fk1 * d1 + q * scale;
            d1 = d0;
            d0 = smpl;
            *obuf++ = (Sint32)d0 >> 16;
            q = AdxQtblFloat1[b];
            smpl = fk0 * d0 + fk1 * d1 + q * scale;
            d1 = d0;
            d0 = smpl;
            *obuf++ = (Sint32)d0 >> 16;
        }
    }
    dly[0] = (Sint32)d0 >> 16;
    dly[1] = (Sint32)d1 >> 16;
    return nblk;
}

/* The same for stereo, whose blocks alternate between the channels: nblk counts both channels' blocks. */
Sint32 ADX_DecodeSteFloatAsSte(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                               Sint16 k0, Sint16 k1)
{
    Uint8 *p_l;
    Uint8 *p_r;
    Float32 fk0;
    Float32 fk1;
    Float32 d0_l;
    Float32 d1_l;
    Float32 d0_r;
    Float32 d1_r;
    Float32 scale_l;
    Float32 scale_r;
    Float32 smpl;
    Float32 q_l;
    Float32 q_r;
    Sint16 sc;
    Sint32 out;
    Sint32 i;
    Sint32 j;
    Uint8 b_l;
    Uint8 b_r;

    d0_l = (Float32)(dly_l[0] << 16);
    d1_l = (Float32)(dly_l[1] << 16);
    d0_r = (Float32)(dly_r[0] << 16);
    d1_r = (Float32)(dly_r[1] << 16);
    fk0 = (Float32)(k0 << 4) / 65536.0f;
    fk1 = (Float32)(k1 << 4) / 65536.0f;
    p_r = ibuf;
    for (i = 0; i < nblk / 2; i++) {
        /* the left block, then the right one */
        p_l = p_r;
        p_r += ADX_BLKLEN;
        sc = ADX_SCALE(p_l);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_l = (Float32)((sc & 0x1FFF) + 1);
        sc = ADX_SCALE(p_r);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_r = (Float32)((sc & 0x1FFF) + 1);
        p_l += 2;
        p_r += 2;
        for (j = 0; j < 32; j += 2) {
            b_l = *p_l++;
            b_r = *p_r++;
            q_l = AdxQtblFloat0[b_l];
            q_r = AdxQtblFloat0[b_r];
            smpl = fk0 * d0_l + fk1 * d1_l + q_l * scale_l;
            d1_l = d0_l;
            d0_l = smpl;
            smpl = fk0 * d0_r + fk1 * d1_r + q_r * scale_r;
            d1_r = d0_r;
            d0_r = smpl;
            out = (Sint32)d0_l;
            *obuf_l++ = out >> 16;
            out = (Sint32)d0_r;
            *obuf_r++ = out >> 16;
            q_l = AdxQtblFloat1[b_l];
            q_r = AdxQtblFloat1[b_r];
            smpl = fk0 * d0_l + fk1 * d1_l + q_l * scale_l;
            d1_l = d0_l;
            d0_l = smpl;
            smpl = fk0 * d0_r + fk1 * d1_r + q_r * scale_r;
            d1_r = d0_r;
            d0_r = smpl;
            out = (Sint32)d0_l;
            *obuf_l++ = out >> 16;
            out = (Sint32)d0_r;
            *obuf_r++ = out >> 16;
        }
    }
    dly_l[0] = (Sint32)d0_l >> 16;
    dly_l[1] = (Sint32)d1_l >> 16;
    dly_r[0] = (Sint32)d0_r >> 16;
    dly_r[1] = (Sint32)d1_r >> 16;
    return nblk;
}

/* The same, mixed to mono: each sample pair at 0.7 of their sum, in both outputs. */
Sint32 ADX_DecodeSteFloatAsMono(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                                Sint16 k0, Sint16 k1)
{
    Uint8 *p_l;
    Uint8 *p_r;
    Float32 fk0;
    Float32 fk1;
    Float32 d0_l;
    Float32 d1_l;
    Float32 d0_r;
    Float32 d1_r;
    Float32 scale_l;
    Float32 scale_r;
    Float32 smpl;
    Float32 q_l;
    Float32 q_r;
    Sint16 sc;
    Sint16 mix;
    Sint32 i;
    Sint32 j;
    Uint8 b_l;
    Uint8 b_r;

    d0_l = (Float32)(dly_l[0] << 16);
    d1_l = (Float32)(dly_l[1] << 16);
    d0_r = (Float32)(dly_r[0] << 16);
    d1_r = (Float32)(dly_r[1] << 16);
    fk0 = (Float32)(k0 << 4) / 65536.0f;
    fk1 = (Float32)(k1 << 4) / 65536.0f;
    p_r = ibuf;
    for (i = 0; i < nblk / 2; i++) {
        /* the left block, then the right one */
        p_l = p_r;
        p_r += ADX_BLKLEN;
        sc = ADX_SCALE(p_l);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_l = (Float32)((sc & 0x1FFF) + 1);
        sc = ADX_SCALE(p_r);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_r = (Float32)((sc & 0x1FFF) + 1);
        p_l += 2;
        p_r += 2;
        for (j = 0; j < 32; j += 2) {
            b_l = *p_l++;
            b_r = *p_r++;
            q_l = AdxQtblFloat0[b_l];
            q_r = AdxQtblFloat0[b_r];
            smpl = fk0 * d0_l + fk1 * d1_l + q_l * scale_l;
            d1_l = d0_l;
            d0_l = smpl;
            smpl = fk0 * d0_r + fk1 * d1_r + q_r * scale_r;
            d1_r = d0_r;
            d0_r = smpl;
            mix = (Sint32)((d0_l + d0_r) * 0.7f) >> 16;
            *obuf_r++ = mix;
            *obuf_l++ = mix;
            q_l = AdxQtblFloat1[b_l];
            q_r = AdxQtblFloat1[b_r];
            smpl = fk0 * d0_l + fk1 * d1_l + q_l * scale_l;
            d1_l = d0_l;
            d0_l = smpl;
            smpl = fk0 * d0_r + fk1 * d1_r + q_r * scale_r;
            d1_r = d0_r;
            d0_r = smpl;
            mix = (Sint32)((d0_l + d0_r) * 0.7f) >> 16;
            *obuf_r++ = mix;
            *obuf_l++ = mix;
        }
    }
    dly_l[0] = (Sint32)d0_l >> 16;
    dly_l[1] = (Sint32)d1_l >> 16;
    dly_r[0] = (Sint32)d0_r >> 16;
    dly_r[1] = (Sint32)d1_r >> 16;
    return nblk;
}

/* Stereo either kept or mixed to mono, as ADX_SetDecodeSteAsMonoSw says */
Sint32 ADX_DecodeSteFloat(Uint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                          Sint16 k0, Sint16 k1)
{
    if (adx_decode_output_mono_flag == 0) {
        return ADX_DecodeSteFloatAsSte(ibuf, nblk, obuf_l, dly_l, obuf_r, dly_r, k0, k1);
    }
    return ADX_DecodeSteFloatAsMono(ibuf, nblk, obuf_l, dly_l, obuf_r, dly_r, k0, k1);
}
