/* newlib's mallocr.c, malloc: the pool and its counts, sbrk'd as it grows, and malloc itself. */
#include "mallocr.h"

/* each bin's list starts empty, at itself */
#define IAV(i) bin_at(i), bin_at(i)

mbinptr __malloc_av_[NAV * 2 + 2] = {
    0, 0,
    IAV(0), IAV(1), IAV(2), IAV(3), IAV(4), IAV(5), IAV(6), IAV(7),
    IAV(8), IAV(9), IAV(10), IAV(11), IAV(12), IAV(13), IAV(14), IAV(15),
    IAV(16), IAV(17), IAV(18), IAV(19), IAV(20), IAV(21), IAV(22), IAV(23),
    IAV(24), IAV(25), IAV(26), IAV(27), IAV(28), IAV(29), IAV(30), IAV(31),
    IAV(32), IAV(33), IAV(34), IAV(35), IAV(36), IAV(37), IAV(38), IAV(39),
    IAV(40), IAV(41), IAV(42), IAV(43), IAV(44), IAV(45), IAV(46), IAV(47),
    IAV(48), IAV(49), IAV(50), IAV(51), IAV(52), IAV(53), IAV(54), IAV(55),
    IAV(56), IAV(57), IAV(58), IAV(59), IAV(60), IAV(61), IAV(62), IAV(63),
    IAV(64), IAV(65), IAV(66), IAV(67), IAV(68), IAV(69), IAV(70), IAV(71),
    IAV(72), IAV(73), IAV(74), IAV(75), IAV(76), IAV(77), IAV(78), IAV(79),
    IAV(80), IAV(81), IAV(82), IAV(83), IAV(84), IAV(85), IAV(86), IAV(87),
    IAV(88), IAV(89), IAV(90), IAV(91), IAV(92), IAV(93), IAV(94), IAV(95),
    IAV(96), IAV(97), IAV(98), IAV(99), IAV(100), IAV(101), IAV(102), IAV(103),
    IAV(104), IAV(105), IAV(106), IAV(107), IAV(108), IAV(109), IAV(110), IAV(111),
    IAV(112), IAV(113), IAV(114), IAV(115), IAV(116), IAV(117), IAV(118), IAV(119),
    IAV(120), IAV(121), IAV(122), IAV(123), IAV(124), IAV(125), IAV(126), IAV(127),
};

unsigned long __malloc_trim_threshold = DEFAULT_TRIM_THRESHOLD;
unsigned long __malloc_top_pad = DEFAULT_TOP_PAD;
char *__malloc_sbrk_base = (char *)(-1);
unsigned long __malloc_max_sbrked_mem = 0; /* the most got from sbrk */
unsigned long __malloc_max_total_mem = 0;  /* the same, mmap aside */
struct mallinfo __malloc_current_mallinfo = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

/* top made bigger with memory from sbrk */
static void malloc_extend_top(struct _reent *reent_ptr, INTERNAL_SIZE_T nb)
{
    char *brk;                      /* what sbrk returned */
    INTERNAL_SIZE_T front_misalign; /* unusable bytes at the front of it */
    INTERNAL_SIZE_T correction;     /* the second sbrk's bytes */
    char *new_brk;                  /* what the second sbrk returned */
    INTERNAL_SIZE_T top_size;       /* top's new size */
    mchunkptr old_top = top;
    INTERNAL_SIZE_T old_top_size = chunksize(old_top);
    char *old_end = (char *)(chunk_at_offset(old_top, old_top_size));

    /* the request, with top_pad and the least overhead */
    INTERNAL_SIZE_T sbrk_size = nb + __malloc_top_pad + MINSIZE;
    unsigned long pagesz = malloc_getpagesize;

    /* past the first time, rounded to keep the page boundary (the first is corrected to one below, as is
       anything another sbrk caller put between) */
    if (__malloc_sbrk_base != (char *)(-1)) {
        sbrk_size = (sbrk_size + (pagesz - 1)) & ~(pagesz - 1);
    }

    brk = (char *)(MORECORE(sbrk_size));

    /* failed, or another sbrk caller took the space after top */
    if (brk == (char *)(MORECORE_FAILURE) || (brk < old_end && old_top != initial_top)) {
        return;
    }

    sbrked_mem += sbrk_size;

    if (brk == old_end) { /* only top grows */
        top_size = sbrk_size + old_top_size;
        set_head(top, top_size | PREV_INUSE);
    } else {
        if (__malloc_sbrk_base == (char *)(-1)) { /* the first time: the base */
            __malloc_sbrk_base = brk;
        } else { /* another sbrk caller's bytes count as sbrk'd */
            sbrked_mem += brk - (char *)old_end;
        }

        /* the first chunk aligned */
        front_misalign = (POINTER_UINT)chunk2mem(brk) & MALLOC_ALIGN_MASK;
        if (front_misalign > 0) {
            correction = (MALLOC_ALIGNMENT) - front_misalign;
            brk += correction;
        } else {
            correction = 0;
        }

        /* and the next sbrk on a page boundary */
        correction += pagesz - ((POINTER_UINT)(brk + sbrk_size) & (pagesz - 1));

        new_brk = (char *)(MORECORE(correction));
        if (new_brk == (char *)(MORECORE_FAILURE)) {
            return;
        }

        sbrked_mem += correction;

        top = (mchunkptr)brk;
        top_size = new_brk - brk + correction;
        set_head(top, top_size | PREV_INUSE);

        if (old_top != initial_top) {
            /* another sbrk caller came between: two fenceposts keep the old top from merging */

            /* the caller did something very wrong if there is no room for them */
            if (old_top_size < MINSIZE) {
                set_head(top, PREV_INUSE); /* malloc returns 0 */
                return;
            }

            /* a multiple of MALLOC_ALIGNMENT still */
            old_top_size = (old_top_size - 3 * SIZE_SZ) & ~MALLOC_ALIGN_MASK;
            set_head_size(old_top, old_top_size);
            chunk_at_offset(old_top, old_top_size)->size = SIZE_SZ | PREV_INUSE;
            chunk_at_offset(old_top, old_top_size + SIZE_SZ)->size = SIZE_SZ | PREV_INUSE;
            /* the rest freed, if there is room */
            if (old_top_size >= MINSIZE) {
                _free_r(reent_ptr, chunk2mem(old_top));
            }
        }
    }

    if ((unsigned long)sbrked_mem > (unsigned long)__malloc_max_sbrked_mem) {
        __malloc_max_sbrked_mem = sbrked_mem;
    }
    if ((unsigned long)(sbrked_mem) > (unsigned long)__malloc_max_total_mem) {
        __malloc_max_total_mem = sbrked_mem;
    }
}

void *_malloc_r(struct _reent *reent_ptr, unsigned int bytes)
{
    mchunkptr victim;               /* the chunk looked at or taken */
    INTERNAL_SIZE_T victim_size;    /* its size */
    int idx;                        /* the bin index */
    mbinptr bin;                    /* its bin */
    mchunkptr remainder;            /* what a split leaves */
    long remainder_size;            /* its size */
    int remainder_index;            /* its bin index */
    unsigned long block;            /* the block bit */
    int startidx;                   /* the first bin of a block looked through */
    mchunkptr fwd;                  /* for linking */
    mchunkptr bck;
    mbinptr q;

    INTERNAL_SIZE_T nb = request2size(bytes); /* the padded size */

    MALLOC_LOCK;

    /* an exact fit in a bin */
    if (is_small_request(nb)) { /* quicker for small ones */
        idx = smallbin_index(nb);

        /* a small bin needs no search or size check */
        q = bin_at(idx);
        victim = last(q);

        if (victim != q) {
            victim_size = chunksize(victim);
            unlink(victim, bck, fwd);
            set_inuse_bit_at_offset(victim, victim_size);
            MALLOC_UNLOCK;
            return chunk2mem(victim);
        }

        idx += 2; /* the search below starts past the two bins looked at */
    } else {
        idx = bin_index(nb);
        bin = bin_at(idx);

        for (victim = last(bin); victim != bin; victim = victim->bk) {
            victim_size = chunksize(victim);
            remainder_size = long_sub_size_t(victim_size, nb);

            if (remainder_size >= (long)MINSIZE) { /* too big */
                --idx; /* searched again below, after the last remainder */
                break;
            } else if (remainder_size >= 0) { /* an exact fit */
                unlink(victim, bck, fwd);
                set_inuse_bit_at_offset(victim, victim_size);
                MALLOC_UNLOCK;
                return chunk2mem(victim);
            }
        }

        ++idx;
    }

    /* the last split's remainder */
    if ((victim = last_remainder->fd) != last_remainder) {
        victim_size = chunksize(victim);
        remainder_size = long_sub_size_t(victim_size, nb);

        if (remainder_size >= (long)MINSIZE) { /* split it again */
            remainder = chunk_at_offset(victim, nb);
            set_head(victim, nb | PREV_INUSE);
            link_last_remainder(remainder);
            set_head(remainder, remainder_size | PREV_INUSE);
            set_foot(remainder, remainder_size);
            MALLOC_UNLOCK;
            return chunk2mem(victim);
        }

        clear_last_remainder;

        if (remainder_size >= 0) { /* use it up */
            set_inuse_bit_at_offset(victim, victim_size);
            MALLOC_UNLOCK;
            return chunk2mem(victim);
        }

        /* or put it in its bin */
        frontlink(victim, victim_size, remainder_index, bck, fwd);
    }

    /* the best fit in the blocks of big enough bins that may not be empty, a block at a time */
    if ((block = idx2binblock(idx)) <= binblocks) {
        /* the first marked block */
        if ((block & binblocks) == 0) {
            /* from a block boundary */
            idx = (idx & ~(BINBLOCKWIDTH - 1)) + BINBLOCKWIDTH;
            block <<= 1;
            while ((block & binblocks) == 0) {
                idx += BINBLOCKWIDTH;
                block <<= 1;
            }
        }

        /* each block that may not be empty */
        for (;;) {
            startidx = idx; /* for a block looked through in part */
            q = bin = bin_at(idx);

            /* each bin in it */
            do {
                /* the first chunk big enough */
                for (victim = last(bin); victim != bin; victim = victim->bk) {
                    victim_size = chunksize(victim);
                    remainder_size = long_sub_size_t(victim_size, nb);

                    if (remainder_size >= (long)MINSIZE) { /* split */
                        remainder = chunk_at_offset(victim, nb);
                        set_head(victim, nb | PREV_INUSE);
                        unlink(victim, bck, fwd);
                        link_last_remainder(remainder);
                        set_head(remainder, remainder_size | PREV_INUSE);
                        set_foot(remainder, remainder_size);
                        MALLOC_UNLOCK;
                        return chunk2mem(victim);
                    } else if (remainder_size >= 0) { /* take */
                        set_inuse_bit_at_offset(victim, victim_size);
                        unlink(victim, bck, fwd);
                        MALLOC_UNLOCK;
                        return chunk2mem(victim);
                    }
                }

                bin = next_bin(bin);

                /* with 16-byte chunks every other small bin is empty */
                if (idx < MAX_SMALLBIN) {
                    bin = next_bin(bin);
                    ++idx;
                }
            } while ((++idx & (BINBLOCKWIDTH - 1)) != 0);

            /* the block's bit cleared, going back to clear a block looked through in part */
            do {
                if ((startidx & (BINBLOCKWIDTH - 1)) == 0) {
                    binblocks &= ~block;
                    break;
                }
                --startidx;
                q = prev_bin(q);
            } while (first(q) == q);

            /* the next block that may not be empty */
            if ((block <<= 1) <= binblocks && (block != 0)) {
                while ((block & binblocks) == 0) {
                    idx += BINBLOCKWIDTH;
                    block <<= 1;
                }
            } else {
                break;
            }
        }
    }

    /* top, which must keep a remainder so that it always exists */
    remainder_size = long_sub_size_t(chunksize(top), nb);
    if (chunksize(top) < nb || remainder_size < (long)MINSIZE) {
        /* made bigger */
        malloc_extend_top(reent_ptr, nb);
        remainder_size = long_sub_size_t(chunksize(top), nb);
        if (chunksize(top) < nb || remainder_size < (long)MINSIZE) {
            MALLOC_UNLOCK;
            return 0; /* no memory */
        }
    }

    victim = top;
    set_head(victim, nb | PREV_INUSE);
    top = chunk_at_offset(victim, nb);
    set_head(top, remainder_size | PREV_INUSE);
    MALLOC_UNLOCK;
    return chunk2mem(victim);
}
