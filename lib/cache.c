/* SCE's libkernl: the data cache written back or thrown away over a range, line by line from the cache's tags. */
#include "eekernel.h"

#define DCACHE_WAY_SIZE 0x1000 /* the bytes one way covers: 64 lines of 64 */
#define DCACHE_LINE 0x40
#define DCACHE_TAG(taglo) ((taglo) & 0xFFFFF000)

/* writes back the lines of both ways whose tags fall in start to end */
void _sceSDC(unsigned int start, unsigned int end)
{
    int i;
    unsigned int addr;

    for (i = 0; i < DCACHE_WAY_SIZE; i += DCACHE_LINE) {
        __asm__ __volatile__("sync\n\tcache 0x10, 0(%1)\n\tsync\n\tmfc0 %0, $28" : "=r"(addr) : "r"(i));
        addr = DCACHE_TAG(addr) + i;
        if (addr >= start && addr <= end) {
            __asm__ __volatile__("sync\n\tcache 0x14, 0(%0)\n\tsync" : : "r"(i));
        }
        __asm__ __volatile__("sync\n\tcache 0x10, 1(%1)\n\tsync\n\tmfc0 %0, $28" : "=r"(addr) : "r"(i));
        addr = DCACHE_TAG(addr) + i;
        if (addr >= start && addr <= end) {
            __asm__ __volatile__("sync\n\tcache 0x14, 1(%0)\n\tsync" : : "r"(i));
        }
        __asm__ __volatile__("sync");
    }
}

void SyncDCache(void *start, void *end)
{
    unsigned int intr;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(intr));
    intr &= STATUS_EIE;
    if (intr) {
        DIntr();
    }
    _sceSDC((unsigned int)start & ~(DCACHE_LINE - 1), (unsigned int)end & ~(DCACHE_LINE - 1));
    if (intr) {
        EIntr();
    }
}

void iSyncDCache(void *start, void *end)
{
    _sceSDC((unsigned int)start & ~(DCACHE_LINE - 1), (unsigned int)end & ~(DCACHE_LINE - 1));
}

/* throws away the lines of both ways whose tags fall in start to end */
void _sceIDC(unsigned int start, unsigned int end)
{
    int i;
    unsigned int addr;

    for (i = 0; i < DCACHE_WAY_SIZE; i += DCACHE_LINE) {
        __asm__ __volatile__("sync\n\tcache 0x10, 0(%1)\n\tsync\n\tmfc0 %0, $28" : "=r"(addr) : "r"(i));
        addr = DCACHE_TAG(addr) + i;
        if (addr >= start && addr <= end) {
            __asm__ __volatile__("sync\n\tcache 0x16, 0(%0)\n\tsync" : : "r"(i));
        }
        __asm__ __volatile__("sync\n\tcache 0x10, 1(%1)\n\tsync\n\tmfc0 %0, $28" : "=r"(addr) : "r"(i));
        addr = DCACHE_TAG(addr) + i;
        if (addr >= start && addr <= end) {
            __asm__ __volatile__("sync\n\tcache 0x16, 1(%0)\n\tsync" : : "r"(i));
        }
        __asm__ __volatile__("sync");
    }
}

void InvalidDCache(void *start, void *end)
{
    unsigned int intr;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(intr));
    intr &= STATUS_EIE;
    if (intr) {
        DIntr();
    }
    _sceIDC((unsigned int)start & ~(DCACHE_LINE - 1), (unsigned int)end & ~(DCACHE_LINE - 1));
    if (intr) {
        EIntr();
    }
}

void iInvalidDCache(void *start, void *end)
{
    _sceIDC((unsigned int)start & ~(DCACHE_LINE - 1), (unsigned int)end & ~(DCACHE_LINE - 1));
}
