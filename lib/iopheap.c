/* SCE's libkernl: the IOP's memory, each call a SIF RPC to the IOP's heap server (iopheap). */
#include "sifdev.h"
#include "sifrpc.h"
#include "stddef.h"

#define IH_RPC_SERVER 0x80000003
#define IH_PATH_MAX 252 /* sceSifLoadIopHeap's file name, with its 0 */

/* the heap server's functions */
enum {
    IH_ALLOC = 1,
    IH_FREE,
    IH_LOAD,
    IH_ALLOC_SYS,
    IH_QUERY_MEM_SIZE,
    IH_QUERY_MAX_FREE,
    IH_QUERY_TOTAL_FREE,
    IH_QUERY_BLOCK_TOP,
    IH_QUERY_BLOCK_SIZE
};

/* a call's packet */
typedef union {
    unsigned int size; /* sceSifAllocIopHeap */
    void *addr;        /* a block's: sceSifFreeSysMemory and the queries of one */
    struct {
        unsigned int size;
        int type;
        void *addr;
    } sys; /* sceSifAllocSysMemory */
} IH_PKT;

/* sceSifLoadIopHeap's packet */
typedef struct {
    void *addr;
    char path[IH_PATH_MAX];
} IH_LOAD_PKT;

/* the server's answer */
typedef union {
    unsigned int size;
    void *addr;
    int ret;
} IH_RET;

static sceSifClientData cd;
static IH_RET rdata __attribute__((aligned(64)));
static IH_PKT sdata __attribute__((aligned(64)));
static IH_LOAD_PKT _lih_data __attribute__((aligned(64)));

static int _bind = -1; /* 0 once the server is bound */

int sceSifInitIopHeap(void)
{
    int i;

    while (1) {
        if (sceSifBindRpc(&cd, IH_RPC_SERVER, 0) < 0) {
            return -1;
        }
        if (cd.serve != NULL) {
            _bind = 0;
            break;
        }
        i = 0x100000; /* a while before the next try */
        while (i--) {
        }
    }
    return 0;
}

void *sceSifAllocIopHeap(unsigned int size)
{
    if (_bind < 0) {
        return NULL;
    }
    sdata.size = size;
    if (sceSifCallRpc(&cd, IH_ALLOC, 0, &sdata, sizeof(sdata.size), &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return NULL;
    }
    return rdata.addr;
}

void *sceSifAllocSysMemory(int type, unsigned int size, void *addr)
{
    if (_bind < 0) {
        return NULL;
    }
    sdata.sys.size = size;
    sdata.sys.type = type;
    sdata.sys.addr = addr;
    if (sceSifCallRpc(&cd, IH_ALLOC_SYS, 0, &sdata, sizeof(sdata.sys), &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return NULL;
    }
    return rdata.addr;
}

int sceSifFreeSysMemory(void *addr)
{
    if (_bind < 0) {
        return 0;
    }
    sdata.addr = addr;
    if (sceSifCallRpc(&cd, IH_FREE, 0, &sdata, sizeof(sdata.addr), &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return -1;
    }
    return rdata.ret;
}

int sceSifFreeIopHeap(void *addr)
{
    return sceSifFreeSysMemory(addr);
}

int sceSifLoadIopHeap(const char *path, void *addr)
{
    int i;

    if (_bind < 0) {
        return 0;
    }
    for (i = 0; i < IH_PATH_MAX; i++) {
        if ((_lih_data.path[i] = path[i]) == '\0') {
            break;
        }
    }
    if (i == IH_PATH_MAX) {
        _lih_data.path[IH_PATH_MAX - 1] = '\0';
        i = IH_PATH_MAX - 1;
    }
    _lih_data.addr = addr;
    _lih_data.path[IH_PATH_MAX - 1] = '\0';
    if (sceSifCallRpc(&cd, IH_LOAD, 0, &_lih_data, offsetof(IH_LOAD_PKT, path) + i + 1, &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return -1;
    }
    return rdata.ret;
}

unsigned int sceSifQueryMemSize(void)
{
    if (_bind < 0) {
        return 0;
    }
    if (sceSifCallRpc(&cd, IH_QUERY_MEM_SIZE, 0, NULL, 0, &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return 0xFFFFFFFF;
    }
    return rdata.size;
}

unsigned int sceSifQueryMaxFreeMemSize(void)
{
    if (_bind < 0) {
        return 0;
    }
    if (sceSifCallRpc(&cd, IH_QUERY_MAX_FREE, 0, NULL, 0, &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return 0xFFFFFFFF;
    }
    return rdata.size;
}

unsigned int sceSifQueryTotalFreeMemSize(void)
{
    if (_bind < 0) {
        return 0;
    }
    if (sceSifCallRpc(&cd, IH_QUERY_TOTAL_FREE, 0, NULL, 0, &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return 0xFFFFFFFF;
    }
    return rdata.size;
}

void *sceSifQueryBlockTopAddress(void *addr)
{
    if (_bind < 0) {
        return NULL;
    }
    sdata.addr = addr;
    if (sceSifCallRpc(&cd, IH_QUERY_BLOCK_TOP, 0, &sdata, sizeof(sdata.addr), &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return (void *)0xFFFFFFFF;
    }
    return rdata.addr;
}

unsigned int sceSifQueryBlockSize(void *addr)
{
    if (_bind < 0) {
        return 0;
    }
    sdata.addr = addr;
    if (sceSifCallRpc(&cd, IH_QUERY_BLOCK_SIZE, 0, &sdata, sizeof(sdata.addr), &rdata, sizeof(rdata), NULL, NULL) < 0) {
        return 0xFFFFFFFF;
    }
    return rdata.size;
}
