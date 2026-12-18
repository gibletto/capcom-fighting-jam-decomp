/* The Capcom sound engine's interface: the driver's start-up and server, the TSB requests, and sending a bank's
   wave data to the SPU. */
#include "cse.h"
#include "efl.h"
#include "eml.h"
#include "eekernel.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"

#define SPUBANKID_MAX 16

/* the RPC commands */
#define CMD_VTRANS_STATUS 0x20000000
#define CMD_SEND_BD 0x30000000

typedef struct {
    unsigned char InitializeFlag;
    unsigned char ___dummy0___;
    unsigned char ___dummy1___;
    unsigned char ___dummy2___;
    unsigned int Counter;
    unsigned int SpuBankId[SPUBANKID_MAX]; /* the id of the wave data in each bank, or -1 */
} CSE_SYSWORK;

/* the IOP's report on wave data transfers */
typedef struct {
    int result;
    unsigned int guid;
    unsigned char vtrans_move;
    unsigned char sifdma_move;
    unsigned char dma_remain;
    unsigned char mbx_remain;
} CSE_VTRANS_RESULT;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
} CSE_RPC_PARAM;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    unsigned int e_addr;
    unsigned int s_addr;
    unsigned int size;
} CSE_SPUID_PARAM;

static CSE_SYSWORK cseSysWork;

int cseInitSndDrv(void) {
    unsigned int i;

    flSifRpcInit();
    mlRpcQueueInit();
    mlSeInitSndDrv();
    mlTsbInit();
    cseSysWork.InitializeFlag = 1;
    cseSysWork.Counter = 0;
    for (i = 0; i < SPUBANKID_MAX; i++) {
        cseSysWork.SpuBankId[i] = -1;
    }
    return 0;
}

int cseExecServer(void) {
    if (cseSysWork.InitializeFlag == 1) {
        mlTsbExecServer();
        mlRpcQueueSend();
        cseSysWork.Counter++;
        return 0;
    }
    return -1;
}

/* NumArgSets pairs follow: an RTPC number and the amount to add to it. */
int cseTsbRequest(unsigned short bank, unsigned short code, int NumArgSets, ...) {
    int rtpc[RTPC_MAX] = {};
    int i;
    int cmd;
    int prm;
    va_list vlist;

    va_start(vlist, NumArgSets);
    for (i = 0; i < NumArgSets; i++) {
        cmd = va_arg(vlist, int);
        prm = va_arg(vlist, int);
        if (cmd < RTPC_MAX) {
            rtpc[cmd] += prm;
        }
    }
    return mlTsbRequest(bank, code, rtpc);
}

int cseCheckVTransStatus(unsigned int vtrans_check_type) {
    CSE_RPC_PARAM param;
    CSE_VTRANS_RESULT *pResult;
    unsigned int numReqInQueue;
    int result;

    param.cmd = CMD_VTRANS_STATUS;
    pResult = flSifRpcSend(SIFRPC_STAT, &param, sizeof(param));
    numReqInQueue = mlRpcQueueGetNumVtransReq();
    result = 0;
    if (numReqInQueue != 0) {
        result |= CSE_VTRANS_QUEUED;
    }
    if (pResult->dma_remain != 0) {
        result |= CSE_VTRANS_DMA;
    }
    if (pResult->sifdma_move != 0) {
        result |= CSE_VTRANS_SIFDMA;
    }
    if (pResult->vtrans_move != 0) {
        result |= CSE_VTRANS_SPU;
    }
    switch (vtrans_check_type) {
    case 0:
        if (result == 0) {
            result = 0;
        } else {
            result |= CSE_VTRANS_BUSY;
        }
        break;
    case 1:
        if (!(result & (CSE_VTRANS_QUEUED | CSE_VTRANS_DMA | CSE_VTRANS_SIFDMA))) {
            result = 0;
        } else {
            result |= CSE_VTRANS_BUSY;
        }
        break;
    default:
        scePrintf("[C.S.E] Unknown parameter in cseCheckVtransStatus().\n");
        break;
    }
#ifndef TARGET_PS2
    printf("0x%08X\n", result);
#endif
    return result;
}

int cseSendBd2SpuWithId(void *ee_addr, unsigned int size, unsigned int bank, unsigned int id) {
    CSE_SPUID_PARAM param = {};

    bank &= 0xF;
    if (cseSysWork.SpuBankId[bank] != id) {
        cseSysWork.SpuBankId[bank] = id;
        param.cmd = CMD_SEND_BD;
        param.e_addr = (unsigned int)ee_addr;
        param.s_addr = mlMemMapGetBankAddr(bank);
        param.size = size;
        mlRpcQueueSetData(SIFRPC_VTRANS, &param, sizeof(param));
    }
    return 0;
}

int cseGetBdSize(void *pPhd) {
    _ps2_head_chunk *pHead = pPhd;

    if (strncmp(pPhd, "Head", 4) != 0) {
        return -1;
    }
    return pHead->bodySize;
}
