/* SCE's libkernl: the EE's file I/O, each call a SIF RPC to the IOP's file server (filestub). */
#include "eekernel.h"
#include "sceerrno.h"
#include "sif.h"
#include "sifcmd.h"
#include "sifdev.h"
#include "sifrpc.h"
#include "stdarg.h"
#include "stddef.h"
#include "string.h"

#define UNCACHED(p) ((void *)((unsigned int)(p) | 0x20000000))

/* a field of a reply, copied out whatever its alignment */
#define FS_GET(v, p) memcpy(&(v), (p), sizeof(v))

#define SCE_FS_MAXNAME 1024
#define FS_IOBS 32       /* the files and directories open at once */
#define FS_QUEUE 32      /* the no-wait calls in flight */
#define FS_RCVBUF 0x440  /* one of the buffers the IOP's replies arrive in */
#define FS_DATA_MAX 1024 /* the most an ioctl or devctl moves each way */

#define FS_IOB_USED 0x10000000 /* the flags of an iob taken while its open is on the way */
#define FS_UNCACHED 0x20000000 /* sceRead and sceWrite: the buffer is not in the data cache */

#define FS_RPC_SERVER 0x80000001
#define FS_CMD_RCV (SIF_CMDI_SYSTEM | 0x11)      /* a call's reply */
#define FS_CMD_POWEROFF (SIF_CMDI_SYSTEM | 0x13) /* the power button */

/* the file server's functions */
enum {
    FS_OPEN,
    FS_CLOSE,
    FS_READ,
    FS_WRITE,
    FS_LSEEK,
    FS_IOCTL,
    FS_REMOVE,
    FS_MKDIR,
    FS_RMDIR,
    FS_DOPEN,
    FS_DCLOSE,
    FS_DREAD,
    FS_GETSTAT,
    FS_CHSTAT,
    FS_FORMAT,
    FS_ADDDRV,
    FS_DELDRV,
    FS_RENAME,
    FS_CHDIR,
    FS_SYNC,
    FS_MOUNT,
    FS_UMOUNT,
    FS_LSEEK64,
    FS_DEVCTL,
    FS_SYMLINK,
    FS_READLINK,
    FS_IOCTL2,
    FS_POWEROFF,
    FS_INIT = 0xFF
};

/* an open file or directory: the IOP's descriptor and the open's flags, 0 when free */
typedef struct {
    int fd;
    int flags;
    int unused[2];
} FS_IOB;

/* each call's packet starts with where its result goes and whom to wake when it is there */
typedef struct {
    int semid; /* negated for a no-wait call: nobody waits */
    void *ret;
    int retsize;
} FS_HDR;

typedef struct {
    FS_HDR h;
    int flag;
    int mode;
    char name[SCE_FS_MAXNAME];
    int iob;
} FS_OPEN_PKT;

typedef struct {
    FS_HDR h;
    int fd;
    int iob;
} FS_CLOSE_PKT;

typedef struct {
    FS_HDR h;
    int fd;
    int offset;
    int whence;
    int iob;
} FS_LSEEK_PKT;

typedef struct {
    FS_HDR h;
    int fd;
    long offset;
    int whence;
    int iob;
} FS_LSEEK64_PKT;

typedef struct {
    FS_HDR h;
    int fd;
    void *buf;
    int size;
    int unused;
    int iob;
} FS_READ_PKT;

/* the bytes up to the buffer's first 16-byte line go in the packet: the DMA only moves whole lines */
typedef struct {
    FS_HDR h;
    int fd;
    const void *buf;
    int size;
    int head;
    char head_data[16];
    int iob;
} FS_WRITE_PKT;

typedef struct {
    FS_HDR h;
    int fd;
    int cmd;
    char arg[FS_DATA_MAX];
    void *buf;
    unsigned int buflen;
    unsigned int arglen;
} FS_IOCTL_PKT;

/* the calls that take only a name */
typedef struct {
    FS_HDR h;
    char name[SCE_FS_MAXNAME];
} FS_NAME_PKT;

typedef struct {
    FS_HDR h;
    int mode;
    char name[SCE_FS_MAXNAME];
} FS_MKDIR_PKT;

typedef struct {
    FS_HDR h;
    struct sce_stat *buf;
    unsigned char name[SCE_FS_MAXNAME];
} FS_GETSTAT_PKT;

typedef struct {
    FS_HDR h;
    int cbit;
    struct sce_stat stat;
    unsigned char name[SCE_FS_MAXNAME];
} FS_CHSTAT_PKT;

typedef struct {
    FS_HDR h;
    char dev[SCE_FS_MAXNAME];
    char blockdev[SCE_FS_MAXNAME];
    char arg[SCE_FS_MAXNAME];
    int arglen;
} FS_FORMAT_PKT;

typedef struct {
    FS_HDR h;
    char fsname[SCE_FS_MAXNAME];
    char devname[SCE_FS_MAXNAME];
    char arg[SCE_FS_MAXNAME];
    int flag;
    int arglen;
} FS_MOUNT_PKT;

typedef struct {
    FS_HDR h;
    void *device;
} FS_ADDDRV_PKT;

/* sceRename and sceSymlink */
typedef struct {
    FS_HDR h;
    char old[SCE_FS_MAXNAME];
    char new[SCE_FS_MAXNAME];
} FS_RENAME_PKT;

typedef struct {
    FS_HDR h;
    int unused;
    int flag;
    char name[SCE_FS_MAXNAME];
} FS_SYNC_PKT;

typedef struct {
    FS_HDR h;
    char name[SCE_FS_MAXNAME];
    char arg[FS_DATA_MAX];
    int cmd;
    unsigned int arglen;
    void *buf;
    unsigned int buflen;
} FS_DEVCTL_PKT;

typedef struct {
    FS_HDR h;
    unsigned int buflen;
    char *buf;
    char name[SCE_FS_MAXNAME];
} FS_READLINK_PKT;

typedef union {
    FS_HDR h;
    FS_OPEN_PKT open;
    FS_CLOSE_PKT close;
    FS_LSEEK_PKT lseek;
    FS_LSEEK64_PKT lseek64;
    FS_READ_PKT read;
    FS_WRITE_PKT write;
    FS_IOCTL_PKT ioctl;
    FS_NAME_PKT name;
    FS_MKDIR_PKT mkdir;
    FS_GETSTAT_PKT getstat;
    FS_CHSTAT_PKT chstat;
    FS_FORMAT_PKT format;
    FS_MOUNT_PKT mount;
    FS_ADDDRV_PKT adddrv;
    FS_RENAME_PKT rename;
    FS_SYNC_PKT sync;
    FS_DEVCTL_PKT devctl;
    FS_READLINK_PKT readlink;
} FS_PKT;

/* sceRead's reply, after its result: the bytes outside the buffer's whole lines, which the DMA does not move */
typedef struct {
    int head;
    int tail;
    char *head_dest;
    char *tail_dest;
    char head_data[64];
    char tail_data[64];
} FS_READ_RCV;

typedef struct {
    void (*func)(void *);
    void *arg;
} FS_POFF;

void _sceFs_Rcv_Intr(void *pkt, void *arg);
int sceFsInit(void);

static void *ip0;
static FS_PKT _send_data __attribute__((aligned(64)));
static int _rcv_data_rpc[16] __attribute__((aligned(64)));
static char _rcv_data_cmd[2][FS_RCVBUF] __attribute__((aligned(64)));
static FS_IOB _iob[FS_IOBS];
static sceSifClientData _cd;
static char _fsversion[4];
static int _sif_FsRcv_Data __attribute__((aligned(64)));
static FS_POFF _sif_FsPoff_Data __attribute__((aligned(64)));
static void *sceCbPoff_Gp __attribute__((aligned(64)));

/* the semaphores of the no-wait calls in flight; _sceFs_Rcv_Intr frees each as its reply comes */
volatile int _sceFs_q[FS_QUEUE] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};
static int ee_retbuf_sel = 0;
static int _fs_init = 0;
static int _fs_rcv_bufdbl = 0;
static int _fs_semid = -1;
static int _fs_iob_semid = -1;
static int _fs_fsq_semid = -1;

extern char __ps2_klibinfo__[];
static char *_fswildcard;

void _sceFsIobSemaMK(void)
{
    struct SemaParam sp;

    if (_fs_iob_semid == -1) {
        sp.initCount = 1;
        sp.maxCount = 1;
        sp.option = 0;
        _fs_iob_semid = CreateSema(&sp);
        _fs_fsq_semid = CreateSema(&sp);
    }
}

FS_IOB *new_iob(void)
{
    FS_IOB *iob;

    _sceFsIobSemaMK();
    WaitSema(_fs_iob_semid);
    for (iob = _iob; iob < &_iob[FS_IOBS]; iob++) {
        if (iob->flags == 0) {
            iob->flags = FS_IOB_USED;
            SignalSema(_fs_iob_semid);
            return iob;
        }
    }
    SignalSema(_fs_iob_semid);
    return NULL;
}

FS_IOB *get_iob(int fd)
{
    FS_IOB *iob;

    _sceFsIobSemaMK();
    WaitSema(_fs_iob_semid);
    if ((unsigned int)fd >= FS_IOBS) {
        SignalSema(_fs_iob_semid);
        return NULL;
    }
    iob = &_iob[fd];
    SignalSema(_fs_iob_semid);
    return iob;
}

/* SIF command handler for a call's reply: copies its result and any data out, then wakes the caller */
void _sceFs_Rcv_Intr(void *pkt, void *arg)
{
    int semid;
    int cmd;
    void *dest;
    int size;
    void *data;
    unsigned int len;
    FS_READ_RCV *rr;
    char *buf;
    char *p;
    char *u;
    int i;

    ee_retbuf_sel = (_fs_rcv_bufdbl != 0) ? ((sceSifCmdHdr *)pkt)->opt : 0;
    buf = UNCACHED(_rcv_data_cmd[ee_retbuf_sel]);
    FS_GET(semid, buf);
    FS_GET(cmd, buf + 4);
    FS_GET(dest, buf + 8);
    FS_GET(size, buf + 12);
    if (semid >= 0) {
        memcpy(dest, buf + 16, size);
    }
    switch (cmd) {
    case FS_READ:
        rr = (FS_READ_RCV *)(buf + 20);
        if (rr->head > 0) {
            p = rr->head_dest;
            u = UNCACHED(p);
            for (i = 0; i < rr->head; i++) {
                p[i] = u[i] = rr->head_data[i];
            }
        }
        if (rr->tail > 0) {
            p = rr->tail_dest;
            u = UNCACHED(p);
            for (i = 0; i < rr->tail; i++) {
                p[i] = u[i] = rr->tail_data[i];
            }
        }
        break;
    case FS_DREAD:
        if (*(int *)dest > 0) {
            FS_GET(data, buf + 20);
            memcpy(data, buf + 24, sizeof(struct sce_dirent));
        }
        break;
    case FS_GETSTAT:
        FS_GET(data, buf + 20);
        memcpy(data, buf + 24, sizeof(struct sce_stat));
        break;
    case FS_DEVCTL:
    case FS_READLINK:
    case FS_IOCTL2:
        FS_GET(data, buf + 20);
        FS_GET(len, buf + 24);
        if (len > FS_DATA_MAX) {
            len = FS_DATA_MAX;
        }
        memcpy(data, buf + 28, len);
        break;
    }
    if (semid < 0) {
        semid = -semid;
        for (i = 0; i < FS_QUEUE; i++) {
            if (_sceFs_q[i] == semid) {
                _sceFs_q[i] = -1;
                break;
            }
        }
    } else {
        iSignalSema(semid);
    }
}

void _sceFsSemInit(void)
{
    struct SemaParam sp;

    if (_fs_semid == -1) {
        sp.initCount = 1;
        sp.maxCount = 1;
        sp.option = 0;
        _fs_semid = CreateSema(&sp);
    }
}

int _sceFsWaitS(int cmd)
{
    _sceFsSemInit();
    WaitSema(_fs_semid);
    return 0;
}

static void _sceFsSigSema(void)
{
    SignalSema(_fs_semid);
}

void *scePowerOffHandler(void (*func)(void *), void *addr)
{
    FS_POFF *p = &_sif_FsPoff_Data;
    void *old;
    int oldei;

    _sceFsWaitS(FS_POWEROFF);
    if (!_fs_init) {
        sceFsInit();
    }
    oldei = DIntr();
    old = p->func;
    p->arg = addr;
    p->func = func;
    /* the caller's gp, for the handler; the assembler leaves the store where it is */
    __asm__ __volatile__(".set noreorder\n\tsw $gp, %0\n\t.set reorder" : "=m"(sceCbPoff_Gp));
    if (oldei) {
        EIntr();
    }
    _sceFsSigSema();
    return old;
}

void _sceFs_Poff_Intr(void *pkt, void *arg)
{
    FS_POFF *p = arg;
    void *gp;

    if (p->func != NULL) {
        __asm__ __volatile__("move %0, $gp\n\tlw $gp, %1" : "=&r"(gp) : "m"(sceCbPoff_Gp));
        p->func(p->arg);
        __asm__ __volatile__("move $gp, %0" : : "r"(gp));
    }
    ExitHandler();
}

int sceFsInit(void)
{
    static void *rcv_adr[2];
    FS_POFF *poff = &_sif_FsPoff_Data;
    FS_IOB *iob;
    int oldei;
    int mode;
    int i;

    sceSifInitRpc(0);
    poff->func = NULL;
    poff->arg = NULL;
    oldei = DIntr();
    sceSifAddCmdHandler(FS_CMD_RCV, (sceSifCmdHandler)_sceFs_Rcv_Intr, &_sif_FsRcv_Data);
    sceSifAddCmdHandler(FS_CMD_POWEROFF, (sceSifCmdHandler)_sceFs_Poff_Intr, poff);
    if (oldei) {
        EIntr();
    }
    while (1) {
        if (sceSifBindRpc(&_cd, FS_RPC_SERVER, 0) < 0) {
            return -1;
        }
        if (_cd.serve != NULL) {
            break;
        }
        i = 0x100000; /* a while before the next try */
        while (i--) {
        }
    }
    _sceFsIobSemaMK();
    WaitSema(_fs_iob_semid);
    for (iob = _iob; iob < &_iob[FS_IOBS]; iob++) {
        iob->flags = 0;
    }
    SignalSema(_fs_iob_semid);
    rcv_adr[0] = _rcv_data_cmd[0];
    rcv_adr[1] = _rcv_data_cmd[1];
    if (sceSifCallRpc(&_cd, FS_INIT, 0, rcv_adr, sizeof(rcv_adr), _rcv_data_rpc, 8, NULL, NULL) < 0) {
        return -SCE_ECALLMISS;
    }
    FS_GET(_fsversion, UNCACHED(_rcv_data_rpc));
    FS_GET(mode, UNCACHED(&_rcv_data_rpc[1]));
    _fs_rcv_bufdbl = mode == 2;
    _fs_init = 1;
    return 0;
}

int _fs_version(void)
{
    char *kver = &__ps2_klibinfo__[12];

    return memcmp(_fsversion, kver, 4) != 0 && memcmp(_fsversion, _fswildcard, 4) != 0 && memcmp(kver, _fswildcard, 4) != 0;
}

int sceFsReset(void)
{
    _fs_init = 0;
    memset(_fsversion, 0, sizeof(_fsversion));
    return 0;
}

int sceOpen(const char *filename, int flag, ...)
{
    FS_OPEN_PKT *p = &_send_data.open;
    struct SemaParam sp;
    va_list ap;
    int ret;
    FS_IOB *iob;
    int mode;
    int semid;
    int r;
    int i;

    _sceFsWaitS(FS_OPEN);
    if (!_fs_init) {
        sceFsInit();
    }
    if (_fs_version()) {
        _sceFsSigSema();
        return -SCE_EVERSIONMISS;
    }
    iob = new_iob();
    if (iob == NULL) {
        _sceFsSigSema();
        return -SCE_ENODEV;
    }
    va_start(ap, flag);
    mode = va_arg(ap, int);
    va_end(ap);
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = filename[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
    }
    p->flag = flag & 0x7FFFFFFF;
    p->mode = mode;
    p->iob = iob - _iob;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_OPEN, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    r = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (r == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    if (ret < 0) {
        WaitSema(_fs_iob_semid);
        iob->flags = 0;
        SignalSema(_fs_iob_semid);
        return ret;
    }
    r = iob - _iob; /* the descriptor is the iob's index */
    WaitSema(_fs_iob_semid);
    iob->fd = ret;
    iob->flags |= flag;
    SignalSema(_fs_iob_semid);
    return r;
}

int sceClose(int fd)
{
    FS_CLOSE_PKT *p = &_send_data.close;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int semid;
    int ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_CLOSE);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    p->fd = iob->fd;
    p->iob = iob - _iob;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_CLOSE, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    iob->flags = 0;
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    if (ret < 0) {
        return ret;
    }
    return 0;
}

int sceLseek(int fd, int offset, int whence)
{
    FS_LSEEK_PKT *p = &_send_data.lseek;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int flags;
    int semid;
    int ok;
    int q;

    iob = get_iob(fd);
    _sceFsWaitS(FS_LSEEK);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    flags = iob->flags;
    p->fd = iob->fd;
    p->offset = offset;
    p->whence = whence;
    p->iob = iob - _iob;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (flags & SCE_NOWAIT) {
        WaitSema(_fs_fsq_semid);
        for (q = 0; q < FS_QUEUE; q++) {
            if (_sceFs_q[q] == -1) {
                _sceFs_q[q] = p->h.semid;
                p->h.semid = -p->h.semid;
                break;
            }
        }
        SignalSema(_fs_fsq_semid);
    }
    if (sceSifCallRpc(&_cd, FS_LSEEK, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    if (flags & SCE_NOWAIT) {
        DeleteSema(semid);
        return 0;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceRead(int fd, void *buf, int nbyte)
{
    FS_READ_PKT *p = &_send_data.read;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int flags;
    int semid;
    int ok;
    int q;

    iob = get_iob(fd);
    _sceFsWaitS(FS_READ);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    flags = iob->flags;
    p->fd = iob->fd;
    p->iob = iob - _iob;
    p->buf = buf;
    p->size = nbyte;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (flags & SCE_NOWAIT) {
        WaitSema(_fs_fsq_semid);
        for (q = 0; q < FS_QUEUE; q++) {
            if (_sceFs_q[q] == -1) {
                _sceFs_q[q] = p->h.semid;
                p->h.semid = -p->h.semid;
                break;
            }
        }
        SignalSema(_fs_fsq_semid);
    }
    if (!(flags & FS_UNCACHED)) {
        sceSifWriteBackDCache(buf, nbyte);
    }
    sceSifWriteBackDCache(p, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_READ, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    if (flags & SCE_NOWAIT) {
        DeleteSema(semid);
        return 0;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceWrite(int fd, const void *buf, int nbyte)
{
    FS_WRITE_PKT *p = &_send_data.write;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int flags;
    int semid;
    int ok;
    int q;
    int head;
    int i;

    iob = get_iob(fd);
    _sceFsWaitS(FS_WRITE);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    flags = iob->flags;
    p->fd = iob->fd;
    p->iob = iob - _iob;
    p->size = nbyte;
    p->buf = buf;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (flags & SCE_NOWAIT) {
        WaitSema(_fs_fsq_semid);
        for (q = 0; q < FS_QUEUE; q++) {
            if (_sceFs_q[q] == -1) {
                _sceFs_q[q] = p->h.semid;
                p->h.semid = -p->h.semid;
                break;
            }
        }
        SignalSema(_fs_fsq_semid);
    }
    /* the bytes before the buffer's first 16-byte boundary go in the packet */
    if (((unsigned int)buf & 0xF) == 0) {
        head = 0;
    } else {
        head = ((unsigned int)buf >> 4 << 4) + 16 - (unsigned int)buf;
    }
    if (nbyte < head) {
        head = nbyte;
    }
    if (!(flags & FS_UNCACHED)) {
        sceSifWriteBackDCache((void *)buf, nbyte);
    }
    buf = UNCACHED(buf);
    p->head = head;
    for (i = 0; i < head; i++) {
        p->head_data[i] = ((char *)buf)[i];
    }
    if (sceSifCallRpc(&_cd, FS_WRITE, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    if (flags & SCE_NOWAIT) {
        DeleteSema(semid);
        return 0;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

/* Sends request req with arg to fd's device and waits for its answer; SCE_FS_EXECUTING and requests 2 and 3
   are answered here. */
int sceIoctl(int fd, int req, void *arg)
{
    FS_IOCTL_PKT *p = &_send_data.ioctl;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int semid;
    int ok;
    int i;
    int wait = 1; /* wait for the answer */

    iob = get_iob(fd);
    _sceFsWaitS(FS_IOCTL);
    ip0 = arg;
    if (!_fs_init) {
        sceFsInit();
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    p->buf = NULL;
    p->buflen = 0;
    switch (req) {
    case SCE_FS_EXECUTING:
        WaitSema(_fs_fsq_semid);
        for (i = 0; i < FS_QUEUE; i++) {
            if (_sceFs_q[i] != -1) {
                break;
            }
        }
        if (i == FS_QUEUE) {
            *(int *)ip0 = 0;
        } else {
            *(int *)ip0 = 1;
        }
        SignalSema(_fs_fsq_semid);
        _sceFsSigSema();
        return 0;
    case 2:
        *(int *)arg = *(int *)UNCACHED(&_rcv_data_cmd[ee_retbuf_sel][16]);
        _sceFsSigSema();
        return 0;
    case 3:
        *(long *)arg = *(long *)UNCACHED(&_rcv_data_cmd[ee_retbuf_sel][16]);
        _sceFsSigSema();
        return 0;
    }
    p->fd = iob->fd;
    p->cmd = req;
    if (arg == NULL) {
        p->arglen = 0;
    } else {
        p->arglen = FS_DATA_MAX;
        memcpy(p->arg, arg, FS_DATA_MAX);
    }
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    sceSifWriteBackDCache(&_send_data, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_IOCTL, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    if (wait) {
        WaitSema(semid);
    }
    DeleteSema(semid);
    return ret;
}

int sceIoctl2(int fd, int req, void *arg, unsigned int arglen, void *buf, unsigned int buflen)
{
    FS_IOCTL_PKT *p = &_send_data.ioctl;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int semid;
    int ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_IOCTL2);
    if (!_fs_init) {
        sceFsInit();
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    if (arglen > FS_DATA_MAX || buflen > FS_DATA_MAX) {
        _sceFsSigSema();
        return -SCE_EINVAL;
    }
    if (arg == NULL) {
        p->arglen = 0;
    } else {
        memcpy(p->arg, arg, arglen);
    }
    p->fd = iob->fd;
    p->cmd = req;
    p->arglen = arglen;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->buflen = buflen;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    p->buf = buf;
    p->h.semid = semid;
    sceSifWriteBackDCache(&_send_data, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_IOCTL2, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

/* the calls that send only a name */
int _sceCallCode(const char *name, int cmd)
{
    FS_NAME_PKT *p = &_send_data.name;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(cmd);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = name[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
        i = SCE_FS_MAXNAME - 1;
    }
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, cmd, 0, &_send_data, offsetof(FS_NAME_PKT, name) + i + 1, _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceRemove(const char *name)
{
    return _sceCallCode(name, FS_REMOVE);
}

int sceMkdir(const char *name, int mode)
{
    FS_MKDIR_PKT *p = &_send_data.mkdir;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_MKDIR);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = name[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
        i = SCE_FS_MAXNAME - 1;
    }
    p->mode = mode;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_MKDIR, 0, &_send_data, offsetof(FS_MKDIR_PKT, name) + i + 1, _rcv_data_rpc, 4, NULL, NULL) <
        0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceRmdir(const char *name)
{
    return _sceCallCode(name, FS_RMDIR);
}

int sceFormat(const char *dev, const char *blockdev, void *arg, int arglen)
{
    FS_FORMAT_PKT *p = &_send_data.format;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_FORMAT);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->dev[i] = dev[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->dev[SCE_FS_MAXNAME - 1] = '\0';
    }
    if (blockdev == NULL) {
        p->blockdev[0] = '\0';
    } else {
        for (i = 0; i < SCE_FS_MAXNAME; i++) {
            if ((p->blockdev[i] = blockdev[i]) == '\0') {
                break;
            }
        }
        if (i == SCE_FS_MAXNAME) {
            p->blockdev[SCE_FS_MAXNAME - 1] = '\0';
        }
    }
    if (arglen > SCE_FS_MAXNAME) {
        _sceFsSigSema();
        return -SCE_E2BIG;
    }
    for (i = 0; i < arglen; i++) {
        p->arg[i] = ((char *)arg)[i];
    }
    p->arglen = arglen;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    sceSifWriteBackDCache(&_send_data, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_FORMAT, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceAddDrv(void *device)
{
    FS_ADDDRV_PKT *p = &_send_data.adddrv;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;

    _sceFsWaitS(FS_ADDDRV);
    if (!_fs_init) {
        sceFsInit();
    }
    p->device = device;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_ADDDRV, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -1;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -1;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceDelDrv(const char *name)
{
    return _sceCallCode(name, FS_DELDRV);
}

int sceDopen(const char *name)
{
    FS_IOB *iob;
    int ret;

    _sceFsWaitS(FS_DOPEN);
    if (!_fs_init) {
        sceFsInit();
    }
    _sceFsSigSema();
    iob = new_iob();
    if (iob == NULL) {
        return -SCE_ENODEV;
    }
    ret = _sceCallCode(name, FS_DOPEN);
    if (ret < 0) {
        WaitSema(_fs_iob_semid);
        iob->flags = 0;
        SignalSema(_fs_iob_semid);
        return ret;
    }
    WaitSema(_fs_iob_semid);
    iob->fd = ret;
    ret = iob - _iob;
    SignalSema(_fs_iob_semid);
    return ret;
}

int sceDclose(int fd)
{
    FS_CLOSE_PKT *p = &_send_data.close;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int semid;
    int ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_DCLOSE);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    p->fd = iob->fd;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_DCLOSE, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    iob->flags = 0;
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    if (ret < 0) {
        return ret;
    }
    return 0;
}

int sceDread(int fd, struct sce_dirent *buf)
{
    FS_READ_PKT *p = &_send_data.read;
    struct SemaParam sp;
    int ret;
    FS_IOB *iob;
    int semid;
    int ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_DREAD);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    p->buf = buf;
    p->fd = iob->fd;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_DREAD, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        WaitSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceGetstat(const char *name, struct sce_stat *buf)
{
    FS_GETSTAT_PKT *p = &_send_data.getstat;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_GETSTAT);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = name[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
        i = SCE_FS_MAXNAME - 1;
    }
    p->buf = buf;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_GETSTAT, 0, &_send_data, offsetof(FS_GETSTAT_PKT, name) + i + 1, _rcv_data_rpc, 4, NULL,
                      NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceChstat(const char *name, struct sce_stat *buf, unsigned int cbit)
{
    FS_CHSTAT_PKT *p = &_send_data.chstat;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_CHSTAT);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = name[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
        i = SCE_FS_MAXNAME - 1;
    }
    p->stat = *buf;
    p->cbit = cbit;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    sceSifWriteBackDCache(&_send_data, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_CHSTAT, 0, &_send_data, offsetof(FS_CHSTAT_PKT, name) + i + 1, _rcv_data_rpc, 4, NULL, NULL) <
        0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceRename(const char *old, const char *new)
{
    FS_RENAME_PKT *p = &_send_data.rename;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_RENAME);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->old[i] = old[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->old[SCE_FS_MAXNAME - 1] = '\0';
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->new[i] = new[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->new[SCE_FS_MAXNAME - 1] = '\0';
    }
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    sceSifWriteBackDCache(&_send_data, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_RENAME, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceChdir(const char *name)
{
    return _sceCallCode(name, FS_CHDIR);
}

int sceSync(const char *path, int flag)
{
    FS_SYNC_PKT *p = &_send_data.sync;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_SYNC);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = path[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
    }
    p->flag = flag;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_SYNC, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceMount(const char *fsname, const char *devname, int flag, void *arg, int arglen)
{
    FS_MOUNT_PKT *p = &_send_data.mount;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_MOUNT);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->fsname[i] = fsname[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->fsname[SCE_FS_MAXNAME - 1] = '\0';
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->devname[i] = devname[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->devname[SCE_FS_MAXNAME - 1] = '\0';
    }
    if (arglen > SCE_FS_MAXNAME) {
        _sceFsSigSema();
        return -SCE_E2BIG;
    }
    for (i = 0; i < arglen; i++) {
        p->arg[i] = ((char *)arg)[i];
    }
    p->arglen = arglen;
    p->flag = flag;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    sceSifWriteBackDCache(&_send_data, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_MOUNT, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceUmount(const char *name)
{
    return _sceCallCode(name, FS_UMOUNT);
}

long sceLseek64(int fd, long offset, int whence)
{
    FS_LSEEK64_PKT *p = &_send_data.lseek64;
    struct SemaParam sp;
    long ret;
    FS_IOB *iob;
    int flags;
    int semid;
    int ok;
    int q;

    iob = get_iob(fd);
    _sceFsWaitS(FS_LSEEK64);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == NULL || iob->flags == 0) {
        _sceFsSigSema();
        return -SCE_EBADF;
    }
    flags = iob->flags;
    p->fd = iob->fd;
    p->offset = offset;
    p->whence = whence;
    p->iob = iob - _iob;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.semid = semid;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    if (flags & SCE_NOWAIT) {
        WaitSema(_fs_fsq_semid);
        for (q = 0; q < FS_QUEUE; q++) {
            if (_sceFs_q[q] == -1) {
                _sceFs_q[q] = p->h.semid;
                p->h.semid = -p->h.semid;
                break;
            }
        }
        SignalSema(_fs_fsq_semid);
    }
    if (sceSifCallRpc(&_cd, FS_LSEEK64, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    if (flags & SCE_NOWAIT) {
        DeleteSema(semid);
        return 0;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceDevctl(const char *devname, int cmd, const void *arg, unsigned int arglen, void *buf, unsigned int buflen)
{
    FS_DEVCTL_PKT *p = &_send_data.devctl;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_DEVCTL);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = devname[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
    }
    if (arglen > FS_DATA_MAX || buflen > FS_DATA_MAX) {
        _sceFsSigSema();
        return -SCE_EINVAL;
    }
    for (i = 0; i < arglen; i++) {
        p->arg[i] = ((char *)arg)[i];
    }
    p->arglen = arglen;
    p->cmd = cmd;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->buflen = buflen;
    p->h.ret = &ret;
    p->h.retsize = sizeof(ret);
    p->buf = buf;
    p->h.semid = semid;
    sceSifWriteBackDCache(&_send_data, sizeof(*p));
    if (sceSifCallRpc(&_cd, FS_DEVCTL, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceSymlink(const char *existing, const char *new)
{
    FS_RENAME_PKT *p = &_send_data.rename;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_RENAME);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->old[i] = existing[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->old[SCE_FS_MAXNAME - 1] = '\0';
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->new[i] = new[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->new[SCE_FS_MAXNAME - 1] = '\0';
    }
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_SYMLINK, 0, &_send_data, sizeof(*p), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

int sceReadlink(const char *path, char *buf, unsigned int bufsize)
{
    FS_READLINK_PKT *p = &_send_data.readlink;
    struct SemaParam sp;
    int ret;
    int semid;
    int ok;
    int i;

    _sceFsWaitS(FS_RENAME);
    if (!_fs_init) {
        sceFsInit();
    }
    for (i = 0; i < SCE_FS_MAXNAME; i++) {
        if ((p->name[i] = path[i]) == '\0') {
            break;
        }
    }
    if (i == SCE_FS_MAXNAME) {
        p->name[SCE_FS_MAXNAME - 1] = '\0';
    }
    if (bufsize >= SCE_FS_MAXNAME) {
        bufsize = SCE_FS_MAXNAME - 1;
    }
    p->buf = buf;
    p->buflen = bufsize;
    sceSifWriteBackDCache(buf, bufsize);
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    semid = CreateSema(&sp);
    p->h.ret = &ret;
    p->h.semid = semid;
    p->h.retsize = sizeof(ret);
    if (sceSifCallRpc(&_cd, FS_READLINK, 0, &_send_data, sizeof(FS_RENAME_PKT), _rcv_data_rpc, 4, NULL, NULL) < 0) {
        DeleteSema(semid);
        _sceFsSigSema();
        return -SCE_EAGAIN;
    }
    ok = *(int *)UNCACHED(_rcv_data_rpc);
    _sceFsSigSema();
    if (ok == 0) {
        DeleteSema(semid);
        return -SCE_EAGAIN;
    }
    WaitSema(semid);
    DeleteSema(semid);
    return ret;
}

/* the version the IOP or this library gives when any version goes */
static char *_fswildcard = "....";
