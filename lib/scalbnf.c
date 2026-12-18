/* newlib's scalbnf: x times 2 to the n, by moving its exponent. */
#include "fdlibm.h"

#define OVERFLOW_INT 50000

static const float
    two25 = 3.355443200e+07,   /* 0x4c000000 */
    twom25 = 2.9802322388e-08, /* 0x33000000 */
    huge = 1.0e+30,
    tiny = 1.0e-30;

float scalbnf(float x, int n)
{
    int k, ix;
    unsigned int hx;

    GET_FLOAT_WORD(ix, x);
    hx = ix & 0x7fffffff;
    k = hx >> 23; /* the exponent */
    if (FLT_UWORD_IS_ZERO(hx)) {
        return x;
    }
    if (!FLT_UWORD_IS_FINITE(hx)) {
        return x + x; /* NaN or Inf */
    }
    if (FLT_UWORD_IS_SUBNORMAL(hx)) {
        x *= two25;
        GET_FLOAT_WORD(ix, x);
        k = ((ix & 0x7f800000) >> 23) - 25;
        if (n < -50000) {
            return tiny * x; /* underflow */
        }
    }
    k = k + n;
    if (k > FLT_LARGEST_EXP) {
        return huge * copysignf(huge, x); /* overflow */
    }
    if (k > 0) { /* normal */
        SET_FLOAT_WORD(x, (ix & 0x807fffff) | (k << 23));
        return x;
    }
    if (k < FLT_SMALLEST_EXP) {
        if (n > OVERFLOW_INT) { /* n + k overflowed */
            return huge * copysignf(huge, x); /* overflow */
        } else {
            return tiny * copysignf(tiny, x); /* underflow */
        }
    }
    k += 25; /* subnormal */
    SET_FLOAT_WORD(x, (ix & 0x807fffff) | (k << 23));
    return x * twom25;
}
