/* newlib's mallocr.c, calloc: malloc, then the whole chunk cleared. */
#include "mallocr.h"

void *_calloc_r(struct _reent *reent_ptr, unsigned int n, unsigned int elem_size)
{
    mchunkptr p;
    INTERNAL_SIZE_T csz;
    INTERNAL_SIZE_T sz = n * elem_size;
    void *mem;

    mem = _malloc_r(reent_ptr, sz);
    if (mem == 0) {
        return 0;
    } else {
        p = mem2chunk(mem);
        csz = chunksize(p);
        MALLOC_ZERO(mem, csz - SIZE_SZ);
        return mem;
    }
}
