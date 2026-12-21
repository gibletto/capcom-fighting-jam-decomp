/*
 * cse_host.c  The sound engine's link to the IOP (CSE's eflSifRpc and emlRpcQueue): the game's queued commands go
 * to the host's driver (port/snd/cse_drv.c) when the engine's server sends them, the wave data straight into the
 * SPU's RAM. Every transfer is over at once, so the driver's status is idle. The starts, key-offs, stops and LFOs
 * go through snd_req.c, which drops those a frame run again made before; volumes, mono and the wave data are set
 * again as they come.
 */

#include "decomp.h"
#include "host.h"

#include "cse_drv.h"
#include "snd_req.h"
#include "spu.h"
#include "state.h"

/* the driver's commands (emlSndDrv.c's, and cse.c's CMD_SEND_BD) */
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
#define CMD_SEND_BD 0x30000000

/* the commands' packets, as emlSndDrv.c and cse.c build them */
typedef struct {
    unsigned int cmd;
    unsigned int guid;
    CSE_REQP reqp;
    CSE_PHDP phdp;
} START;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    CSE_REQP reqp;
    unsigned short pmd_speed, pmd_depth, amd_speed, amd_depth;
} LFO;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    unsigned char bank;
    unsigned char vol;
} BANKVOL;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    unsigned char mono;
} MONO;

typedef struct {
    unsigned int cmd;
    unsigned int guid;
    unsigned int e_addr;
    unsigned int s_addr;
    unsigned int size;
} SEND_BD;

#define QUEUE_MAX 32
#define DATA_MAX 64

/* the requests waiting for the server's next send */
static struct {
    unsigned int type;
    unsigned char data[DATA_MAX];
} queue[QUEUE_MAX];
static int queued;
static int unknown_said;

/* the driver's status (cse.c's CSE_VTRANS_RESULT and the rest): nothing moving */
static uint8_t status[256] __attribute__((aligned(16)));

static void req(CseReq *r, const CSE_REQP *q)
{
    r->flags = q->flags;
    r->attr = q->attr;
    r->prio = q->prio;
    r->bank = q->bank;
    r->note = q->note;
    r->id1 = q->id1;
    r->id2 = q->id2;
    r->vol = q->vol;
    r->pan = q->pan;
    r->pitch = q->pitch;
    r->bend = q->bend;
    r->limit = q->limit;
    r->kofftime = q->kofftime;
    r->guid = q->guid;
}

/* a command to the driver */
static void command(unsigned int type, const void *data)
{
    union {
        unsigned int cmd;
        START start;
        LFO lfo;
        BANKVOL bankvol;
        MONO mono;
        SEND_BD send_bd;
        unsigned char bytes[DATA_MAX];
    } u;
    CseReq r;

    memcpy(&u, data, DATA_MAX);
    if (type == SIFRPC_VTRANS && u.cmd == CMD_SEND_BD) {
        /* the SIF's DMA reads the EE's memory a quadword at a time: an address's low 4 bits are dropped. The game
           sends its fighters' banks from 4 bytes into a quadword (sound.c's pw->ram_adrs is the pack's file 1,
           0x24 in), and their blocks line up only from the quadword's start */
        spu_upload(u.send_bd.s_addr, (const void *)(uintptr_t)(u.send_bd.e_addr & ~15u), u.send_bd.size);
        return;
    }
    if (u.cmd >= CMD_SE_START && u.cmd <= CMD_SE_LFO) {
        unsigned int guid = u.start.guid;
        int now;

        u.start.guid = 0; /* (the packet's own, unused, and left unset by the game: its stack's) */
        now = snd_req(SND_REQ_CSE, u.bytes, DATA_MAX);
        u.start.guid = guid;
        if (!now) {
            return;
        }
    }
    switch (u.cmd) {
    case CMD_SE_START: {
        const START *p = &u.start;
        CseSound snd;

        req(&r, &p->reqp);
        snd.vol = p->phdp.vol;
        snd.pan = p->phdp.pan;
        snd.pitch = p->phdp.pitch;
        snd.bend_low = p->phdp.bendLow;
        snd.bend_high = p->phdp.bendHigh;
        snd.adsr1 = p->phdp.adsr1;
        snd.adsr2 = p->phdp.adsr2;
        snd.freq = p->phdp.freq;
        snd.s_addr = p->phdp.s_addr;
        snd_req_started(cse_drv_start(&r, &snd));
        break;
    }
    case CMD_SE_KEYOFF:
        req(&r, &u.start.reqp);
        cse_drv_key_off(&r);
        break;
    case CMD_SE_STOP:
    case CMD_SE_STOPBANK:
        req(&r, &u.start.reqp);
        cse_drv_stop(&r);
        break;
    case CMD_SE_LFO: {
        const LFO *p = &u.lfo;

        req(&r, &p->reqp);
        cse_drv_lfo(&r, p->pmd_speed, p->pmd_depth, p->amd_speed, p->amd_depth);
        break;
    }
    case CMD_SYS_BANKVOL:
        cse_drv_bank_volume(u.bankvol.bank, u.bankvol.vol);
        break;
    case CMD_SYS_MONO:
        cse_drv_mono(u.mono.mono);
        break;
    default:
        if (!unknown_said) {
            unknown_said = 1;
            host_log("sound: a driver command %08X not known (type %u)", u.cmd, type);
        }
        break;
    }
}

int flSifRpcInit(void)
{
    return 1;
}

void *flSifRpcSend(unsigned int CmdType, void *pData, unsigned int DataSize)
{
    if (CmdType == SIFRPC_INIT) {
        cse_drv_reset();
    } else if (CmdType == SIFRPC_SND || CmdType == SIFRPC_VTRANS) {
        unsigned char data[DATA_MAX] = { 0 };

        memcpy(data, pData, DataSize < DATA_MAX ? DataSize : DATA_MAX);
        command(CmdType, data);
    }
    memset(status, 0, sizeof status);
    return status;
}

int mlRpcQueueInit(void)
{
    queued = 0;
    return 0;
}

int mlRpcQueueSetData(unsigned int type, void *data, unsigned int size)
{
    if (queued == QUEUE_MAX) {
        return -1;
    }
    queue[queued].type = type;
    memset(queue[queued].data, 0, DATA_MAX);
    memcpy(queue[queued].data, data, size < DATA_MAX ? size : DATA_MAX);
    return ++queued;
}

unsigned int mlRpcQueueSend(void)
{
    int i;

    for (i = 0; i < queued; i++) {
        command(queue[i].type, queue[i].data);
    }
    queued = 0;
    return 0;
}

unsigned int mlRpcQueueGetNumVtransReq(void)
{
    int i;
    unsigned int n = 0;

    for (i = 0; i < queued; i++) {
        n += queue[i].type == SIFRPC_VTRANS;
    }
    return n;
}

void cse_host_state(void)
{
    state_add(queue, sizeof queue, "CSE queue");
    state_add(&queued, sizeof queued, "CSE queued");
}
