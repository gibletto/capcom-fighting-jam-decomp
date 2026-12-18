/* libgcc2.c's __udivdi3: one unsigned long divided by another. */
#include "udivmoddi4.h"

unsigned long __udivdi3(unsigned long n, unsigned long d)
{
    return __udivmoddi4(n, d, (unsigned long *)0);
}
