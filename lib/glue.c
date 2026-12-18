/* SCE's libkernl: newlib's system calls (the console through the tty), and the vertical blank waits. */
#include "eekernel.h"
#include "eeregs.h"
#include "errno.h"
#include "stat.h"
#include "unistd.h"

static int ttyinit = 0; /* the tty is set up */

void sceResetttyinit(void)
{
    ttyinit = 0;
}

void VSync(void)
{
    int intr;

    intr = DIntr();
    *I_STAT = 1 << INTC_VBLANK_S;
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
    while (!(*I_STAT & (1 << INTC_VBLANK_S))) {
    }
    intr = DIntr();
    *I_STAT = 1 << INTC_VBLANK_S;
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
}

long VSync2(void)
{
    volatile int flag;
    volatile unsigned long csr;
    int intr;

    flag = 0;
    SetVSyncFlag(&flag, &csr);
    intr = DIntr();
    *I_STAT = 1 << INTC_VBLANK_S;
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
    while (!(*I_STAT & (1 << INTC_VBLANK_S)) && flag == 0) {
    }
    intr = DIntr();
    *I_STAT = 1 << INTC_VBLANK_S;
    __asm__ __volatile__("sync");
    if (intr) {
        EIntr();
    }
    return csr;
}

int write(int fd, const void *buf, unsigned int cnt)
{
    if (fd == 1 || fd == 2) {
        if (!ttyinit) {
            if (!sceTtyInit()) {
                return -1;
            }
            ttyinit = 1;
        }
        return sceTtyWrite(buf, cnt);
    }
    return -1;
}

int read(int fd, void *buf, unsigned int cnt)
{
    if (fd == 0) {
        if (!ttyinit) {
            if (!sceTtyInit()) {
                return -1;
            }
            ttyinit = 1;
        }
        return sceTtyRead(buf, cnt);
    }
    return -1;
}

int open(const char *path, int flags)
{
    *__errno() = EIO;
    return -1;
}

int close(int fd)
{
    return -1;
}

int ioctl(int fd, int request, void *arg)
{
    return -1;
}

long lseek(int fd, long pos, int whence)
{
    return -1;
}

void *sbrk(unsigned int incr)
{
    static char *heap_ptr = &_end;
    unsigned int status;
    unsigned int intr;
    char *old;
    char *top;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(intr));
    intr &= STATUS_EIE;
    if (intr) {
        do {
            __asm__ __volatile__("di");
            __asm__ __volatile__("sync.p");
            __asm__ __volatile__("mfc0 %0, $12" : "=r"(status));
        } while (status & STATUS_EIE);
    }
    top = heap_ptr + incr;
    if ((char *)EndOfHeap() < top) {
        *__errno() = ENOMEM;
        if (intr) {
            __asm__ __volatile__("ei");
        }
        return (void *)-1;
    }
    old = heap_ptr;
    heap_ptr = top;
    if (intr) {
        __asm__ __volatile__("ei");
    }
    return old;
}

int isatty(int fd)
{
    return 1;
}

int fstat(int fd, struct stat *pstat)
{
    pstat->st_mode = S_IFCHR;
    pstat->st_blksize = 0;
    return 0;
}

int getpid(void)
{
    return 1;
}

int kill(int pid, int sig)
{
    if (pid == 1) {
        Exit(sig);
    }
    return 0;
}

int stat(const char *path, struct stat *pstat)
{
    *__errno() = EIO;
    return -1;
}

int unlink(const char *path)
{
    *__errno() = EIO;
    return -1;
}
