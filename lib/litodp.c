/* gcc's fp-bit.c, si_to_float for doubles: an int as a double. */
#include "fp-bit.h"

double litodp(int arg_a)
{
    fp_number_type in;

    in.class = CLASS_NUMBER;
    in.sign = arg_a < 0;
    if (!arg_a) {
        in.class = CLASS_ZERO;
    } else {
        in.normal_exp = FRACBITS + NGARDS;
        if (in.sign) {
            /* the most negative int has no positive one */
            if (arg_a == (int)0x80000000) {
                return -2147483648.0;
            }
            in.fraction.ll = (-arg_a);
        } else {
            in.fraction.ll = arg_a;
        }

        while (in.fraction.ll < (1L << (FRACBITS + NGARDS))) {
            in.fraction.ll <<= 1;
            in.normal_exp -= 1;
        }
    }
    return pack_d(&in);
}
