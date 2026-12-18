/* newlib's __errno: where errno is, in the running thread's state. */
#include "reent.h"

int *__errno(void)
{
    return &_REENT->_errno;
}
