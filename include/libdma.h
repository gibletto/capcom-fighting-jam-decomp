/* The EE's DMA library: tags and channels. */
#ifndef LIBDMA_H
#define LIBDMA_H

#include "eeregs.h"

/* a DMA tag */
typedef struct _sceDmaTag {
    unsigned short qwc;
    unsigned char mark;
    unsigned char id;
    struct _sceDmaTag *next;
    unsigned int p[2];
} sceDmaTag;

/* a DMA channel's registers */
typedef struct {
    tD_CHCR chcr;
    unsigned int p0[3];
    void *madr;
    unsigned int p1[3];
    unsigned int qwc;
    unsigned int p2[3];
    sceDmaTag *tadr;
    unsigned int p3[3];
    void *as0;
    unsigned int p4[3];
    void *as1;
    unsigned int p5[3];
    unsigned int p6[4];
    unsigned int p7[4];
    void *sadr;
    unsigned int p8[3];
} sceDmaChan;

/* the DMA controller's settings: the stall source and drain channels, the memory FIFO drain channel, the release
   cycle (0 none), the channels' priorities, the stall and the ring buffer */
typedef struct {
    unsigned char sts;
    unsigned char std;
    unsigned char mfd;
    unsigned char rcycle;
    unsigned short express;
    unsigned short notify;
    unsigned short sqwc;
    unsigned short tqwc;
    void *rbadr;
    unsigned int rbmsk;
} sceDmaEnv;

/* the channels, as sceDmaGetChan takes them */
#define SCE_DMA_VIF0 0
#define SCE_DMA_VIF1 1
#define SCE_DMA_GIF 2
#define SCE_DMA_fromIPU 3
#define SCE_DMA_toIPU 4
#define SCE_DMA_fromSIF0 5
#define SCE_DMA_toSIF1 6
#define SCE_DMA_SIF2 7
#define SCE_DMA_fromSPR 8
#define SCE_DMA_toSPR 9

int sceDmaReset(int mode);
int sceDmaPutEnv(sceDmaEnv *env);
sceDmaEnv *sceDmaGetEnv(sceDmaEnv *env);
void *sceDmaPutStallAddr(void *addr);
sceDmaChan *sceDmaGetChan(int id);
void sceDmaSend(sceDmaChan *d, void *tag);
void sceDmaSendN(sceDmaChan *d, void *addr, int size);
void sceDmaSendI(sceDmaChan *d, void *addr, int size);
void sceDmaRecv(sceDmaChan *d);
void sceDmaRecvN(sceDmaChan *d, void *addr, int size);
void sceDmaRecvI(sceDmaChan *d, void *addr, int size);
int sceDmaSync(sceDmaChan *d, int mode, int timeout);
int sceDmaWatch(sceDmaChan *d, void *addr, int mode, int timeout);
unsigned int sceDmaPause(sceDmaChan *d);
int sceDmaRestart(sceDmaChan *d, unsigned int chcr);

#endif
