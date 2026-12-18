/* libgcc2.c's __muldi3: the product of two longs. */
#include "libgcc2.h"

long __muldi3(long u, long v)
{
    DIunion w;
    DIunion uu, vv;

    uu.ll = u, vv.ll = v;

    w.ll = __umulsidi3(uu.s.low, vv.s.low);
    w.s.high += ((unsigned int)uu.s.low * (unsigned int)vv.s.high + (unsigned int)uu.s.high * (unsigned int)vv.s.low);

    return w.ll;
}
