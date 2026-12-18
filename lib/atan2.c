/* newlib's atan2 wrapper, built for IEEE behaviour only: no matherr or errno. */
#include "fdlibm.h"

double atan2(double y, double x)
{
    return __ieee754_atan2(y, x);
}
