/* newlib's __kernel_cosf: cos(x + y) for |x| up to about pi/4, y the tail of x. */
#include "fdlibm.h"

static const float
    one = 1.0000000000e+00, /* 0x3f800000 */
    C1 = 4.1666667908e-02,  /* 0x3d2aaaab */
    C2 = -1.3888889225e-03, /* 0xbab60b61 */
    C3 = 2.4801587642e-05,  /* 0x37d00d01 */
    C4 = -2.7557314297e-07, /* 0xb493f27c */
    C5 = 2.0875723372e-09,  /* 0x310f74f6 */
    C6 = -1.1359647598e-11; /* 0xad47d74e */

float __kernel_cosf(float x, float y)
{
    float a, hz, z, r, qx;
    int ix;

    GET_FLOAT_WORD(ix, x);
    ix &= 0x7fffffff; /* |x| */
    if (ix < 0x32000000) { /* |x| < 2**-27 */
        if ((int)x == 0) {
            return one; /* raise inexact */
        }
    }
    z = x * x;
    r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
    if (ix < 0x3e99999a) { /* |x| < 0.3 */
        return one - ((float)0.5 * z - (z * r - x * y));
    } else {
        if (ix > 0x3f480000) { /* |x| > 0.78125 */
            qx = (float)0.28125;
        } else {
            SET_FLOAT_WORD(qx, ix - 0x01000000); /* x/4 */
        }
        hz = (float)0.5 * z - qx;
        a = one - qx;
        return a - (hz - (z * r - x * y));
    }
}
