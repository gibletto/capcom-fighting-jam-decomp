/* gcc's fp-bit.c, float_to_si for doubles: a double as an int, toward 0 and clamped. */
#include "fp-bit.h"

int dptoli(double arg_a)
{
    fp_number_type a;
    int tmp;
    FLO_union_type au;

    au.value = arg_a;
    unpack_d(&au, &a);

    if (iszero(&a)) {
        return 0;
    }
    if (isnan(&a)) {
        return 0;
    }
    if (isinf(&a)) {
        return a.sign ? (-MAX_SI_INT) - 1 : MAX_SI_INT;
    }
    /* a number, but under 1 */
    if (a.normal_exp < 0) {
        return 0;
    }
    if (a.normal_exp > 30) {
        return a.sign ? (-MAX_SI_INT) - 1 : MAX_SI_INT;
    }
    tmp = a.fraction.ll >> ((FRACBITS + NGARDS) - a.normal_exp);
    return a.sign ? (-tmp) : (tmp);
}
