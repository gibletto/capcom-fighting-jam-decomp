/* SCE's libkernl: what crt0 leaves to the library, and the kernel's system call table found for GetSystemCallEntry. */
#include "eekernel.h"
#include "sifdev.h"
#include "stddef.h"

#define KERNEL_START ((unsigned int *)0x80000000)
#define KERNEL_END ((unsigned int *)0x80080000)

#define SC_COPY 0x5A         /* Copy's system call */
#define SC_FIND_ADDRESS 0x83 /* FindAddress's */

/* a system call set up to run a routine of ours in kernel mode */
struct SysEntry {
    int syscall;
    void *func;
};

static unsigned int *kFindAddress(unsigned int *start, unsigned int *end, unsigned int value);
static int kCopy(unsigned int *dest, unsigned int *src, unsigned int size);

static unsigned int *_SyscallEntry = 0; /* the kernel's system call table */
static struct SysEntry SysEntry[2] = {
    { SC_FIND_ADDRESS, kFindAddress },
    { SC_COPY, kCopy },
};
int __sce_sema_id = 0;
int __sce_eh_sema_id = 0;

static void supplement_crt0(void)
{
    struct SemaParam sema;
    struct SemaParam eh_sema;

    sema.maxCount = 1;
    sema.initCount = 1;
    eh_sema.maxCount = 1;
    eh_sema.initCount = 1;
    __sce_sema_id = CreateSema(&sema);
    __sce_eh_sema_id = CreateSema(&eh_sema);
}

int __sceKernlGetEhSemaId(void)
{
    return __sce_eh_sema_id;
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

/* the first word from start to end that is value: NULL if none */
static unsigned int *kFindAddress(unsigned int *start, unsigned int *end, unsigned int value)
{
    while (*start != value && start < end) {
        start++;
    }
    if (start >= end) {
        return NULL;
    }
    return start;
}

/* kFindAddress in kernel mode */
static unsigned int *FindAddress(unsigned int *start, unsigned int *end, unsigned int value)
{
    register unsigned int *ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x83\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

/* the kernel's entry of system call syscall */
void *GetSystemCallEntry(int syscall)
{
    void *entry;

    Copy(&entry, _SyscallEntry + syscall, sizeof(entry));
    return entry;
}

static void setup(int syscall, void *func);

/* finds the table: the one address where kFindAddress's and kCopy's entries both sit */
static void InitSystemCallTableAddress(void)
{
    unsigned int *find;
    unsigned int *copy;
    unsigned int *find_table;
    unsigned int *copy_table;

    setup(SysEntry[0].syscall, SysEntry[0].func);
    setup(SysEntry[1].syscall, SysEntry[1].func);
    find = FindAddress(KERNEL_START, KERNEL_END, (unsigned int)kFindAddress);
    copy = FindAddress(KERNEL_START, KERNEL_END, (unsigned int)kCopy);
    find_table = find - SC_FIND_ADDRESS;
    copy_table = copy - SC_COPY;
    while (find_table != copy_table) {
        if (find_table < copy_table) {
            find = FindAddress(find + 1, KERNEL_END, (unsigned int)kFindAddress);
            find_table = find - SC_FIND_ADDRESS;
        } else {
            copy = FindAddress(copy + 1, KERNEL_END, (unsigned int)kCopy);
            copy_table = copy - SC_COPY;
        }
    }
    _SyscallEntry = find_table;
}

/* sets system call syscall to func */
static void setup(int syscall, void *func)
{
    __asm__ __volatile__("addiu $3, $0, 0x74\n\tsyscall" : : : "$2", "$3");
}

void _InitSys(void)
{
    supplement_crt0();
    InitSystemCallTableAddress();
    InitAlarm();
    InitTimer(2);
    StartTimerSystemTime();
    InitThread();
    InitExecPS2();
    InitTLBFunctions();
    sceSifInitRebootNotify();
}
