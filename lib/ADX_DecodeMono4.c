/* CRI ADX's decoders: ADX's 4-bit blocks expanded with integer arithmetic, the scales unscrambled with the key */
#include "cri_adxt.h"

/* a nibble as a signed number */
const Sint32 AdxQtbl[16] = {0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1};

/* a block: its scale, big-endian, then 32 samples of 4 bits */
#define ADX_BLKLEN 18

/* a block's scale; its top bit set means the data has ended */
#define ADX_SCALE(p) ((*(Uint16 *)(p) << 8 & 0xFF00) | (Uint8)(p)[1])

/* holds a sample to 16 bits */
#define ADX_CLIP(v)                        \
    if ((Uint32)((v) + 0x8000) > 0xFFFF) { \
        if ((v) < -0x8000) {               \
            (v) = -0x8000;                 \
        } else if ((v) > 0x7FFF) {         \
            (v) = 0x7FFF;                  \
        }                                  \
    }

/* Expands nblk blocks of ibuf to obuf with the history in dly (kept up to date) and the coefficients k0 and k1;
   gives the blocks done, or the block whose scale is bad */
Sint32 ADX_DecodeMono4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *dly, Sint16 k0, Sint16 k1, Sint16 *ext_k0,
                       Sint16 ext_km, Sint16 ext_ka)
{
    Sint8 *p;
    Sint32 d0;
    Sint32 d1;
    Sint32 scale;
    Sint32 smpl;
    Sint16 sc;
    Sint32 i;
    Sint32 j;
    Sint32 n;

    d0 = dly[0];
    d1 = dly[1];
    p = ibuf;
    for (i = 0; i < nblk; i++) {
        sc = ADX_SCALE(p);
        if (sc & 0x8000) {
            return i;
        }
        scale = ((sc ^ *ext_k0) & 0x1FFF) + 1;
        *ext_k0 = (*ext_k0 * ext_km + ext_ka) & 0x7FFF;
        p += 2;
        for (j = 0; j < 32; j += 2) {
            /* a byte holds two samples: the high nibble first, then the low one */
            n = *p++;
            smpl = (k0 * d0 + k1 * d1 >> 12) + (n >> 4) * scale;
            ADX_CLIP(smpl);
            d1 = d0;
            d0 = smpl;
            *obuf++ = d0;
            n = AdxQtbl[n & 0xF];
            smpl = (k0 * d0 + k1 * d1 >> 12) + n * scale;
            ADX_CLIP(smpl);
            d1 = d0;
            d0 = smpl;
            *obuf++ = d0;
        }
    }
    dly[0] = d0;
    dly[1] = d1;
    return nblk;
}

/* The same for stereo mixed to mono, written to both outputs: nblk counts both channels' blocks, which alternate. */
Sint32 ADX_DecodeSte4AsMono(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                            Sint16 k0, Sint16 k1, Sint16 *ext_k0, Sint16 ext_km, Sint16 ext_ka)
{
    Sint8 *p;
    Sint32 d0_l;
    Sint32 d1_l;
    Sint32 d0_r;
    Sint32 d1_r;
    Sint32 scale_l;
    Sint32 scale_r;
    Sint32 smpl;
    Sint16 sc;
    Sint32 i;
    Sint32 npair;
    Sint32 j;
    Sint32 n_l;
    Sint32 n_r;
    Sint32 hi_l;
    Sint32 hi_r;

    d0_l = dly_l[0];
    d1_l = dly_l[1];
    d0_r = dly_r[0];
    d1_r = dly_r[1];
    npair = nblk / 2;
    p = ibuf;
    for (i = 0; i < npair; i++) {
        sc = ADX_SCALE(p);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_l = ((sc ^ *ext_k0) & 0x1FFF) + 1;
        *ext_k0 = (*ext_k0 * ext_km + ext_ka) & 0x7FFF;
        sc = ADX_SCALE(p + ADX_BLKLEN);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_r = ((sc ^ *ext_k0) & 0x1FFF) + 1;
        *ext_k0 = (*ext_k0 * ext_km + ext_ka) & 0x7FFF;
        p += 2;
        for (j = 0; j < 32; j += 2) {
            n_l = p[0];
            n_r = p[ADX_BLKLEN];
            p++;
            hi_l = n_l >> 4;
            hi_r = n_r >> 4;
            smpl = (k0 * d0_l + k1 * d1_l >> 12) + hi_l * scale_l;
            ADX_CLIP(smpl);
            d1_l = d0_l;
            d0_l = smpl;
            smpl = (k0 * d0_r + k1 * d1_r >> 12) + hi_r * scale_r;
            ADX_CLIP(smpl);
            d1_r = d0_r;
            d0_r = smpl;
            smpl = (d0_l + d0_r) * 7 / 10;
            ADX_CLIP(smpl);
            *obuf_r++ = smpl;
            *obuf_l++ = smpl;
            n_l = AdxQtbl[n_l & 0xF];
            n_r = AdxQtbl[n_r & 0xF];
            smpl = (k0 * d0_l + k1 * d1_l >> 12) + n_l * scale_l;
            ADX_CLIP(smpl);
            d1_l = d0_l;
            d0_l = smpl;
            smpl = (k0 * d0_r + k1 * d1_r >> 12) + n_r * scale_r;
            ADX_CLIP(smpl);
            d1_r = d0_r;
            d0_r = smpl;
            smpl = (d0_l + d0_r) * 7 / 10;
            ADX_CLIP(smpl);
            *obuf_r++ = smpl;
            *obuf_l++ = smpl;
        }
        p += ADX_BLKLEN;
    }
    dly_l[0] = d0_l;
    dly_l[1] = d1_l;
    dly_r[0] = d0_r;
    dly_r[1] = d1_r;
    return nblk;
}

/* The same for stereo kept as stereo */
Sint32 ADX_DecodeSte4AsSte(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                           Sint16 k0, Sint16 k1, Sint16 *ext_k0, Sint16 ext_km, Sint16 ext_ka)
{
    Sint8 *p;
    Sint32 d0_l;
    Sint32 d1_l;
    Sint32 d0_r;
    Sint32 d1_r;
    Sint32 scale_l;
    Sint32 scale_r;
    Sint32 smpl;
    Sint16 sc;
    Sint32 i;
    Sint32 npair;
    Sint32 j;
    Sint32 n_l;
    Sint32 n_r;
    Sint32 hi_l;
    Sint32 hi_r;

    d0_l = dly_l[0];
    d1_l = dly_l[1];
    d0_r = dly_r[0];
    d1_r = dly_r[1];
    npair = nblk / 2;
    p = ibuf;
    for (i = 0; i < npair; i++) {
        sc = ADX_SCALE(p);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_l = ((sc ^ *ext_k0) & 0x1FFF) + 1;
        *ext_k0 = (*ext_k0 * ext_km + ext_ka) & 0x7FFF;
        sc = ADX_SCALE(p + ADX_BLKLEN);
        if (sc & 0x8000) {
            return i * 2;
        }
        scale_r = ((sc ^ *ext_k0) & 0x1FFF) + 1;
        *ext_k0 = (*ext_k0 * ext_km + ext_ka) & 0x7FFF;
        p += 2;
        for (j = 0; j < 32; j += 2) {
            n_l = p[0];
            n_r = p[ADX_BLKLEN];
            p++;
            hi_l = n_l >> 4;
            hi_r = n_r >> 4;
            smpl = (k0 * d0_l + k1 * d1_l >> 12) + hi_l * scale_l;
            ADX_CLIP(smpl);
            d1_l = d0_l;
            d0_l = smpl;
            smpl = (k0 * d0_r + k1 * d1_r >> 12) + hi_r * scale_r;
            ADX_CLIP(smpl);
            d1_r = d0_r;
            d0_r = smpl;
            *obuf_l++ = d0_l;
            *obuf_r++ = d0_r;
            n_l = AdxQtbl[n_l & 0xF];
            n_r = AdxQtbl[n_r & 0xF];
            smpl = (k0 * d0_l + k1 * d1_l >> 12) + n_l * scale_l;
            ADX_CLIP(smpl);
            d1_l = d0_l;
            d0_l = smpl;
            smpl = (k0 * d0_r + k1 * d1_r >> 12) + n_r * scale_r;
            ADX_CLIP(smpl);
            d1_r = d0_r;
            d0_r = smpl;
            *obuf_l++ = d0_l;
            *obuf_r++ = d0_r;
        }
        p += ADX_BLKLEN;
    }
    dly_l[0] = d0_l;
    dly_l[1] = d1_l;
    dly_r[0] = d0_r;
    dly_r[1] = d1_r;
    return nblk;
}

/* Stereo either kept or mixed to mono, as ADX_SetDecodeSteAsMonoSw says */
Sint32 ADX_DecodeSte4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r, Sint16 *dly_r,
                      Sint16 k0, Sint16 k1, Sint16 *ext_k0, Sint16 ext_km, Sint16 ext_ka)
{
    if (adx_decode_output_mono_flag == 0) {
        return ADX_DecodeSte4AsSte(ibuf, nblk, obuf_l, dly_l, obuf_r, dly_r, k0, k1, ext_k0, ext_km, ext_ka);
    }
    return ADX_DecodeSte4AsMono(ibuf, nblk, obuf_l, dly_l, obuf_r, dly_r, k0, k1, ext_k0, ext_km, ext_ka);
}
