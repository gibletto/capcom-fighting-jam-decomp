/* newlib's _read_r: read for a thread, setting the thread's errno from the system's on failure. */
#include "reent.h"
#include "unistd.h"

long _read_r(struct _reent *ptr, int fd, void *buf, unsigned int cnt)
{
    long ret;

    errno = 0;
    if ((ret = read(fd, buf, cnt)) == -1 && errno != 0) {
        ptr->_errno = errno;
    }
    return ret;
}
