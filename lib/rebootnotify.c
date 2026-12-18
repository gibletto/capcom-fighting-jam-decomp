/* SCE's libkernl: the handlers told of the IOP's reboot, before it and after it. */
#include "eekernel.h"
#include "sifdev.h"
#include "stddef.h"
#include "string.h"

#define SYS_NOTIFY_MAX 32          /* the system's table */
#define NOTIFY_SYSTEM 0x80000000   /* a position's flag: in the system's table */
#define NOTIFY_ERROR 0x80000000    /* sceSifAddRebootNotifyHandler's error flag */
#define SIF_ENOBUFS 105            /* errno's ENOBUFS: the position is past its table */

static REBOOT_NOTIFY *g_pUserRebootBuf = NULL;
static int g_iUserRebootSize = 0;
static REBOOT_NOTIFY g_SysRebootBuf[SYS_NOTIFY_MAX];

void sceSifInitRebootNotify(void)
{
    g_pUserRebootBuf = NULL;
    g_iUserRebootSize = 0;
    memset(g_SysRebootBuf, 0, sizeof(g_SysRebootBuf));
}

REBOOT_NOTIFY *sceSifSetRebootNotifyBuffer(REBOOT_NOTIFY *buf, int size)
{
    REBOOT_NOTIFY *old;
    int intr;

    intr = DIntr();
    old = g_pUserRebootBuf;
    g_pUserRebootBuf = buf;
    g_iUserRebootSize = size;
    memset(buf, 0, size * sizeof(*buf));
    if (intr) {
        EIntr();
    }
    return old;
}

int sceSifAddRebootNotifyHandler(unsigned int pos, REBOOT_HANDLER func, void *data)
{
    REBOOT_NOTIFY *table;
    unsigned int max;
    int intr;

    if (pos & NOTIFY_SYSTEM) {
        pos &= ~NOTIFY_SYSTEM;
        table = g_SysRebootBuf;
        max = SYS_NOTIFY_MAX;
    } else {
        table = g_pUserRebootBuf;
        max = g_iUserRebootSize;
    }
    if (pos >= max) {
        return NOTIFY_ERROR | SIF_ENOBUFS;
    }
    intr = DIntr();
    table[pos].func = func;
    table[pos].data = data;
    table[pos].gp = GetGP();
    if (intr) {
        EIntr();
    }
    return 0;
}

int sceSifRemoveRebootNotifyHandler(unsigned int pos)
{
    REBOOT_NOTIFY *table;
    unsigned int max;

    if (pos & NOTIFY_SYSTEM) {
        pos &= ~NOTIFY_SYSTEM;
        table = g_SysRebootBuf;
        max = SYS_NOTIFY_MAX;
    } else {
        table = g_pUserRebootBuf;
        max = g_iUserRebootSize;
    }
    if (pos >= max) {
        return -SIF_ENOBUFS;
    }
    table[pos].func = NULL;
    return 0;
}

void sceSifExecNotifyHandler(int system, int mode)
{
    REBOOT_NOTIFY *table;
    int max;
    void *gp;
    int i;

    if (system) {
        table = g_SysRebootBuf;
        max = SYS_NOTIFY_MAX;
    } else {
        table = g_pUserRebootBuf;
        max = g_iUserRebootSize;
    }
    gp = GetGP();
    for (i = 0; i < max; i++) {
        if (table[i].func != NULL) {
            SetGP(table[i].gp);
            table[i].func(mode, table[i].data);
        }
    }
    SetGP(gp);
}
