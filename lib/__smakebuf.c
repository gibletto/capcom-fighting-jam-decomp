/* newlib's makebuf.c: a FILE's buffer, malloc'd, or its one-byte _nbuf if that fails or it is unbuffered. */
#include "malloc.h"
#include "stat.h"
#include "unistd.h"
#include "local.h"

void __smakebuf(FILE *fp)
{
    unsigned int size, couldbetty;
    void *p;
    struct stat st;

    if (fp->_flags & __SNBF) {
        fp->_bf._base = fp->_p = fp->_nbuf;
        fp->_bf._size = 1;
        return;
    }
    if (fp->_file < 0 || _fstat_r(fp->_data, fp->_file, &st) < 0) {
        couldbetty = 0;
        size = BUFSIZ;
        fp->_flags |= __SNPT; /* no fseek optimisation */
    } else {
        couldbetty = (st.st_mode & S_IFMT) == S_IFCHR;
        size = BUFSIZ;
        /* fseek optimised only on a regular file (the test of __sseek is paranoia) */
        if ((st.st_mode & S_IFMT) == S_IFREG && fp->_seek == __sseek) {
            fp->_flags |= __SOPT;
            fp->_blksize = 1024;
        } else {
            fp->_flags |= __SNPT;
        }
    }
    if ((p = _malloc_r(fp->_data, size)) == 0) {
        fp->_flags |= __SNBF;
        fp->_bf._base = fp->_p = fp->_nbuf;
        fp->_bf._size = 1;
    } else {
        fp->_data->__cleanup = _cleanup_r;
        fp->_flags |= __SMBF;
        fp->_bf._base = fp->_p = (unsigned char *)p;
        fp->_bf._size = size;
        if (couldbetty && isatty(fp->_file)) {
            fp->_flags |= __SLBF;
        }
    }
}
