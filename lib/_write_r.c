/* newlib's _write_r: write for a thread, setting the thread's errno from the system's on failure. */
#include "reent.h"
#include "unistd.h"

long _write_r(struct _reent *ptr, int fd, const void *buf, unsigned int cnt)
{
    long ret;

    errno = 0;
    if ((ret = write(fd, buf, cnt)) == -1 && errno != 0) {
        ptr->_errno = errno;
    }
    return ret;
}
