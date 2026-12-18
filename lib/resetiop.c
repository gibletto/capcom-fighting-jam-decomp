/* SCE's libkernl: resetting and rebooting the IOP. */
#include "eekernel.h"
#include "sif.h"
#include "sifcmd.h"
#include "sifdev.h"
#include "sifrpc.h"

#define RESET_ARG_MAX 80 /* the reset's argument, with its 0 */
#define REBOOT_LOADER "rom0:UDNL "

/* SIF_CMDC_RESET_CMD's packet */
typedef struct {
    sceSifCmdHdr chdr;
    int arglen;
    int mode;
    char arg[RESET_ARG_MAX];
} RESET_PKT;

static RESET_PKT rdata __attribute__((aligned(64)));

int sceSifResetIop(const char *arg, int mode)
{
    sceSifDmaData dma;
    unsigned int iop;
    int len;

    sceSifExecNotifyHandler(0, 0);
    sceSifExecNotifyHandler(1, 0);
    sceSifStopDma();
    iop = sceSifGetReg(SIF_SYSREG_SUBADDR);
    rdata.mode = mode;
    for (len = 0; arg[len] != '\0'; len++) {
        rdata.arg[len] = arg[len];
    }
    rdata.chdr.daddr = 0;
    rdata.arglen = len;
    rdata.chdr.fcode = SIF_CMDC_RESET_CMD;
    rdata.chdr.dsize = 0;
    rdata.chdr.psize = sizeof(rdata);
    dma.data = (unsigned int)&rdata;
    dma.addr = iop;
    dma.size = sizeof(rdata);
    dma.mode = SIF_DMA_ERT | SIF_DMA_INT_O;
    sceSifWriteBackDCache(&rdata, sizeof(rdata));
    sceSifSetReg(SIF_REG_SMFLAG, SIF_STAT_BOOTEND);
    if (sceSifSetDma(&dma, 1) != 0) {
        sceSifSetReg(SIF_REG_SMFLAG, SIF_STAT_SIFINIT);
        sceSifSetReg(SIF_REG_SMFLAG, SIF_STAT_CMDINIT);
        sceSifSetReg(SIF_SYSREG_RPCINIT, 0);
        sceSifSetReg(SIF_SYSREG_SUBADDR, 0);
        return 1;
    }
    return 0;
}

int sceSifIsAliveIop(void)
{
    if (sceSifGetReg(SIF_REG_SMFLAG) & SIF_STAT_SIFINIT) {
        return 1;
    }
    return 0;
}

int sceSifSyncIop(void)
{
    if (sceSifGetReg(SIF_REG_SMFLAG) & SIF_STAT_BOOTEND) {
        sceResetttyinit();
        sceSifExecNotifyHandler(1, 1);
        sceSifExecNotifyHandler(0, 1);
        return 1;
    }
    return 0;
}

int sceSifRebootIop(const char *img)
{
    char arg[RESET_ARG_MAX];
    const char *s = REBOOT_LOADER;
    const char *p;
    char *d;

    for (p = img; *p != '\0'; p++) {
    }
    if (p + sizeof(REBOOT_LOADER) - img > sizeof(arg)) {
        scePrintf("too long parameter '%s'\n", img);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    d = arg;
    while (*s != '\0') {
        *d++ = *s++;
    }
    while (*img != '\0') {
        *d++ = *img++;
    }
    *d = '\0';
    return sceSifResetIop(arg, 0);
}
