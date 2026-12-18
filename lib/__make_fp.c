/* gcc's fp-bit.c, __make_fp: a float from its parts. */
#define FLOAT
#include "fp-bit.h"

float __make_fp(fp_class_type class, unsigned int sign, int exp, unsigned int frac)
{
    fp_number_type in;

    in.class = class;
    in.sign = sign;
    in.normal_exp = exp;
    in.fraction.ll = frac;
    return pack_d(&in);
}
