/* CRI DTX: a DTX shares a work buffer with its peer on the IOP. The IOP's side writes the EE's half and counts its
   transfers in the buffer's last 64 bytes; the EE's side sends its half back by SIF DMA once the receive callback
   has taken the data. DTX_CallUrpc runs a function on the IOP through SIF RPC. */
#include "cri_dtx.h"
#include "cri_sj.h"
#include "cri_svm.h"
#include "eekernel.h"
#include "sif.h"
#include "sifrpc.h"
#include "stddef.h"
#include "stdio.h"
#include "string.h"

#define DTX_MAX_ID 8
#define DTX_RPC_CREATE 2
#define DTX_RPC_DESTROY 3
#define DTX_URPC_BASE 0x400 /* DTX_CallUrpc's function numbers start here */
#define DTX_URPC_MAX 64
#define DTX_BUF_WORDS 64
#define DTX_TAIL_SIZE 64
#define DTX_UNCACHED 0x20000000 /* or'd into an EE address: the same memory, bypassing the data cache */
#define DTX_PADDR_MASK 0x0FFFFFFF
#define DTX_BIND_WAIT 0x10000 /* how long DTX_Init waits before binding the server again */

/* the work buffer's last 64 bytes */
typedef struct {
    Sint32 reserved[15];
    Sint32 cnt; /* transfers so far */
} DTX_TAIL;

struct _dtx_obj {
    Sint8 used;
    Sint8 stat; /* a DMA to the IOP is under way */
    Sint8 sndable;
    Sint32 rmt; /* the IOP's DTX */
    Sint32 cnt;
    Sint8 *eewk;
    Sint32 len; /* the buffer less its tail */
    DTX_TAIL *tail;
    Sint32 iopwk;
    Sint32 wklen;
    DTX_CBF rcvcbf;
    void *rcvobj;
    DTX_CBF sndcbf;
    void *sndobj;
    sceSifDmaData dma;
    Uint32 dmaid;
};

typedef struct _dtx_obj DTX_OBJ;

/* the IOP's requests to DTX_Create and DTX_Destroy: a created DTX goes back in place of the first word */
typedef union {
    struct {
        Sint32 id;
        void *eewk;
        Sint32 iopwk;
        Sint32 wklen;
    } create;
    DTX dtx;
} DTX_RPC_ARG;

typedef void (*DTX_URPCFN)(void *obj, Sint32 *arg, Sint32 narg);

Char8 *dtx_build = "\nDTX Ver.1.04 Build:Sep 18 2003 10:00:10\n";
Sint32 dtx_rpc_id = 0x90000200;
volatile Sint32 dtx_proc_init_flag = 0;
Sint32 dtx_send_sw = 1;
/* defined at the end of the file, after the routines' own statics, which CRI's build placed first */
extern Sint32 dtx_init_cnt;
extern DTX_OBJ dtx_clnt[DTX_MAX_ID];
extern DTX_OBJ dtx_svr[DTX_MAX_ID];
extern sceSifClientData dtx_cd;
extern sceSifServeData dtx_sd;
extern Sint32 dtx_svrbuf[DTX_BUF_WORDS];
extern DTX_URPCFN dtx_urpc_fn[DTX_URPC_MAX];
extern void *dtx_urpc_obj[DTX_URPC_MAX];

static Sint32 dtx_sbuf[DTX_BUF_WORDS] __attribute__((aligned(64)));
static Sint32 dtx_rbuf[DTX_BUF_WORDS] __attribute__((aligned(64)));

void *dtx_rpc_func(Uint32 fno, void *data, Sint32 size)
{
    DTX_RPC_ARG *arg = data;

    SJCRS_Lock();
    switch (fno) {
    case 0:
    case 1:
        break;
    case DTX_RPC_CREATE:
        arg->dtx = DTX_Create(arg->create.id, arg->create.eewk, arg->create.iopwk, arg->create.wklen);
        break;
    case DTX_RPC_DESTROY:
        DTX_Destroy(arg->dtx);
        break;
    default:
        if (fno - DTX_URPC_BASE < DTX_URPC_MAX && dtx_urpc_fn[fno - DTX_URPC_BASE] != NULL) {
            dtx_urpc_fn[fno - DTX_URPC_BASE](dtx_urpc_obj[fno - DTX_URPC_BASE], data, size / sizeof(Sint32));
        }
        break;
    }
    SJCRS_Unlock();
    return data;
}

Sint32 dtx_svr_proc(void)
{
    sceSifQueueData qd;
    sceSifQueueData qd2;

    sceSifSetRpcQueue(&qd, GetThreadId());
    sceSifSetRpcQueue(&qd2, GetThreadId());
    sceSifRegisterRpc(&dtx_sd, dtx_rpc_id, dtx_rpc_func, dtx_svrbuf, NULL, NULL, &qd);
    dtx_proc_init_flag = 1;
    sceSifRpcLoop(&qd);
    return 0;
}

Sint32 dtx_create_rmt(Sint32 id, void *eewk, Sint32 iopwk, Sint32 wklen)
{
    dtx_sbuf[0] = id;
    dtx_sbuf[1] = (Sint32)eewk;
    dtx_sbuf[2] = iopwk;
    dtx_sbuf[3] = wklen;
    sceSifCallRpc(&dtx_cd, DTX_RPC_CREATE, 0, dtx_sbuf, 4 * sizeof(Sint32), dtx_rbuf, sizeof(Sint32), NULL, NULL);
    return dtx_rbuf[0];
}

void dtx_destroy_rmt(Sint32 rmt)
{
    dtx_sbuf[0] = rmt;
    sceSifCallRpc(&dtx_cd, DTX_RPC_DESTROY, 0, dtx_sbuf, sizeof(Sint32), dtx_rbuf, 0, NULL, NULL);
}

void dtx_def_rcvcbf(void *obj, void *buf, Sint32 bsize)
{
    static Sint32 cnt = 0;

    cnt++;
}

void dtx_def_sndcbf(void *obj, void *buf, Sint32 bsize)
{
    static Sint32 cnt = 0;
    Sint32 i;

    for (i = 0; i < bsize; i++) {
        ((Uint8 *)buf)[i] = 0xAA;
    }
    sprintf(buf, "Hello from EE (%d)", cnt);
    cnt++;
}

DTX DTX_Open(Sint32 id)
{
    if (id < 0 || id >= DTX_MAX_ID) {
        return NULL;
    }
    return &dtx_clnt[id];
}

void DTX_Close(DTX dtx)
{
    dtx->rcvcbf = NULL;
    dtx->rcvobj = NULL;
    dtx->sndcbf = NULL;
    dtx->sndobj = NULL;
}

DTX DTX_Create(Sint32 id, void *eewk, Sint32 iopwk, Sint32 wklen)
{
    DTX dtx;

    if ((Uint32)eewk & 0x3F) {
        scePrintf("eewk is not alignment 64 byte\n");
        return NULL;
    }
    if (iopwk & 0x1F) {
        scePrintf("iopwk is not alignment 32 byte\n");
        return NULL;
    }
    if (wklen & 0x3F) {
        scePrintf("wklen=%d is not 64*N\n", wklen);
        return NULL;
    }
    if (id < 0 || id >= DTX_MAX_ID) {
        scePrintf("illeagal ID (%d) \n", id);
        return NULL;
    }
    dtx = &dtx_clnt[id];
    if (dtx->used != 0) {
        return NULL;
    }
    dtx->rmt = dtx_create_rmt(id, eewk, iopwk, wklen);
    if (dtx->rmt == 0) {
        scePrintf("DTX_Create: can't create DTX of server\n");
        return NULL;
    }
    dtx->len = wklen - DTX_TAIL_SIZE;
    dtx->wklen = wklen;
    dtx->iopwk = iopwk;
    dtx->tail = (DTX_TAIL *)((Uint32)((Sint8 *)eewk + dtx->len) | DTX_UNCACHED);
    dtx->cnt = 0;
    dtx->eewk = eewk;
    dtx->stat = 0;
    memset(eewk, 0, dtx->len);
    SyncDCache(dtx->eewk, dtx->eewk + dtx->len + DTX_TAIL_SIZE - 1);
    InvalidDCache(dtx->eewk, dtx->eewk + dtx->len + DTX_TAIL_SIZE - 1);
    dtx->rcvcbf = dtx_def_rcvcbf;
    dtx->rcvobj = NULL;
    dtx->sndcbf = dtx_def_sndcbf;
    dtx->sndobj = NULL;
    dtx->sndable = 1;
    dtx->used = 1;
    return dtx;
}

/* lets the DMA under way finish first */
void DTX_Destroy(DTX dtx)
{
    dtx->sndable = 0;
    while (dtx->stat == 1) {
        DTX_ExecServer();
    }
    dtx_destroy_rmt(dtx->rmt);
    memset(dtx, 0, sizeof(DTX_OBJ));
}

void DTX_SetRcvCbf(DTX dtx, DTX_CBF func, void *obj)
{
    dtx->rcvcbf = func;
    dtx->rcvobj = obj;
}

void DTX_SetSndCbf(DTX dtx, DTX_CBF func, void *obj)
{
    dtx->sndcbf = func;
    dtx->sndobj = obj;
}

/* takes what the IOP has sent, then, once the last DMA is done, sends the buffer back */
void DTX_ExecHndl(DTX dtx)
{
    static Sint32 cnt = 0;

    cnt++;
    if (dtx->stat == 1 && dtx->cnt < dtx->tail->cnt) {
        InvalidDCache(dtx->eewk, dtx->eewk + dtx->len - 1);
        dtx->rcvcbf(dtx->rcvobj, dtx->eewk, dtx->len);
        dtx->cnt = dtx->tail->cnt;
        dtx->stat = 0;
    }
    if (dtx->stat == 0 && dtx->sndable == 1 && dtx_send_sw == 1) {
        dtx->sndcbf(dtx->sndobj, dtx->eewk, dtx->len);
        dtx->cnt++;
        dtx->tail->cnt = dtx->cnt;
        SyncDCache(dtx->eewk, dtx->eewk + dtx->len - 1);
        InvalidDCache(dtx->eewk, dtx->eewk + dtx->len + DTX_TAIL_SIZE - 1);
        dtx->dma.data = (Uint32)dtx->eewk & DTX_PADDR_MASK;
        dtx->dma.addr = dtx->iopwk;
        dtx->dma.size = dtx->wklen;
        dtx->dma.mode = 0;
        dtx->dmaid = sceSifSetDma(&dtx->dma, 1);
        dtx->stat = 1;
    }
}

/* binds to the IOP's server, waiting for it to start */
void DTX_Init(void)
{
    Sint32 i;
    Sint32 end;

    if (dtx_init_cnt == 0) {
        for (;;) {
            if (sceSifBindRpc(&dtx_cd, dtx_rpc_id, 0) < 0) {
                scePrintf("E0092101: DTX_Init bind errr\n");
                for (;;) {
                }
            }
            if (dtx_cd.serve != NULL) {
                break;
            }
            /* waits a while for the IOP's server to start */
            end = -1;
            for (i = DTX_BIND_WAIT - 1; i != end; i -= 4) {
            }
        }
    }
    dtx_init_cnt++;
}

void DTX_Finish(void)
{
    Sint32 i;

    dtx_init_cnt--;
    if (dtx_init_cnt == 0) {
        for (i = 0; i < DTX_MAX_ID; i++) {
            if (dtx_clnt[i].used == 1) {
                DTX_Destroy(&dtx_clnt[i]);
            }
        }
    }
}

Sint32 DTX_CallUrpc(Sint32 fno, Sint32 *sbuf, Sint32 nsbuf, Sint32 *rbuf, Sint32 nrbuf)
{
    Sint32 i;

    SVM_Lock();
    for (i = 0; i < nsbuf; i++) {
        dtx_sbuf[i] = sbuf[i];
    }
    sceSifCallRpc(&dtx_cd, fno + DTX_URPC_BASE, 0, dtx_sbuf, nsbuf * sizeof(Sint32), dtx_rbuf,
                  nrbuf * sizeof(Sint32), NULL, NULL);
    for (i = 0; i < nrbuf; i++) {
        rbuf[i] = dtx_rbuf[i];
    }
    SVM_Unlock();
    return dtx_rbuf[0];
}

void DTX_ExecServer(void)
{
    Sint32 i;

    SJCRS_Lock();
    for (i = 0; i < DTX_MAX_ID; i++) {
        if (dtx_clnt[i].used == 1) {
            DTX_ExecHndl(&dtx_clnt[i]);
        }
    }
    SJCRS_Unlock();
}

Sint32 dtx_init_cnt = 0;
DTX_OBJ dtx_clnt[DTX_MAX_ID] = { { 0 } };
DTX_OBJ dtx_svr[DTX_MAX_ID] = { { 0 } };
sceSifClientData dtx_cd = { { 0 } };
sceSifServeData dtx_sd = { 0 };
Sint32 dtx_svrbuf[DTX_BUF_WORDS] __attribute__((aligned(16))) = { 0 };
DTX_URPCFN dtx_urpc_fn[DTX_URPC_MAX] = { 0 };
void *dtx_urpc_obj[DTX_URPC_MAX] = { 0 };
