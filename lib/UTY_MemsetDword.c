/* CRI UTY: filling memory with a 32-bit value */
#include "cri_uty.h"

/* from the end down, sixteen words a pass after the odd ones */
void UTY_MemsetDword(void *dst, Uint32 val, Uint32 nword)
{
    Uint32 *p;
    Uint32 n;

    p = (Uint32 *)dst + nword;
    for (n = nword & 15; n != 0; n--) {
        *--p = val;
    }
    for (nword >>= 4; nword != 0; nword--) {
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
