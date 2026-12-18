/* SCE's libkernl: the CPU's interrupts off and on, each saying whether they were on. */
#include "eekernel.h"

int DIntr(void)
{
    unsigned int eie;
    unsigned int status;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(eie));
    eie &= STATUS_EIE;
    if (eie) {
        do {
            __asm__ __volatile__("di; sync.p; mfc0 %0, $12" : "=r"(status));
        } while (status & STATUS_EIE);
    }
    return eie != 0;
}

int EIntr(void)
{
    unsigned int eie;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(eie));
    eie &= STATUS_EIE;
    __asm__ __volatile__("ei");
    return eie != 0;
}
