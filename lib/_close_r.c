/* newlib's _close_r: close for a thread, setting the thread's errno from the system's on failure. */
#include "reent.h"
#include "unistd.h"

int _close_r(struct _reent *ptr, int fd)
{
    int ret;

    errno = 0;
    if ((ret = close(fd)) == -1 && errno != 0) {
        ptr->_errno = errno;
    }
    return ret;
}
