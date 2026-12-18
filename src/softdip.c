/* Soft DIP switches: none are read in this build. */
#include "softdip.h"

char SD[56];

void softdip_init(void)
{
    int i;

    /* through unsigned char *, or the compiler counts the loop down */
    for (i = 0; i < 56; i++) {
        ((unsigned char *)SD)[i] = 0;
    }
}

char _isdip(int sw, int bit)
{
    return 0;
}
