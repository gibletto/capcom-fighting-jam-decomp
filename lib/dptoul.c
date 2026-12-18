/* gcc's fp-bit.c, float_to_usi for doubles: a double as an unsigned int, toward 0 and clamped. */
#include "fp-bit.h"

unsigned int dptoul(double arg_a)
{
    fp_number_type a;
    FLO_union_type au;

    au.value = arg_a;
    unpack_d(&au, &a);

    if (iszero(&a)) {
        return 0;
    }
    if (isnan(&a)) {
        return 0;
    }
    /* negative */
    if (a.sign) {
        return 0;
    }
    if (isinf(&a)) {
        return MAX_USI_INT;
    }
    /* a number, but under 1 */
    if (a.normal_exp < 0) {
        return 0;
    }
    if (a.normal_exp > 31) {
        return MAX_USI_INT;
    } else if (a.normal_exp > (FRACBITS + NGARDS)) {
        return a.fraction.ll << (a.normal_exp - (FRACBITS + NGARDS));
    } else {
        return a.fraction.ll >> ((FRACBITS + NGARDS) - a.normal_exp);
    }
}
