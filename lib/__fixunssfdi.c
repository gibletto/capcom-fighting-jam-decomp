/* libgcc2.c's __fixunssfdi: a float as an unsigned long, through a double (0 for a negative one). */
#include "libgcc2.h"

#define WORD_SIZE 32
#define HIGH_WORD_COEFF (((unsigned long)1) << WORD_SIZE)

long __fixunssfdi(float original_a)
{
    double a = original_a; /* a double loses none of its bits */
    double b;
    unsigned long v;

    if (a < 0) {
        return 0;
    }

    /* the high word, as a double, then as an int shifted into place */
    b = (a / HIGH_WORD_COEFF);
    v = (unsigned int)b;
    v <<= WORD_SIZE;
    /* what is left is the low word: added in, or taken off if it comes out negative (a has more bits than an
       int) */
    a -= (double)v;
    if (a < 0) {
        v -= (unsigned int)(-a);
    } else {
        v += (unsigned int)a;
    }
    return v;
}
