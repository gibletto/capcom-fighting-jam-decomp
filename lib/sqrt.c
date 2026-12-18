/* newlib's sqrt wrapper, built for IEEE behaviour only: no matherr or errno. */
#include "fdlibm.h"

double sqrt(double x)
{
    return __ieee754_sqrt(x);
}
