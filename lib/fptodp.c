/* gcc's fp-bit.c, sf_to_df: a float as a double. */
#define FLOAT
#include "fp-bit.h"

double fptodp(float arg_a)
{
    fp_number_type in;
    FLO_union_type au;

    au.value = arg_a;
    unpack_d(&au, &in);

    return __make_dp(in.class, in.sign, in.normal_exp, ((unsigned long)in.fraction.ll) << F_D_BITOFF);
}
