/* newlib's isnan: whether a double is a NaN, without a branch. */
#include "fdlibm.h"

int isnan(double x)
{
    int hx, lx;

    EXTRACT_WORDS(hx, lx, x);
    hx &= 0x7fffffff;
    hx |= (unsigned int)(lx | -lx) >> 31;
    hx = 0x7ff00000 - hx;
    return (int)((unsigned int)hx >> 31);
}
