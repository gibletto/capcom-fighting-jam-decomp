/* SCE's __malloc_lock and __malloc_unlock: malloc's pool held by one thread at a time, which may take it again. */
#include "eekernel.h"
#include "malloc.h"

extern int __sce_sema_id; /* the C library's semaphore, made at startup */

int __malloc_lock_owner = -1; /* the thread holding the pool, or -1 */
static int call_count = 0;    /* how many times it has taken it */

void __malloc_lock(struct _reent *ptr)
{
    int id = GetThreadId();

    if (__malloc_lock_owner == id) {
        call_count++;
    } else {
        WaitSema(__sce_sema_id);
        __malloc_lock_owner = id;
        call_count++;
    }
}

void __malloc_unlock(struct _reent *ptr)
{
    if (--call_count == 0) {
        __malloc_lock_owner = -1;
        SignalSema(__sce_sema_id);
    }
}
