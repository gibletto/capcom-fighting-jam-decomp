/* SCE's libkernl: ExecPS2, LoadExecPS2, ExecOSD and Exit, which hand the kernel their arguments and shut the
   library down first. */
#include "eekernel.h"
#include "string.h"

#define ARG_MAX 15 /* the arguments the kernel's area has room for, with the name */

/* a system call set up to run a routine of ours in kernel mode */
struct SysEntry {
    int syscall;
    void *func;
};

static int kCopy(char *dest, char *src, unsigned int size);

static struct SysEntry SysEntry[1] = {
    { 0x5A, kCopy },
};

/* kCopy in kernel mode */
static int Copy(void *dest, void *src, unsigned int size)
{
    register int ret __asm__("$2");

    __asm__ __volatile__("addiu $3, $0, 0x5A\n\tsyscall" : "=r"(ret) : : "$3");
    return ret;
}

static int kCopy(char *dest, char *src, unsigned int size)
{
    unsigned int i;

    for (i = 0; i < size; i++) {
        *dest++ = *src++;
    }
    return 0;
}

/* sets system call syscall to func */
static void setup(int syscall, void *func)
{
    __asm__ __volatile__("addiu $3, $0, 0x74\n\tsyscall" : : : "$2", "$3");
}

/* copies name and the arguments into the kernel's argument area: the pointers, then the strings after them;
   returns the name's copy */
static char *SetArg(const char *name, int argc, char *argv[])
{
    char **arg = _kExecArg;
    char *str = (char *)(arg + ARG_MAX + 1);
    char *ret = str;
    int len;
    int i;

    setup(SysEntry[0].syscall, SysEntry[0].func);
    if (argc > ARG_MAX) {
        argc = ARG_MAX;
    }
    Copy(arg++, &str, sizeof(str));
    len = strlen(name) + 1;
    Copy(str, (void *)name, len);
    str += len;
    for (i = 0; i < argc; i++) {
        Copy(arg++, &str, sizeof(str));
        len = strlen(argv[i]) + 1;
        Copy(str, argv[i], len);
        str += len;
    }
    return ret;
}

static void TerminateLibrary(void)
{
    InitTLB();
}

int ExecPS2(void *entry, void *gp, int argc, char *argv[])
{
    SetArg("", argc, argv);
    TerminateLibrary();
    return _ExecPS2(entry, gp, argc, _kExecArg + 1);
}

void LoadExecPS2(const char *name, int argc, char *argv[])
{
    char *path = SetArg(name, argc, argv);

    TerminateLibrary();
    _LoadExecPS2(path, argc, _kExecArg + 1);
}

void Exit(int status)
{
    TerminateLibrary();
    _Exit(status);
}

void ExecOSD(int argc, char *argv[])
{
    SetArg("", argc, argv);
    TerminateLibrary();
    _ExecOSD(argc, _kExecArg + 1);
}
