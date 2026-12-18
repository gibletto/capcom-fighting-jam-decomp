/* SCE's libmc: the memory cards, each call an RPC to the IOP's mcserv, most of them ended by sceMcSync. */
#include "eekernel.h"
#include "libmc.h"
#include "sifcmd.h"
#include "sifrpc.h"
#include "stddef.h"
#include "string.h"

#define UNCACHED(p) ((void *)((unsigned int)(p) | 0x20000000)) /* p read past the data cache */

#define MC_SERVER 0x80000400
#define MC_NAME_MAX 0x3FF

/* the RPC numbers: also what sceMcSync gives back as the command that ended */
#define MC_FUNC_GET_INFO 0x01
#define MC_FUNC_OPEN 0x02
#define MC_FUNC_CLOSE 0x03
#define MC_FUNC_SEEK 0x04
#define MC_FUNC_READ 0x05
#define MC_FUNC_WRITE 0x06
#define MC_FUNC_FLUSH 0x0A
#define MC_FUNC_MKDIR 0x0B
#define MC_FUNC_CHDIR 0x0C
#define MC_FUNC_GET_DIR 0x0D
#define MC_FUNC_SET_INFO 0x0E
#define MC_FUNC_DELETE 0x0F
#define MC_FUNC_FORMAT 0x10
#define MC_FUNC_UNFORMAT 0x11
#define MC_FUNC_GET_ENT_SPACE 0x12
#define MC_FUNC_RENAME 0x13
#define MC_FUNC_CHANGE_PRI 0x14
#define MC_FUNC_GET_SLOT_MAX 0x15
#define MC_FUNC_CHECK_NEW_CARD 0x35
#define MC_FUNC_INIT 0xFE

#define MC_ERR_NO_SERVER -100
#define MC_ERR_BUSY -200
#define MC_ERR_NO_NAME -210
#define MC_ERR_OLD_MCSERV -120
#define MC_ERR_OLD_MCMAN -121

/* a call on an open file or a card */
typedef struct {
    int fd;
    int port;
    int slot;
    int size;
    int offset;
    int mode;
    void *buff;
    void *rdata;
    unsigned char data[16];
} MC_ORD_PKT;

/* a call that names a file */
typedef struct {
    int port;
    int slot;
    int mode;
    int maxent;
    void *table;
    char name[MC_NAME_MAX + 1];
} MC_FNAME_PKT;

/* what the IOP sends back with a read's end (a read's unaligned head and tail) or with sceMcGetInfo's */
typedef struct {
    int size1;
    int size2;
    unsigned char *dst1;
    unsigned char *dst2;
    unsigned char buf1[0x40];
    unsigned char buf2[0x40];
    int format;
} __attribute__((aligned(64))) MC_RD_INTR;

static char __ps2_libinfo__[16] = "PsIIlibmc   2810";
static int mcRunCmdNo = 0;
static int semaidRegFunc = -1;
static int semaid_timerfunc = -1;

static sceSifClientData mcClientID;
static int *typeAddr;
static int *freeAddr;
static int *formAddr;
static sceMcTblGetDir buffFileInfo;
static MC_ORD_PKT sifParamOrd;
static MC_FNAME_PKT sifParamFname;
static MC_RD_INTR sifParamNext;
static char currentDir[0x1000] __attribute__((aligned(64)));
static int retval[16];

int sceMcInit(void)
{
    struct SemaParam param;
    int ret;
    int i;

    if (semaidRegFunc < 0) {
        param.option = 0;
        param.initCount = 1;
        param.maxCount = 1;
        semaidRegFunc = CreateSema(&param);
        param.maxCount = 1;
        param.initCount = 0;
        param.option = 0;
        semaid_timerfunc = CreateSema(&param);
    }
    sceMcSync(0, NULL, NULL);
    WaitSema(semaidRegFunc);
    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&mcClientID, MC_SERVER, 0) < 0) {
            scePrintf("bind error libmc \n");
            while (1) {
            }
        }
        if (mcClientID.serve != NULL) {
            break;
        }
        for (i = 0x100000; i != 0; i--) {
        }
    }
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_INIT, 0, &sifParamOrd, sizeof(sifParamOrd), retval, 12, NULL, NULL);
    SignalSema(semaidRegFunc);
    if (ret < 0) {
        mcClientID.serve = NULL;
        return ret - 100;
    }
    if (retval[1] < 0x20A) {
        scePrintf("libmc: too old release of mcserv.irx\n");
        mcClientID.serve = NULL;
        return MC_ERR_OLD_MCSERV;
    }
    if (retval[2] < 0x20E) {
        scePrintf("libmc: too old release of mcman.irx\n");
        mcClientID.serve = NULL;
        return MC_ERR_OLD_MCMAN;
    }
    return retval[0];
}

int sceMcEnd(void)
{
    if (semaidRegFunc >= 0) {
        DeleteSema(semaidRegFunc);
        semaidRegFunc = -1;
        DeleteSema(semaid_timerfunc);
    }
    return 1;
}

sceSifClientData *_lmcGetClientPtr(int **rdata, int **cmd)
{
    *rdata = retval;
    *cmd = &mcRunCmdNo;
    retval[15] = semaidRegFunc;
    return &mcClientID;
}

static void mceSifRpcEndFunc(void *data)
{
    iSignalSema(semaid_timerfunc);
}

int sceMcChangeThreadPriority(int level)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.mode = level;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_CHANGE_PRI, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_CHANGE_PRI;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcGetSlotMax(int port)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.port = port;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_GET_SLOT_MAX, 0, &sifParamOrd, sizeof(sifParamOrd), retval, 4, NULL, NULL);
    if (ret != 0) {
        SignalSema(semaidRegFunc);
        return ret;
    }
    SignalSema(semaidRegFunc);
    return retval[0];
}

int sceMcOpen(int port, int slot, const char *name, int mode)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    if (name == NULL || *name == '\0') {
        SignalSema(semaidRegFunc);
        return MC_ERR_NO_NAME;
    }
    strncpy(sifParamFname.name, name, MC_NAME_MAX);
    sifParamFname.port = port;
    sifParamFname.mode = mode;
    sifParamFname.slot = slot;
    sifParamFname.name[MC_NAME_MAX] = '\0';
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_OPEN, SIF_RPCM_NOWAIT, &sifParamFname, sizeof(sifParamFname), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_OPEN;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcMkdir(int port, int slot, const char *name)
{
    int ret = sceMcOpen(port, slot, name, 0x40);

    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_MKDIR;
    }
    return ret;
}

int sceMcClose(int fd)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.fd = fd;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_CLOSE, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_CLOSE;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcSeek(int fd, int offset, int mode)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.fd = fd;
    sifParamOrd.offset = offset;
    sifParamOrd.mode = mode;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_SEEK, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_SEEK;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

static void mceIntrReadFixAlign(void *data)
{
    MC_RD_INTR *p = UNCACHED(data);
    unsigned char *dst;
    int i;

    if (p->size1 != 0) {
        dst = p->dst1;
        for (i = 0; i < p->size1; i++) {
            *dst++ = p->buf1[i];
        }
    }
    if (p->size2 != 0) {
        dst = p->dst2;
        for (i = 0; i < p->size2; i++) {
            *dst++ = p->buf2[i];
        }
    }
    iSignalSema(semaid_timerfunc);
}

int sceMcRead(int fd, void *buff, int size)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.fd = fd;
    sifParamOrd.rdata = &sifParamNext;
    sifParamOrd.buff = buff;
    sifParamOrd.size = size;
    sceSifWriteBackDCache(buff, size);
    sceSifWriteBackDCache(&sifParamNext, sizeof(sifParamNext));
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_READ, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceIntrReadFixAlign, &sifParamNext);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_READ;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcWrite(int fd, const void *buff, int size)
{
    int ret;
    unsigned int i;
    int start;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.fd = fd;
    if (size < 17) {
        sifParamOrd.mode = size;
        sifParamOrd.size = 0;
        sifParamOrd.buff = NULL;
    } else {
        /* the bytes up to the next 16-byte line go in the packet */
        start = (int)buff - 16;
        sifParamOrd.mode = (((int)buff - 1) & 0xFFFFFFF0) - start;
        sifParamOrd.size = size - sifParamOrd.mode;
        sifParamOrd.buff = (char *)buff + sifParamOrd.mode;
    }
    for (i = 0; i < sifParamOrd.mode; i++) {
        sifParamOrd.data[i] = ((const unsigned char *)buff)[i];
    }
    FlushCache(WRITEBACK_DCACHE);
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_WRITE, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_WRITE;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcSync(int mode, int *cmd, int *result)
{
    int ret;

    if (mcRunCmdNo == 0) {
        return -1;
    }
    ret = 0;
    if (PollSema(semaid_timerfunc) < 0) {
        ret = 1; /* still running */
    }
    if (mode == 0 && ret) {
        WaitSema(semaid_timerfunc);
        ret = 0;
    }
    ret = !ret;
    if (cmd != NULL) {
        *cmd = mcRunCmdNo;
    }
    if (ret != 0) {
        mcRunCmdNo = 0;
        if (result != NULL) {
            *result = retval[0];
        }
        SignalSema(semaidRegFunc);
    }
    return ret;
}

static void mceGetInfoApdx(void *data)
{
    MC_RD_INTR *p = UNCACHED(data);

    if (typeAddr != NULL) {
        *typeAddr = p->size1;
    }
    if (freeAddr != NULL) {
        *freeAddr = p->size2;
    }
    if (formAddr != NULL) {
        *formAddr = p->format;
    }
    iSignalSema(semaid_timerfunc);
}

int sceMcGetInfo(int port, int slot, int *type, int *free, int *format)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    sifParamOrd.rdata = &sifParamNext;
    if (type != NULL) {
        sifParamOrd.mode = 1;
    } else {
        sifParamOrd.mode = 0;
    }
    if (free != NULL) {
        sifParamOrd.offset = 1;
    } else {
        sifParamOrd.offset = 0;
    }
    if (format != NULL) {
        sifParamOrd.size = 1;
    } else {
        sifParamOrd.size = 0;
    }
    typeAddr = type;
    freeAddr = free;
    formAddr = format;
    sceSifWriteBackDCache(&sifParamNext, sizeof(sifParamNext));
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_GET_INFO, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceGetInfoApdx, &sifParamNext);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_GET_INFO;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcUdCheckNewCard(void)
{
    if (sceSifCallRpc(&mcClientID, MC_FUNC_CHECK_NEW_CARD, 0, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                      mceSifRpcEndFunc, NULL) != 0) {
        scePrintf("sceMcUdCheckNewCard RPC faild\n");
        return -1;
    }
    return retval[0];
}

int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    if (name == NULL || *name == '\0') {
        SignalSema(semaidRegFunc);
        return MC_ERR_NO_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = mode;
    sifParamFname.maxent = maxent;
    sifParamFname.table = table;
    strncpy(sifParamFname.name, name, MC_NAME_MAX);
    sifParamFname.name[MC_NAME_MAX] = '\0';
    if (maxent >= 0) {
        sceSifWriteBackDCache(table, maxent * sizeof(sceMcTblGetDir));
    }
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_GET_DIR, SIF_RPCM_NOWAIT, &sifParamFname, sizeof(sifParamFname), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_GET_DIR;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

static void mceStorePwd(void *data)
{
    char *pwd = data;
    int len;

    if (pwd != NULL) {
        if (strlen(UNCACHED(currentDir)) < sizeof(sifParamFname.name)) {
            len = strlen(UNCACHED(currentDir));
        } else {
            len = MC_NAME_MAX;
        }
        memcpy(pwd, UNCACHED(currentDir), len);
        pwd[len] = '\0';
    }
    iSignalSema(semaid_timerfunc);
}

int sceMcChdir(int port, int slot, const char *newDir, char *pwd)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    if (newDir == NULL || *newDir == '\0') {
        SignalSema(semaidRegFunc);
        return MC_ERR_NO_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.table = currentDir;
    sifParamFname.slot = slot;
    strncpy(sifParamFname.name, newDir, MC_NAME_MAX);
    sifParamFname.name[MC_NAME_MAX] = '\0';
    sceSifWriteBackDCache(currentDir, 0x400);
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_CHDIR, SIF_RPCM_NOWAIT, &sifParamFname, sizeof(sifParamFname), retval, 4,
                        mceStorePwd, pwd);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_CHDIR;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcFormat(int port, int slot)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_FORMAT, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_FORMAT;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcDelete(int port, int slot, const char *name)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    if (name == NULL || *name == '\0') {
        SignalSema(semaidRegFunc);
        return MC_ERR_NO_NAME;
    }
    strncpy(sifParamFname.name, name, MC_NAME_MAX);
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.name[MC_NAME_MAX] = '\0';
    sifParamFname.mode = 0;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_DELETE, SIF_RPCM_NOWAIT, &sifParamFname, sizeof(sifParamFname), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_DELETE;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcFlush(int fd)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.fd = fd;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_FLUSH, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_FLUSH;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcSetFileInfo(int port, int slot, const char *name, const char *info, unsigned int valid)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    if (name == NULL || *name == '\0') {
        SignalSema(semaidRegFunc);
        return MC_ERR_NO_NAME;
    }
    valid &= 7;
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = valid;
    memcpy(&buffFileInfo, info, sizeof(buffFileInfo));
    sifParamFname.table = &buffFileInfo;
    strncpy(sifParamFname.name, name, MC_NAME_MAX);
    sifParamFname.name[MC_NAME_MAX] = '\0';
    FlushCache(WRITEBACK_DCACHE);
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_SET_INFO, SIF_RPCM_NOWAIT, &sifParamFname, sizeof(sifParamFname), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_SET_INFO;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcRename(int port, int slot, const char *oldName, const char *newName)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    if (oldName == NULL || *oldName == '\0' || newName == NULL) {
        SignalSema(semaidRegFunc);
        return MC_ERR_NO_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = 0x10;
    strncpy(sifParamFname.name, oldName, MC_NAME_MAX);
    sifParamFname.name[MC_NAME_MAX] = '\0';
    strncpy((char *)buffFileInfo.EntryName, newName, sizeof(buffFileInfo.EntryName));
    buffFileInfo.EntryName[sizeof(buffFileInfo.EntryName) - 1] = '\0';
    sifParamFname.table = &buffFileInfo;
    FlushCache(WRITEBACK_DCACHE);
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_SET_INFO, SIF_RPCM_NOWAIT, &sifParamFname, sizeof(sifParamFname), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_RENAME;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcUnformat(int port, int slot)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_UNFORMAT, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd), retval, 4,
                        mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_UNFORMAT;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}

int sceMcGetEntSpace(int port, int slot, const char *path)
{
    int ret;

    if (mcClientID.serve == NULL) {
        return MC_ERR_NO_SERVER;
    }
    if (PollSema(semaidRegFunc) < 0) {
        return MC_ERR_BUSY;
    }
    if (path == NULL || *path == '\0') {
        SignalSema(semaidRegFunc);
        return MC_ERR_NO_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    strncpy(sifParamFname.name, path, MC_NAME_MAX);
    sifParamFname.name[MC_NAME_MAX] = '\0';
    ret = sceSifCallRpc(&mcClientID, MC_FUNC_GET_ENT_SPACE, SIF_RPCM_NOWAIT, &sifParamFname, sizeof(sifParamFname), retval,
                        4, mceSifRpcEndFunc, NULL);
    if (ret == 0) {
        mcRunCmdNo = MC_FUNC_GET_ENT_SPACE;
    } else {
        SignalSema(semaidRegFunc);
    }
    return ret;
}
