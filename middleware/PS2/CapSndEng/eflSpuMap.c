/* The map of SPU memory: where each bank's wave data starts, page by page. */
#include "efl.h"
#include "eekernel.h"
#include "string.h"

#define SPU_TOP 0x5020    /* the first address after the SPU's reserved area */
#define SPU_END 0x200000  /* the end of SPU memory */

typedef struct {
    unsigned int BankAddr[SPUBANK_MAX];
    unsigned int BankSize[SPUBANK_MAX];
    unsigned int EEA_Addr[2];
} CURRMAP;

PSPUMAP *pSpuMap;
CURRMAP CurrMap;
volatile unsigned int CurrPage;
unsigned int SpuTopAddr;

int flSpuMapInit(PSPUMAP *pMap) {
    unsigned int i;

    if (strncmp(pMap->Head.TagStrings, "SPUMAPDT", 8) != 0) {
        return -1;
    }
    pSpuMap = pMap;
    CurrPage = 0;
    SpuTopAddr = SPU_TOP;
    for (i = 0; i < SPUBANK_MAX; i++) {
        CurrMap.BankAddr[i] = SPU_TOP;
        CurrMap.BankSize[i] = 0;
    }
    flSpuMapChgPage(0);
    return 0;
}

int flSpuMapChgPage(unsigned int page) {
    int i;
    unsigned int addr;
    PSPUMAP_PAGE *pPage;

    if (pSpuMap->Head.NumPages - 1 > page) {
        return -1;
    }
    CurrPage = page;
    pPage = &pSpuMap->Page[CurrPage];
    addr = SpuTopAddr;
    for (i = 0; i < SPUBANK_MAX; i++) {
        CurrMap.BankAddr[i] = addr;
        CurrMap.BankSize[i] = pPage->BankSize[i];
        if (CurrMap.BankSize[i] + CurrMap.BankAddr[i] > SPU_END) {
            /* "the address is wrong", in Shift-JIS */
            scePrintf("\x83\x41\x83\x68\x83\x8C\x83\x58\x82\xAA\x95\xCF\n");
            return -1;
        }
        addr += pPage->BankSize[i];
    }
    return 0;
}

unsigned int flSpuMapGetBankAddr(unsigned int bank) {
    if (bank >= SPUBANK_MAX) {
        return 0;
    }
    return CurrMap.BankAddr[bank];
}
