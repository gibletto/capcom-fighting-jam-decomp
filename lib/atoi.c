/* newlib's atoi: a string's int, in decimal. */
#include "stdlib.h"

int atoi(const char *s)
{
    return (int)strtol(s, 0, 10);
}
