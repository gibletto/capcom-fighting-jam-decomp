/* newlib's malloc.h: the reentrant allocator and the lock around its pool. */
#ifndef MALLOC_H
#define MALLOC_H

#include "reent.h"

void *_malloc_r(struct _reent *r, unsigned int nbytes);
void _free_r(struct _reent *r, void *aptr);
void *_calloc_r(struct _reent *r, unsigned int n, unsigned int elem);
void *_realloc_r(struct _reent *r, void *oldmem, unsigned int bytes);
int _malloc_trim_r(struct _reent *r, unsigned int pad);
void __malloc_lock(struct _reent *r);
void __malloc_unlock(struct _reent *r);

#endif
