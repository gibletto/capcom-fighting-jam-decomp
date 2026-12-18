/* The EE's IOP control: rebooting it, loading its modules and its file I/O. */
#ifndef SIFDEV_H
#define SIFDEV_H

#define SCE_RDONLY 0x0001
#define SCE_WRONLY 0x0002
#define SCE_CREAT 0x0200
#define SCE_TRUNC 0x0400
#define SCE_NOWAIT 0x8000 /* the call returns at once; sceIoctl's SCE_FS_EXECUTING tells when it is done */

#define SCE_SEEK_SET 0
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2

/* a file's state, as sceGetstat gives it and sceChstat sets it */
struct sce_stat {
    unsigned int st_mode;
    unsigned int st_attr;
    unsigned int st_size;
    unsigned char st_ctime[8];
    unsigned char st_atime[8];
    unsigned char st_mtime[8];
    unsigned int st_hisize;
    unsigned int st_private[6];
};

/* a directory's entry, as sceDread gives it */
struct sce_dirent {
    struct sce_stat d_stat;
    char d_name[256];
    void *d_private;
};

#define SCE_FS_EXECUTING 0x0001 /* sceIoctl's request: whether a SCE_NOWAIT call is still running */

/* ours: a handler told of the IOP's reboot (mode 0 before it, 1 after), and its entry in a table of them */
typedef void (*REBOOT_HANDLER)(int mode, void *data);
typedef struct {
    REBOOT_HANDLER func;
    void *data;
    void *gp; /* the gp it runs with */
    int reserved;
} REBOOT_NOTIFY;

/* an ELF file loaded by sceSifLoadElf: where it starts, and its gp */
typedef struct {
    int epc;
    int gp;
    int sp;
    int dummy;
} sceExecData;

int sceSifResetIop(const char *arg, int mode);
int sceSifIsAliveIop(void);
int sceSifSyncIop(void);
int sceSifRebootIop(const char *img);
void sceSifInitRebootNotify(void);
REBOOT_NOTIFY *sceSifSetRebootNotifyBuffer(REBOOT_NOTIFY *buf, int size);
int sceSifAddRebootNotifyHandler(unsigned int pos, REBOOT_HANDLER func, void *data);
int sceSifRemoveRebootNotifyHandler(unsigned int pos);
void sceSifExecNotifyHandler(int system, int mode);
int sceSifLoadModule(const char *filename, int args, const char *argp);
int sceSifLoadModuleBuffer(const void *addr, int args, const char *argp);
int sceSifLoadFileReset(void);
int sceSifLoadStartModule(const char *filename, int args, const char *argp, int *result);
int sceSifLoadStartModuleBuffer(const void *addr, int args, const char *argp, int *result);
int sceSifStopModule(int modid, int args, const char *argp, int *result);
int sceSifUnloadModule(int modid);
int sceSifSearchModuleByName(const char *name);
int sceSifSearchModuleByAddress(const void *addr);
int sceSifLoadElfPart(const char *path, const char *secname, sceExecData *data);
int sceSifLoadElf(const char *path, sceExecData *data);
int sceSifGetIopAddr(unsigned int addr, void *val, unsigned int type);
int sceSifSetIopAddr(unsigned int addr, void *val, unsigned int type);
int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadIopHeap(const char *path, void *addr);
void *sceSifAllocSysMemory(int type, unsigned int size, void *addr);
int sceSifFreeSysMemory(void *addr);
unsigned int sceSifQueryMemSize(void);
unsigned int sceSifQueryMaxFreeMemSize(void);
unsigned int sceSifQueryTotalFreeMemSize(void);
void *sceSifQueryBlockTopAddress(void *addr);
unsigned int sceSifQueryBlockSize(void *addr);
int sceFsReset(void);
int sceOpen(const char *filename, int flag, ...);
int sceClose(int fd);
int sceRead(int fd, void *buf, int nbyte);
int sceWrite(int fd, const void *buf, int nbyte);
int sceLseek(int fd, int offset, int where);
long sceLseek64(int fd, long offset, int where);
int sceIoctl(int fd, int req, void *arg);

#endif
