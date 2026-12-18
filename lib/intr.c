/* SCE's libkernl: the INTC's and DMAC's interrupt masks, each change made with interrupts off and synced. */
#include "eekernel.h"

/* 1 in an interrupt handler: Status's IE bit clear */
int QueryIntrContext(void)
{
    unsigned int status;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(status));
    return (status ^ 1) & 1;
}

int DisableIntc(int cause)
{
    unsigned int intr;
    int ret;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(intr));
    intr &= STATUS_EIE;
    if (intr) {
        DIntr();
    }
    ret = _DisableIntc(cause);
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
    return ret;
}

int EnableIntc(int cause)
{
    unsigned int intr;
    int ret;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(intr));
    intr &= STATUS_EIE;
    if (intr) {
        DIntr();
    }
    ret = _EnableIntc(cause);
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
    return ret;
}

int DisableDmac(int channel)
{
    unsigned int intr;
    int ret;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(intr));
    intr &= STATUS_EIE;
    if (intr) {
        DIntr();
    }
    ret = _DisableDmac(channel);
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
    return ret;
}

int EnableDmac(int channel)
{
    unsigned int intr;
    int ret;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(intr));
    intr &= STATUS_EIE;
    if (intr) {
        DIntr();
    }
    ret = _EnableDmac(channel);
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
    return ret;
}

int iEnableIntc(int cause)
{
    int ret = _iEnableIntc(cause);

    __asm__ __volatile__("sync");
    return ret;
}

int iDisableIntc(int cause)
{
    int ret = _iDisableIntc(cause);

    __asm__ __volatile__("sync");
    return ret;
}

int iEnableDmac(int channel)
{
    int ret = _iEnableDmac(channel);

    __asm__ __volatile__("sync");
    return ret;
}

int iDisableDmac(int channel)
{
    int ret = _iDisableDmac(channel);

    __asm__ __volatile__("sync");
    return ret;
}
