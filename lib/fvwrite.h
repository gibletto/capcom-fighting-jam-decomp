/* newlib's fvwrite.h: the I/O vectors __sfvwrite writes out. */
#ifndef FVWRITE_H
#define FVWRITE_H

#include "local.h"

struct __siov {
    const void *iov_base;
    unsigned int iov_len;
};
struct __suio {
    struct __siov *uio_iov;
    int uio_iovcnt;
    int uio_resid;
};

int __sfvwrite(FILE *fp, struct __suio *uio);

#endif
