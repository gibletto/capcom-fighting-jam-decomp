/* libgcc2.c's __moddi3: the remainder of one long divided by another, with the dividend's sign. */
#include "udivmoddi4.h"

long __moddi3(long u, long v)
{
    long c = 0;
    DIunion uu, vv;
    long w;

    uu.ll = u;
    vv.ll = v;

    if (uu.s.high < 0) {
        c = ~c, uu.ll = __negdi2(uu.ll);
    }
    if (vv.s.high < 0) {
        vv.ll = __negdi2(vv.ll);
    }

    (void)__udivmoddi4(uu.ll, vv.ll, (unsigned long *)&w);
    if (c) {
        w = __negdi2(w);
    }

    return w;
}
