/* newlib's libm, s_infconst.c: positive infinity as a double. */
#include "fdlibm.h"

const union __dmath __infinity[1] = {{{0, 0x7FF00000}}};
