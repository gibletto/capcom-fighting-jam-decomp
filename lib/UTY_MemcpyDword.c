/* CRI UTY: copying 32-bit words */
#include "cri_uty.h"

/* four words read, then written */
#define UTY_COPY4(d, s, i) \
    w0 = *(s)++;           \
    w1 = *(s)++;           \
    w2 = *(s)++;           \
    w3 = *(s)++;           \
    (d)[(i) + 0] = w0;     \
    (d)[(i) + 1] = w1;     \
    (d)[(i) + 2] = w2;     \
    (d)[(i) + 3] = w3

/* sixteen words a pass after the odd ones */
void UTY_MemcpyDword(void *dst, const void *src, Uint32 nword)
{
    Uint32 *d;
    const Uint32 *s;
    Uint32 w0;
    Uint32 w1;
    Uint32 w2;
    Uint32 w3;
    Uint32 n;

    d = dst;
    s = src;
    for (n = nword & 15; n != 0; n--) {
        *d++ = *s++;
    }
    for (nword >>= 4; nword != 0; nword--) {
        UTY_COPY4(d, s, 0);
        UTY_COPY4(d, s, 4);
        UTY_COPY4(d, s, 8);
        UTY_COPY4(d, s, 12);
        d += 16;
    }
}
