/* newlib's abs: the absolute value of an int. */
#include "stdlib.h"

int abs(int i)
{
    return i < 0 ? -i : i;
}
