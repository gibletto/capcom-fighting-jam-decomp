/* The foundation library's memory manager: blocks registered by handle in a memory area, kept in a list in address
   order, and compacted on request. The area fills upward when direction is set, downward from its end when not. */
#include "memmgr.h"
#include "prilay.h"

#define PLMEM_NONE 0xFFFF /* no block: the end of the list, or no free entry */

/* x rounded up, or down, to a multiple of align, a power of two */
#define PLMEM_ALIGN(x, align) (~((align) - 1) & ((unsigned int)(x) + (align) - 1))
#define PLMEM_ALIGN_DOWN(x, align) (~((align) - 1) & (unsigned int)(x))

static inline unsigned int plmemGetFreeBlock(MEM_MGR *memmgr);
static inline void plmemRemoveBlockList(MEM_MGR *memmgr, unsigned int han);
static void plmemAppendBlockList(MEM_MGR *memmgr, unsigned int han);

void plmemInit(MEM_MGR *memmgr, MEM_BLOCK *block, int count, void *mem_ptr, int memsize, int memalign, int direction)
{
    memmgr->cnt = count;
    memmgr->block = block;
    memmgr->memsize = memsize;
    memmgr->direction = direction;
    memmgr->memalign = memalign;
    if (direction) {
        memmgr->memptr = (unsigned char *)PLMEM_ALIGN(mem_ptr, memalign);
    } else {
        memmgr->memptr = (unsigned char *)PLMEM_ALIGN_DOWN((unsigned char *)mem_ptr + memsize, memalign);
    }
    memmgr->memnow = memmgr->memptr;
    memmgr->used_size = 0;
    memmgr->tmemsize = 0;
    memmgr->blocklist = PLMEM_NONE;
    plMemset(block, 0, count * sizeof(MEM_BLOCK));
#ifdef HOST_PORT
    memmgr->packed = PLMEM_NONE;
    memmgr->free_from = 0;
#endif
}

/* Inlined in plmemRegisterC and plmemRegisterS. */
#pragma auto_inline on
unsigned int plmemRegister(MEM_MGR *memmgr, int len)
{
    return plmemRegisterAlign(memmgr, len, memmgr->memalign);
}
#pragma auto_inline reset

/* the bytes left between the blocks and the temporary area */
static inline unsigned int plmemFreeSize(MEM_MGR *memmgr)
{
    if (memmgr->direction) {
        return memmgr->memptr + memmgr->memsize - memmgr->memnow - memmgr->tmemsize;
    }
    return memmgr->memnow - (memmgr->memptr - memmgr->memsize) - memmgr->tmemsize;
}

unsigned int plmemRegisterAlign(MEM_MGR *memmgr, int len, int align)
{
    unsigned int index;

    if (plmemFreeSize(memmgr) <= len + align) {
        return 0;
    }
    if (len == 0) {
        return 0;
    }
    index = plmemGetFreeBlock(memmgr);
    if (index == PLMEM_NONE) {
        return 0;
    }
    memmgr->block[index].id = 0;
    memmgr->block[index].len = len;
    memmgr->block[index].align = memmgr->memalign;
    if (memmgr->direction) {
        memmgr->block[index].ptr = memmgr->memnow;
        memmgr->memnow = (unsigned char *)PLMEM_ALIGN(memmgr->block[index].ptr + len, align);
    } else {
        memmgr->block[index].ptr = (unsigned char *)PLMEM_ALIGN_DOWN(memmgr->memnow - len, align);
        memmgr->memnow = memmgr->block[index].ptr;
    }
    memmgr->used_size += len;
    plmemAppendBlockList(memmgr, index);
    return index + 1;
}

/* plmemRegister, compacting the area first when there isn't room */
unsigned int plmemRegisterC(MEM_MGR *memmgr, int len)
{
    unsigned int handle;

    handle = plmemRegister(memmgr, len);
    if (handle == 0) {
        plmemCompact(memmgr);
        return plmemRegister(memmgr, len);
    }
    return handle;
}

/* plmemRegister into the first gap between the blocks that len fits */
unsigned int plmemRegisterS(MEM_MGR *memmgr, int len)
{
    unsigned int size;
    MEM_BLOCK *now_block;
    MEM_BLOCK *next_block;
    unsigned char *data_ptr;
    unsigned int index;

    size = PLMEM_ALIGN(len, memmgr->memalign);
    index = plmemGetFreeBlock(memmgr);
    if (index == PLMEM_NONE) {
        return 0;
    }
    if (memmgr->blocklist == PLMEM_NONE) {
        return plmemRegister(memmgr, len);
    }
    now_block = &memmgr->block[memmgr->blocklist];
    if (memmgr->direction) {
#ifdef HOST_PORT
        /* a host's: the walk from where the blocks stop lying end to end, which no gap before fits (but a size of 0) */
        int packed = 1;

        if (size > 0 && memmgr->packed != PLMEM_NONE) {
            now_block = &memmgr->block[memmgr->packed];
        }
#endif
        while (now_block->next != PLMEM_NONE) {
            next_block = &memmgr->block[now_block->next];
            data_ptr = (unsigned char *)PLMEM_ALIGN(now_block->ptr + now_block->len, memmgr->memalign);
#ifdef HOST_PORT
            packed = packed && next_block->ptr == data_ptr;
            if (packed && size > 0) {
                memmgr->packed = now_block->next;
            }
#endif
            if (size <= next_block->ptr - data_ptr) {
                memmgr->block[index].id = 0;
                memmgr->block[index].len = len;
                memmgr->block[index].align = memmgr->memalign;
                memmgr->block[index].ptr = data_ptr;
                memmgr->used_size += len;
                plmemAppendBlockList(memmgr, index);
                return index + 1;
            }
            now_block = next_block;
        }
        data_ptr = (unsigned char *)PLMEM_ALIGN(now_block->ptr + now_block->len, memmgr->memalign);
        if (size <= memmgr->memnow - data_ptr) {
            memmgr->block[index].id = 0;
            memmgr->block[index].len = len;
            memmgr->block[index].align = memmgr->memalign;
            memmgr->block[index].ptr = data_ptr;
            memmgr->used_size += len;
            plmemAppendBlockList(memmgr, index);
            return index + 1;
        }
    } else {
        while (now_block->next != PLMEM_NONE) {
            next_block = &memmgr->block[now_block->next];
            if (size <= now_block->ptr - (unsigned char *)PLMEM_ALIGN(next_block->ptr + next_block->len, memmgr->memalign)) {
                memmgr->block[index].id = 0;
                memmgr->block[index].len = len;
                memmgr->block[index].align = memmgr->memalign;
                memmgr->block[index].ptr = now_block->ptr - size;
                memmgr->used_size += len;
                plmemAppendBlockList(memmgr, index);
                return index + 1;
            }
            now_block = next_block;
        }
        if (size <= now_block->ptr - memmgr->memnow) {
            memmgr->block[index].id = 0;
            memmgr->block[index].len = len;
            memmgr->block[index].align = memmgr->memalign;
            memmgr->block[index].ptr = now_block->ptr - size;
            memmgr->used_size += len;
            plmemAppendBlockList(memmgr, index);
            return index + 1;
        }
    }
    return plmemRegister(memmgr, len);
}

/* whether len bytes don't fit in the free space */
static inline int plmemNoRoom(MEM_MGR *memmgr, unsigned int len)
{
    return plmemFreeSize(memmgr) < len;
}

/* len bytes at the far end of the area, held by nothing: 0 when there isn't room even after compacting */
void *plmemTemporaryUse(MEM_MGR *memmgr, int len)
{
    len = PLMEM_ALIGN(len, memmgr->memalign);
    if (plmemNoRoom(memmgr, len)) {
        plmemCompact(memmgr);
        len = PLMEM_ALIGN(len, memmgr->memalign);
        if (plmemNoRoom(memmgr, len)) {
            return 0;
        }
    }
    if (memmgr->direction) {
        return memmgr->memptr + memmgr->memsize - len;
    }
    return memmgr->memptr - memmgr->memsize;
}

void *plmemRetrieve(MEM_MGR *memmgr, unsigned int handle)
{
    int index;

    index = handle - 1;
    if (index >= memmgr->cnt || handle == 0) {
        return 0;
    }
    return memmgr->block[index].ptr;
}

int plmemRelease(MEM_MGR *memmgr, unsigned int handle)
{
    int index;

    index = handle - 1;
    if (index >= memmgr->cnt) {
        return 0;
    }
    if (memmgr->block[index].len == 0) {
        return 0;
    }
    memmgr->used_size -= memmgr->block[index].len;
#ifdef HOST_PORT
    /* (a host's: a gap where it was, so the blocks lie end to end only to the one before it; its entry unused) */
    if (memmgr->packed != PLMEM_NONE &&
        (index == memmgr->packed || (memmgr->direction ? memmgr->block[index].ptr < memmgr->block[memmgr->packed].ptr
                                                       : memmgr->block[index].ptr > memmgr->block[memmgr->packed].ptr))) {
        memmgr->packed = memmgr->block[index].prev;
    }
    if (index < memmgr->free_from) {
        memmgr->free_from = index;
    }
#endif
    memmgr->block[index].len = 0;
    memmgr->block[index].ptr = 0;
    plmemRemoveBlockList(memmgr, index);
    return 1;
}

/* The blocks moved together, in list order, from the start of the area: the end of the last one. */
void *plmemCompact(MEM_MGR *memmgr)
{
    MEM_BLOCK *now_block;
    MEM_BLOCK *next_block;
    unsigned char *data_ptr;

#ifdef HOST_PORT
    memmgr->packed = PLMEM_NONE;
#endif
    if (memmgr->blocklist == PLMEM_NONE) {
        memmgr->memnow = memmgr->memptr;
        return memmgr->memnow;
    }
    now_block = &memmgr->block[memmgr->blocklist];
    if (memmgr->direction) {
        data_ptr = (unsigned char *)PLMEM_ALIGN(memmgr->memptr, memmgr->memalign);
        if (data_ptr != now_block->ptr) {
            plMemmove(data_ptr, now_block->ptr, now_block->len);
            now_block->ptr = data_ptr;
        }
        while (now_block->next != PLMEM_NONE) {
            next_block = &memmgr->block[now_block->next];
            data_ptr = (unsigned char *)PLMEM_ALIGN(now_block->ptr + now_block->len, memmgr->memalign);
            if (data_ptr != next_block->ptr) {
                plMemmove(data_ptr, next_block->ptr, next_block->len);
                next_block->ptr = data_ptr;
            }
            now_block = next_block;
        }
        memmgr->memnow = (unsigned char *)PLMEM_ALIGN(now_block->ptr + now_block->len, memmgr->memalign);
    } else {
        data_ptr = (unsigned char *)PLMEM_ALIGN_DOWN(memmgr->memptr - now_block->len, memmgr->memalign);
        if (data_ptr != now_block->ptr) {
            plMemmove(data_ptr, now_block->ptr, now_block->len);
            now_block->ptr = data_ptr;
        }
        while (now_block->next != PLMEM_NONE) {
            next_block = &memmgr->block[now_block->next];
            data_ptr = (unsigned char *)PLMEM_ALIGN_DOWN(now_block->ptr - next_block->len, memmgr->memalign);
            if (data_ptr != next_block->ptr) {
                plMemmove(data_ptr, next_block->ptr, next_block->len);
                next_block->ptr = data_ptr;
            }
            now_block = next_block;
        }
        memmgr->memnow = now_block->ptr;
    }
    return memmgr->memnow;
}

/* block han put into the list, in address order */
static void plmemAppendBlockList(MEM_MGR *memmgr, unsigned int han)
{
    MEM_BLOCK *block_ptr;
    MEM_BLOCK *now_block;
    unsigned int next_han;
    unsigned int now_han;

    block_ptr = &memmgr->block[han];
    next_han = memmgr->blocklist;
    now_han = PLMEM_NONE;
    if (next_han == PLMEM_NONE) {
        memmgr->blocklist = han;
        block_ptr->prev = PLMEM_NONE;
        block_ptr->next = PLMEM_NONE;
        return;
    }
    now_block = &memmgr->block[next_han];
    if (memmgr->direction) {
        if (block_ptr->ptr < now_block->ptr) {
            /* it goes first */
#ifdef HOST_PORT
            /* (a host's: and the blocks lie end to end only to it) */
            memmgr->packed = PLMEM_NONE;
#endif
        } else {
#ifdef HOST_PORT
            /* (a host's: the walk from the last of those lying end to end, if it's before the block: those before it
               are too, the list going up) */
            if (memmgr->packed != PLMEM_NONE && memmgr->block[memmgr->packed].ptr < block_ptr->ptr) {
                next_han = memmgr->packed;
                now_block = &memmgr->block[next_han];
            }
#endif
            while (now_block->ptr < block_ptr->ptr) {
                now_han = next_han;
                next_han = now_block->next;
                if (next_han == PLMEM_NONE) {
                    break;
                }
                now_block = &memmgr->block[next_han];
            }
        }
    } else {
        if (block_ptr->ptr > now_block->ptr) {
            /* it goes first */
        } else {
            while (now_block->ptr > block_ptr->ptr) {
                now_han = next_han;
                next_han = now_block->next;
                if (next_han == PLMEM_NONE) {
                    break;
                }
                now_block = &memmgr->block[next_han];
            }
        }
    }
#ifdef HOST_PORT
    /* (a host's: put in among those lying end to end, they do so only to the one before it) */
    if (memmgr->packed != PLMEM_NONE && memmgr->direction && !(memmgr->block[memmgr->packed].ptr < block_ptr->ptr)) {
        memmgr->packed = now_han;
    }
#endif
    block_ptr->prev = now_han;
    block_ptr->next = next_han;
    if (now_han != PLMEM_NONE) {
        now_block = &memmgr->block[now_han];
        now_block->next = han;
    }
    if (next_han != PLMEM_NONE) {
        now_block = &memmgr->block[next_han];
        now_block->prev = han;
    }
}

/* block han taken out of the list */
static inline void plmemRemoveBlockList(MEM_MGR *memmgr, unsigned int han)
{
    MEM_BLOCK *block_ptr;
    MEM_BLOCK *now_block;

    block_ptr = &memmgr->block[han];
    if (block_ptr->prev != PLMEM_NONE) {
        now_block = &memmgr->block[block_ptr->prev];
        now_block->next = block_ptr->next;
    } else {
        memmgr->blocklist = block_ptr->next;
        if (memmgr->blocklist == PLMEM_NONE) {
            memmgr->memnow = memmgr->memptr;
        }
    }
    if (block_ptr->next != PLMEM_NONE) {
        now_block = &memmgr->block[block_ptr->next];
        now_block->prev = block_ptr->prev;
    }
}

/* an unused entry in the block table, cleared: PLMEM_NONE when all are in use */
static inline unsigned int plmemGetFreeBlock(MEM_MGR *memmgr)
{
    int i;

#ifdef HOST_PORT
    /* (a host's: from the first entry that may be unused) */
    for (i = memmgr->free_from; i < memmgr->cnt; i++) {
        if (memmgr->block[i].len == 0) {
            plMemset(&memmgr->block[i], 0, sizeof(MEM_BLOCK));
            memmgr->free_from = i;
            return i;
        }
    }
    memmgr->free_from = memmgr->cnt;
    return PLMEM_NONE;
#else
    for (i = 0; i < memmgr->cnt; i++) {
        if (memmgr->block[i].len == 0) {
            plMemset(&memmgr->block[i], 0, sizeof(MEM_BLOCK));
            return i;
        }
    }
    return PLMEM_NONE;
#endif
}
