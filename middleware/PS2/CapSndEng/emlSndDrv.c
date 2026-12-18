/* The sound driver's commands: playing, stopping and shaping sound effects, and the mixer's settings. */
#include "eml.h"
#include "efl.h"

/* the sound driver's commands */
#define CMD_SE_START 0x10000000
#define CMD_SE_KEYOFF 0x10000001
#define CMD_SE_STOP 0x10000002
#define CMD_SE_STOPBANK 0x10000003
#define CMD_SE_LFO 0x10000004
#ifdef TARGET_PS2
#define CMD_SYS_MONO 0x10000009
#define CMD_SYS_BANKVOL 0x1000000A
#else
#define CMD_SYS_MONO 0x10000007
#define CMD_SYS_BANKVOL 0x10000009
#endif

/* CSE_REQP's flags */
#define REQF_PRIO 0x1    /* prio is set: keep only its low 7 bits */
#define REQF_ID 0xE      /* the request names its voices by id */
#define REQF_NOTE 0x10   /* note is set: keep only its low 7 bits */
#define REQF_BANK 0x20   /* the request names its voices by bank */
#define REQF_GLOBAL 0x40 /* the request is for every voice */

#define BANK_ALL 0xFF

/* SendSeChange takes CheckReqFlags inline in turn. */
#pragma inline_depth(4)

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    unsigned char mono;
} CSE_SYS_PARAM_MONO;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    unsigned char bank;
    unsigned char vol;
} CSE_SYS_PARAM_BANKVOL;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    CSE_REQP reqp;
    unsigned short pmd_speed;
    unsigned short pmd_depth;
    unsigned short amd_speed;
    unsigned short amd_depth;
} CSE_SYS_PARAM_LFO;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    CSE_REQP reqp;
    CSE_PHDP phdp;
} CSE_SYS_PARAM_SNDSTART;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    CSE_REQP reqp;
} CSE_SYS_PARAM_SECHANGE;

static inline int StartSound(CSE_PHDP *pPHDP, CSE_REQP *pREQP) {
    CSE_SYS_PARAM_SNDSTART param;

    param.cmd = CMD_SE_START;
    param.phdp = *pPHDP;
    param.reqp = *pREQP;
    mlRpcQueueSetData(SIFRPC_SND, &param, sizeof(param));
    return 0;
}

static inline int CheckReqFlags(CSE_REQP *pReqp) {
    if (pReqp->flags & REQF_PRIO) {
        pReqp->prio &= 0x7F;
    } else {
        pReqp->flags |= REQF_PRIO;
        pReqp->prio = 0x7F;
    }
    if (pReqp->flags & REQF_BANK) {
        if (!(pReqp->flags & REQF_ID)) {
            return -1;
        }
    } else if (pReqp->flags & REQF_GLOBAL) {
        return -1;
    }
    if (pReqp->flags & REQF_NOTE) {
        pReqp->note &= 0x7F;
    }
    return 0;
}

static inline int SendSeChange(CSE_REQP *pReqp, int cmd) {
    CSE_SYS_PARAM_SECHANGE param = {};

    switch (cmd) {
    default:
        return -1;
    case CMD_SE_STOPBANK:
    case CMD_SE_STOP:
    case CMD_SE_KEYOFF:
        param.cmd = cmd;
        param.reqp = *pReqp;
        if (CheckReqFlags(&param.reqp) == -1) {
            return -1;
        }
        mlRpcQueueSetData(SIFRPC_SND, &param, sizeof(param));
        return 0;
    }
}

int mlSysSetMono(unsigned int mono_sw) {
    CSE_SYS_PARAM_MONO param = {};

    param.cmd = CMD_SYS_MONO;
    param.mono = mono_sw & 1;
    mlRpcQueueSetData(SIFRPC_SND, &param, sizeof(param));
    return 0;
}

int mlSysSetBankVolume(int bank, int vol) {
    CSE_SYS_PARAM_BANKVOL param = {};

    param.cmd = CMD_SYS_BANKVOL;
    param.bank = bank == BANK_ALL ? bank : bank & 0xF;
    param.vol = vol & 0x7F;
    mlRpcQueueSetData(SIFRPC_SND, &param, sizeof(param));
    return 0;
}

int mlSeSetLfo(CSE_REQP *pReqp, unsigned short pmd_speed, unsigned short pmd_depth, unsigned short amd_speed,
               unsigned short amd_depth) {
    CSE_SYS_PARAM_LFO param = {};

    param.cmd = CMD_SE_LFO;
    param.reqp = *pReqp;
    param.pmd_speed = pmd_speed;
    param.pmd_depth = pmd_depth;
    param.amd_speed = amd_speed;
    param.amd_depth = amd_depth;
    mlRpcQueueSetData(SIFRPC_SND, &param, sizeof(param));
    return 0;
}

int mlSeStop(CSE_REQP *pReqp) {
    return SendSeChange(pReqp, CMD_SE_STOP);
}

int mlSeKeyoff(CSE_REQP *pReqp) {
    return SendSeChange(pReqp, CMD_SE_KEYOFF);
}

#ifdef TARGET_PS2
int mlSeStopBankAll(int bank) {
    CSE_REQP reqp = {};

    reqp.flags = 0x8;
    reqp.bank = bank & 15;
    return SendSeChange(&reqp, CMD_SE_STOP);
}

#endif
int mlSeStopGlobalAll(void) {
    CSE_REQP reqp = {};

    reqp.flags = REQF_PRIO | 0x2;
    reqp.prio = 0x7F;
    return SendSeChange(&reqp, CMD_SE_STOP);
}

int mlSeInitSndDrv(void) {
    flSifRpcSend(SIFRPC_INIT, 0, 0);
    return 0;
}

/* Starts a voice for each of the program's splits that covers the request's note. */
int PlaySe(CSE_REQP *pReqp, unsigned short bank, unsigned short prog) {
    _ps2_head_chunk *pHEAD;
    CSE_PHDPADDR PhdPAddr = {};
    CSE_PHDP phdp;
    int NumSplit;
    int i;
    int result;

    pHEAD = mlMemMapGetPhdAddr(bank);
    NumSplit = GetNumSplit(pHEAD, prog);
    for (i = 0; i < NumSplit; i++) {
        result = GetPhdParam(&PhdPAddr, pHEAD, prog, pReqp->note, i);
        if (result >= 0) {
            CalcPhdParam(&phdp, &PhdPAddr, pReqp->note, mlMemMapGetBankAddr(bank));
            StartSound(&phdp, pReqp);
        }
    }
    return 0;
}
