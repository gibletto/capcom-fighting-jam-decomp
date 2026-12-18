/* newlib's ungetc.c: a byte pushed back onto a FILE, into a buffer of its own that grows as needed. */
#include "string.h"
#include "malloc.h"
#include "local.h"

/* ungetc's buffer made larger: from _ubuf to a malloc'd one, then doubled */
int __submore(FILE *fp)
{
    int i;
    unsigned char *p;

    if (fp->_ub._base == fp->_ubuf) {
        /* a new buffer, rather than expanding the old one */
        if ((p = (unsigned char *)_malloc_r(fp->_data, BUFSIZ)) == 0) {
            return EOF;
        }
        fp->_ub._base = p;
        fp->_ub._size = BUFSIZ;
        p += BUFSIZ - sizeof(fp->_ubuf);
        for (i = sizeof(fp->_ubuf); --i >= 0;) {
            p[i] = fp->_ubuf[i];
        }
        fp->_p = p;
        return 0;
    }
    i = fp->_ub._size;
    p = (unsigned char *)_realloc_r(fp->_data, fp->_ub._base, i << 1);
    if (p == 0) {
        return EOF;
    }
    memcpy(p + i, p, i);
    fp->_p = p + i;
    fp->_ub._base = p;
    fp->_ub._size = i << 1;
    return 0;
}

int ungetc(int c, FILE *fp)
{
    if (c == EOF) {
        return EOF;
    }

    /* stdio set up, though whatever read the byte being pushed back should have done it */
    CHECK_INIT(fp);

    /* not at end of file after an ungetc */
    fp->_flags &= ~__SEOF;

    if ((fp->_flags & __SRD) == 0) {
        /* not reading: no good unless it reads and writes; then any writing is flushed */
        if ((fp->_flags & __SRW) == 0) {
            return EOF;
        }
        if (fp->_flags & __SWR) {
            if (fflush(fp)) {
                return EOF;
            }
            fp->_flags &= ~__SWR;
            fp->_w = 0;
            fp->_lbfsize = 0;
        }
        fp->_flags |= __SRD;
    }
    c = (unsigned char)c;

    /* in the middle of ungetc'ing: carry on, growing the buffer if need be */
    if (HASUB(fp)) {
        if (fp->_r >= fp->_ub._size && __submore(fp)) {
            return EOF;
        }
        *--fp->_p = c;
        fp->_r++;
        return c;
    }

    /* back up if that gives the byte back, but never replace the original (sscanf scans const data) */
    if (fp->_bf._base != 0 && fp->_p > fp->_bf._base && fp->_p[-1] == c) {
        fp->_p--;
        fp->_r++;
        return c;
    }

    /* an ungetc buffer: _ubuf, to begin with */
    fp->_ur = fp->_r;
    fp->_up = fp->_p;
    fp->_ub._base = fp->_ubuf;
    fp->_ub._size = sizeof(fp->_ubuf);
    fp->_ubuf[sizeof(fp->_ubuf) - 1] = c;
    fp->_p = &fp->_ubuf[sizeof(fp->_ubuf) - 1];
    fp->_r = 1;
    return c;
}
