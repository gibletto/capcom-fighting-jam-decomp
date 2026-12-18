/* gcc's fp-bit.c, unpack_d for floats: a float's class, sign, exponent and fraction. */
#define FLOAT
#include "fp-bit.h"

void unpack_d(FLO_union_type *src, fp_number_type *dst)
{
    fractype fraction;
    int exp;
    int sign;

    fraction = src->bits.fraction;
    exp = src->bits.exp;
    sign = src->bits.sign;

    dst->sign = sign;
    if (exp == 0) {
        /* no denormals: 0 */
        dst->class = CLASS_ZERO;
    } else {
        /* every other exponent is a number */
        dst->normal_exp = exp - EXPBIAS;
        dst->class = CLASS_NUMBER;
        dst->fraction.ll = (fraction << NGARDS) | IMPLICIT_1;
    }
}
