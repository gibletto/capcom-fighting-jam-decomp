/* gcc's fp-bit.c, df_to_sf: a double as a float. */
#include "fp-bit.h"

float dptofp(double arg_a)
{
    fp_number_type in;
    unsigned int sffrac;
    FLO_union_type au;

    au.value = arg_a;
    unpack_d(&au, &in);

    sffrac = in.fraction.ll >> F_D_BITOFF;

    /* the lowest guard bit set if any bits dropped were */
    if ((in.fraction.ll & (((unsigned int)1 << F_D_BITOFF) - 1)) != 0) {
        sffrac |= 1;
    }

    return __make_fp(in.class, in.sign, in.normal_exp, sffrac);
}
