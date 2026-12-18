/* newlib's mallocr.c (Doug Lea's malloc), what its routines share: each is built from it on its own. SCE's build
   aligns chunks to 16 bytes and has no mmap; malloc's pool and its counts are malloc_extend_top's module's. */
#ifndef MALLOCR_H
#define MALLOCR_H

#include "string.h"
#include "malloc.h"

#define INTERNAL_SIZE_T unsigned int
#define POINTER_UINT unsigned int

#define DEFAULT_TRIM_THRESHOLD (128L * 1024L) /* top space kept before free gives it back */
#define DEFAULT_TOP_PAD (0)                   /* extra space asked of sbrk */
#define malloc_getpagesize (4096)
#define MORECORE(size) _sbrk_r(reent_ptr, (size))
#define MORECORE_FAILURE -1
#define MALLOC_LOCK __malloc_lock(reent_ptr)
#define MALLOC_UNLOCK __malloc_unlock(reent_ptr)

/* a size difference as a long, negative when x < y (a long is wider than a size) */
#define long_sub_size_t(x, y) ((x < y) ? -((long)(y - x)) : (x - y))

struct malloc_chunk {
    INTERNAL_SIZE_T prev_size; /* the previous chunk's size, if it is free */
    INTERNAL_SIZE_T size;      /* in bytes, with the overhead; the low bits are flags */
    struct malloc_chunk *fd;   /* the bin's list, if free */
    struct malloc_chunk *bk;
};
typedef struct malloc_chunk *mchunkptr;

/* what mallinfo returns */
struct mallinfo {
    int arena;    /* the space got from the system */
    int ordblks;  /* the free chunks */
    int smblks;   /* unused: 0 */
    int hblks;    /* the mmapped regions */
    int hblkhd;   /* the space in them */
    int usmblks;  /* unused: 0 */
    int fsmblks;  /* unused: 0 */
    int uordblks; /* the space allocated */
    int fordblks; /* the free space */
    int keepcost; /* the top space malloc_trim could give back */
};

/* sizes and alignments */
#define SIZE_SZ (sizeof(INTERNAL_SIZE_T))
#define MALLOC_ALIGNMENT 16
#define MALLOC_ALIGN MALLOC_ALIGNMENT
#define MALLOC_ALIGN_MASK (MALLOC_ALIGNMENT - 1)
#define MINSIZE (sizeof(struct malloc_chunk))

/* between a chunk's header and the memory malloc returns */
#define chunk2mem(p) ((void *)((char *)(p) + 2 * SIZE_SZ))
#define mem2chunk(mem) ((mchunkptr)((char *)(mem) - 2 * SIZE_SZ))

/* a request padded to a chunk's size */
#define request2size(req)                                                                  \
    (((long)((req) + (SIZE_SZ + MALLOC_ALIGN_MASK)) < (long)(MINSIZE + MALLOC_ALIGN_MASK)) \
         ? ((MINSIZE + MALLOC_ALIGN_MASK) & ~(MALLOC_ALIGN_MASK))                          \
         : (((req) + (SIZE_SZ + MALLOC_ALIGN_MASK)) & ~(MALLOC_ALIGN_MASK)))

#define PREV_INUSE 0x1 /* the previous chunk is in use */
#define IS_MMAPPED 0x2 /* the chunk came from mmap */
#define SIZE_BITS (PREV_INUSE | IS_MMAPPED)

/* the chunks either side */
#define next_chunk(p) ((mchunkptr)(((char *)(p)) + ((p)->size & ~PREV_INUSE)))
#define prev_chunk(p) ((mchunkptr)(((char *)(p)) - ((p)->prev_size)))
#define chunk_at_offset(p, s) ((mchunkptr)(((char *)(p)) + (s)))

/* in-use bits: p's own is in the next chunk's size */
#define inuse(p) ((((mchunkptr)(((char *)(p)) + ((p)->size & ~PREV_INUSE)))->size) & PREV_INUSE)
#define prev_inuse(p) ((p)->size & PREV_INUSE)
#define chunk_is_mmapped(p) ((p)->size & IS_MMAPPED)
#define set_inuse(p) ((mchunkptr)(((char *)(p)) + ((p)->size & ~PREV_INUSE)))->size |= PREV_INUSE
#define clear_inuse(p) ((mchunkptr)(((char *)(p)) + ((p)->size & ~PREV_INUSE)))->size &= ~(PREV_INUSE)
#define inuse_bit_at_offset(p, s) (((mchunkptr)(((char *)(p)) + (s)))->size & PREV_INUSE)
#define set_inuse_bit_at_offset(p, s) (((mchunkptr)(((char *)(p)) + (s)))->size |= PREV_INUSE)
#define clear_inuse_bit_at_offset(p, s) (((mchunkptr)(((char *)(p)) + (s)))->size &= ~(PREV_INUSE))

/* sizes: without the flags, at the head keeping the in-use bit or not, and at the foot of a free chunk */
#define chunksize(p) ((p)->size & ~(SIZE_BITS))
#define set_head_size(p, s) ((p)->size = (((p)->size & PREV_INUSE) | (s)))
#define set_head(p, s) ((p)->size = (s))
#define set_foot(p, s) (((mchunkptr)((char *)(p) + (s)))->prev_size = (s))

/* The bins: pairs of pointers heading lists of free chunks, each pair laid out as if in a chunk. Bins under 512
   bytes hold one size each, 8 bytes apart; bigger ones are spaced about logarithmically. The first two pairs
   are top and the last remainder. */
#define NAV 128 /* bins */
typedef struct malloc_chunk *mbinptr;
extern mbinptr __malloc_av_[NAV * 2 + 2];

#define bin_at(i) ((mbinptr)((char *)&(__malloc_av_[2 * (i) + 2]) - 2 * SIZE_SZ))
#define next_bin(b) ((mbinptr)((char *)(b) + 2 * sizeof(mbinptr)))
#define prev_bin(b) ((mbinptr)((char *)(b) - 2 * sizeof(mbinptr)))

#define top (bin_at(0)->fd)            /* the topmost chunk */
#define last_remainder (bin_at(1))     /* what the last split left */
#define initial_top ((mchunkptr)(bin_at(0))) /* top's bin, of size 0, until the first sbrk */

#define first(b) ((b)->fd)
#define last(b) ((b)->bk)

#define bin_index(sz)                                                                   \
    (((((unsigned long)(sz)) >> 9) == 0)      ? (((unsigned long)(sz)) >> 3)            \
     : ((((unsigned long)(sz)) >> 9) <= 4)    ? 56 + (((unsigned long)(sz)) >> 6)       \
     : ((((unsigned long)(sz)) >> 9) <= 20)   ? 91 + (((unsigned long)(sz)) >> 9)       \
     : ((((unsigned long)(sz)) >> 9) <= 84)   ? 110 + (((unsigned long)(sz)) >> 12)     \
     : ((((unsigned long)(sz)) >> 9) <= 340)  ? 119 + (((unsigned long)(sz)) >> 15)     \
     : ((((unsigned long)(sz)) >> 9) <= 1364) ? 124 + (((unsigned long)(sz)) >> 18)     \
                                              : 126)

#define MAX_SMALLBIN_SIZE 512
#define SMALLBIN_WIDTH 8
#define SMALLBIN_WIDTH_BITS 3
#define MAX_SMALLBIN (MAX_SMALLBIN_SIZE / SMALLBIN_WIDTH) - 1
#define smallbin_index(sz) (((unsigned long)(sz)) >> SMALLBIN_WIDTH_BITS)
#define is_small_request(nb) (nb < MAX_SMALLBIN_SIZE - SMALLBIN_WIDTH) /* it and the next bin are small */

/* a bit for each block of 4 bins that may not be empty */
#define BINBLOCKWIDTH 4
#define binblocks (bin_at(0)->size)
#define idx2binblock(ix) ((unsigned long)1 << (ix / BINBLOCKWIDTH))
#define mark_binblock(ii) (binblocks |= idx2binblock(ii))
#define clear_binblock(ii) (binblocks &= ~(idx2binblock(ii)))

extern unsigned long __malloc_trim_threshold;
extern unsigned long __malloc_top_pad;
extern char *__malloc_sbrk_base;          /* the first sbrk's */
extern unsigned long __malloc_max_sbrked_mem;
extern unsigned long __malloc_max_total_mem;
extern struct mallinfo __malloc_current_mallinfo;

#define sbrked_mem (__malloc_current_mallinfo.arena) /* the space got from sbrk */

/* Linking chunks into bins, with variables only as arguments. frontlink puts p of size s in its bin, by size,
   ahead of others of its size. */
#define frontlink(P, S, IDX, BK, FD)                                \
    {                                                               \
        if (S < MAX_SMALLBIN_SIZE) {                                \
            IDX = smallbin_index(S);                                \
            mark_binblock(IDX);                                     \
            BK = bin_at(IDX);                                       \
            FD = BK->fd;                                            \
            P->bk = BK;                                             \
            P->fd = FD;                                             \
            FD->bk = BK->fd = P;                                    \
        } else {                                                    \
            IDX = bin_index(S);                                     \
            BK = bin_at(IDX);                                       \
            FD = BK->fd;                                            \
            if (FD == BK) {                                         \
                mark_binblock(IDX);                                 \
            } else {                                                \
                while (FD != BK && S < chunksize(FD)) {             \
                    FD = FD->fd;                                    \
                }                                                   \
                BK = FD->bk;                                        \
            }                                                       \
            P->bk = BK;                                             \
            P->fd = FD;                                             \
            FD->bk = BK->fd = P;                                    \
        }                                                           \
    }

#define unlink(P, BK, FD) \
    {                     \
        BK = P->bk;       \
        FD = P->fd;       \
        FD->bk = BK;      \
        BK->fd = FD;      \
    }

#define link_last_remainder(P)                                \
    {                                                         \
        last_remainder->fd = last_remainder->bk = P;          \
        P->fd = P->bk = last_remainder;                       \
    }

#define clear_last_remainder (last_remainder->fd = last_remainder->bk = last_remainder)

/* memset and memcpy, with the few words of a small chunk done inline */
#define MALLOC_ZERO(charp, nbytes)                            \
    do {                                                      \
        INTERNAL_SIZE_T mzsz = (nbytes);                      \
        if (mzsz <= 9 * sizeof(mzsz)) {                       \
            INTERNAL_SIZE_T *mz = (INTERNAL_SIZE_T *)(charp); \
            if (mzsz >= 5 * sizeof(mzsz)) {                   \
                *mz++ = 0;                                    \
                *mz++ = 0;                                    \
                if (mzsz >= 7 * sizeof(mzsz)) {               \
                    *mz++ = 0;                                \
                    *mz++ = 0;                                \
                    if (mzsz >= 9 * sizeof(mzsz)) {           \
                        *mz++ = 0;                            \
                        *mz++ = 0;                            \
                    }                                         \
                }                                             \
            }                                                 \
            *mz++ = 0;                                        \
            *mz++ = 0;                                        \
            *mz = 0;                                          \
        } else {                                              \
            memset((charp), 0, mzsz);                         \
        }                                                     \
    } while (0)

#define MALLOC_COPY(dest, src, nbytes)                                \
    do {                                                              \
        INTERNAL_SIZE_T mcsz = (nbytes);                              \
        if (mcsz <= 9 * sizeof(mcsz)) {                               \
            INTERNAL_SIZE_T *mcsrc = (INTERNAL_SIZE_T *)(src);        \
            INTERNAL_SIZE_T *mcdst = (INTERNAL_SIZE_T *)(dest);       \
            if (mcsz >= 5 * sizeof(mcsz)) {                           \
                *mcdst++ = *mcsrc++;                                  \
                *mcdst++ = *mcsrc++;                                  \
                if (mcsz >= 7 * sizeof(mcsz)) {                       \
                    *mcdst++ = *mcsrc++;                              \
                    *mcdst++ = *mcsrc++;                              \
                    if (mcsz >= 9 * sizeof(mcsz)) {                   \
                        *mcdst++ = *mcsrc++;                          \
                        *mcdst++ = *mcsrc++;                          \
                    }                                                 \
                }                                                     \
            }                                                         \
            *mcdst++ = *mcsrc++;                                      \
            *mcdst++ = *mcsrc++;                                      \
            *mcdst = *mcsrc;                                          \
        } else {                                                      \
            memcpy(dest, src, mcsz);                                  \
        }                                                             \
    } while (0)

#endif
