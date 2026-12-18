/* newlib's fflush: a FILE's buffered output written, or every FILE's for 0. */
#include "local.h"

int fflush(FILE *fp)
{
    unsigned char *p;
    int n, t;

    if (fp == 0) {
        return _fwalk(_REENT, fflush);
    }

    CHECK_INIT(fp);

    t = fp->_flags;
    if ((t & __SWR) == 0 || (p = fp->_bf._base) == 0) {
        return 0;
    }
    n = fp->_p - p; /* write this much */

    /* set first, so a longjmp or a setvbuf in the write function finds the FILE consistent */
    fp->_p = p;
    fp->_w = t & (__SLBF | __SNBF) ? 0 : fp->_bf._size;

    while (n > 0) {
        t = (*fp->_write)(fp->_cookie, (char *)p, n);
        if (t <= 0) {
            fp->_flags |= __SERR;
            return EOF;
        }
        p += t;
        n -= t;
    }
    return 0;
}
