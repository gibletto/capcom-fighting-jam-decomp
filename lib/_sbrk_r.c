/* newlib's _sbrk_r: sbrk for a thread, setting the thread's errno from the system's on failure. */
#include "reent.h"
#include "unistd.h"

void *_sbrk_r(struct _reent *ptr, unsigned int incr)
{
    char *ret;

    errno = 0;
    if ((ret = (char *)sbrk(incr)) == (void *)-1 && errno != 0) {
        ptr->_errno = errno;
    }
    return ret;
}
