/* The foundation library's DMA queues. */
#ifndef FLPS2DMA_H
#define FLPS2DMA_H

/* a queue entry is a packet's address with what it is in the top four bits */
#define FL_QUEUE_TYPE(data) (((data) & 0xF0000000) >> 28)
#define FL_QUEUE_ADRS(data) ((data) & 0x0FFFFFFF)
#define FL_QUEUE_PACKET 0      /* a chain of packets ending in an end tag */
#define FL_QUEUE_LOAD_IMAGE 1  /* an image's load packets, ending in a refe tag */
#define FL_QUEUE_STORE_IMAGE 2 /* a packet reading an image back from the GS */
#define FL_QUEUE_PRIMITIVE 4   /* a packet of primitives */
#define FL_QUEUE_CLAY 5        /* a clay's packets (flExecuteClay) */

#ifdef HOST_PORT
extern unsigned char host_spr[0x4000]; /* the host's scratchpad */
#define FL_SPR_ADRS ((unsigned int)host_spr)
#else
#define FL_SPR_ADRS 0x70000000    /* where the scratchpad sits in the EE's address space */
#endif

#if defined(HOST_PORT) && !(__BITINT_MAXWIDTH__ >= 128)
#include "eetypes.h"
/* a quadword's 128 bits cleared: on a host without a 128-bit integer, its four words */
#define QWORD_CLEAR(q) ((q) = (long128){ { 0, 0, 0, 0 } })
#else
#define QWORD_CLEAR(q) ((q) = 0)
#endif

/* one quadword of a DMA packet */
typedef union {
#if defined(HOST_PORT) && __BITINT_MAXWIDTH__ >= 128 /* a host's 128-bit integer */
    signed _BitInt(128) I128 __attribute__((aligned(16)));
#elif defined(HOST_PORT) /* a host without one: eetypes.h's four words */
    long128 I128;
#else
    int I128 __attribute__((mode(TI)));
#endif
    long I64[2];
    int I32[4];
    short I16[8];
    char I8[16];
    unsigned long UI64[2];
    unsigned int UI32[4];
    unsigned short UI16[8];
    unsigned char UI8[16];
#if defined(HOST_PORT) && __BITINT_MAXWIDTH__ >= 128
    unsigned _BitInt(128) UI128;
#elif defined(HOST_PORT)
    long128 UI128;
#else
    unsigned int UI128 __attribute__((mode(TI)));
#endif
    float F32[4];
    double F64[2];
} QWORD;

/* a DMA channel's queue of packets */
typedef struct {
    unsigned int channel_id;             /* 0x00 */
    unsigned int queue_size;             /* 0x04 */
    int handleID;                        /* 0x08 */
    unsigned int dma_queue_handle[2];    /* 0x0C */
    volatile unsigned int queue_ctr[2];  /* 0x14: the packets queued, which the interrupt counts down */
    unsigned int queue_ptr0[2];          /* 0x1C */
    unsigned int queue_ptr1[2];          /* 0x24 */
    unsigned int now_adrs;               /* 0x2C */
    unsigned int dma_normal_mode_status; /* 0x30 */
    unsigned int old_queue_data;         /* 0x34 */
    unsigned int old_endtag;             /* 0x38 */
} FLPS2DmaControl;

int flPS2DmaTerminate(void);
int flPS2DmaWait(void);
void flPS2DmaSend(void);
int flPS2DmaInterrupt(int ch);
int flPS2DmaAddQueue(unsigned int data_adrs, FLPS2DmaControl *dma_ptr);
int flPS2DmaAddQueue2(int type, unsigned int data_adrs, unsigned int endtag_adrs, FLPS2DmaControl *dma_ptr);
void flPS2DmaInitControl(FLPS2DmaControl *dma_ptr, unsigned int queue_size, void *handler);
void flPS2StoreImageB(unsigned int load_ptr, unsigned int size, short dbp, short dbw, short dpsm, short x, short y, short w,
                      short h);
void flPS2VIF1MakeEndLoadImage(unsigned int buff_ptr, unsigned int irq);
unsigned int flPS2VIF1MakeLoadImage(unsigned int buff_ptr, unsigned int irq, unsigned int data_ptr, unsigned int size, short dbp,
                                    short dbw, short dpsm, short x, short y, short w, short h);
unsigned int flPS2VIF1CalcEndLoadImageSize(); /* takes nothing, though most callers pass the image's size */
unsigned int flPS2VIF1CalcLoadImageSize(unsigned int size);
unsigned int flPS2VIF1CodeAddUnpackr(unsigned int tag, int qwc, unsigned int adrs);
unsigned int flPS2VIF1CodeAddMscnt(unsigned int tag);
unsigned int flPS2DmaAddEndTag(); /* takes the tag, qwc and irq, though callers pass a fourth 0 */
unsigned int flPS2DmaAddRetTag(); /* takes the tag, qwc and irq, though flPS2ConvClayData passes a fourth 0 */
unsigned int flPS2DmaAddCallTag(); /* takes the tag, qwc, next tag and irq, though flPS2SetMaterialData passes a fifth 0 */
unsigned int flPS2DmaAddNextTag(); /* takes the tag, qwc, data address and irq, though flPS2ConvClayData passes a fifth 0 */
unsigned int flPS2DmaAddCntTag(); /* takes the tag, qwc and irq, though callers pass a fourth 0 */

#endif
