/* CRI UTY: copying bytes */
#include "cri_uty.h"

/* four bytes read, then written */
#define UTY_COPY4(d, s, i) \
    b0 = *(s)++;           \
    b1 = *(s)++;           \
    b2 = *(s)++;           \
    b3 = *(s)++;           \
    (d)[(i) + 0] = b0;     \
    (d)[(i) + 1] = b1;     \
    (d)[(i) + 2] = b2;     \
    (d)[(i) + 3] = b3

/* thirty-two bytes a pass after the odd ones */
void UTY_MemcpyByte(void *dst, const void *src, Uint32 nbyte)
{
    Sint8 *d;
    const Sint8 *s;
    Sint32 b0;
    Sint32 b1;
    Sint32 b2;
    Sint32 b3;
    Uint32 n;

    d = dst;
    s = src;
    for (n = nbyte & 31; n != 0; n--) {
        *d++ = *s++;
    }
    for (nbyte >>= 5; nbyte != 0; nbyte--) {
        UTY_COPY4(d, s, 0);
        UTY_COPY4(d, s, 4);
        UTY_COPY4(d, s, 8);
        UTY_COPY4(d, s, 12);
        d += 16;
        UTY_COPY4(d, s, 0);
        UTY_COPY4(d, s, 4);
        UTY_COPY4(d, s, 8);
        UTY_COPY4(d, s, 12);
        d += 16;
    }
}
