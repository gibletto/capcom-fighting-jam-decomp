/* newlib's sqrtf wrapper, built for IEEE behaviour only: no matherr or errno. */
#include "fdlibm.h"

float sqrtf(float x)
{
    return __ieee754_sqrtf(x);
}
