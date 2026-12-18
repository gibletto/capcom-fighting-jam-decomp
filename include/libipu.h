/* SCE's libipu: the IPU (image processing unit), its commands and its two DMA channels. */
#ifndef LIBIPU_H
#define LIBIPU_H

#include "eeregs.h"

/* the IPU's commands, in IPU_CMD's top four bits */
#define SCE_IPU_BCLR 0x00000000
#define SCE_IPU_IDEC 0x10000000
#define SCE_IPU_BDEC 0x20000000
#define SCE_IPU_VDEC 0x30000000
#define SCE_IPU_FDEC 0x40000000
#define SCE_IPU_SETIQ 0x50000000
#define SCE_IPU_SETVQ 0x60000000
#define SCE_IPU_CSC 0x70000000
#define SCE_IPU_PACK 0x80000000
#define SCE_IPU_SETTH 0x90000000

#define SCE_IPU_SETIQ_NONINTRA (1 << 27) /* SETIQ: the non-intra matrix */

/* clears the input and sets the bit the decoding starts from */
#define sceIpuBCLR(bp) (*IPU_CMD = SCE_IPU_BCLR | (bp))

/* sceIpuSync's modes */
#define SCE_IPU_SYNC_WAIT 0 /* waits for the command to end */
#define SCE_IPU_SYNC_POLL 1 /* returns whether the IPU is busy */

/* the state of the IPU's DMA channels (4 in, 3 out) and of its bit stream, as sceIpuStopDMA saves it */
typedef struct {
    unsigned int d4madr;
    unsigned int d4tadr;
    unsigned int d4qwc;
    unsigned int d4chcr;
    unsigned int d3madr;
    unsigned int d3qwc;
    unsigned int d3chcr;
    unsigned int ipubp;
    unsigned int ipuctrl;
} sceIpuDmaEnv;

/* a macroblock as the IPU decodes it, and as it converts it */
typedef struct {
    unsigned char y[16 * 16];
    unsigned char cb[8 * 8];
    unsigned char cr[8 * 8];
} sceIpuRAW8;

typedef struct {
    unsigned int pix[16 * 16];
} sceIpuRGB32;

void sceIpuInit(void);
void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);
int sceIpuSync(int mode, unsigned short timeout);

/* whether the IPU is running a command */
static inline int sceIpuIsBusy(void)
{
    return (int)*IPU_CTRL < 0;
}

#endif
