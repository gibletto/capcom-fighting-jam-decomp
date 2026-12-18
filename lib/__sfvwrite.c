/* newlib's fvwrite.c: the regions of an I/O vector written to a FILE, under each of its three kinds of
   buffering. 0, or EOF on an error. */
#include "string.h"
#include "fvwrite.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define COPY(n) (void)memmove((void *)fp->_p, (void *)p, (unsigned int)(n))

/* the next region that isn't empty */
#define GETIOV(extra_work)      \
    while (len == 0) {          \
        extra_work;             \
        p = iov->iov_base;      \
        len = iov->iov_len;     \
        iov++;                  \
    }

/* written to, or set up to be */
#define cantwrite(fp) ((((fp)->_flags & __SWR) == 0 || (fp)->_bf._base == 0) && __swsetup(fp))

int __sfvwrite(FILE *fp, struct __suio *uio)
{
    unsigned int len;
    const char *p;
    struct __siov *iov;
    int w, s;
    char *nl;
    int nlknown, nldist;

    if ((len = uio->uio_resid) == 0) {
        return 0;
    }

    if (cantwrite(fp)) {
        return EOF;
    }

    iov = uio->uio_iov;
    len = 0;
    if (fp->_flags & __SNBF) {
        /* unbuffered: BUFSIZ bytes at most at a time */
        do {
            GETIOV(;);
            w = (*fp->_write)(fp->_cookie, p, MIN(len, BUFSIZ));
            if (w <= 0) {
                goto err;
            }
            p += w;
            len -= w;
        } while ((uio->uio_resid -= w) != 0);
    } else if ((fp->_flags & __SLBF) == 0) {
        /* Fully buffered: a part-full buffer filled and flushed, else a whole buffer's worth written straight
           out. A string takes what fits and claims all of it, so snprintf returns the length needed (and its
           write function goes unused). */
        do {
            GETIOV(;);
            w = fp->_w;
            if (fp->_flags & __SSTR) {
                if (len < w) {
                    w = len;
                }
                COPY(w); /* MIN(fp->_w, len) copied */
                fp->_w -= w;
                fp->_p += w;
                w = len; /* and all of it claimed */
            } else if (fp->_p > fp->_bf._base && len > w) {
                /* filled and flushed */
                COPY(w);
                fp->_p += w;
                if (fflush(fp)) {
                    goto err;
                }
            } else if (len >= (w = fp->_bf._size)) {
                /* written straight out */
                w = (*fp->_write)(fp->_cookie, p, w);
                if (w <= 0) {
                    goto err;
                }
            } else {
                /* filled, and done */
                w = len;
                COPY(w);
                fp->_w -= w;
                fp->_p += w;
            }
            p += w;
            len -= w;
        } while ((uio->uio_resid -= w) != 0);
    } else {
        /* Line buffered: as fully buffered, but only as far as the first newline (with it), or all if there is
           none. */
        nlknown = 0;
        do {
            GETIOV(nlknown = 0);
            if (!nlknown) {
                nl = memchr((void *)p, '\n', len);
                nldist = nl ? nl + 1 - p : len + 1;
                nlknown = 1;
            }
            s = MIN(len, nldist);
            w = fp->_w + fp->_bf._size;
            if (fp->_p > fp->_bf._base && s > w) {
                COPY(w);
                fp->_p += w;
                if (fflush(fp)) {
                    goto err;
                }
            } else if (s >= (w = fp->_bf._size)) {
                w = (*fp->_write)(fp->_cookie, p, w);
                if (w <= 0) {
                    goto err;
                }
            } else {
                w = s;
                COPY(w);
                fp->_w -= w;
                fp->_p += w;
            }
            if ((nldist -= w) == 0) {
                /* the newline copied: flushed, and looked for again */
                if (fflush(fp)) {
                    goto err;
                }
                nlknown = 0;
            }
            p += w;
            len -= w;
        } while ((uio->uio_resid -= w) != 0);
    }
    return 0;

err:
    fp->_flags |= __SERR;
    return EOF;
}
