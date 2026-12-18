/* gcc's fp-bit.c, pack_d for floats: an unpacked number as a float, truncated. */
#define FLOAT
#include "fp-bit.h"

FLO_type pack_d(fp_number_type *src)
{
    FLO_union_type dst;
    fractype fraction = src->fraction.ll;
    int sign = src->sign;
    int exp = 0;

    if (iszero(src)) {
        exp = 0;
        fraction = 0;
    } else if (fraction == 0) {
        exp = 0;
    } else {
        if (src->normal_exp < NORMAL_EXPMIN) {
            /* no denormals: 0 */
            exp = 0;
            fraction = 0;
        } else if (src->normal_exp > EXPBIAS + 1) {
            exp = EXPMAX;
            fraction = 0;
        } else {
            /* an exponent of 255 is a number, unless its fraction has overflowed */
            if (src->normal_exp == EXPBIAS + 1 && fraction >= IMPLICIT_2) {
                exp = EXPMAX;
                fraction = 0;
            } else {
                exp = src->normal_exp + EXPBIAS;
                /* truncated, not rounded */
                fraction >>= NGARDS;
            }
        }
    }

    dst.bits.fraction = fraction;
    dst.bits.exp = exp;
    dst.bits.sign = sign;
    return dst.value;
}
