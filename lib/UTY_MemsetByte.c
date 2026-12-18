/* CRI UTY: filling memory with a byte */
#include "cri_uty.h"

/* from the end down, sixteen bytes a pass after the odd ones */
void UTY_MemsetByte(void *dst, Sint8 val, Uint32 nbyte)
{
    Sint8 *p;
    Uint32 n;

    p = (Sint8 *)dst + nbyte;
    for (n = nbyte & 15; n != 0; n--) {
        *--p = val;
    }
    for (nbyte >>= 4; nbyte != 0; nbyte--) {
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
        *--p = val;
    }
}
