/* newlib's floorf: the largest whole float not above x, by clearing its fraction bits. */
#include "fdlibm.h"

static const float huge = 1.0e30;

float floorf(float x)
{
    int i0, j0;
    unsigned int i, ix;

    GET_FLOAT_WORD(i0, x);
    ix = i0 & 0x7fffffff;
    j0 = (ix >> 23) - 0x7f;
    if (j0 < 23) {
        if (j0 < 0) { /* raise inexact if x != 0 */
            if (huge + x > (float)0.0) { /* 0 with x's sign if |x| < 1 */
                if (i0 >= 0) {
                    i0 = 0;
                } else if (!FLT_UWORD_IS_ZERO(ix)) {
                    i0 = 0xbf800000;
                }
            }
        } else {
            i = 0x007fffff >> j0;
            if ((i0 & i) == 0) {
                return x; /* whole */
            }
            if (huge + x > (float)0.0) { /* raise inexact */
                if (i0 < 0) {
                    i0 += 0x00800000 >> j0;
                }
                i0 &= ~i;
            }
        }
    } else {
        if (!FLT_UWORD_IS_FINITE(ix)) {
            return x + x; /* inf or NaN */
        } else {
            return x; /* whole */
        }
    }
    SET_FLOAT_WORD(x, i0);
    return x;
}
