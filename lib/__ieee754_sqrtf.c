/* newlib's __ieee754_sqrtf: a float's square root, worked out a bit at a time and correctly rounded. */
#include "fdlibm.h"

static const float one = 1.0, tiny = 1.0e-30;

float __ieee754_sqrtf(float x)
{
    float z;
    int sign = (int)0x80000000;
    unsigned int r, hx;
    int ix, s, q, m, t, i;

    GET_FLOAT_WORD(ix, x);
    hx = ix & 0x7fffffff;

    /* Inf and NaN */
    if (!FLT_UWORD_IS_FINITE(hx)) {
        return x * x + x; /* sqrt(NaN) = NaN, sqrt(+inf) = +inf, sqrt(-inf) = sNaN */
    }

    /* zero and negatives */
    if (FLT_UWORD_IS_ZERO(hx)) {
        return x; /* sqrt(+-0) = +-0 */
    }
    if (ix < 0) {
        return (x - x) / (x - x); /* sqrt(-ve) = sNaN */
    }

    /* normalise x */
    m = ix >> 23;
    if (FLT_UWORD_IS_SUBNORMAL(hx)) {
        for (i = 0; (ix & 0x00800000L) == 0; i++) {
            ix <<= 1;
        }
        m -= i - 1;
    }
    m -= 127; /* unbias the exponent */
    ix = (ix & 0x007fffffL) | 0x00800000L;
    if (m & 1) { /* odd m: double x to make it even */
        ix += ix;
    }
    m >>= 1;

    /* the root a bit at a time */
    ix += ix;
    q = s = 0;       /* the root */
    r = 0x01000000L; /* the bit moving right to left */
    while (r != 0) {
        t = s + r;
        if (t <= ix) {
            s = t + r;
            ix -= t;
            q += r;
        }
        ix += ix;
        r >>= 1;
    }

    /* a floating add finds the rounding direction */
    if (ix != 0) {
        z = one - tiny; /* raise inexact */
        if (z >= one) {
            z = one + tiny;
            if (z > one) {
                q += 2;
            } else {
                q += q & 1;
            }
        }
    }
    ix = (q >> 1) + 0x3f000000L;
    ix += m << 23;
    SET_FLOAT_WORD(z, ix);
    return z;
}
