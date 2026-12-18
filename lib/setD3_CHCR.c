/* SCE's libipu: the IPU's DMA channels stopped and restarted, and the wait for a command. */
#include "eekernel.h"
#include "eeregs.h"
#include "libipu.h"

/* sets channel 3's (from the IPU) control with DMA held */
static void setD3_CHCR(unsigned int val)
{
    int intr = DIntr();

    *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
    *D3_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
    if (intr) {
        EIntr();
    }
}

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

/* stops both channels and saves their state and the bit stream's in env */
void sceIpuStopDMA(sceIpuDmaEnv *env)
{
    setD4_CHCR(D_CHCR_DIR_M);
    env->d4madr = *D4_MADR;
    env->d4tadr = *D4_TADR;
    env->d4qwc = *D4_QWC;
    env->d4chcr = *D4_CHCR;
    while (*IPU_CTRL & IPU_CTRL_IFC_M) {
    }
    setD3_CHCR(0);
    env->d3madr = *D3_MADR;
    env->d3qwc = *D3_QWC;
    env->d3chcr = *D3_CHCR;
    env->ipubp = *IPU_BP;
    env->ipuctrl = *IPU_CTRL;
}

/* restarts both channels from env: the input one from the quadwords the IPU's FIFO still held */
void sceIpuRestartDMA(sceIpuDmaEnv *env)
{
    unsigned int bp = env->ipubp & IPU_BP_BP_M;
    unsigned int held = ((env->ipubp >> 16) & 3) + ((env->ipubp >> 8) & 0xF);
    unsigned int madr = env->d4madr - held * 16;
    unsigned int qwc = env->d4qwc + held;

    if (env->d3madr && env->d3qwc) {
        *D3_MADR = env->d3madr;
        *D3_QWC = env->d3qwc;
        setD3_CHCR(env->d3chcr | D_CHCR_STR_M);
    }
    while (sceIpuIsBusy()) {
    }
    *IPU_CMD = SCE_IPU_BCLR | bp;
    while (sceIpuIsBusy()) {
    }
    if (madr && qwc) {
        *D4_MADR = madr;
        *D4_TADR = env->d4tadr;
        *D4_QWC = qwc;
        setD4_CHCR(env->d4chcr | D_CHCR_STR_M);
    }
}

/* waits for the IPU's command to end, or says whether it is still running */
int sceIpuSync(int mode, unsigned short timeout)
{
    int ret = 0;

    switch (mode) {
    case SCE_IPU_SYNC_WAIT:
        while (sceIpuIsBusy()) {
        }
        ret = 0;
        break;
    case SCE_IPU_SYNC_POLL:
        ret = sceIpuIsBusy();
        break;
    }
    return ret;
}
