/* SCE's libdma: the EE's DMA channels, their transfers and the DMA controller's settings. */
#include "eekernel.h"
#include "eeregs.h"
#include "libdma.h"

#define SYNC_TIMEOUT 0x1000000 /* polls before a transfer is taken to be stuck */

static char __ps2_libinfo__[16] = "PsIIlibdma  2800";

/* the channels' registers, by channel number */
static sceDmaChan *dch[10] = {
    (sceDmaChan *)D0_CHCR, (sceDmaChan *)D1_CHCR, (sceDmaChan *)D2_CHCR, (sceDmaChan *)D3_CHCR,
    (sceDmaChan *)D4_CHCR, (sceDmaChan *)D5_CHCR, (sceDmaChan *)D6_CHCR, (sceDmaChan *)D7_CHCR,
    (sceDmaChan *)D8_CHCR, (sceDmaChan *)D9_CHCR,
};

/* the settings sceDmaPutEnv last made */
static sceDmaEnv denv;

/* d's CHCR and MADR, read from the channel each time they are polled */
#define CHCR(d) (*(volatile unsigned int *)&(d)->chcr)
#define MADR(d) (*(void *volatile *)&(d)->madr)

/* waits for d's transfer to end; pauses the channel if it does not */
static void WaitDma(sceDmaChan *d)
{
    int count = SYNC_TIMEOUT;

    while (CHCR(d) & D_CHCR_STR_M) {
        if (--count < 0) {
            scePrintf("libdma: sync timeout\n");
            sceDmaPause(d);
        }
    }
}

/* waits for d's transfer to pass addr; pauses the channel if it does not within timeout polls (0 the default) */
static void WatchDma(sceDmaChan *d, void *addr, int timeout)
{
    int count = timeout ? timeout : SYNC_TIMEOUT;

    while (MADR(d) < addr) {
        if (--count < 0) {
            scePrintf("libdma: sync timeout\n");
            sceDmaPause(d);
        }
    }
}

/* addr as the DMA controller takes it: the scratchpad's addresses with bit 31 set */
static void *CheckAddress(void *addr)
{
    unsigned int a = (unsigned int)addr;

    if (a >> 28 == 7) {
        a &= 0x0FFFFFFF;
        a |= D_MADR_SPR_M;
    }
    return (void *)a;
}

static void memclr(void *p, int size)
{
    char *q = p;

    while (size--) {
        *q++ = 0;
    }
}

sceDmaChan *sceDmaGetChan(int id)
{
    if (id >= 0 && id < 10) {
        return dch[id];
    }
    return 0;
}

/* the channels sceDmaReset clears: all but the SIF's (5, 6 and 7) */
static const int isclr[10] = {1, 1, 1, 1, 1, 0, 0, 0, 1, 1};

/* clears the channels and the controller's settings, and enables DMA if mode is 1: whether DMA was enabled */
int sceDmaReset(int mode)
{
    sceDmaEnv env;
    int enabled = *D_CTRL & D_CTRL_DMAE_M;
    int i;

    for (i = 0; i < 10; i++) {
        if (isclr[i]) {
            CHCR(dch[i]) = 0;
            dch[i]->tadr = 0;
            dch[i]->madr = 0;
            dch[i]->as1 = 0;
            dch[i]->as0 = 0;
            dch[i]->sadr = 0;
        }
    }
    /* a 1 written clears a status bit and flips a mask bit: the statuses cleared, then the masks set cleared */
    *D_STAT = 0xFF1F;
    *D_STAT &= 0xFF1F0000;
    memclr(&env, sizeof(env));
    sceDmaPutEnv(&env);
    if (mode == 1) {
        *D_CTRL |= D_CTRL_DMAE_M;
    }
    return enabled;
}

/* D_CTRL's settings for sceDmaEnv's sts, std and mfd, by channel number */
static const unsigned char ststbl[10] = {0, 0, 0, 3, 0, 1, 0, 0, 2, 0};
static const unsigned char stdtbl[10] = {0, 1, 2, 0, 0, 0, 3, 0, 0, 0};
static const unsigned char mfdtbl[10] = {0, 2, 3, 0, 0, 0, 0, 0, 0, 0};

/* sets the controller from env: 0, or -1 to -4 for a bad sts, std, mfd or rcycle */
int sceDmaPutEnv(sceDmaEnv *env)
{
    /* the registers are all read, then all rewritten */
    unsigned int ctrl = *D_CTRL;
    unsigned int pcr = *D_PCR;
    unsigned int sqwc = *D_SQWC;
    unsigned int rbor = *D_RBOR;
    unsigned int rbsr = *D_RBSR;

    if (env->sts >= 10) {
        return -1;
    }
    if (env->std >= 10) {
        return -2;
    }
    if (env->mfd >= 10) {
        return -3;
    }
    if (env->rcycle >= 7) {
        return -4;
    }
    ctrl = (ctrl & ~D_CTRL_STS_M) | (ststbl[env->sts] << 4);
    ctrl = (ctrl & ~D_CTRL_STD_M) | (stdtbl[env->std] << 6);
    ctrl = (ctrl & ~D_CTRL_MFD_M) | (mfdtbl[env->mfd] << 2);
    if (env->rcycle) {
        ctrl |= D_CTRL_RELE_M;
        ctrl = (ctrl & ~D_CTRL_RCYC_M) | ((env->rcycle - 1) << 8);
    } else {
        ctrl &= ~D_CTRL_RELE_M;
    }
    pcr = (env->express << 16) | env->notify;
    sqwc = (env->tqwc << 16) | env->sqwc;
    rbor = (unsigned int)env->rbadr;
    rbsr = env->rbmsk;
    *D_CTRL = ctrl;
    *D_PCR = pcr;
    *D_SQWC = sqwc;
    *D_RBOR = rbor;
    *D_RBSR = rbsr;
    denv = *env;
    return 0;
}

sceDmaEnv *sceDmaGetEnv(sceDmaEnv *env)
{
    *env = denv;
    return env;
}

/* sets the stall address: the one before */
void *sceDmaPutStallAddr(void *addr)
{
    void *old = (void *)*D_STADR;

    *D_STADR = (unsigned int)addr;
    return old;
}

/* starts a chain transfer from the tag at tag */
void sceDmaSend(sceDmaChan *d, void *tag)
{
    tag = CheckAddress(tag);
    WaitDma(d);
    if (d->tadr != (sceDmaTag *)-1) {
        d->tadr = tag;
    }
    d->qwc = 0;
    d->chcr.MOD = 1;
    d->chcr.DIR = 1;
    d->chcr.STR = 1;
}

/* starts a normal transfer of size quadwords from addr */
void sceDmaSendN(sceDmaChan *d, void *addr, int size)
{
    addr = CheckAddress(addr);
    WaitDma(d);
    if (d->madr != (void *)-1) {
        d->madr = addr;
    }
    d->qwc = size;
    d->chcr.MOD = 0;
    d->chcr.DIR = 1;
    d->chcr.STR = 1;
}

/* starts an interleaved transfer of size quadwords from addr */
void sceDmaSendI(sceDmaChan *d, void *addr, int size)
{
    addr = CheckAddress(addr);
    WaitDma(d);
    if (d->madr != (void *)-1) {
        d->madr = addr;
    }
    d->qwc = size;
    d->chcr.MOD = 2;
    d->chcr.DIR = 1;
    d->chcr.STR = 1;
}

/* starts a chain transfer to memory */
void sceDmaRecv(sceDmaChan *d)
{
    WaitDma(d);
    d->qwc = 0;
    d->chcr.MOD = 1;
    d->chcr.DIR = 0;
    d->chcr.STR = 1;
}

/* starts a normal transfer of size quadwords to addr */
void sceDmaRecvN(sceDmaChan *d, void *addr, int size)
{
    addr = CheckAddress(addr);
    WaitDma(d);
    if (d->madr != (void *)-1) {
        d->madr = addr;
    }
    d->qwc = size;
    d->chcr.MOD = 0;
    d->chcr.DIR = 0;
    d->chcr.STR = 1;
}

/* starts an interleaved transfer of size quadwords to addr */
void sceDmaRecvI(sceDmaChan *d, void *addr, int size)
{
    addr = CheckAddress(addr);
    WaitDma(d);
    if (d->madr != (void *)-1) {
        d->madr = addr;
    }
    d->qwc = size;
    d->chcr.MOD = 2;
    d->chcr.DIR = 0;
    d->chcr.STR = 1;
}

/* mode 1: whether d's transfer is running. Else waits for it to end: 0 */
int sceDmaSync(sceDmaChan *d, int mode, int timeout)
{
    if (mode == 1) {
        return d->chcr.STR;
    }
    WaitDma(d);
    return 0;
}

/* mode 1: whether d's transfer has yet to pass addr. Else waits for it to: 0 */
int sceDmaWatch(sceDmaChan *d, void *addr, int mode, int timeout)
{
    if (mode == 1) {
        return d->madr < addr;
    }
    WatchDma(d, addr, timeout);
    return 0;
}

/* stops d's transfer, holding the other channels meanwhile: d's CHCR as it was */
unsigned int sceDmaPause(sceDmaChan *d)
{
    int intr = DIntr();
    unsigned int enabler = *D_ENABLER;
    unsigned int chcr;

    if (!(enabler & D_ENABLE_CPND_M)) {
        *D_ENABLEW = enabler | D_ENABLE_CPND_M;
    }
    (void)*D_CTRL; /* read back once the hold is set */
    chcr = CHCR(d);
    CHCR(d) = chcr & ~D_CHCR_STR_M;
    *D_ENABLEW = enabler;
    if (intr) {
        EIntr();
    }
    return chcr;
}

/* restarts d with chcr, sceDmaPause's result: whether it was running */
int sceDmaRestart(sceDmaChan *d, unsigned int chcr)
{
    int running = d->chcr.STR;

    CHCR(d) = chcr;
    return running;
}
