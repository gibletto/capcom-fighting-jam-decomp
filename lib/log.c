/* newlib's log wrapper, built for IEEE behaviour only: no matherr or errno. */
#include "fdlibm.h"

double log(double x)
{
    return __ieee754_log(x);
}
