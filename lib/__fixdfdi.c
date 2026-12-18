/* libgcc2.c's __fixdfdi: a double as a long. */
#include "libgcc2.h"

long __fixdfdi(double a)
{
    if (a < 0) {
        return -__fixunsdfdi(-a);
    }
    return __fixunsdfdi(a);
}
