/* newlib's refill.c: a FILE's read buffer filled again. */
#include "malloc.h"
#include "local.h"

/* a line-buffered output FILE flushed */
static int lflush(FILE *fp)
{
    if ((fp->_flags & (__SLBF | __SWR)) == (__SLBF | __SWR)) {
        return fflush(fp);
    }
    return 0;
}

/* EOF at end of file or on an error, else 0 */
int __srefill(FILE *fp)
{
    CHECK_INIT(fp);

    fp->_r = 0; /* largely a convenience for callers */

    /* SysV does not make this test */
    if (fp->_flags & __SEOF) {
        return EOF;
    }

    /* not reading: then it had better be open for reading and writing */
    if ((fp->_flags & __SRD) == 0) {
        if ((fp->_flags & __SRW) == 0) {
            return EOF;
        }
        /* switch to reading */
        if (fp->_flags & __SWR) {
            if (fflush(fp)) {
                return EOF;
            }
            fp->_flags &= ~__SWR;
            fp->_w = 0;
            fp->_lbfsize = 0;
        }
        fp->_flags |= __SRD;
    } else {
        /* reading: from ungetc's buffer, if there is one; drop it for the buffer underneath, and return if
           that has anything left */
        if (HASUB(fp)) {
            FREEUB(fp);
            if ((fp->_r = fp->_ur) != 0) {
                fp->_p = fp->_up;
                return 0;
            }
        }
    }

    if (fp->_bf._base == 0) {
        __smakebuf(fp);
    }

    /* line-buffered output flushed before reading a line-buffered or unbuffered file, as ANSI C says */
    if (fp->_flags & (__SLBF | __SNBF)) {
        _fwalk(fp->_data, lflush);
    }
    fp->_p = fp->_bf._base;
    fp->_r = (*fp->_read)(fp->_cookie, (char *)fp->_p, fp->_bf._size);
    fp->_flags &= ~__SMOD; /* the buffer is as read again */
    if (fp->_r <= 0) {
        if (fp->_r == 0) {
            fp->_flags |= __SEOF;
        } else {
            fp->_r = 0;
            fp->_flags |= __SERR;
        }
        return EOF;
    }
    return 0;
}
