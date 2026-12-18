/* Namco's acMem library: transfers between the EE and the System 246 board's memories, made by the IOP's ACMEM
   module over a SIF RPC. One request runs at a time; its channel's done function is called when it ends. */
#include "acmem.h"
#include "eekernel.h"
#include "sceerrno.h"
#include "sifrpc.h"

#define ACMEM_RPC 0x76500001 /* ACMEM's RPC server */
#define ACMEM_INIT 1         /* starts ACMEM (buff[2] 1, buff[3] acMemInit's param) or stops it (both 0) */
#define ACMEM_TRANSFER 2     /* runs buff[2]'s buff[3] transfers */

#define ACMEM_ERR_NOT_INIT -6 /* acMemInit has not bound the library, or its call failed */
#define ACMEM_ERR_BUSY -11    /* a request is running */

/* the library's state: state is 0 before acMemInit, 1 when idle and 2 while a request runs */
typedef struct {
    int buff[16]; /* the call's arguments and ACMEM's reply */
    int bound;
    int state;
    AC_MEM *mem; /* the channel whose request is running */
    sceSifClientData cd __attribute__((aligned(16)));
} AC_MEM_RPC;

static AC_MEM_RPC acmem;

/* the end of a call: tells the channel the result */
static void acMemDone(void *data)
{
    AC_MEM_RPC *rpc = data;
    AC_MEM *mem = rpc->mem;
    int state = 1;

    if (mem != 0 && mem->done != 0) {
        mem->done(mem->arg, rpc->buff[1]);
    }
    rpc->mem = 0;
    rpc->state = state;
}

/* mem set up as a channel: done(arg, result) is called when its request ends; mode 1 makes a request return
   at once */
AC_MEM *acMemSetup(AC_MEM *mem, AC_MEM_DONE done, void *arg, int mode)
{
    if (mem != 0) {
        mem->done = done;
        mem->arg = arg;
        mem->timeout = mode ? -1000000 : 1000000;
        mem->state = 0;
    }
    return mem;
}

/* binds to ACMEM, retrying until its server is up */
static inline int acMemBind(sceSifClientData *cd)
{
    int ret;
    int i = 0;

    for (;;) {
        while (--i >= 0) {
        }
        if ((ret = sceSifBindRpc(cd, ACMEM_RPC, 0)) < 0) {
            scePrintf("acMemInit:rpc:bind error %d\n", ret);
            return ACMEM_ERR_NOT_INIT;
        }
        if (cd->serve != 0) {
            break;
        }
        i = 0x10000;
    }
    return ret;
}

/* binds the library to ACMEM and starts it with param */
int acMemInit(int param)
{
    AC_MEM_RPC *rpc = &acmem;
    AC_MEM mem;
    int nowait;
    int ret;

    if (rpc->state != 0) {
        return ACMEM_ERR_BUSY;
    }
    if (rpc->bound == 0 && acMemBind(&rpc->cd) < 0) {
        return ACMEM_ERR_NOT_INIT;
    }
    acMemSetup(&mem, 0, 0, 0);
    rpc->buff[3] = param;
    rpc->mem = &mem;
    nowait = (unsigned int)mem.timeout >> 31;
    rpc->buff[2] = 1;
    ret = sceSifCallRpc(&rpc->cd, ACMEM_INIT, nowait, rpc, 16, rpc, 16, acMemDone, rpc);
    if (ret < 0) {
        rpc->state = 1;
    } else if (nowait == 0) {
        ret = rpc->buff[1];
    }
    if (ret >= 0) {
        rpc->bound = 1;
    } else {
        rpc->state = 0;
    }
    return ret;
}

/* marks the library busy: 0, or below 0 when it cannot take a call */
static inline int acMemLock(AC_MEM_RPC *rpc)
{
    int intr;
    int ret;

    intr = DIntr();
    ret = rpc->state;
    if (ret == 0) {
        ret = ACMEM_ERR_NOT_INIT;
    } else if (ret >= 2) {
        ret = ACMEM_ERR_BUSY;
    } else {
        ret = 0;
        rpc->state = 2;
    }
    if (intr) {
        EIntr();
    }
    return ret;
}

/* adrs is in main memory's cached segment, and even: the data cache may hold it */
#define CACHED(adrs) (((unsigned int)(adrs) & 0xF0000001) == 0)

/* starts mem's num transfers from req */
static int acMemTransfer(AC_MEM_RPC *rpc, AC_MEM *mem, AC_MEM_REQ *req, int num)
{
    AC_MEM_REQ *r;
    unsigned int mask;
    unsigned int src;
    unsigned int dst;
    int size;
    int nowait;
    int result;
    int ret;
    int n;

    ret = acMemLock(rpc);
    if (ret >= 0) {
        rpc->buff[2] = (int)req;
        rpc->buff[3] = num;
        if (num > 0) {
            r = req;
            mask = 0xFFFFFFE;
            n = num;
            do {
                size = r->size;
                dst = (unsigned int)r->dst;
                src = (unsigned int)r->src;
                r++;
                if (size > 0) {
                    if (CACHED(src)) {
                        SyncDCache((void *)(src & mask), (void *)((src & mask) + size - 1));
                    }
                    if (CACHED(dst)) {
                        SyncDCache((void *)(dst & mask), (void *)((dst & mask) + size - 1));
                    }
                }
            } while (--n != 0);
        }
        SyncDCache(req, (char *)(req + num) - 1);
        nowait = (unsigned int)mem->timeout >> 31;
        rpc->mem = mem;
        result = sceSifCallRpc(&rpc->cd, ACMEM_TRANSFER, nowait, rpc, 16, rpc, 16, acMemDone, rpc);
        if (result < 0) {
            rpc->state = 1;
        } else if (nowait == 0 && (result = rpc->buff[1]) == 0) {
            result = -rpc->buff[0];
        }
        ret = result;
    }
    return ret;
}

/* starts num transfers from req (16-byte aligned) on mem's channel */
int acMemRequest(AC_MEM *mem, AC_MEM_REQ *req, int num)
{
    if (mem == 0 || num < 0) {
        return -SCE_EINVAL;
    }
    if (req == 0 || ((unsigned int)req & 0xF) != 0) {
        return -SCE_EFAULT;
    }
    return acMemTransfer(&acmem, mem, req, num);
}

/* stops ACMEM: its reply, or below 0 */
int acMemExit(void)
{
    AC_MEM_RPC *rpc = &acmem;
    int ret;

    ret = acMemLock(rpc);
    if (ret >= 0) {
        rpc->buff[2] = 0;
        rpc->buff[3] = 0;
        if (sceSifCallRpc(&rpc->cd, ACMEM_INIT, 0, rpc, 16, rpc, 16, 0, 0) < 0) {
            ret = -SCE_EIO;
        } else {
            rpc->state = 0;
            rpc->mem = 0;
            ret = rpc->buff[1];
        }
    }
    return ret;
}
