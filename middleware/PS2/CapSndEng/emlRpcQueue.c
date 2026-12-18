/* The queue of RPCs to the IOP's sound driver: requests wait here until the next server tick sends them. */
#include "eml.h"
#include "efl.h"
#include "eekernel.h"
#include "string.h"

#define RPCQUEUE_MAX 32
#define RPCQUEUE_DATA_MAX 64

typedef struct {
    unsigned int Type;
    unsigned char Data[RPCQUEUE_DATA_MAX];
    unsigned int Size;
} CSE_RPCQUEUE;

/* the IOP's answer to a request */
typedef struct {
    int result;
    unsigned int guid;
} CSE_RPCQUEUE_RESULT;

CSE_RPCQUEUE RpcQueue[RPCQUEUE_MAX] __attribute__((aligned(64)));
unsigned int ixTop;
unsigned int ixEnd;
unsigned int num;
unsigned int numVTransReq;

int mlRpcQueueInit(void) {
    ixTop = 0;
    ixEnd = 0;
    num = 0;
    numVTransReq = 0;
    return 0;
}

/* mlRpcQueueSend also takes it inline. */
#pragma auto_inline on
int mlRpcQueueSetData(unsigned int type, void *data, unsigned int size) {
    if (num == RPCQUEUE_MAX) {
        scePrintf("mlRpcQueueSetData : Queue is full!\n");
        return -1;
    }
    RpcQueue[ixTop].Type = type;
    RpcQueue[ixTop].Size = size;
    memset(RpcQueue[ixTop].Data, 0, sizeof(RpcQueue[ixTop].Data));
    memcpy(RpcQueue[ixTop].Data, data, size);
    ixTop = (ixTop + 1) % RPCQUEUE_MAX;
    num++;
    if (type == SIFRPC_VTRANS) {
        numVTransReq++;
    }
    return num;
}
#pragma auto_inline reset

/* Sends each queued request once; a request the IOP turns away goes back on the queue. */
unsigned int mlRpcQueueSend(void) {
    CSE_RPCQUEUE_RESULT *pResult;
    int result;
    unsigned int num_loop;

    for (num_loop = num; num_loop != 0; num_loop--) {
        pResult = flSifRpcSend(RpcQueue[ixEnd].Type, RpcQueue[ixEnd].Data, RpcQueue[ixEnd].Size);
        if (pResult->result >= 0) {
            num--;
            if (RpcQueue[ixEnd].Type == SIFRPC_VTRANS) {
                numVTransReq--;
            }
        } else {
            result = mlRpcQueueSetData(RpcQueue[ixEnd].Type, RpcQueue[ixEnd].Data, RpcQueue[ixEnd].Size);
            if (result >= 0) {
                num--;
                if (RpcQueue[ixEnd].Type == SIFRPC_VTRANS) {
                    numVTransReq--;
                }
            } else {
                ixTop = (ixTop + 1) % RPCQUEUE_MAX;
            }
        }
        ixEnd = (ixEnd + 1) % RPCQUEUE_MAX;
    }
    return num;
}

unsigned int mlRpcQueueGetNumVtransReq(void) {
    return numVTransReq;
}
