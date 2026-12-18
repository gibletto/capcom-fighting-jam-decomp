/* Where each bank's PHD is in EE memory and its wave data in SPU memory. */
#include "eml.h"
#include "efl.h"

#define PHDADDR_MAX 16

void *PhdAddr[PHDADDR_MAX];

int mlMemMapInit(void *pSpuMemMap) {
    int i;
    int result;

    result = flSpuMapInit(pSpuMemMap);
    if (result < 0) {
        return result;
    }
    for (i = 0; i < PHDADDR_MAX; i++) {
        ((unsigned int *)PhdAddr)[i] = 0;
    }
    return 0;
}

unsigned int mlMemMapGetBankAddr(unsigned int bank) {
    return flSpuMapGetBankAddr(bank);
}

int mlMemMapSetPhdAddr(unsigned int bank, void *addr) {
    if (bank >= PHDADDR_MAX) {
        return -1;
    }
    PhdAddr[bank] = addr;
    return 0;
}

void *mlMemMapGetPhdAddr(unsigned int bank) {
    if (bank >= PHDADDR_MAX) {
        return 0;
    }
    return PhdAddr[bank];
}
