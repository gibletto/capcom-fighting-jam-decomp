/* newlib's findfp.c: stdio's three standard FILEs, and free FILEs found or allocated for fopen. */
#include "string.h"
#include "malloc.h"
#include "local.h"
#include "errno.h"

#define NDYNAMIC 4 /* FILEs added at a time */

static void std(FILE *ptr, int flags, int file, struct _reent *data)
{
    ptr->_p = 0;
    ptr->_r = 0;
    ptr->_w = 0;
    ptr->_flags = flags;
    ptr->_file = file;
    ptr->_bf._base = 0;
    ptr->_bf._size = 0;
    ptr->_lbfsize = 0;
    ptr->_cookie = ptr;
    ptr->_read = __sread;
    ptr->_write = __swrite;
    ptr->_seek = __sseek;
    ptr->_close = __sclose;
    ptr->_data = data;
}

struct _glue *__sfmoreglue(struct _reent *d, int n)
{
    struct _glue *g;
    FILE *p;

    g = (struct _glue *)_malloc_r(d, sizeof(*g) + n * sizeof(FILE));
    if (g == 0) {
        return 0;
    }
    p = (FILE *)(g + 1);
    g->_next = 0;
    g->_niobs = n;
    g->_iobs = p;
    memset(p, 0, n * sizeof(FILE));
    return g;
}

/* a free FILE for fopen and the like */
FILE *__sfp(struct _reent *d)
{
    FILE *fp;
    int n;
    struct _glue *g;

    if (!d->__sdidinit) {
        __sinit(d);
    }
    for (g = &d->__sglue;; g = g->_next) {
        for (fp = g->_iobs, n = g->_niobs; --n >= 0; fp++) {
            if (fp->_flags == 0) {
                goto found;
            }
        }
        if (g->_next == 0 && (g->_next = __sfmoreglue(d, NDYNAMIC)) == 0) {
            break;
        }
    }
    d->_errno = ENOMEM;
    return 0;

found:
    fp->_flags = 1;     /* taken; the caller sets the real flags */
    fp->_p = 0;         /* no current pointer */
    fp->_w = 0;         /* nothing to read or write */
    fp->_r = 0;
    fp->_bf._base = 0;  /* no buffer */
    fp->_bf._size = 0;
    fp->_lbfsize = 0;   /* not line buffered */
    fp->_file = -1;     /* no file */
    fp->_ub._base = 0;  /* no ungetc buffer */
    fp->_ub._size = 0;
    fp->_lb._base = 0;  /* no line buffer */
    fp->_lb._size = 0;
    fp->_data = d;
    return fp;
}

/* what exit calls through __cleanup, set whenever a file is opened or buffered: output flushed */
void _cleanup_r(struct _reent *ptr)
{
    _fwalk(ptr, fflush);
}

void _cleanup(void)
{
    _cleanup_r(_REENT);
}

/* stdio set up: stdin, stdout line buffered, stderr unbuffered */
void __sinit(struct _reent *s)
{
    s->__cleanup = _cleanup_r; /* conservative */
    s->__sdidinit = 1;
    std(s->__sf + 0, __SRD, 0, s);
    std(s->__sf + 1, __SWR | __SLBF, 1, s);
    std(s->__sf + 2, __SWR | __SNBF, 2, s);
    s->__sglue._next = 0;
    s->__sglue._niobs = 3;
    s->__sglue._iobs = &s->__sf[0];
}
