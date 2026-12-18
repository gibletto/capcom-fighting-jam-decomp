/* The SIF RPC channels to the IOP's sound driver: 'Comm' for commands, 'Stat' for its status, and 'ThMon' for
   its thread monitor. */
#include "efl.h"
#include "eekernel.h"
#include "sifrpc.h"
#include "stdio.h"
#include "string.h"

#define COMMSENDBUF_MAX 64
#define COMMRECVBUF_MAX 64
#define STATSENDBUF_MAX 32
#define STATRECVBUF_MAX 32
#define THMONSENDBUF_MAX 16
#define THMONRECVBUF_MAX 1024

/* the IOP side's RPC numbers */
#define SIFNUM_COMM 0x01234567
#define SIFNUM_STAT 0x09876543
#define SIFNUM_THMON 0x77755500

#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct {
    unsigned char CommSendBuf[COMMSENDBUF_MAX];
    unsigned char CommRecvBuf[COMMRECVBUF_MAX];
    unsigned char StatSendBuf[STATSENDBUF_MAX];
    unsigned char StatRecvBuf[STATRECVBUF_MAX];
} CSE_RPCBUFF __attribute__((aligned(64)));

sceSifClientData ScdComm;
sceSifClientData ScdStat;
sceSifClientData ScdThMon;
CSE_RPCBUFF RpcBuff;
unsigned char ThMonSendBuf[THMONSENDBUF_MAX];
unsigned char ThMonRecvBuf[THMONRECVBUF_MAX] __attribute__((aligned(64)));
sceSifClientData *pScd;
void *pSendBuf;
void *pRecvBuf;
unsigned int SendBufSize;
unsigned int RecvBufSize;

int flSifRpcInit(void) {
    sceSifInitRpc(0);

    scePrintf("Binding SIF RPC 'Comm'......");
    do {
        if (sceSifBindRpc(&ScdComm, SIFNUM_COMM, 0) < 0) {
            printf("sndtest(EE_RPC) : Error : sceSifBindRpc \n");
        }
        DelayThread(1000);
    } while (ScdComm.serve == 0);
    scePrintf("Done!\n");

    scePrintf("Binding SIF RPC 'Stat'......");
    do {
        if (sceSifBindRpc(&ScdStat, SIFNUM_STAT, 0) < 0) {
            printf("sndtest(EE_RPC) : Error : sceSifBindRpc \n");
        }
        DelayThread(1000);
    } while (ScdStat.serve == 0);
    scePrintf("Done!\n");

    scePrintf("Binding SIF RPC 'ThMon'......");
    do {
        if (sceSifBindRpc(&ScdThMon, SIFNUM_THMON, 0) < 0) {
            printf("sndtest(EE_RPC) : Error : sceSifBindRpc \n");
        }
        DelayThread(1000);
    } while (ScdThMon.serve == 0);
    scePrintf("Done!\n");
    return 0;
}

/* Sends pData on CmdType's channel and waits for the answer; returns the buffer that holds it. */
void *flSifRpcSend(unsigned int CmdType, void *pData, unsigned int DataSize) {
    int result;

    switch (CmdType) {
    case SIFRPC_INIT:
    case SIFRPC_VTRANS:
    case SIFRPC_SND:
        memset(RpcBuff.CommSendBuf, 0xFF, COMMSENDBUF_MAX);
        memset(RpcBuff.CommRecvBuf, 0xFF, COMMRECVBUF_MAX);
        memcpy(RpcBuff.CommSendBuf, pData, MIN(DataSize, COMMSENDBUF_MAX));
        pScd = &ScdComm;
        pSendBuf = RpcBuff.CommSendBuf;
        pRecvBuf = RpcBuff.CommRecvBuf;
        SendBufSize = COMMSENDBUF_MAX;
        RecvBufSize = COMMRECVBUF_MAX;
        break;
    case SIFRPC_STAT:
        memset(RpcBuff.StatSendBuf, 0xFF, STATSENDBUF_MAX);
        memset(RpcBuff.StatRecvBuf, 0xFF, STATRECVBUF_MAX);
        memcpy(RpcBuff.StatSendBuf, pData, MIN(DataSize, STATSENDBUF_MAX));
        pScd = &ScdStat;
        pSendBuf = RpcBuff.StatSendBuf;
        pRecvBuf = RpcBuff.StatRecvBuf;
        SendBufSize = STATSENDBUF_MAX;
        RecvBufSize = STATRECVBUF_MAX;
        break;
    case SIFRPC_THMON:
        memset(ThMonSendBuf, 0xFF, THMONSENDBUF_MAX);
        memset(ThMonRecvBuf, 0xFF, THMONRECVBUF_MAX);
        pScd = &ScdThMon;
        pSendBuf = ThMonSendBuf;
        pRecvBuf = ThMonRecvBuf;
        SendBufSize = THMONSENDBUF_MAX;
        RecvBufSize = THMONRECVBUF_MAX;
        break;
    default:
        printf("sndtest(EE_RPC) : Error : Unknown command.\n");
        return 0;
    }
    while (sceSifCheckStatRpc(&pScd->rpcd) == 1) {
    }
    FlushCache(WRITEBACK_DCACHE);
    do {
        result = sceSifCallRpc(pScd, CmdType, 0, pSendBuf, SendBufSize, pRecvBuf, RecvBufSize, 0, 0);
        if (result < 0) {
            scePrintf("sceSifCallRpc : error!\n");
        }
    } while (result != 0);
    return pRecvBuf;
}
