/* gcc's fp-bit.c, __fpcmp_parts for doubles: two unpacked numbers compared, -1, 0 or 1 as a < b, a == b or a > b,
   and 1 for a NaN. */
#include "fp-bit.h"

int __fpcmp_parts_d(fp_number_type *a, fp_number_type *b)
{
    if (isnan(a) || isnan(b)) {
        return 1; /* unordered */
    }
    if (isinf(a) && isinf(b)) {
        /* +inf > -inf, and equal signs are equal */
        return b->sign - a->sign;
    }
    /* but not both */
    if (isinf(a)) {
        return a->sign ? -1 : 1;
    }
    if (isinf(b)) {
        return b->sign ? 1 : -1;
    }
    if (iszero(a) && iszero(b)) {
        return 0;
    }
    if (iszero(a)) {
        return b->sign ? 1 : -1;
    }
    if (iszero(b)) {
        return a->sign ? -1 : 1;
    }
    /* two numbers: the signs, */
    if (a->sign != b->sign) {
        return a->sign ? -1 : 1;
    }
    /* then the exponents, */
    if (a->normal_exp > b->normal_exp) {
        return a->sign ? -1 : 1;
    }
    if (a->normal_exp < b->normal_exp) {
        return a->sign ? 1 : -1;
    }
    /* then the fractions */
    if (a->fraction.ll > b->fraction.ll) {
        return a->sign ? -1 : 1;
    }
    if (a->fraction.ll < b->fraction.ll) {
        return a->sign ? 1 : -1;
    }
    return 0;
}
