/* gcc's fp-bit.c, divide for doubles: the fractions divided a bit at a time, truncated. */
#include "fp-bit.h"

static inline fp_number_type *_fpdiv_parts(fp_number_type *a, fp_number_type *b)
{
    fractype bit;
    fractype numerator;
    fractype denominator;
    fractype quotient;

    if (isnan(a)) {
        return a;
    }
    if (isnan(b)) {
        return b;
    }

    a->sign = a->sign ^ b->sign;

    if (isinf(a) || iszero(a)) {
        if (a->class == b->class) {
            return nan();
        }
        return a;
    }

    if (isinf(b)) {
        a->fraction.ll = 0;
        a->normal_exp = 0;
        return a;
    }
    if (iszero(b)) {
        a->class = CLASS_INFINITY;
        return a;
    }

    /* the quotient (numerator / denominator) * 2^(numerator's exponent - denominator's) */
    {
        a->normal_exp = a->normal_exp - b->normal_exp;
        numerator = a->fraction.ll;
        denominator = b->fraction.ll;

        if (numerator < denominator) {
            /* the fraction less than 1.0 */
            numerator *= 2;
            a->normal_exp--;
        }
        bit = IMPLICIT_1;
        quotient = 0;
        while (bit) {
            if (numerator >= denominator) {
                quotient |= bit;
                numerator -= denominator;
            }
            bit >>= 1;
            numerator *= 2;
        }

        /* truncated: no rounding */
        a->fraction.ll = quotient;
        return (a);
    }
}

double dpdiv(double arg_a, double arg_b)
{
    fp_number_type a;
    fp_number_type b;
    fp_number_type *res;
    FLO_union_type au, bu;

    au.value = arg_a;
    bu.value = arg_b;

    unpack_d(&au, &a);
    unpack_d(&bu, &b);

    res = _fpdiv_parts(&a, &b);

    return pack_d(res);
}
