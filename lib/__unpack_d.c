/* gcc's fp-bit.c, unpack_d for doubles: a double's class, sign, exponent and fraction. */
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
    } else if (exp == EXPMAX) {
        /* SCE's: an infinity or NaN gets the exponent 1023, and an infinity the fraction 1.0 */
        dst->normal_exp = EXPBIAS;
        if (fraction == 0) {
            dst->class = CLASS_INFINITY;
            dst->fraction.ll = IMPLICIT_1;
        } else {
            if (fraction & QUIET_NAN) {
                dst->class = CLASS_QNAN;
            } else {
                dst->class = CLASS_SNAN;
            }
            /* the NaN's own bits kept */
            dst->fraction.ll = fraction;
        }
    } else {
        dst->normal_exp = exp - EXPBIAS;
        dst->class = CLASS_NUMBER;
        dst->fraction.ll = (fraction << NGARDS) | IMPLICIT_1;
    }
}
