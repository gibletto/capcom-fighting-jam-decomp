/* SCE's libkernl: the EE's SIF remote procedure calls (sifrpc), over sifcmd's commands. */
#include "eekernel.h"
#include "eetypes.h"
#include "sif.h"
#include "sifcmd.h"
#include "sifrpc.h"
#include "stddef.h"

#define RPC_PKTS 32    /* the packets of each table */
#define RPC_PKT_SIZE 64

/* rec_id: the packet's index in its table << 16, and these */
#define RPC_PKT_ALLOC 0x01 /* in use */
#define RPC_PKT_INDEX 0x04 /* the index is valid: the answer comes back in the client table's packet */

#define RPC_ALARM_TICKS 0x800 /* a busy SIF: the answer sent again this much later */
#define UNCACHED(p) ((void *)((unsigned int)(p) | 0x20000000)) /* p seen through the uncached segment */

/* the header of sifrpc's packets */
typedef struct {
    sceSifCmdHdr chdr;
    unsigned int rec_id;
    void *pkt_addr; /* the packet's own address, sent back with the answer */
    int rpc_id;
} RPC_PKT_HDR;

/* a request, and what its command carries */
typedef struct {
    RPC_PKT_HDR h;
    sceSifClientData *client; /* whose it is: for SIF_CMDC_RPC_RDATA a sceSifReceiveData, which starts the same */
    union {
        unsigned int command; /* SIF_CMDC_RPC_BIND: the server asked for */
        struct { /* SIF_CMDC_RPC_CALL */
            unsigned int fno;
            int ssize;
            void *receive;
            int rsize;
            int rmode;
            sceSifServeData *serve;
        } call;
        struct { /* SIF_CMDC_RPC_RDATA: data asked of the other side */
            void *src;
            void *dest;
            int size;
        } other;
    } u;
} RPC_REQ_PKT;

/* SIF_CMDC_RPC_END: the answer to a request, and what it carries */
typedef struct {
    RPC_PKT_HDR h;
    sceSifClientData *client;
    unsigned int cid; /* the command answered */
    union {
        struct { /* SIF_CMDC_RPC_BIND's: the server found, NULL if there is none */
            sceSifServeData *serve; /* the server's serve data, an address on its side */
            void *buff;
            void *cbuff;
        } bind;
        struct { /* SIF_CMDC_RPC_RDATA's: the data sent with it */
            void *src;
            void *dest;
            int size;
        } other;
    } u;
} RPC_END_PKT;

/* sifrpc's state, the data of its command handlers */
typedef struct {
    int pid;                       /* the last packet's id */
    void *pkt_table;               /* the packets sent */
    int pkt_table_len;
    int unused1;                   /* set to 0, never read */
    int unused2;                   /* set to 0, never read */
    void *rdata_table;             /* the answers sent */
    int rdata_table_len;
    void *client_table;            /* the answers to packets that name their index */
    int client_table_len;
    int rdata_table_idx;           /* the next answer's packet */
    sceSifQueueData *active_queue; /* the queues set, a list */
} RPC_DATA;

static unsigned char _packet_buffer[RPC_PKTS * RPC_PKT_SIZE] __attribute__((aligned(64)));
static unsigned char _free_buffer[RPC_PKTS * RPC_PKT_SIZE] __attribute__((aligned(64)));
static unsigned char _free_buffer2[RPC_PKTS * RPC_PKT_SIZE] __attribute__((aligned(64)));
static RPC_DATA _data_table;

static int _sceSifInitCheck = 0;

/* a free packet of the packet table, with the next packet id: NULL if all are in use */
void *_sceRpcGetPacket(RPC_DATA *rd);

/* the handlers of the RPC commands from the IOP; data is the packet, arg _data_table */
void _request_end(void *data, void *arg);
void _request_bind(void *data, void *arg);
void _request_call(void *data, void *arg);
void _request_rdata(void *data, void *arg);

void sceSifInitRpc(unsigned int mode)
{
    sceSifCmdHdr *init;

    DIntr();
    if (_sceSifInitCheck != 0) {
        EIntr();
        return;
    }
    _sceSifInitCheck = 1;
    EIntr();
    sceSifInitCmd();
    DIntr();
    _data_table.pkt_table = UNCACHED(_packet_buffer);
    _data_table.pkt_table_len = RPC_PKTS;
    _data_table.unused1 = 0;
    _data_table.unused2 = 0;
    _data_table.rdata_table = UNCACHED(_free_buffer);
    _data_table.rdata_table_len = RPC_PKTS;
    _data_table.client_table = UNCACHED(_free_buffer2);
    _data_table.client_table_len = RPC_PKTS;
    _data_table.pid = 1;
    _data_table.rdata_table_idx = 0;
    sceSifAddCmdHandler(SIF_CMDC_RPC_END, _request_end, &_data_table);
    sceSifAddCmdHandler(SIF_CMDC_RPC_BIND, _request_bind, &_data_table);
    sceSifAddCmdHandler(SIF_CMDC_RPC_CALL, _request_call, &_data_table);
    sceSifAddCmdHandler(SIF_CMDC_RPC_RDATA, _request_rdata, &_data_table);
    EIntr();
    if (sceSifGetReg(SIF_SYSREG_RPCINIT) != 0) {
        return;
    }
    init = (sceSifCmdHdr *)&_packet_buffer[RPC_PKT_SIZE];
    init->opt = 1; /* the IOP's sifrpc to start: it sets sreg 0 once it has */
    sceSifSendCmd(SIF_CMDC_INIT_CMD, init, sizeof(*init), NULL, NULL, 0);
    while (sceSifGetSreg(0) == 0) {
    }
    sceSifSetReg(SIF_SYSREG_RPCINIT, 1);
}

void sceSifExitRpc(void)
{
    sceSifExitCmd();
    _sceSifInitCheck = 0;
}

void *_sceRpcGetPacket(RPC_DATA *rd)
{
    RPC_PKT_HDR *pkt;
    int pid;
    int i;

    DIntr();
    pkt = rd->pkt_table;
    for (i = 0; i < rd->pkt_table_len; i++) {
        if (!(pkt->rec_id & RPC_PKT_ALLOC)) {
            pkt->rec_id = (i << 16) | RPC_PKT_INDEX | RPC_PKT_ALLOC;
            if (++rd->pid == 1) {
                rd->pid++;
                pid = 1;
            } else {
                pid = rd->pid;
            }
            pkt->pkt_addr = pkt;
            pkt->rpc_id = pid;
            EIntr();
            return pkt;
        }
        pkt = (RPC_PKT_HDR *)((char *)pkt + RPC_PKT_SIZE);
    }
    EIntr();
    return NULL;
}

void _sceRpcFreePacket(RPC_PKT_HDR *pkt)
{
    pkt->rpc_id = 0;
    pkt->rec_id &= ~RPC_PKT_ALLOC;
}

void *_sceRpcGetFPacket(RPC_DATA *rd)
{
    int index = rd->rdata_table_idx % rd->rdata_table_len;
    void *pkt = (char *)rd->rdata_table + index * RPC_PKT_SIZE;

    rd->rdata_table_idx = index + 1;
    return pkt;
}

void *_sceRpcGetFPacket2(RPC_DATA *rd, int index)
{
    if (index < 0 || index >= rd->client_table_len) {
        return _sceRpcGetFPacket(rd);
    }
    return (char *)rd->client_table + index * RPC_PKT_SIZE;
}

void _request_end(void *data, void *arg)
{
    RPC_END_PKT *end = data;
    sceSifClientData *client;
    void *gp;

    switch (end->cid) {
    case SIF_CMDC_RPC_CALL:
        client = end->client;
        if (client->func != NULL) {
            gp = SetGP(client->gp);
            client->func(client->para);
            SetGP(gp);
        }
        break;
    case SIF_CMDC_RPC_BIND:
        end->client->serve = end->u.bind.serve;
        end->client->buff = end->u.bind.buff;
        break;
    case SIF_CMDC_RPC_RDATA:
        break;
    }
    client = end->client;
    if (client->rpcd.tid >= 0) {
        iSignalSema(client->rpcd.tid);
    }
    _sceRpcFreePacket(client->rpcd.paddr);
    client->rpcd.paddr = NULL;
}

static unsigned long _alarm_rdata(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc)
{
    RPC_END_PKT *end = arg;

    return isceSifSendCmd(SIF_CMDC_RPC_END, end, RPC_PKT_SIZE, end->u.other.src, end->u.other.dest,
                          end->u.other.size) != 0
               ? 0
               : RPC_ALARM_TICKS;
}

void _request_rdata(void *data, void *arg)
{
    RPC_REQ_PKT *req = data;
    RPC_END_PKT *end;

    if (req->h.rec_id & RPC_PKT_INDEX) {
        end = _sceRpcGetFPacket2(arg, req->h.rec_id >> 16);
    } else {
        end = _sceRpcGetFPacket(arg);
    }
    end->h.pkt_addr = req->h.pkt_addr;
    end->client = req->client;
    end->cid = SIF_CMDC_RPC_RDATA;
    end->u.other.src = req->u.other.src;
    end->u.other.dest = req->u.other.dest;
    end->u.other.size = req->u.other.size;
    if (isceSifSendCmd(SIF_CMDC_RPC_END, end, RPC_PKT_SIZE, req->u.other.src, req->u.other.dest,
                       req->u.other.size) == 0) {
        iSetTimerAlarm(RPC_ALARM_TICKS, _alarm_rdata, end);
    }
}

int sceSifGetOtherData(sceSifReceiveData *rd, void *src, void *dest, int size, unsigned int mode)
{
    RPC_REQ_PKT *other;
    struct SemaParam sema;

    other = _sceRpcGetPacket(&_data_table);
    if (other == NULL) {
        return -1;
    }
    rd->rpcd.paddr = other;
    rd->rpcd.pid = other->h.rpc_id;
    other->u.other.src = src;
    other->u.other.dest = dest;
    other->u.other.size = size;
    other->h.pkt_addr = other;
    other->client = (sceSifClientData *)rd;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        rd->rpcd.tid = CreateSema(&sema);
        if (rd->rpcd.tid < 0) {
            _sceRpcFreePacket(&other->h);
            return -3;
        }
        if (sceSifSendCmd(SIF_CMDC_RPC_RDATA, other, RPC_PKT_SIZE, NULL, NULL, 0) == 0) {
            _sceRpcFreePacket(&other->h);
            DeleteSema(rd->rpcd.tid);
            return -2;
        }
        WaitSema(rd->rpcd.tid);
        DeleteSema(rd->rpcd.tid);
        return 0;
    }
    rd->rpcd.tid = -1;
    if (sceSifSendCmd(SIF_CMDC_RPC_RDATA, other, RPC_PKT_SIZE, NULL, NULL, 0) == 0) {
        _sceRpcFreePacket(&other->h);
        return -2;
    }
    return 0;
}

static sceSifServeData *_search_svdata(unsigned int command, RPC_DATA *rd)
{
    sceSifQueueData *qd;
    sceSifServeData *sd;

    for (qd = rd->active_queue; qd != NULL; qd = qd->next) {
        for (sd = qd->link; sd != NULL; sd = sd->link) {
            if (sd->command == command) {
                return sd;
            }
        }
    }
    return NULL;
}

static unsigned long _alarm_bind(int id, unsigned long scheduled, unsigned long actual, void *arg, void *pc)
{
    return isceSifSendCmd(SIF_CMDC_RPC_END, arg, RPC_PKT_SIZE, NULL, NULL, 0) != 0 ? 0 : RPC_ALARM_TICKS;
}

void _request_bind(void *data, void *arg)
{
    RPC_REQ_PKT *req = data;
    RPC_END_PKT *end;
    sceSifServeData *sd;

    end = _sceRpcGetFPacket(arg);
    end->h.pkt_addr = req->h.pkt_addr;
    end->client = req->client;
    end->cid = SIF_CMDC_RPC_BIND;
    sd = _search_svdata(req->u.command, arg);
    if (sd == NULL) {
        end->u.bind.serve = NULL;
        end->u.bind.buff = NULL;
    } else {
        end->u.bind.serve = sd;
        end->u.bind.buff = sd->buff;
    }
    if (isceSifSendCmd(SIF_CMDC_RPC_END, end, RPC_PKT_SIZE, NULL, NULL, 0) == 0) {
        iSetTimerAlarm(RPC_ALARM_TICKS, _alarm_bind, end);
    }
}

int sceSifBindRpc(sceSifClientData *client, unsigned int rpc_number, unsigned int mode)
{
    RPC_REQ_PKT *bind;
    struct SemaParam sema;

    client->command = 0;
    client->serve = NULL;
    bind = _sceRpcGetPacket(&_data_table);
    if (bind == NULL) {
        return -1;
    }
    client->rpcd.paddr = bind;
    client->rpcd.pid = bind->h.rpc_id;
    bind->u.command = rpc_number;
    bind->h.pkt_addr = bind;
    bind->client = client;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            _sceRpcFreePacket(&bind->h);
            return -3;
        }
        if (sceSifSendCmd(SIF_CMDC_RPC_BIND, bind, RPC_PKT_SIZE, NULL, NULL, 0) == 0) {
            _sceRpcFreePacket(&bind->h);
            DeleteSema(client->rpcd.tid);
            return -2;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
        return 0;
    }
    client->rpcd.tid = -1;
    if (sceSifSendCmd(SIF_CMDC_RPC_BIND, bind, RPC_PKT_SIZE, NULL, NULL, 0) == 0) {
        _sceRpcFreePacket(&bind->h);
        return -2;
    }
    return 0;
}

void _request_call(void *data, void *arg)
{
    RPC_REQ_PKT *call = data;
    sceSifServeData *sd = call->u.call.serve;
    sceSifQueueData *base = sd->base;

    if (base->start == NULL) {
        base->start = sd;
        base->end = sd;
    } else {
        base->end->next = sd;
        base->end = sd;
    }
    sd->client = call->client;
    sd->paddr = call->h.pkt_addr;
    sd->fno = call->u.call.fno;
    sd->size = call->u.call.ssize;
    sd->receive = call->u.call.receive;
    sd->rsize = call->u.call.rsize;
    sd->rmode = call->u.call.rmode;
    sd->rid = call->h.rec_id;
    if (base->key >= 0 && base->active == 0) {
        iWakeupThread(base->key);
    }
}

int sceSifCallRpc(sceSifClientData *client, unsigned int rpc_number, unsigned int mode, void *send, int ssize,
                  void *receive, int rsize, sceSifEndFunc end_function, void *end_param)
{
    RPC_REQ_PKT *call;
    struct SemaParam sema;

    call = _sceRpcGetPacket(&_data_table);
    if (call == NULL) {
        return -1;
    }
    client->para = end_param;
    client->rpcd.pid = call->h.rpc_id;
    client->rpcd.paddr = call;
    client->func = end_function;
    client->gp = GetGP();
    call->u.call.fno = rpc_number;
    call->u.call.ssize = ssize;
    call->u.call.receive = receive;
    call->u.call.rsize = rsize;
    call->h.pkt_addr = call;
    call->u.call.serve = client->serve;
    call->client = client;
    if (!(mode & SIF_RPCM_NOWBDC)) {
        if (send == receive) {
            sceSifWriteBackDCache(send, rsize > ssize ? rsize : ssize);
        } else {
            if (ssize > 0) {
                sceSifWriteBackDCache(send, ssize);
            }
            if (rsize > 0) {
                sceSifWriteBackDCache(receive, rsize);
            }
        }
    }
    if (mode & SIF_RPCM_NOWAIT) {
        if (end_function == NULL) {
            call->u.call.rmode = 0;
        } else {
            call->u.call.rmode = 1;
        }
        client->rpcd.tid = -1;
        if (sceSifSendCmd(SIF_CMDC_RPC_CALL, call, RPC_PKT_SIZE, send, client->buff, ssize) != 0) {
            return 0;
        }
        _sceRpcFreePacket(&call->h);
        return -2;
    }
    sema.initCount = 0;
    sema.maxCount = 1;
    client->rpcd.tid = CreateSema(&sema);
    if (client->rpcd.tid < 0) {
        _sceRpcFreePacket(&call->h);
        return -3;
    }
    call->u.call.rmode = 1;
    if (sceSifSendCmd(SIF_CMDC_RPC_CALL, call, RPC_PKT_SIZE, send, client->buff, ssize) == 0) {
        DeleteSema(client->rpcd.tid);
        _sceRpcFreePacket(&call->h);
        return -2;
    }
    WaitSema(client->rpcd.tid);
    DeleteSema(client->rpcd.tid);
    return 0;
}

int sceSifCheckStatRpc(sceSifRpcData *cd)
{
    RPC_PKT_HDR *pkt = cd->paddr;

    if (pkt == NULL || cd->pid != pkt->rpc_id || !(pkt->rec_id & RPC_PKT_ALLOC)) {
        return 0;
    }
    return 1;
}

void sceSifSetRpcQueue(sceSifQueueData *qd, int key)
{
    sceSifQueueData *q;

    DIntr();
    qd->key = key;
    qd->active = 0;
    qd->link = NULL;
    qd->start = NULL;
    qd->end = NULL;
    qd->next = NULL;
    if (_data_table.active_queue == NULL) {
        _data_table.active_queue = qd;
    } else {
        for (q = _data_table.active_queue; q->next != NULL; q = q->next) {
        }
        q->next = qd;
    }
    EIntr();
}

void sceSifRegisterRpc(sceSifServeData *sd, unsigned int command, sceSifServeFunc func, void *buff,
                       sceSifServeFunc cfunc, void *cbuff, sceSifQueueData *qd)
{
    sceSifServeData *s;

    DIntr();
    sd->next = NULL;
    sd->link = NULL;
    sd->command = command;
    sd->func = func;
    sd->buff = buff;
    sd->cfunc = cfunc;
    sd->cbuff = cbuff;
    sd->base = qd;
    if (qd->link == NULL) {
        qd->link = sd;
    } else {
        for (s = qd->link; s->link != NULL; s = s->link) {
        }
        s->link = sd;
    }
    EIntr();
}

sceSifServeData *sceSifRemoveRpc(sceSifServeData *sd, sceSifQueueData *qd)
{
    sceSifServeData *s;

    DIntr();
    s = qd->link;
    if (s == sd) {
        qd->link = s->link;
    } else {
        while (s != NULL) {
            if (s->link == sd) {
                s->link = sd->link;
                break;
            }
            s = s->link;
        }
    }
    EIntr();
    return s;
}

sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *qd)
{
    sceSifQueueData *q;

    DIntr();
    q = _data_table.active_queue;
    if (q == qd) {
        _data_table.active_queue = q->next;
    } else {
        while (q != NULL) {
            if (q->next == qd) {
                q->next = qd->next;
                break;
            }
            q = q->next;
        }
    }
    EIntr();
    return q;
}

sceSifServeData *sceSifGetNextRequest(sceSifQueueData *qd)
{
    sceSifServeData *sd;

    DIntr();
    sd = qd->start;
    if (sd == NULL) {
        qd->active = 0;
    } else {
        qd->active = 1;
        qd->start = sd->next;
    }
    EIntr();
    return sd;
}

void sceSifExecRequest(sceSifServeData *sd)
{
    sceSifDmaData dmat[2];
    RPC_END_PKT *end;
    void *rec;
    unsigned int id;
    int size = 0;
    int n;
    int i;

    rec = sd->func(sd->fno, sd->buff, sd->size);
    if (rec != NULL) {
        size = sd->rsize;
    }
    if (sd->size > 0) {
        sceSifWriteBackDCache(sd->buff, sd->size);
    }
    if (size > 0) {
        sceSifWriteBackDCache(rec, size);
    }
    DIntr();
    if (sd->rid & RPC_PKT_INDEX) {
        end = _sceRpcGetFPacket2(&_data_table, sd->rid >> 16);
    } else {
        end = _sceRpcGetFPacket(&_data_table);
    }
    EIntr();
    end->cid = SIF_CMDC_RPC_CALL;
    end->client = sd->client;
    if (sd->rmode != 0) {
        while (sceSifSendCmd(SIF_CMDC_RPC_END, end, RPC_PKT_SIZE, rec, sd->receive, size) == 0) {
        }
        return;
    }
    end->h.rpc_id = 0;
    end->h.rec_id = 0;
    n = 0;
    if (size > 0) {
        dmat[0].data = (unsigned int)rec;
        dmat[0].addr = (unsigned int)sd->receive;
        dmat[0].size = size;
        dmat[0].mode = 0;
        n = 1;
    }
    dmat[n].data = (unsigned int)end;
    dmat[n].addr = (unsigned int)sd->paddr;
    dmat[n].size = RPC_PKT_SIZE;
    dmat[n].mode = 0;
    n++;
    do {
        id = sceSifSetDma(dmat, n);
        if (id == 0) {
            i = 0x100000; /* a while before the next try */
            while (i--) {
            }
        }
    } while (id == 0);
}

void sceSifRpcLoop(sceSifQueueData *qd)
{
    sceSifServeData *sd;

    while (1) {
        while ((sd = sceSifGetNextRequest(qd)) != NULL) {
            sceSifExecRequest(sd);
        }
        SleepThread();
    }
}
