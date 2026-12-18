/* SCE's libdbc: the pads' device bus, each call an RPC to the IOP's dbcman. */
#include "eekernel.h"
#include "libdbc.h"
#include "sifrpc.h"
#include "stddef.h"

#define DBC_VERSION 3 /* the dbcman.irx this library talks to: 3.x */

#define DBC_GET_VERSION 0x80001363
#define DBC_SERVER 0x80001300
#define DBC_SERVER2 0x8000131B /* SendData2's */
#define DBC_SERVER3 0x8000131C /* SendData3's */

/* the server's functions */
enum {
    DBC_CREATE_SOCKET = 0x80001301,
    DBC_DELETE_SOCKET,
    DBC_GET_DEP_NUMBER,
    DBC_SET_WORK_ADDR,
    DBC_INIT_SOCKET = 0x80001315,
    DBC_RESET_SOCKET,
    DBC_GET_DEVICE_STATUS,
    DBC_SR_DATA,
    DBC_SEND_DATA,
    DBC_RECEIVE_DATA,
    DBC_SEARCH_PORT = 0x8000131D
};

/* the ports' connections, which dbcman writes into the EE's memory */
typedef struct {
    int stat[16];
} DBC_STATUS;

/* the packets, all through one buffer */
typedef struct {
    int number;
    int ret;
} DBC_PKT;

typedef struct {
    int type[5];
    unsigned char name[16];
    int ret;
    void *buff;
    void *buff2;
} DBC_SOCKET_PKT;

typedef struct {
    int number;
    int ret;
    int mode;
    int pad;
    int port;
    int slot;
} DBC_SEARCH_PKT;

typedef struct {
    int number;
    unsigned int cmd;
    int size;
    unsigned char data[0x200];
    int ret;
} DBC_DATA_PKT;

typedef struct {
    int number;
    unsigned int cmd;
    int ssize;
    int rsize;
    unsigned char sdata[0x200];
    unsigned char rdata[0x200];
    int ret;
} DBC_SR_PKT;

typedef struct {
    int number;
    unsigned int cmd;
    int size;
    unsigned char data[0x1080];
    int ret;
} DBC_DATA2_PKT;

typedef struct {
    int number;
    unsigned int cmd;
    int size;
    unsigned char data[0x2080];
    int ret;
} DBC_DATA3_PKT;

static char __ps2_libinfo__[16] = "PsIIlibdbc  2800";
static int isInit = 0;

static int unused;
static sceSifClientData cd __attribute__((aligned(8)));
static sceSifClientData cd2;
static sceSifClientData cd3;
static unsigned int rbuf[0x280 / 4] __attribute__((aligned(64)));
static unsigned int sbuf2[0x1100 / 4] __attribute__((aligned(64)));
static unsigned int sbuf3[0x2100 / 4] __attribute__((aligned(64)));
static DBC_STATUS dma_status[2] __attribute__((aligned(64)));
static DBC_STATUS status;
static int sema;

static void DPRINT(const char *fmt, ...);

int sceDbcGetModVersion(void)
{
    sceSifCallRpc(&cd, DBC_GET_VERSION, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL);
    return rbuf[0];
}

int sceDbcInit(void)
{
    struct SemaParam param;
    int ver;
    int i;

    if (isInit == 1) {
        return 1;
    }
    sema = 0;
    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&cd, DBC_SERVER, 0) < 0) {
            DPRINT("libdbc: bind failed\n");
            return 0;
        }
        if (cd.serve != NULL) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
    while (1) {
        if (sceSifBindRpc(&cd2, DBC_SERVER2, 0) < 0) {
            DPRINT("libdbc: bind failed\n");
            return 0;
        }
        if (cd2.serve != NULL) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
    while (1) {
        if (sceSifBindRpc(&cd3, DBC_SERVER3, 0) < 0) {
            DPRINT("libdbc: bind failed\n");
            return 0;
        }
        if (cd3.serve != NULL) {
            break;
        }
        i = 0x10000;
        while (i--) {
        }
    }
    ver = sceDbcGetModVersion();
    if (ver >> 8 != DBC_VERSION) {
        scePrintf("libdbc: Module version mismatch ");
        scePrintf("[libdbc.a = %d.%d, dbcman.irx = %d.%d]\n", DBC_VERSION, 0, ver >> 8, ver & 0xFF);
        return 0;
    }
    param.initCount = 1;
    param.maxCount = 127;
    sema = CreateSema(&param);
    if (sema < 0) {
        return 0;
    }
    for (i = 0; i < 16; i++) {
        status.stat[i] = 0;
    }
    DPRINT("libdbc: SifDmaAddr %08x\n", dma_status);
    sceDbcSetWorkAddr(dma_status);
    isInit = 1;
    return 1;
}

int sceDbcEnd(void)
{
    if (isInit == 0) {
        return 0;
    }
    isInit = 0;
    if (sema >= 0) {
        DeleteSema(sema);
    }
    return 1;
}

int sceDbcSetWorkAddr(void *addr)
{
    DBC_PKT *pkt;

    pkt = (DBC_PKT *)rbuf;
    pkt->ret = (int)addr;
    if (sceSifCallRpc(&cd, DBC_SET_WORK_ADDR, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcSetWorkAddr: rpc error\n");
        return 0;
    }
    return pkt->number;
}

int sceDbcCreateSocket(sceDbcSocket *socket, void *buff, void *buff2)
{
    DBC_SOCKET_PKT *pkt;
    int i;

    if (isInit == 0) {
        return 0;
    }
    pkt = (DBC_SOCKET_PKT *)rbuf;
    pkt->type[0] = socket->type[0];
    pkt->buff = buff;
    pkt->type[1] = socket->type[1];
    pkt->buff2 = buff2;
    pkt->type[2] = socket->type[2];
    pkt->type[3] = socket->type[3];
    pkt->type[4] = socket->type[4];
    for (i = 0; i < 16; i++) {
        pkt->name[i] = socket->name[i];
    }
    if (sceSifCallRpc(&cd, DBC_CREATE_SOCKET, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcCreateSocket: rpc error\n");
        return 0;
    }
    return pkt->ret;
}

int sceDbcDeleteSocket(int socket_number)
{
    DBC_PKT *pkt;

    if (isInit == 0) {
        return 0;
    }
    pkt = (DBC_PKT *)rbuf;
    pkt->number = socket_number;
    if (sceSifCallRpc(&cd, DBC_DELETE_SOCKET, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcDeleteSocket: rpc error\n");
        return 0;
    }
    return pkt->ret;
}

int sceDbcGetDepNumber(int port)
{
    DBC_PKT *pkt;

    SyncDCache(&dma_status[0], &dma_status[2]);
    DIntr();
    status = dma_status[0];
    EIntr();
    if (status.stat[port] != 1) {
        return -12;
    }
    pkt = (DBC_PKT *)rbuf;
    pkt->number = port;
    if (sceSifCallRpc(&cd, DBC_GET_DEP_NUMBER, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcGetDepNumber: rpc error\n");
        return 0;
    }
    return pkt->ret;
}

int sceDbcGetConnection(int port)
{
    SyncDCache(&dma_status[0], &dma_status[2]);
    DIntr();
    status = dma_status[0];
    EIntr();
    if (status.stat[port] == 1) {
        return 1;
    }
    return 3;
}

int sceDbcInitSocket(int socket_number)
{
    DBC_PKT *pkt;

    pkt = (DBC_PKT *)rbuf;
    pkt->number = socket_number;
    if (sceSifCallRpc(&cd, DBC_INIT_SOCKET, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcInitSocket: rpc error\n");
        return 0;
    }
    return pkt->ret;
}

int sceDbcResetSocket(int socket_number)
{
    DBC_PKT *pkt;

    pkt = (DBC_PKT *)rbuf;
    pkt->number = socket_number;
    if (sceSifCallRpc(&cd, DBC_RESET_SOCKET, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcResetSocket: rpc error\n");
        return 0;
    }
    return pkt->ret;
}

int sceDbcGetDeviceStatus(int socket_number)
{
    DBC_PKT *pkt;

    pkt = (DBC_PKT *)rbuf;
    pkt->number = socket_number;
    if (sceSifCallRpc(&cd, DBC_GET_DEVICE_STATUS, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcGetDeviceStatus: rpc error\n");
        return 0;
    }
    return pkt->ret;
}

int sceDbcSearchPortSpecific(sceDbcPortSpecific *spec)
{
    DBC_SEARCH_PKT *pkt;

    pkt = (DBC_SEARCH_PKT *)rbuf;
    pkt->mode = 2;
    pkt->port = spec->port;
    pkt->slot = spec->slot;
    if (sceSifCallRpc(&cd, DBC_SEARCH_PORT, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcGetDeviceStatus: rpc error\n"); /* sic */
        return -1;
    }
    return pkt->ret;
}

int sceDbcSRData(int socket_number, unsigned int cmd, int *ssize, unsigned char *sdata, int *rsize,
                 unsigned char *rdata)
{
    DBC_SR_PKT *pkt;
    int i;

    pkt = (DBC_SR_PKT *)rbuf;
    pkt->number = socket_number;
    pkt->cmd = cmd;
    pkt->ssize = *ssize;
    pkt->rsize = *rsize;
    for (i = 0; i < *ssize; i++) {
        pkt->sdata[i] = sdata[i];
    }
    if (sceSifCallRpc(&cd, DBC_SR_DATA, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcSRData: rpc error\n");
        return 0;
    }
    if (pkt->ret >= 0) {
        *ssize = pkt->ssize;
        *rsize = pkt->rsize;
        for (i = 0; i < pkt->rsize; i++) {
            rdata[i] = pkt->rdata[i];
        }
    }
    return pkt->ret;
}

int sceDbcSendData(int socket_number, unsigned int cmd, int *size, unsigned char *data)
{
    DBC_DATA_PKT *pkt;
    int i;

    WaitSema(sema);
    pkt = (DBC_DATA_PKT *)rbuf;
    pkt->number = socket_number;
    pkt->cmd = cmd;
    pkt->size = *size;
    for (i = 0; i < *size; i++) {
        pkt->data[i] = data[i];
    }
    if (sceSifCallRpc(&cd, DBC_SEND_DATA, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcSendData: rpc error\n");
        SignalSema(sema);
        return 0;
    }
    if (pkt->ret >= 0) {
        *size = pkt->size;
    }
    SignalSema(sema);
    return pkt->ret;
}

int sceDbcSendData2(int socket_number, unsigned int cmd, int *size, unsigned char *data)
{
    DBC_DATA2_PKT *pkt;
    int i;

    if (*size > (int)sizeof(pkt->data)) {
        DPRINT("libdbc: SendData2 data length too long [%d]\n", *size);
        return 0;
    }
    WaitSema(sema);
    pkt = (DBC_DATA2_PKT *)sbuf2;
    pkt->number = socket_number;
    pkt->cmd = cmd;
    pkt->size = *size;
    for (i = 0; i < *size; i++) {
        pkt->data[i] = data[i];
    }
    if (sceSifCheckStatRpc(&cd2.rpcd) == 1) {
        DPRINT("dbcman : SendData2 BUSY\n");
        SignalSema(sema);
        return 0;
    }
    if (sceSifCallRpc(&cd2, DBC_SERVER2, SIF_RPCM_NOWAIT, sbuf2, sizeof(DBC_DATA2_PKT), sbuf2,
                      sizeof(DBC_DATA2_PKT), NULL, NULL) < 0) {
        DPRINT("sceDbcSendData2: rpc error\n");
        SignalSema(sema);
        return 0;
    }
    SignalSema(sema);
    return 1;
}

int sceDbcSendData3(int socket_number, unsigned int cmd, int *size, unsigned char *data, sceSifEndFunc func)
{
    DBC_DATA3_PKT *pkt;
    int i;

    if (*size > (int)sizeof(pkt->data)) {
        DPRINT("libdbc: SendData3 data length too long\n");
        return 0;
    }
    WaitSema(sema);
    pkt = (DBC_DATA3_PKT *)sbuf3;
    pkt->number = socket_number;
    pkt->cmd = cmd;
    pkt->size = *size;
    for (i = 0; i < *size; i++) {
        pkt->data[i] = data[i];
    }
    if (sceSifCheckStatRpc(&cd3.rpcd) == 1) {
        DPRINT("dbcman : SendData3 BUSY\n");
        SignalSema(sema);
        return 0;
    }
    if (sceSifCallRpc(&cd3, DBC_SERVER3, SIF_RPCM_NOWAIT, sbuf3, sizeof(DBC_DATA3_PKT), sbuf3,
                      sizeof(DBC_DATA3_PKT), func, NULL) < 0) {
        SignalSema(sema);
        return 0;
    }
    SignalSema(sema);
    return 1;
}

int sceDbcReceiveData(int socket_number, unsigned int cmd, int *size, unsigned char *data)
{
    DBC_DATA_PKT *pkt;
    int i;

    pkt = (DBC_DATA_PKT *)rbuf;
    pkt->number = socket_number;
    pkt->cmd = cmd;
    pkt->size = *size;
    if (sceSifCallRpc(&cd, DBC_RECEIVE_DATA, 0, rbuf, sizeof(rbuf), rbuf, sizeof(rbuf), NULL, NULL) < 0) {
        DPRINT("sceDbcReceiveData: rpc error\n");
        return 0;
    }
    if (pkt->ret >= 0) {
        *size = pkt->size;
        for (i = 0; i < pkt->size; i++) {
            data[i] = pkt->data[i];
        }
    }
    return pkt->ret;
}

/* the debug print, compiled out */
static void DPRINT(const char *fmt, ...)
{
}
