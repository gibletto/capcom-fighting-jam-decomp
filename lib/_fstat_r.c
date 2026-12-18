/* newlib's _fstat_r: fstat for a thread, setting the thread's errno from the system's on failure. */
#include "reent.h"
#include "unistd.h"

int _fstat_r(struct _reent *ptr, int fd, struct stat *pstat)
{
    int ret;

    errno = 0;
    if ((ret = fstat(fd, pstat)) == -1 && errno != 0) {
        ptr->_errno = errno;
    }
    return ret;
}
