/* The video input buffer of SCE's MPEG streaming sample: a ring of 2048-byte elements the IPU reads by DMA, through
   a ring of tags that refer to them. */
#ifndef VIBUF_H
#define VIBUF_H

#include "eetypes.h"
#include "libipu.h"

#define VIBUF_ELM_SIZE 2048

/* an address as the DMA controller takes it, and the same memory uncached */
#define DmaAddr(val) ((void *)((unsigned int)(val) & 0x0FFFFFFF))
#define UncAddr(val) ((void *)(((unsigned int)(val) & 0x0FFFFFFF) | 0x20000000))

/* the DMA tags' ids */
#define DMA_ID_REFE 0
#define DMA_ID_CNT 1
#define DMA_ID_NEXT 2
#define DMA_ID_REF 3

typedef struct {
    long pts;
    long dts;
    int pos;
    int len;
} TimeStamp;

typedef struct {
    long128 *data;    /* the elements */
    long128 *tag;     /* a tag for each, and one more that closes the ring */
    int n;            /* the number of elements */
    int dmaStart;     /* the first element the DMA has yet to read, */
    int dmaN;         /* and how many it has been given */
    int readBytes;    /* the bytes put after those */
    int buffSize;
    sceIpuDmaEnv env;
    int sema;
    int isActive;     /* the DMA is not stopped */
    long totalBytes;  /* all the bytes put */
    TimeStamp *ts;
    int n_ts;
    int count_ts;
    int wt_ts;
} ViBuf;

#endif
