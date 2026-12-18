/* newlib's stdio.c: the four operations a FILE on a descriptor does through the reentrant system calls. */
#include "local.h"

int __sread(void *cookie, char *buf, int n)
{
    FILE *fp = (FILE *)cookie;
    int ret;

    ret = _read_r(fp->_data, fp->_file, buf, n);
    /* a read moves the offset on */
    if (ret >= 0) {
        fp->_offset += ret;
    } else {
        fp->_flags &= ~__SOFF; /* paranoia */
    }
    return ret;
}

int __swrite(void *cookie, const char *buf, int n)
{
    FILE *fp = (FILE *)cookie;
    int w;

    if (fp->_flags & __SAPP) {
        _lseek_r(fp->_data, fp->_file, 0, 2);
    }
    fp->_flags &= ~__SOFF; /* in case O_APPEND mode is set */
    w = _write_r(fp->_data, fp->_file, buf, n);
    return w;
}

_fpos_t __sseek(void *cookie, _fpos_t offset, int whence)
{
    FILE *fp = (FILE *)cookie;
    long ret;

    ret = _lseek_r(fp->_data, fp->_file, offset, whence);
    if (ret == -1L) {
        fp->_flags &= ~__SOFF;
    } else {
        fp->_flags |= __SOFF;
        fp->_offset = ret;
    }
    return ret;
}

int __sclose(void *cookie)
{
    FILE *fp = (FILE *)cookie;

    return _close_r(fp->_data, fp->_file);
}
