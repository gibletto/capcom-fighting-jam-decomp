/* gcc's fp-bit.c, __make_dp: a double from its parts. */
#include "fp-bit.h"

double __make_dp(fp_class_type class, unsigned int sign, int exp, unsigned long frac)
{
    fp_number_type in;

    in.class = class;
    in.sign = sign;
    in.normal_exp = exp;
    in.fraction.ll = frac;
    return pack_d(&in);
}
