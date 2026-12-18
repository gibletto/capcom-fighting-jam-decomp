/* newlib's malloc.c: malloc and free on _REENT's pool, which SCE's build locks around each call. */
#include "stdlib.h"
#include "malloc.h"

void *malloc(unsigned int nbytes)
{
    void *p;

    __malloc_lock(_REENT);
    p = _malloc_r(_REENT, nbytes);
    __malloc_unlock(_REENT);
    return p;
}

void free(void *aptr)
{
    __malloc_lock(_REENT);
    _free_r(_REENT, aptr);
    __malloc_unlock(_REENT);
}
