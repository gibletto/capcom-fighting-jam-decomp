/* newlib's mallocr.c, free: a chunk merged with its free neighbours into its bin, or into top; and malloc_trim,
   top's unused pages given back to sbrk. */
#include "mallocr.h"

void _free_r(struct _reent *reent_ptr, void *mem)
{
    mchunkptr p;            /* mem's chunk */
    INTERNAL_SIZE_T hd;     /* its head */
    INTERNAL_SIZE_T sz;     /* its size */
    int idx;                /* its bin index */
    mchunkptr next;         /* the next chunk */
    INTERNAL_SIZE_T nextsz; /* its size */
    INTERNAL_SIZE_T prevsz; /* the previous chunk's size */
    mchunkptr bck;          /* for linking */
    mchunkptr fwd;
    int islr;               /* merged with the last remainder */

    if (mem == 0) { /* free(0) does nothing */
        return;
    }

    MALLOC_LOCK;

    p = mem2chunk(mem);
    hd = p->size;

    sz = hd & ~PREV_INUSE;
    next = chunk_at_offset(p, sz);
    nextsz = chunksize(next);

    if (next == top) { /* merged into top */
        sz += nextsz;

        if (!(hd & PREV_INUSE)) { /* and the chunk before */
            prevsz = p->prev_size;
            p = chunk_at_offset(p, -prevsz);
            sz += prevsz;
            unlink(p, bck, fwd);
        }

        set_head(p, sz | PREV_INUSE);
        top = p;
        if ((unsigned long)(sz) >= (unsigned long)__malloc_trim_threshold) {
            _malloc_trim_r(reent_ptr, __malloc_top_pad);
        }
        MALLOC_UNLOCK;
        return;
    }

    set_head(next, nextsz); /* its in-use bit cleared */

    islr = 0;

    if (!(hd & PREV_INUSE)) { /* merged with the chunk before */
        prevsz = p->prev_size;
        p = chunk_at_offset(p, -prevsz);
        sz += prevsz;

        if (p->fd == last_remainder) { /* kept as the last remainder */
            islr = 1;
        } else {
            unlink(p, bck, fwd);
        }
    }

    if (!(inuse_bit_at_offset(next, nextsz))) { /* and the chunk after */
        sz += nextsz;

        if (!islr && next->fd == last_remainder) { /* the last remainder, again */
            islr = 1;
            link_last_remainder(p);
        } else {
            unlink(next, bck, fwd);
        }
    }

    set_head(p, sz | PREV_INUSE);
    set_foot(p, sz);
    if (!islr) {
        frontlink(p, sz, idx, bck, fwd);
    }

    MALLOC_UNLOCK;
}

/* Memory at the top of the pool given back to the system, all but pad bytes (and a page at most, for the pool's
   own needs). 1 if any was. */
int _malloc_trim_r(struct _reent *reent_ptr, unsigned int pad)
{
    long top_size;     /* the space at the top */
    long extra;        /* what to give back */
    char *current_brk; /* sbrk(0) before */
    char *new_brk;     /* what the negative sbrk returned */

    unsigned long pagesz = malloc_getpagesize;

    MALLOC_LOCK;

    top_size = chunksize(top);
    extra = ((top_size - pad - MINSIZE + (pagesz - 1)) / pagesz - 1) * pagesz;

    if (extra < (long)pagesz) { /* not enough to give back */
        MALLOC_UNLOCK;
        return 0;
    } else {
        /* no one else has called sbrk */
        current_brk = (char *)(MORECORE(0));
        if (current_brk != (char *)(top) + top_size) {
            MALLOC_UNLOCK;
            return 0; /* the memory isn't ours */
        } else {
            new_brk = (char *)(MORECORE(-extra));

            if (new_brk == (char *)(MORECORE_FAILURE)) { /* sbrk failed */
                /* what is there now */
                current_brk = (char *)(MORECORE(0));
                top_size = current_brk - (char *)top;
                if (top_size >= (long)MINSIZE) { /* if not, the pool is lost */
                    sbrked_mem = current_brk - __malloc_sbrk_base;
                    set_head(top, top_size | PREV_INUSE);
                }
                MALLOC_UNLOCK;
                return 0;
            } else {
                /* top made smaller */
                set_head(top, (top_size - extra) | PREV_INUSE);
                sbrked_mem -= extra;
                MALLOC_UNLOCK;
                return 1;
            }
        }
    }
}
