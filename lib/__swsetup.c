/* newlib's wsetup.c: a FILE made ready to write, with a buffer; EOF if it can't be written. */
#include "malloc.h"
#include "local.h"

int __swsetup(FILE *fp)
{
    CHECK_INIT(fp);

    /* not writing: then it had better be open for reading and writing */
    if ((fp->_flags & __SWR) == 0) {
        if ((fp->_flags & __SRW) == 0) {
            return EOF;
        }
        if (fp->_flags & __SRD) {
            /* drop any ungetc data */
            if (HASUB(fp)) {
                FREEUB(fp);
            }
            fp->_flags &= ~(__SRD | __SEOF);
            fp->_r = 0;
            fp->_p = fp->_bf._base;
        }
        fp->_flags |= __SWR;
    }

    /* a buffer if there is none, then _w */
    if (fp->_bf._base == 0) {
        __smakebuf(fp);
    }

    if (fp->_flags & __SLBF) {
        /* line buffered: _lbfsize is -_bf._size for putc, until __SWR goes off */
        fp->_w = 0;
        fp->_lbfsize = -fp->_bf._size;
    } else {
        fp->_w = fp->_flags & __SNBF ? 0 : fp->_bf._size;
    }

    return 0;
}
