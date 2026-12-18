/* The foundation library's frame memory: a block allocated from both ends, released back to a frame mark. */
#include "fbms.h"

/* x rounded up to a multiple of align, a power of two */
#define FMS_ALIGN(x, align) (~((align) - 1) & ((x) + (align) - 1))

int fmsInitialize(FL_FMS *lp, void *memory_ptr, int memsize, int memalign)
{
    memsize = FMS_ALIGN(memsize, memalign);
    lp->memoryblock = memory_ptr;
    lp->align = memalign;
    lp->baseandcap[0] = (unsigned char *)FMS_ALIGN((unsigned int)lp->memoryblock, lp->align);
    lp->baseandcap[1] = (unsigned char *)FMS_ALIGN((unsigned int)(lp->memoryblock + memsize), lp->align);
    lp->frame[0] = lp->baseandcap[0];
    lp->frame[1] = lp->baseandcap[1];
    return 1;
}

void *fmsAllocMemory(FL_FMS *lp, int bytes, int heapnum)
{
    void *pMem;

    bytes = FMS_ALIGN(bytes, lp->align);
    if (lp->frame[0] + bytes > lp->frame[1]) {
        return 0;
    }
    if (heapnum) {
        lp->frame[1] -= bytes;
        pMem = lp->frame[1];
    } else {
        pMem = lp->frame[0];
        lp->frame[0] += bytes;
    }
    return pMem;
}

int fmsGetFrame(FL_FMS *lp, int heapnum, FMS_FRAME *frame)
{
    frame->pFrame = lp->frame[heapnum];
    frame->heapnum = heapnum;
    return 1;
}

void fmsReleaseFrame(FL_FMS *lp, FMS_FRAME *frame)
{
    lp->frame[frame->heapnum] = frame->pFrame;
}
