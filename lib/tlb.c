/* SCE's libkernl: the TLB: the system calls that set its entries, the handlers for its exceptions, and the
   entries a 32MB machine starts with. */
#include "eekernel.h"
#include "stddef.h"

#define TLB_PATCH ((void *)0x80075000) /* where the TLB calls go */
#define TLB_ENTRIES 48
#define UNUSED_PAGES 0xE0000000 /* where the unused entries point, 8KB a page */

/* a system call set up to run a routine of ours in kernel mode */
struct SysEntry {
    int syscall;
    void *func;
};

/* a TLB entry's registers */
struct TLBEntry {
    unsigned int PageMask;
    unsigned int EntryHi;
    unsigned int EntryLo0;
    unsigned int EntryLo1;
};

/* the entries InitTLB32MB sets: the kernel's and the default ones wired, then the extended ones */
struct TLBInfo {
    int nKernel;
    int nDefault;
    int nExtended;
    int nWired;
    struct TLBEntry *kernel;
    struct TLBEntry *defaults;
    struct TLBEntry *extended;
};

static int kCopy(unsigned int *dest, unsigned int *src, unsigned int size);

/* the TLB calls, built to run at TLB_PATCH */
static unsigned int tlbsrc[] = {
    0x3C028007, 0x0000282D, 0x24435300, 0x00000000, 0x8C620000, 0x14820003,
    0x24A50001, 0x03E00008, 0x8C620004, 0x2CA20006, 0x1440FFF9, 0x24630008,
    0x03E00008, 0x0000102D, 0x00051602, 0x304300F0, 0x24020030, 0x10620014,
    0x2C620031, 0x10400009, 0x24020010, 0x1062000E, 0x2C620011, 0x1040000A,
    0x24020020, 0x1060000C, 0x2402FFFF, 0x10000014, 0x00000000, 0x24020050,
    0x10620005, 0x2C620051, 0x10400003, 0x24020040, 0x10620003, 0x00000000,
    0x03E00008, 0x2402FFFF, 0x40842800, 0x40855000, 0x40861000, 0x40871800,
    0x0000040F, 0x42000006, 0x0000040F, 0x42000008, 0x0000040F, 0x40020000,
    0x03E00008, 0x00000000, 0x2C820030, 0x1040000B, 0x2402FFFF, 0x40840000,
    0x40852800, 0x40865000, 0x40871000, 0x40881800, 0x0000040F, 0x42000002,
    0x0000040F, 0x03E00008, 0x0080102D, 0x03E00008, 0x00000000, 0x00000000,
    0x2C820030, 0x14400003, 0x00000000, 0x03E00008, 0x2402FFFF, 0x40840000,
    0x0000040F, 0x42000001, 0x0000040F, 0x40022800, 0xACA20000, 0x40035000,
    0xACC30000, 0x40021000, 0xACE20000, 0x40031800, 0xAD030000, 0x03E00008,
    0x0080102D, 0x00000000, 0x40845000, 0x0000040F, 0x42000008, 0x0000040F,
    0x40040000, 0x04810003, 0x00000000, 0x10000009, 0x2404FFFF, 0x42000001,
    0x0000040F, 0x40022800, 0xACA20000, 0x40031000, 0xACC30000, 0x40021800,
    0xACE20000, 0x03E00008, 0x0080102D, 0x00000000, 0x27BDFFD0, 0xFFB00010,
    0x0080802D, 0x32020FFF, 0x14400007, 0xFFBF0020, 0x3C02000F, 0x2603FFFF,
    0x3442FFFE, 0x0043102B, 0x14400003, 0x3C047000, 0x1000003B, 0x2402FFFF,
    0x03A0282D, 0x34844000, 0x37A60004, 0x0C01D456, 0x37A70008, 0x0040282D,
    0x04A10009, 0x00000000, 0x12000031, 0x0000102D, 0x40053000, 0x24A20001,
    0x40823000, 0x0000040F, 0x10000013, 0x00000000, 0x16000011, 0x24A2FFFF,
    0x3C03E001, 0x00021340, 0x00433021, 0x40023000, 0x2442FFFF, 0x40823000,
    0x40850000, 0x40802800, 0x40865000, 0x40801000, 0x40801800, 0x0000040F,
    0x42000002, 0x0000040F, 0x10000019, 0x0000102D, 0x3C02FFFF, 0x26041000,
    0x3442F000, 0x3C067000, 0x00822024, 0xAFA00000, 0x02021024, 0x00042182,
    0x00021182, 0x3484001F, 0x3442001F, 0x34C64000, 0xAFA20004, 0xAFA40008,
    0x40850000, 0x0000182D, 0x40832800, 0x40865000, 0x40821000, 0x40841800,
    0x0000040F, 0x42000002, 0x0000040F, 0x00A0102D, 0xDFBF0020, 0xDFB00010,
    0x03E00008, 0x27BD0030, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000055, 0x80075038, 0x00000056, 0x800750C8, 0x00000057, 0x80075108,
    0x00000058, 0x80075158, 0x00000059, 0x800751A8, 0x00000003, 0x80075330,
};
void *_kTLBRefillHandler = NULL;
void *_kDebugHandler[16] = { NULL };
char **_kExecArg = NULL;
static struct SysEntry SysEntry[8] = {
    { 0x5A, kCopy },
    { 0x5B, TLB_PATCH },
    { 0x54, _kExitTLBHandler },
    { 0x55, NULL },
    { 0x56, NULL },
    { 0x57, NULL },
    { 0x58, NULL },
    { 0x59, NULL },
};
static struct TLBEntry kernelTLB[] = {
    { 0x00000000, 0x70000000, 0x80000007, 0x00000007 },
    { 0x00006000, 0xFFFF8000, 0x00001E1F, 0x00001F1F },
    { 0x00000000, 0x10000000, 0x00400017, 0x00400053 },
    { 0x00000000, 0x10002000, 0x00400097, 0x004000D7 },
    { 0x00000000, 0x10004000, 0x00400117, 0x00400157 },
    { 0x00000000, 0x10006000, 0x00400197, 0x004001D7 },
    { 0x00000000, 0x10008000, 0x00400217, 0x00400257 },
    { 0x00000000, 0x1000A000, 0x00400297, 0x004002D7 },
    { 0x00000000, 0x1000C000, 0x00400313, 0x00400357 },
    { 0x00000000, 0x1000E000, 0x00400397, 0x004003D7 },
    { 0x0001E000, 0x11000000, 0x00440017, 0x00440415 },
    { 0x0001E000, 0x12000000, 0x00480017, 0x00480415 },
    { 0x01FFE000, 0x1E000000, 0x00780017, 0x007C0017 },
};
static struct TLBEntry defaultTLB[] = {
    { 0x0007E000, 0x00080000, 0x0000201F, 0x0000301F },
    { 0x0007E000, 0x00100000, 0x0000401F, 0x0000501F },
    { 0x0007E000, 0x00180000, 0x0000601F, 0x0000701F },
    { 0x001FE000, 0x00200000, 0x0000801F, 0x0000C01F },
    { 0x001FE000, 0x00400000, 0x0001001F, 0x0001401F },
    { 0x001FE000, 0x00600000, 0x0001801F, 0x0001C01F },
    { 0x007FE000, 0x00800000, 0x0002001F, 0x0003001F },
    { 0x007FE000, 0x01000000, 0x0004001F, 0x0005001F },
    { 0x007FE000, 0x01800000, 0x0006001F, 0x0007001F },
    { 0x0007E000, 0x20080000, 0x00002017, 0x00003017 },
    { 0x0007E000, 0x20100000, 0x00004017, 0x00005017 },
    { 0x0007E000, 0x20180000, 0x00006017, 0x00007017 },
    { 0x001FE000, 0x20200000, 0x00008017, 0x0000C017 },
    { 0x001FE000, 0x20400000, 0x00010017, 0x00014017 },
    { 0x001FE000, 0x20600000, 0x00018017, 0x0001C017 },
    { 0x007FE000, 0x20800000, 0x00020017, 0x00030017 },
    { 0x007FE000, 0x21000000, 0x00040017, 0x00050017 },
    { 0x007FE000, 0x21800000, 0x00060017, 0x00070017 },
};
static struct TLBEntry extendTLB[] = {
    { 0x0007E000, 0x30100000, 0x0000403F, 0x0000503F },
    { 0x0007E000, 0x30180000, 0x0000603F, 0x0000703F },
    { 0x001FE000, 0x30200000, 0x0000803F, 0x0000C03F },
    { 0x001FE000, 0x30400000, 0x0001003F, 0x0001403F },
    { 0x001FE000, 0x30600000, 0x0001803F, 0x0001C03F },
    { 0x007FE000, 0x30800000, 0x0002003F, 0x0003003F },
    { 0x007FE000, 0x31000000, 0x0004003F, 0x0005003F },
    { 0x007FE000, 0x31800000, 0x0006003F, 0x0007003F },
};
struct TLBInfo TLBInfo = {
    sizeof(kernelTLB) / sizeof(kernelTLB[0]),
    sizeof(defaultTLB) / sizeof(defaultTLB[0]),
    sizeof(extendTLB) / sizeof(extendTLB[0]),
    0,
    kernelTLB,
    defaultTLB,
    extendTLB,
};

void *SetTLBHandler(void *handler)
{
    _kTLBRefillHandler = handler;
    SetVTLBRefillHandler(1, _kTLBException);
    SetVTLBRefillHandler(2, _kTLBException);
    SetVTLBRefillHandler(3, _kTLBException);
    return handler;
}

void *SetDebugHandler(int cause, void *handler)
{
    void *old;

    if (cause < 1 || cause > 13) {
        return (void *)-1;
    }
    old = _kDebugHandler[cause];
    _kDebugHandler[cause] = handler;
    if (cause >= 1 && cause <= 3) { /* the TLB exceptions, which take the refill vector */
        SetVTLBRefillHandler(cause, _kDebugException);
    } else {
        SetVCommonHandler(cause, _kDebugException);
    }
    return old;
}

/* kCopy in kernel mode */
static int Copy(void *dest, void *src, unsigned int size)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x5A\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

static int kCopy(unsigned int *dest, unsigned int *src, unsigned int size)
{
    unsigned int i;

    for (i = 0; i < size / 4; i++) {
        *dest++ = *src++;
    }
    return 0;
}

/* the patch's entry for system call syscall */
static void *GetEntryAddress(int syscall)
{
    register void *ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x5B\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

/* sets system call syscall to func */
static void setup(int syscall, void *func)
{
    __asm__ __volatile__("addiu $3, $0, 0x74\n\tsyscall" : : : "$2", "$3");
}

void InitTLBFunctions(void)
{
    int i;

    setup(SysEntry[0].syscall, SysEntry[0].func);
    Copy(TLB_PATCH, tlbsrc, sizeof(tlbsrc));
    FlushCache(WRITEBACK_DCACHE);
    FlushCache(INVALIDATE_ICACHE);
    setup(SysEntry[1].syscall, SysEntry[1].func);
    setup(SysEntry[2].syscall, SysEntry[2].func);
    for (i = 3; i < sizeof(SysEntry) / sizeof(SysEntry[0]); i++) {
        setup(SysEntry[i].syscall, GetEntryAddress(SysEntry[i].syscall));
    }
    _kExecArg = GetEntryAddress(3);
}

int PutTLBEntry(unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0, unsigned int EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x55\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int iPutTLBEntry(unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0, unsigned int EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, -0x55\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int _SetTLBEntry(unsigned int index, unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0, unsigned int EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x56\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int SetTLBEntry(unsigned int index, unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0,
                unsigned int EntryLo1)
{
    if (index - 13 >= TLB_ENTRIES - 13) {
        return -1;
    }
    return _SetTLBEntry(index, PageMask, EntryHi, EntryLo0, EntryLo1);
}

int iSetTLBEntry(unsigned int index, unsigned int PageMask, unsigned int EntryHi, unsigned int EntryLo0, unsigned int EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, -0x56\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int GetTLBEntry(unsigned int index, unsigned int *PageMask, unsigned int *EntryHi, unsigned int *EntryLo0, unsigned int *EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x57\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int iGetTLBEntry(unsigned int index, unsigned int *PageMask, unsigned int *EntryHi, unsigned int *EntryLo0, unsigned int *EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, -0x57\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int ProbeTLBEntry(unsigned int EntryHi, unsigned int *PageMask, unsigned int *EntryLo0, unsigned int *EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x58\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int iProbeTLBEntry(unsigned int EntryHi, unsigned int *PageMask, unsigned int *EntryLo0, unsigned int *EntryLo1)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, -0x58\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int ExpandScratchPad(unsigned int page)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x59\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

int InitTLB(void)
{
    if (GetMemorySize() == 0x2000000) {
        return InitTLB32MB();
    }
    return _InitTLB();
}

int InitTLB32MB(void)
{
    register int i __asm__("$25"); /* t9, which the system call stubs leave alone */
    int n;
    int j;
    struct TLBEntry *e;

    kprintf("# TLB spad=0 kernel=1:%d default=%d:%d extended=%d:%d\n", TLBInfo.nKernel - 1, TLBInfo.nKernel,
            TLBInfo.nKernel + TLBInfo.nDefault - 1, TLBInfo.nKernel + TLBInfo.nDefault,
            TLBInfo.nKernel + TLBInfo.nDefault + TLBInfo.nExtended - 1);
    __asm__ __volatile__("mtc0 $0, $6\n\tsync.p");
    i = 0;
    n = TLBInfo.nKernel;
    if (n > TLB_ENTRIES) {
        kprintf("# TLB over flow (1)");
        Exit(1);
    }
    for (e = TLBInfo.kernel; i < n; i++, e++) {
        _SetTLBEntry(i, e->PageMask, e->EntryHi, e->EntryLo0, e->EntryLo1);
    }
    n = i + TLBInfo.nDefault;
    if (n > TLB_ENTRIES) {
        kprintf("# TLB over flow (2)");
        Exit(1);
    }
    for (e = TLBInfo.defaults; i < n; i++, e++) {
        _SetTLBEntry(i, e->PageMask, e->EntryHi, e->EntryLo0, e->EntryLo1);
    }
    TLBInfo.nWired = i;
    __asm__ __volatile__("mtc0 %0, $6\n\tsync.p" : : "r"(i));
    if (TLBInfo.nExtended > 0) {
        n = i + TLBInfo.nExtended;
        if (n > TLB_ENTRIES) {
            kprintf("# TLB over flow (3)");
            Exit(1);
        }
        for (e = TLBInfo.extended; i < n; i++, e++) {
            _SetTLBEntry(i, e->PageMask, e->EntryHi, e->EntryLo0, e->EntryLo1);
        }
    }
    for (j = i; j < TLB_ENTRIES; j++) {
        _SetTLBEntry(j, 0, UNUSED_PAGES + j * 0x2000, 0, 0);
    }
    return i;
}
