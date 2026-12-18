/* newlib's fread: count objects of size bytes read from fp; fewer at end of file or on an error. */
#include "string.h"
#include "local.h"

unsigned int fread(void *buf, unsigned int size, unsigned int count, FILE *fp)
{
    unsigned int resid;
    char *p;
    int r;
    unsigned int total;

    if ((resid = count * size) == 0) {
        return 0;
    }
    if (fp->_r < 0) {
        fp->_r = 0;
    }
    total = resid;
    p = buf;

    while (resid > (r = fp->_r)) {
        memcpy(p, fp->_p, r);
        fp->_p += r;
        /* __srefill sets fp->_r */
        p += r;
        resid -= r;
        if (__srefill(fp)) {
            return (total - resid) / size; /* no more input: what was read */
        }
    }
    memcpy(p, fp->_p, resid);
    fp->_r -= resid;
    fp->_p += resid;
    return count;
}
