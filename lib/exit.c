/* newlib's exit: the atexit functions, last registered first, then stdio's cleanup, then _exit. */
#include "stdlib.h"
#include "reent.h"
#include "unistd.h"

void exit(int code)
{
    struct _atexit *p;
    int n;

    for (p = _REENT->_atexit; p; p = p->_next) {
        for (n = p->_ind; --n >= 0;) {
            (*p->_fns[n])();
        }
    }
    if (_REENT->__cleanup) {
        (*_REENT->__cleanup)(_REENT);
    }
    _exit(code);
}
