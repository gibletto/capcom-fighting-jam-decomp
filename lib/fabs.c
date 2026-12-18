/* newlib's fabs: the magnitude of a double, its sign bit cleared. */
#include "fdlibm.h"

double fabs(double x)
{
    unsigned int high;

    GET_HIGH_WORD(high, x);
    SET_HIGH_WORD(x, high & 0x7fffffff);
    return x;
}
