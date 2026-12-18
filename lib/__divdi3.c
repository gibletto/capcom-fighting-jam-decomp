/* libgcc2.c's __divdi3: one long divided by another, through the unsigned division. */
#include "udivmoddi4.h"

long __divdi3(long u, long v)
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
        c = ~c, vv.ll = __negdi2(vv.ll);
    }

    w = __udivmoddi4(uu.ll, vv.ll, (unsigned long *)0);
    if (c) {
        w = __negdi2(w);
    }

    return w;
}
