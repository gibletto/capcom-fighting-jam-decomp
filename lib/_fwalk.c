/* newlib's _fwalk: function called on each FILE in use, the results ORed together. */
#include "local.h"

int _fwalk(struct _reent *ptr, int (*function)(FILE *))
{
    FILE *fp;
    int n, ret = 0;
    struct _glue *g;

    for (g = &ptr->__sglue; g != 0; g = g->_next) {
        for (fp = g->_iobs, n = g->_niobs; --n >= 0; fp++) {
            if (fp->_flags != 0) {
                ret |= (*function)(fp);
            }
        }
    }
    return ret;
}
