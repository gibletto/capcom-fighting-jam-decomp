/* The foundation library's frame memory: a block allocated from both ends, released back to a frame mark. */
#ifndef FBMS_H
#define FBMS_H

/* a frame memory block: heap 0 grows up from its base, heap 1 down from its cap */
typedef struct {
    unsigned char *memoryblock;   /* 0x00 */
    unsigned char *baseandcap[2]; /* 0x04: the aligned base and cap */
    unsigned char *frame[2];      /* 0x0C: each heap's next free end */
    int align;                    /* 0x14 */
} FL_FMS;

/* a mark in the frame memory: what was allocated after it goes when it is released */
typedef struct {
    unsigned char *pFrame; /* 0x0 */
    int heapnum;           /* 0x4 */
} FMS_FRAME;

int fmsInitialize(FL_FMS *lp, void *memory_ptr, int memsize, int memalign);
void *fmsAllocMemory(FL_FMS *lp, int bytes, int heapnum); /* 0 when the heaps would meet */
int fmsGetFrame(FL_FMS *lp, int heapnum, FMS_FRAME *frame);
void fmsReleaseFrame(FL_FMS *lp, FMS_FRAME *frame);

#endif
