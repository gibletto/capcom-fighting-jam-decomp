/* libgcc2.c's __umoddi3: the remainder of one unsigned long divided by another. */
#include "udivmoddi4.h"

unsigned long __umoddi3(unsigned long u, unsigned long v)
{
    unsigned long w;

    (void)__udivmoddi4(u, v, &w);

    return w;
}
