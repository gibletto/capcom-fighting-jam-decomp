/* newlib's _lseek_r: lseek for a thread, setting the thread's errno from the system's on failure. */
#include "reent.h"
#include "unistd.h"

long _lseek_r(struct _reent *ptr, int fd, long pos, int whence)
{
    long ret;

    errno = 0;
    if ((ret = lseek(fd, pos, whence)) == (long)-1 && errno != 0) {
        ptr->_errno = errno;
    }
    return ret;
}
