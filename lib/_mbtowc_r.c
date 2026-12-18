/* newlib's _mbtowc_r: one multibyte character as a wide one, built without MB_CAPABLE: the "C" locale's bytes. */
#include "reent.h"

int _mbtowc_r(struct _reent *r, int *pwc, const char *s, unsigned int n, int *state)
{
    int dummy;
    unsigned char *t = (unsigned char *)s;

    if (pwc == 0) {
        pwc = &dummy;
    }
    if (s != 0 && n == 0) {
        return -1;
    }
    if (s == 0) {
        return 0; /* not state-dependent */
    }
    *pwc = (int)*t;
    if (*t == '\0') {
        return 0;
    }
    return 1;
}
