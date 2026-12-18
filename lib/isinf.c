/* newlib's isinf: whether a double is infinite, without a branch. */
#include "fdlibm.h"

int isinf(double x)
{
    int hx, lx;

    EXTRACT_WORDS(hx, lx, x);
    hx &= 0x7fffffff;
    hx |= (unsigned int)(lx | -lx) >> 31;
    hx = 0x7ff00000 - hx;
    return 1 - (int)((unsigned int)(hx | -hx) >> 31);
}
