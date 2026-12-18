/* The TSB, each bank's table of sound requests: what a request code plays, the chain of requests it links to, and
   echoes that replay a request a set number of times. */
#include "eml.h"
#include "string.h"

#define TSB_MAX 16
#define ECHOWORK_MAX 16
#define RTPC_MAX 10

#define TSB_LINK_END 0xFFFF

/* what a TSB request does */
enum {
    TSB_NOP,
    TSB_KEYON,
    TSB_KEYOFF,
    TSB_STOP,
    TSB_NOP_4,
    TSB_LFO,
    TSB_ECHO,
    TSB_ECHO_STOP,
    TSB_NOP_8,
    TSB_NOP_9,
    TSB_NOP_10,
    TSB_NOP_11,
    TSB_NOP_12
};

/* the RTPCs: amounts a request adds to the TSB's settings */
enum {
    RTPC_PROG,
    RTPC_NOTE,
    RTPC_ID1,
    RTPC_ID2,
    RTPC_PRIO,
    RTPC_VOL,
    RTPC_PAN,
    RTPC_PITCH,
    RTPC_KOFFTIME,
    RTPC_LIMIT
};

/* one request in a TSB */
typedef struct {
    unsigned char cmd;
    unsigned char dummy0;
    unsigned char dummy1;
    unsigned char dummy2;
    unsigned short flags;
    unsigned char prog;
    unsigned char note;
    unsigned char attr;
    unsigned char prio;
    unsigned char id1; /* its low 4 bits pick the echo */
    unsigned char id2;
    unsigned char vol;
    unsigned char pan;
    short pitch;
    unsigned int kofftime;
    unsigned char limit;
    unsigned char dummy3;
    unsigned short link; /* the request to go on to, or TSB_LINK_END */
    unsigned short param0;
    unsigned short param1;
    unsigned short param2;
    unsigned short param3;
} CSE_TSBDATA;

typedef struct {
    unsigned char tag[4];
    unsigned int chunkSize;
    unsigned int dataSize;
    unsigned int numRequest;
    CSE_TSBDATA tsbData[1]; /* numRequest of them */
} CSE_TSB;

typedef struct {
    unsigned short BeFlag;
    unsigned char Bank;
    unsigned char Code;
    unsigned short Interval;
    unsigned short Times;
    unsigned short VolDec1st;
    unsigned short VolDec;
    unsigned short CurrInterval;
    unsigned short CurrTimes;
    int Rtpc[RTPC_MAX];
} CSE_ECHOWORK;

CSE_TSB *gpTsb[TSB_MAX];
CSE_ECHOWORK EchoWork[ECHOWORK_MAX];

static int mlTsbMoveEchoWork(void);

static inline CSE_TSBDATA *mlTsbGetDataAdrs(unsigned int bank, unsigned int code) {
    if (gpTsb[bank] == 0) {
        return 0;
    }
    if (code >= gpTsb[bank]->numRequest) {
        return 0;
    }
    return &gpTsb[bank]->tsbData[code];
}

static inline void mlTsbSetToReqp(CSE_REQP *pReqp, CSE_TSBDATA *pTSB, unsigned short bank) {
    pReqp->flags = pTSB->flags;
    pReqp->bank = bank;
    pReqp->note = pTSB->note;
    pReqp->vol = pTSB->vol;
    pReqp->pan = pTSB->pan;
    pReqp->pitch = pTSB->pitch;
    pReqp->prio = pTSB->prio;
    pReqp->id1 = pTSB->id1;
    pReqp->id2 = pTSB->id2;
    pReqp->kofftime = pTSB->kofftime;
    pReqp->attr = pTSB->attr;
    pReqp->limit = pTSB->limit;
}

static inline int mlTsbKeyOn(CSE_TSBDATA *pTSB, CSE_REQP *pReqp, unsigned int bank, unsigned int prog) {
    if (pTSB->flags & 0x2) {
        pReqp->flags = pTSB->flags & ~0x8;
    } else {
        pReqp->flags = pTSB->flags | 0x8;
    }
    PlaySe(pReqp, bank, prog);
    return 0;
}

static inline int mlTsbInitEchoWork(void) {
    unsigned int i;

    for (i = 0; i < ECHOWORK_MAX; i++) {
        memset(&EchoWork[i], 0, sizeof(CSE_ECHOWORK));
    }
    return 0;
}

static inline CSE_ECHOWORK *mlTsbPickupEchoWork(unsigned int index) {
    memset(&EchoWork[index], 0, sizeof(CSE_ECHOWORK));
    EchoWork[index].BeFlag = 1;
    return &EchoWork[index];
}

static inline int mlTsbCreateEcho(unsigned int bank, unsigned int code, int *pRtpc) {
    CSE_ECHOWORK *pEchoWork;
    CSE_TSBDATA *pTsb;

    pTsb = mlTsbGetDataAdrs(bank, code);
    pEchoWork = mlTsbPickupEchoWork(pTsb->id1 & 0xF);
    if (pEchoWork == 0) {
        return -1;
    }
    pEchoWork->Bank = bank;
    pEchoWork->Code = code;
    pEchoWork->Interval = pTsb->param0;
    pEchoWork->VolDec1st = pTsb->param1;
    pEchoWork->VolDec = pTsb->param2;
    pEchoWork->Times = pTsb->param3;
    pEchoWork->CurrInterval = 1;
    pEchoWork->CurrTimes = pEchoWork->Times;
    memcpy(pEchoWork->Rtpc, pRtpc, sizeof(pEchoWork->Rtpc));
    return 0;
}

static inline int mlTsbStopEcho(unsigned int bank, unsigned int code) {
    CSE_TSBDATA *pTsb = mlTsbGetDataAdrs(bank, code);

    EchoWork[pTsb->id1 & 0xF].BeFlag = 0;
    return 0;
}

int mlTsbInit(void) {
    unsigned int i;

    mlTsbInitEchoWork();
    for (i = 0; i < TSB_MAX; i++) {
        gpTsb[i] = 0;
    }
    return 0;
}

int mlTsbExecServer(void) {
    mlTsbMoveEchoWork();
    return 0;
}

int mlTsbSetBankAddr(unsigned int bank, void *addr) {
    gpTsb[bank] = addr;
    return 0;
}

/* Plays request code from bank's TSB and the requests it links to, each with aRtpc added to its settings. */
int mlTsbRequest(unsigned short bank, unsigned short code, int *aRtpc) {
    CSE_REQP reqp = {};
    CSE_TSBDATA *pTSB;

    while (1) {
        pTSB = mlTsbGetDataAdrs(bank, code);
        if (pTSB == 0) {
            return -1;
        }
        mlTsbSetToReqp(&reqp, pTSB, bank);
        reqp.note += aRtpc[RTPC_NOTE];
        reqp.id1 += aRtpc[RTPC_ID1];
        reqp.id2 += aRtpc[RTPC_ID2];
        reqp.prio += aRtpc[RTPC_PRIO];
        reqp.vol += aRtpc[RTPC_VOL];
        reqp.pan += aRtpc[RTPC_PAN];
        reqp.pitch += aRtpc[RTPC_PITCH];
        reqp.kofftime += aRtpc[RTPC_KOFFTIME];
        reqp.limit += aRtpc[RTPC_LIMIT];
        switch (pTSB->cmd) {
        case TSB_NOP:
        case TSB_NOP_4:
        case TSB_NOP_8:
        case TSB_NOP_9:
        case TSB_NOP_10:
        case TSB_NOP_11:
        case TSB_NOP_12:
        default:
            break;
        case TSB_ECHO:
            mlTsbCreateEcho(bank, code, aRtpc);
            break;
        case TSB_ECHO_STOP:
            mlTsbStopEcho(bank, code);
            break;
        case TSB_KEYON:
            mlTsbKeyOn(pTSB, &reqp, bank, pTSB->prog + aRtpc[RTPC_PROG]);
            break;
        case TSB_KEYOFF:
            mlSeKeyoff(&reqp);
            break;
        case TSB_STOP:
            mlSeStop(&reqp);
            break;
        case TSB_LFO:
            mlSeSetLfo(&reqp, pTSB->param0, pTSB->param1, pTSB->param2, pTSB->param3);
            break;
        }
        if (pTSB->link != TSB_LINK_END && pTSB->link != code) {
            code = pTSB->link;
        } else {
            break;
        }
    }
    return 0;
}

/* Counts down each echo's interval and replays its request when it runs out, quieter each time. */
static int mlTsbMoveEchoWork(void) {
    unsigned int i;
    CSE_ECHOWORK *pEchoWork;
    CSE_TSBDATA *pTSB;
    CSE_REQP reqp = {};

    for (i = 0; i < ECHOWORK_MAX; i++) {
        pEchoWork = &EchoWork[i];
        if (pEchoWork->BeFlag == 1) {
            pEchoWork->CurrInterval--;
            if (pEchoWork->CurrInterval == 0) {
                pTSB = mlTsbGetDataAdrs(pEchoWork->Bank, pEchoWork->Code);
                mlTsbSetToReqp(&reqp, pTSB, pEchoWork->Bank);
                reqp.note += pEchoWork->Rtpc[RTPC_NOTE];
                reqp.id1 += pEchoWork->Rtpc[RTPC_ID1];
                reqp.id2 += pEchoWork->Rtpc[RTPC_ID2];
                reqp.prio += pEchoWork->Rtpc[RTPC_PRIO];
                reqp.vol += pEchoWork->Rtpc[RTPC_VOL];
                reqp.pan += pEchoWork->Rtpc[RTPC_PAN];
                reqp.pitch += pEchoWork->Rtpc[RTPC_PITCH];
                reqp.kofftime += pEchoWork->Rtpc[RTPC_KOFFTIME];
                reqp.limit += pEchoWork->Rtpc[RTPC_LIMIT];
                mlTsbKeyOn(pTSB, &reqp, pEchoWork->Bank, pTSB->prog + pEchoWork->Rtpc[RTPC_PROG]);
                pEchoWork->CurrTimes--;
                if (pEchoWork->CurrTimes == 0) {
                    pEchoWork->BeFlag = 0;
                } else {
                    pEchoWork->CurrInterval = pEchoWork->Interval;
                    if (pEchoWork->CurrTimes == pEchoWork->Times - 1) {
                        pEchoWork->Rtpc[RTPC_VOL] -= pEchoWork->VolDec1st;
                    } else {
                        pEchoWork->Rtpc[RTPC_VOL] -= pEchoWork->VolDec;
                    }
                    if (pEchoWork->Rtpc[RTPC_VOL] < -127) {
                        pEchoWork->BeFlag = 0;
                    }
                }
            }
        }
    }
    return 0;
}
