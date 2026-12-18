/* newlib's atol: a string's long, in decimal. */
#include "stdlib.h"

long atol(const char *s)
{
    return strtol(s, 0, 10);
}
