/* gcc's fp-bit.c, compare for doubles: -1, 0 or 1 as a < b, a == b or a > b. */
#include "fp-bit.h"

int dpcmp(double arg_a, double arg_b)
{
    fp_number_type a;
    fp_number_type b;
    FLO_union_type au, bu;

    au.value = arg_a;
    bu.value = arg_b;

    unpack_d(&au, &a);
    unpack_d(&bu, &b);

    return __fpcmp_parts_d(&a, &b);
}
