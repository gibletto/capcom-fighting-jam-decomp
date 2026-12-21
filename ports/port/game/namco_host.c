/*
 * namco_host.c  The System 246's board libraries for the arcade program: n246Jvio (the I/O's switches and coins)
 * and acMem (the board's backup memory and the I/O's buffers). The cabinet is a Jamma one (n246JvioJammaMode):
 * node 0 has both sides' switches, as the library's Jamma reading leaves them, and no JVS boards boot. The
 * switches and coins are the pads' (host_pad: select puts a coin in). The backup memory is host_backup_path's file
 * (the front end's cfj_backup.bin), or memory alone.
 */

#include "decomp.h"
#include "host.h"
#include "state.h"

#define BACKUP_SIZE 0x8000

/* the board's memories, and the IOP module buffer, as arcade/boot.c's HOST_PORT forms name them */
unsigned char host_backup_mem[BACKUP_SIZE] __attribute__((aligned(64)));
unsigned char host_jvs_recv[0x300] __attribute__((aligned(64)));
unsigned char host_jvs_send[0x300] __attribute__((aligned(64)));
unsigned char host_iop_buf[0x80000] __attribute__((aligned(64)));

static JVIO_NODE nodes[2];
static unsigned char work[0x600] __attribute__((aligned(64)));

/* the units a slot's coins give, as the library counts them: coin_rate's to a coin, less those used */
static void coin_rest(JVIO_NODE *n, int slot)
{
    n->coin_rest[slot] = n->coin[slot] * (n->coin_rate[slot] != 0 ? n->coin_rate[slot] : 1) - n->coin_used[slot];
}

void n246JvioInit(void)
{
    memset(nodes, 0, sizeof nodes);
    nodes[0].present = 1;
}

void n246JvioModeSet(int mode)
{
    (void)mode;
}

unsigned char n246JvioJammaMode(void)
{
    return 1;
}

unsigned char n246JvioBoardNum(void)
{
    return 0;
}

int n246JvioBoot(int step)
{
    (void)step;
    return 0;
}

unsigned char n246JvioPlBoard(int pl)
{
    (void)pl;
    return 0;
}

unsigned char n246JvioPlSlot(int pl)
{
    return pl != 0;
}

JVIO_NODE *n246JvioNode(unsigned char node)
{
    return &nodes[node != 0];
}

unsigned char n246JvioTestSw(void)
{
    return nodes[0].system | (nodes[0].sys_sw & 0x80);
}

unsigned char *n246JvioWork(void)
{
    return work;
}

/* the pads (host_pad) as the cabinet's switches, the inverse of arcade/boot.c's jvs_sw_bit to sw_bit: the punches
   on push 1 to 3 (square, triangle, R1), the kicks on 4 to 6 (cross, circle, R2); select puts a coin in. The cabinet's
   own (host_cabinet) as the Jamma side has them: the test switch in the system byte, the service button in side 1's
   switches and, each press, a service credit (the library's jv_jamma_read) */
static const struct {
    uint16_t pad, jvs;
} jvs_map[] = {
    { HOST_PAD_START, 0x8000 }, { HOST_PAD_UP, 0x2000 }, { HOST_PAD_DOWN, 0x1000 }, { HOST_PAD_LEFT, 0x0800 },
    { HOST_PAD_RIGHT, 0x0400 }, { HOST_PAD_SQUARE, 0x0200 }, { HOST_PAD_TRIANGLE, 0x0100 }, { HOST_PAD_R1, 0x0080 },
    { HOST_PAD_CROSS, 0x0040 }, { HOST_PAD_CIRCLE, 0x0020 }, { HOST_PAD_R2, 0x0010 },
};

static uint16_t select_was[2]; /* each side's coin switch at the last frame */
static uint8_t service_was;    /* and the service button's */

void n246JvioRecvFrame(void)
{
    int side;
    size_t i;

    nodes[0].system = (host_cabinet & HOST_CAB_TEST) ? JVS_SYS_TEST : 0;
    if ((host_cabinet & HOST_CAB_SERVICE) && !service_was) {
        nodes[0].credit[0]++;
    }
    service_was = host_cabinet & HOST_CAB_SERVICE;

    for (side = 0; side < 2; side++) {
        uint16_t b = host_pad[side].buttons, sw = 0;

        for (i = 0; i < sizeof jvs_map / sizeof jvs_map[0]; i++) {
            if (b & jvs_map[i].pad) {
                sw |= jvs_map[i].jvs;
            }
        }
        nodes[0].sw[side][0] = sw | (side == 0 && (host_cabinet & HOST_CAB_SERVICE) ? JVS_SW_SERVICE : 0);
        if ((b & HOST_PAD_SELECT) && !select_was[side]) {
            nodes[0].coin[side]++;
            coin_rest(&nodes[0], side);
        }
        select_was[side] = b & HOST_PAD_SELECT;
    }
}

void n246JvioSendFrame(void)
{
}

int n246JvioCoinDec(int board, int slot, unsigned short num)
{
    JVIO_NODE *n = n246JvioNode((unsigned char)board);

    n->coin[slot] = n->coin[slot] > num ? n->coin[slot] - num : 0;
    coin_rest(n, slot);
    return 0;
}


int n246JvioCreditDec(int board, int slot, unsigned short num)
{
    JVIO_NODE *n = n246JvioNode((unsigned char)board);

    n->credit[slot] = n->credit[slot] > num ? n->credit[slot] - num : 0;
    return 0;
}

void n246JvioCoinMechSet(int board, int slot, unsigned short mech)
{
    JVIO_NODE *n = n246JvioNode((unsigned char)board);

    n->coin_rate[slot] = mech;
    coin_rest(n, slot);
}

void n246JvioCounterSet(unsigned char num)
{
    (void)num;
}

void n246JvioMonitorSet(unsigned short contrast, unsigned short bright_r, unsigned short bright_g,
                        unsigned short bright_b, unsigned short sub_r, unsigned short sub_g, unsigned short sub_b)
{
    (void)contrast;
    (void)bright_r;
    (void)bright_g;
    (void)bright_b;
    (void)sub_r;
    (void)sub_g;
    (void)sub_b;
}

int n246JvioReady(int read_first)
{
    (void)read_first;
    return 1;
}

void n246JvioReqClear(void)
{
}

unsigned char n246JvioInputSet(unsigned char node, char kind, unsigned char num)
{
    (void)node;
    (void)kind;
    return num;
}

int n246JvioReqAdd(unsigned char node)
{
    (void)node;
    return 0;
}

int n246JvioReqSend(void)
{
    return 0;
}

char *n246JvioNodeInfo(unsigned char node, int no, char *text)
{
    (void)node;
    (void)no;
    text[0] = 0;
    return text;
}

/* acMem: a transfer is done as it's asked for */
int acMemInit(int param)
{
    FILE *f = host_backup_path != NULL ? fopen(host_backup_path, "rb") : NULL;

    (void)param;
    memset(host_backup_mem, 0, sizeof host_backup_mem);
    if (f != NULL) {
        if (fread(host_backup_mem, 1, sizeof host_backup_mem, f) != sizeof host_backup_mem) {
            host_log("%s: short, the rest left clear", host_backup_path);
        }
        fclose(f);
    }
    return 0;
}

AC_MEM *acMemSetup(AC_MEM *mem, AC_MEM_DONE done, void *arg, int mode)
{
    (void)mode;
    mem->done = done;
    mem->arg = arg;
    mem->state = 0;
    done(arg, 0);
    return mem;
}

int acMemRequest(AC_MEM *mem, AC_MEM_REQ *req, int num)
{
    int wrote = 0;
    int i;

    for (i = 0; i < num; i++) {
        unsigned char *dst = req[i].dst;

        memmove(dst, req[i].src, req[i].size);
        if (dst < host_backup_mem + BACKUP_SIZE && dst + req[i].size > host_backup_mem) {
            wrote = 1;
        }
    }
    if (wrote && host_backup_path != NULL) {
        host_save(host_backup_path, host_backup_mem, sizeof host_backup_mem);
    }
    mem->done(mem->arg, 0);
    return 0;
}

void namco_host_state(void)
{
    state_add(host_backup_mem, sizeof host_backup_mem, "backup memory");
    state_add(host_jvs_recv, sizeof host_jvs_recv, "JVS in");
    state_add(host_jvs_send, sizeof host_jvs_send, "JVS out");
    state_add(host_iop_buf, sizeof host_iop_buf, "IOP buffer");
    state_add(nodes, sizeof nodes, "JVIO nodes");
    state_add(work, sizeof work, "JVIO work");
    state_add(select_was, sizeof select_was, "coin switches");
    state_add(&service_was, sizeof service_was, "service button");
}
