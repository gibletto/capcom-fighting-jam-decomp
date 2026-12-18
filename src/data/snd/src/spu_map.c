/* The SPU memory map (efl.h's PSPUMAP): one page, and how much SPU memory each bank's samples have in it. */
#include "snd_data.h"

/* a word as the four bytes it is in memory */
#define WORD(n) (n) & 0xFF, (n) >> 8 & 0xFF, (n) >> 16 & 0xFF, (n) >> 24 & 0xFF

char SpuMap[80] = {
    /* the tag and one page */
    'S', 'P', 'U', 'M', 'A', 'P', 'D', 'T', WORD(1), WORD(0),
    /* the shared bank, none, the two fighters' and the coin's */
    WORD(0xEDFE0), WORD(0), WORD(0x7D000), WORD(0x7D000), WORD(0x13000),
};
