/* newlib's mallocr.c, realloc: a chunk grown in place into the free chunks either side or top where it can, else
   moved; then any room left over freed. */
#include "mallocr.h"

void *_realloc_r(struct _reent *reent_ptr, void *oldmem, unsigned int bytes)
{
    INTERNAL_SIZE_T nb;             /* the padded request */

    mchunkptr oldp;                 /* oldmem's chunk */
    INTERNAL_SIZE_T oldsize;        /* its size */

    mchunkptr newp;                 /* the chunk returned */
    INTERNAL_SIZE_T newsize;        /* its size */
    void *newmem;                   /* its memory */

    mchunkptr next;                 /* the chunk after oldp */
    INTERNAL_SIZE_T nextsize;       /* its size */

    mchunkptr prev;                 /* the chunk before oldp */
    INTERNAL_SIZE_T prevsize;       /* its size */

    mchunkptr remainder;            /* the room split off newp */
    INTERNAL_SIZE_T remainder_size; /* its size */

    mchunkptr bck;                  /* for linking */
    mchunkptr fwd;

    /* realloc of 0 is malloc */
    if (oldmem == 0) {
        return _malloc_r(reent_ptr, bytes);
    }

    MALLOC_LOCK;

    newp = oldp = mem2chunk(oldmem);
    newsize = oldsize = chunksize(oldp);

    nb = request2size(bytes);

    if ((long)(oldsize) < (long)(nb)) {
        /* forward */
        next = chunk_at_offset(oldp, oldsize);
        if (next == top || !inuse(next)) {
            nextsize = chunksize(next);

            /* into top only if it leaves a remainder */
            if (next == top) {
                if ((long)(nextsize + newsize) >= (long)(nb + MINSIZE)) {
                    newsize += nextsize;
                    top = chunk_at_offset(oldp, nb);
                    set_head(top, (newsize - nb) | PREV_INUSE);
                    set_head_size(oldp, nb);
                    MALLOC_UNLOCK;
                    return chunk2mem(oldp);
                }
            }

            /* into the next chunk */
            else if (((long)(nextsize + newsize) >= (long)(nb))) {
                unlink(next, bck, fwd);
                newsize += nextsize;
                goto split;
            }
        } else {
            next = 0;
            nextsize = 0;
        }

        /* backward */
        if (!prev_inuse(oldp)) {
            prev = prev_chunk(oldp);
            prevsize = chunksize(prev);

            /* forward and backward first, saving a merge later */
            if (next != 0) {
                /* into top */
                if (next == top) {
                    if ((long)(nextsize + prevsize + newsize) >= (long)(nb + MINSIZE)) {
                        unlink(prev, bck, fwd);
                        newp = prev;
                        newsize += prevsize + nextsize;
                        newmem = chunk2mem(newp);
                        MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
                        top = chunk_at_offset(newp, nb);
                        set_head(top, (newsize - nb) | PREV_INUSE);
                        set_head_size(newp, nb);
                        MALLOC_UNLOCK;
                        return newmem;
                    }
                }

                /* into the next chunk */
                else if (((long)(nextsize + prevsize + newsize) >= (long)(nb))) {
                    unlink(next, bck, fwd);
                    unlink(prev, bck, fwd);
                    newp = prev;
                    newsize += nextsize + prevsize;
                    newmem = chunk2mem(newp);
                    MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
                    goto split;
                }
            }

            /* backward only */
            if (prev != 0 && (long)(prevsize + newsize) >= (long)nb) {
                unlink(prev, bck, fwd);
                newp = prev;
                newsize += prevsize;
                newmem = chunk2mem(newp);
                MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
                goto split;
            }
        }

        /* a new chunk */
        newmem = _malloc_r(reent_ptr, bytes);

        if (newmem == 0) { /* no memory */
            MALLOC_UNLOCK;
            return 0;
        }

        /* no copy if it is the chunk after oldp (which only sbrk can make it) */
        if ((newp = mem2chunk(newmem)) == next_chunk(oldp)) {
            newsize += chunksize(newp);
            newp = oldp;
            goto split;
        }

        /* else copied, and the old one freed */
        MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
        _free_r(reent_ptr, oldmem);
        MALLOC_UNLOCK;
        return newmem;
    }

split: /* the room left over split off */

    remainder_size = long_sub_size_t(newsize, nb);

    if (remainder_size >= (long)MINSIZE) { /* split off, and freed */
        remainder = chunk_at_offset(newp, nb);
        set_head_size(newp, nb);
        set_head(remainder, remainder_size | PREV_INUSE);
        set_inuse_bit_at_offset(remainder, remainder_size);
        _free_r(reent_ptr, chunk2mem(remainder));
    } else {
        set_head_size(newp, newsize);
        set_inuse_bit_at_offset(newp, newsize);
    }

    MALLOC_UNLOCK;
    return chunk2mem(newp);
}
