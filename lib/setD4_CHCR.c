/* SCE's libipu: the IPU's reset. */
#include "eekernel.h"
#include "eeregs.h"
#include "eetypes.h"
#include "libipu.h"

static char __ps2_libinfo__[16] = "PsIIlibipu  2800";

/* MPEG's default intra quantiser matrix, in zigzag order, and one row of the non-intra matrix (all 16s) */
static unsigned char iqval[80] __attribute__((aligned(16))) = {
    8,  16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
    27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
    29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
    35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
};

/* the default VQ palette: 16 colours, 5 bits a component */
static unsigned short vqval[16] __attribute__((aligned(16))) = {
    0x0000, 0x0421, 0x0842, 0x03E0, 0x1084, 0x14A5, 0x18C6, 0x1CE7,
    0x001F, 0x2529, 0x294A, 0x7C00, 0x318C, 0x35AD, 0x7FFF, 0x39CE,
};

/* writes the quadword at p to the IPU's input FIFO */
#define IPU_FIFO_PUT(p) (*IPU_in_FIFO = *(volatile long128 *)(p))

/* sets channel 4's (to the IPU) control with DMA held */
static void setD4_CHCR(unsigned int val)
{
    int intr = DIntr();

    *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
    *D4_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
    if (intr) {
        EIntr();
    }
}

/* resets the IPU and gives it the default quantiser matrices, VQ palette and thresholds */
void sceIpuInit(void)
{
    setD4_CHCR(D_CHCR_DIR_M);
    *IPU_CTRL = IPU_CTRL_RST_M;
    while (sceIpuIsBusy()) {
    }
    *IPU_CMD = SCE_IPU_BCLR;
    while (sceIpuIsBusy()) {
    }
    IPU_FIFO_PUT(&iqval[0]);
    IPU_FIFO_PUT(&iqval[16]);
    IPU_FIFO_PUT(&iqval[32]);
    IPU_FIFO_PUT(&iqval[48]);
    IPU_FIFO_PUT(&iqval[64]);
    IPU_FIFO_PUT(&iqval[64]);
    IPU_FIFO_PUT(&iqval[64]);
    IPU_FIFO_PUT(&iqval[64]);
    *IPU_CMD = SCE_IPU_SETIQ;
    while (sceIpuIsBusy()) {
    }
    *IPU_CMD = SCE_IPU_SETIQ | SCE_IPU_SETIQ_NONINTRA;
    while (sceIpuIsBusy()) {
    }
    IPU_FIFO_PUT(&vqval[0]);
    IPU_FIFO_PUT(&vqval[8]);
    *IPU_CMD = SCE_IPU_SETVQ;
    while (sceIpuIsBusy()) {
    }
    *IPU_CMD = SCE_IPU_SETTH;
    while (sceIpuIsBusy()) {
    }
    *IPU_CTRL = IPU_CTRL_RST_M;
    while (sceIpuIsBusy()) {
    }
    *IPU_CMD = SCE_IPU_BCLR;
    while (sceIpuIsBusy()) {
    }
}
