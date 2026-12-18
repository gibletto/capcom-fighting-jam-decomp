/* newlib's floor: the largest whole double not above x, by clearing its fraction bits. */
#include "fdlibm.h"

static const double huge = 1.0e300;

double floor(double x)
{
    int i0, i1, j0;
    unsigned int i, j;

    EXTRACT_WORDS(i0, i1, x);
    j0 = ((i0 >> 20) & 0x7ff) - 0x3ff;
    if (j0 < 20) {
        if (j0 < 0) { /* raise inexact if x != 0 */
            if (huge + x > 0.0) { /* 0 with x's sign if |x| < 1 */
                if (i0 >= 0) {
                    i0 = i1 = 0;
                } else if (((i0 & 0x7fffffff) | i1) != 0) {
                    i0 = 0xbff00000;
                    i1 = 0;
                }
            }
        } else {
            i = 0x000fffff >> j0;
            if (((i0 & i) | i1) == 0) {
                return x; /* whole */
            }
            if (huge + x > 0.0) { /* raise inexact */
                if (i0 < 0) {
                    i0 += 0x00100000 >> j0;
                }
                i0 &= ~i;
                i1 = 0;
            }
        }
    } else if (j0 > 51) {
        if (j0 == 0x400) {
            return x + x; /* inf or NaN */
        } else {
            return x; /* whole */
        }
    } else {
        i = (unsigned int)0xffffffff >> (j0 - 20);
        if ((i1 & i) == 0) {
            return x; /* whole */
        }
        if (huge + x > 0.0) { /* raise inexact */
            if (i0 < 0) {
                if (j0 == 20) {
                    i0 += 1;
                } else {
                    j = i1 + (1 << (52 - j0));
                    if (j < i1) {
                        i0 += 1; /* a carry */
                    }
                    i1 = j;
                }
            }
            i1 &= ~i;
        }
    }
    INSERT_WORDS(x, i0, i1);
    return x;
}
