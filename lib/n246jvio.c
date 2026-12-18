/* Namco's n246Jvio: the System 246's JVS master. The IOP side (jvfirm.bin) runs the JVS bus; the library and it
   share a work of two halves, moved by the game's jvio_ hooks: what the IOP reports, and what the library asks of
   it, with a packet buffer each way. */
#include "eekernel.h"
#include "n246jvio.h"
#include "stddef.h"
#include "stdio.h"
#include "string.h"

#define JV_VERSION 0x213 /* the jvfirm.bin this library goes with: 0x21x */

/* the IOP's start-up handshake: each step written to send.cmd, and echoed in recv.cmd once taken */
#define JV_BOOT 0xA326
#define JV_REACT 0x5998
#define JV_RUN 0x3E6F

/* JVS */
#define JVS_SYNC 0xE0
#define JVS_BROADCAST 0xFF
#define JVS_IOIDENT 0x10
#define JVS_CMDREV 0x11
#define JVS_JVSREV 0x12
#define JVS_COMMVER 0x13
#define JVS_FEATCHK 0x14
#define JVS_MAINID 0x15
#define JVS_SWINP 0x20
#define JVS_COININ 0x21
#define JVS_ANLINP 0x22
#define JVS_ROTINP 0x23
#define JVS_SCRPOSINP 0x25
#define JVS_MISCSWINP 0x26
#define JVS_COINDEC 0x30
#define JVS_GENOUT1 0x32
#define JVS_ANLOUT 0x33
#define JVS_RESET 0xF0
#define JVS_SETADDR 0xF1
#define JVS_RESET_ARG 0xD9

/* Namco's own commands */
#define JVN_SYSSW 0x70 /* the board's switches */
#define JVN_SYSSW_PL 0x18 /* JVN_SYSSW's PL: "PL" and two bytes */
#define JVN_LED 0x71 /* the LED board's: a sub-command follows */
#define JVN_LED_RESTART 0x04
#define JVN_LED_VERSION 0x02
#define JVN_LED_BLOCK 0x05
#define JVN_LED_STORE 0x06
#define JVN_LED_FINISH 0x08
#define JVN_IN 0x73 /* words in: 0x80, then how many */

/* a player's switch word: the first byte high */
#define JVS_SW_SERVICE 0x4000

/* the feature check's answer: four bytes a feature, ended by JVS_FEAT_END */
#define JVS_FEAT_END 0x00
#define JVS_FEAT_SWITCH 0x01
#define JVS_FEAT_COIN 0x02
#define JVS_FEAT_ANALOG 0x03
#define JVS_FEAT_ROTARY 0x04
#define JVS_FEAT_KEYCODE 0x05
#define JVS_FEAT_SCREEN 0x06
#define JVS_FEAT_MISC 0x07
#define JVS_FEAT_CARD 0x10
#define JVS_FEAT_HOPPER 0x11
#define JVS_FEAT_GPO 0x12
#define JVS_FEAT_ANALOG_OUT 0x13
#define JVS_FEAT_CHAR 0x14
#define JVS_FEAT_BACKUP 0x15

#define JV_NODES 32
#define JV_SEQ 0x3700 /* a packet number's high byte */
#define JV_NAMCO_UNLOCK 0x615A /* jv_namco_unlock's value for Namco's commands to any board */
#define JV_ID_MAX 100 /* the ID string's characters kept */
#define JV_FIELD_LEN 0x100

/* the IOP's report */
typedef struct {
    unsigned short cmd;     /* 0x000: the last handshake step taken */
    unsigned short version; /* 0x002 */
    unsigned char pad004[4];
    unsigned short ee; /* 0x008: n246JvioIopText's EE */
    unsigned char pad00A[0xA];
    unsigned char jamma; /* 0x014 */
    unsigned char pad015[3];
    unsigned short flags; /* 0x018 */
    unsigned short tc; /* 0x01A: n246JvioIopText's TC */
    unsigned char pad01C[4];
    unsigned char monitor[7]; /* 0x020 */
    unsigned char pad027;
    unsigned short monitor_done;  /* 0x028: the last monitor packet taken */
    unsigned short monitor_level[3]; /* 0x02A: the levels read back, red, green and blue */
    unsigned char sys_sw; /* 0x030 */
    unsigned char jamma_system;          /* 0x031: the Jamma side's, as JVS sends them */
    unsigned short jamma_sw[2];          /* 0x032: each side's switches */
    unsigned short jamma_coin[2][2];     /* 0x036: each slot's coin counter, read twice */
    unsigned short jamma_service;        /* 0x03E: the service credits counted */
    unsigned short done;  /* 0x040: the last packet answered */
    unsigned short done2; /* 0x042: the last tx2 packet answered */
    unsigned short error; /* 0x044: the last packet that failed */
    unsigned char pad046;
    unsigned char sense; /* 0x047: the sense line, under 0x46 once the last board has its address */
    unsigned short link0; /* 0x048 */
    unsigned char pad04A[2];
    unsigned char rx_count; /* 0x04C: n246JvioIopText's RX */
    unsigned char pad04D[0xA];
    unsigned char frame; /* 0x057: the IOP's frame count */
    unsigned char pad058[2];
    unsigned char rx[0x100]; /* 0x05A */
    unsigned char rx2[0x100];
    unsigned char link[JV_NODES]; /* 0x25A */
    unsigned char pad27A[0x86];
} JV_RECV;

/* the library's requests */
typedef struct {
    unsigned short cmd;   /* 0x000 */
    unsigned short frame; /* 0x002 */
    unsigned char counter; /* 0x004: CounterSet's */
    unsigned char pad005[2];
    unsigned char mode;       /* 0x007 */
    unsigned char monitor[7]; /* 0x008 */
    unsigned char monitor_read; /* 1: read the levels back into recv.monitor_level */
    unsigned short monitor_seq; /* MonitorSet's packet number, JV_SEQ in the high byte */
    unsigned char pad012[6];
    unsigned short seq; /* 0x018 */
    unsigned short seq2;  /* 0x01A: the tx2 packet's */
    unsigned char reply;  /* 0x01C: tx wants an answer */
    unsigned char reply2;
    unsigned char tx2_ready; /* 0x01E: ReqSend's packet is in tx2 */
    unsigned char frame8; /* 0x01F */
    unsigned char out_mode; /* 0x020: 0x40 once the frame packet carries outputs, 0xFF at start */
    unsigned char pad021;
    unsigned char tx[0x100]; /* 0x022 */
    unsigned char tx2[0x100];
    unsigned char spare[2]; /* zeroed by Init, read by nothing here */
    unsigned char pad224[0xDC];
} JV_SEND;

typedef struct {
    JV_RECV recv;
    JV_SEND send;
} JV_WORK;

typedef struct {
    char *name;
    unsigned char sys_sw;
    unsigned char pl_set;
} JV_BOARD;

static char jv_version[] = "Library Ver2.13 (UpDate 2003.2/21) for System246 written by Funatsu";

static JV_WORK jv_work;
static JVIO_NODE jv_node[JV_NODES];
static unsigned char jv_board_num;
static unsigned char jv_req[32];
static int jv_req_len; /* tx2's length */
static int jv_dec_step; /* jv_coin_take_step's */
static int jv_dec_node;
static int jv_dec_slot;
static int jv_dec_left; /* the coins the slot should have once taken */
static int jv_log;
static unsigned short jv_jamma_count[3]; /* the Jamma side's counters: coins 1 and 2, service */
static unsigned short jv_jamma_taken[3]; /* how much of each was taken off */
static unsigned char jv_dummy[0x40];
static int jv_setup_step; /* the setup sequence's step, with its boot step, board and errors */
static int jv_setup_boot;
static int jv_setup_node;
static int jv_setup_errors;
static int jv_namco_unlock;
static int jv_jamma;
static unsigned char jv_jamma_system;
static int jv_boot_node;
static int jv_boot_step;
static unsigned short jv_dec_frame; /* recv.frame when the take went out */
static unsigned char jv_led_seq; /* the LED packets' sequence number */
static unsigned char jv_vol_r; /* the monitor's colour volumes its calibration settles on */
static unsigned char jv_vol_g;
static unsigned char jv_vol_b;
static char jv_text[0x40];

static void jv_wait(int frames);
static void jv_reset(void);
static void jv_setaddr(unsigned char node);
static int jv_setaddr_check(unsigned char node);
static void jv_cmdrev(unsigned char node);
static int jv_cmdrev_check(unsigned char n);
static void jv_ioident(unsigned char node);
static int jv_ioident_check(unsigned char n);
static void jv_featchk(unsigned char node);
static int jv_featchk_check(unsigned char n);
static char *jv_id_field(unsigned char n, char letter, char *out);
static int jv_jvs_rev(unsigned char n);
static void jv_rx_log(volatile unsigned char *pkt);
static void jv_node_clear(void);
static void jv_jamma_read(void);
static int jv_rx_frame(void);
static void jv_service_read(void);
static void jv_out_set(void);
static void jv_jamma_take(void);
static void jv_coin_take_step(void);
static void jv_coin_take_done(void);
static void jv_credit_take(void);
static void jv_mainid(unsigned char n, unsigned char *id);
static int jv_mainid_check(unsigned char n);
static void jv_tx_close(volatile unsigned char *pkt);
static void jv_tx_send(int frame, int reply);
static void jv_frame_sync(void);
static int jv_led_version(unsigned char n);
static int jv_led_version_check(unsigned char n);
static void jv_led_block(unsigned char n, unsigned char pass, unsigned char *list, unsigned char *data);
static int jv_led_block_check(unsigned char n, unsigned char mode);
static void jv_led_store(unsigned char n);
static int jv_led_store_check(unsigned char n, unsigned char mode);
static void jv_led_finish(unsigned char n);
static int jv_led_finish_check(unsigned char n);
static void jv_led_restart(unsigned char n);
static int jv_led_restart_check(unsigned char n);
static void jv_pl_set(unsigned char n, unsigned char data0, unsigned char data1);
static int jv_pl_set_check(unsigned char n);
static void jv_out_mode_set(unsigned char mode);

void n246JvioInit(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    unsigned short flags;
    int i;

    jv_node_clear();
    for (i = 0; i < 3; i++) {
        jv_jamma_count[i] = 0;
        jv_jamma_taken[i] = 0;
    }
    send->seq = 0;
    send->seq2 = 0;
    send->reply = 0;
    send->reply2 = 0;
    send->tx2_ready = 0;
    send->out_mode = 0xFF;
    send->frame8 = 0;
    send->counter = 1;
    send->mode = 0;
    send->monitor_read = 0;
    send->monitor_seq = 0;
    send->spare[0] = 0;
    send->spare[1] = 0;
    send->cmd = JV_BOOT;
    jvio_send();
    printf("n246Jvio boot\n");
    while (recv->cmd != JV_BOOT) {
        jv_wait(4);
    }
    send->cmd = JV_REACT;
    jvio_send();
    printf("n246Jvio mother reaction\n");
    while (recv->cmd != JV_REACT) {
        jv_wait(4);
    }
    flags = 0;
    send->cmd = JV_RUN;
    jvio_send();
    while (recv->cmd != JV_RUN) {
        jv_wait(4);
        if (flags != recv->flags) {
            flags = ~flags;
            flags &= recv->flags;
            if (flags & 1) {
                printf("n246Jvio mother start v_blank\n");
            }
            if (flags & 2) {
                printf("n246Jvio mother run main loop\n");
            }
            if (flags & 4) {
                printf("n246Jvio mother read jamma sw\n");
            }
            flags = recv->flags;
        }
    }
    if (flags != recv->flags) {
        flags = ~flags;
        flags &= recv->flags;
        if (flags & 1) {
            printf("n246Jvio mother start v_blank\n");
        }
        if (flags & 2) {
            printf("n246Jvio mother run Main loop\n");
        }
        if (flags & 4) {
            printf("n246Jvio mother read Jamma sw\n");
        }
        flags = recv->flags;
    }
    if ((recv->version & 0xFFF0) == (JV_VERSION & 0xFFF0)) {
        printf("n246Jvio version %04X/%04X\n", JV_VERSION, recv->version);
    } else {
        printf("n246Jvio err for mismatch version\n");
        printf("  n246Jvio   version= %04X\n", JV_VERSION);
        printf("  jvfirm.bin version= %04X\n", recv->version);
    }
    jv_setup_step = 0;
    send->monitor[0] = recv->monitor[0];
    jv_namco_unlock = 0;
    jv_jamma_system = 0;
    send->monitor[1] = recv->monitor[1];
    jv_log = 0;
    send->monitor[2] = recv->monitor[2];
    send->monitor[3] = recv->monitor[3];
    send->monitor[4] = recv->monitor[4];
    send->monitor[5] = recv->monitor[5];
    send->monitor[6] = recv->monitor[6];
    jv_jamma = recv->jamma;
    jvio_send();
}

/* the IOP's report read into the nodes: the switches, each board's link, the frame packet's answer */
void n246JvioRecvFrame(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    JVIO_NODE *node;
    int i;

    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    node = jv_node;
    node->sys_sw = recv->sys_sw;
    if (jv_jamma != 0) {
        jv_jamma_read();
    }
    if (jv_board_num != 0) {
        node->status = recv->link0;
        for (i = 1; i < JV_NODES; i++) {
            jv_node[i].status = recv->link[i];
        }
        jv_rx_frame();
        jv_service_read();
    }
}

void n246JvioSendFrame(void)
{
    volatile JV_SEND *send = &jv_work.send;

    jv_out_set();
    jv_jamma_take();
    jv_coin_take_step();
    jv_credit_take();
    send->frame8++;
    send->frame++;
    jvio_cache_sync(&jv_work.send, &jv_work.send + 1);
}

void n246JvioCountGet(int *count)
{
    *count++ = jv_dec_step;
    *count++ = jv_dec_node;
    *count++ = jv_dec_slot;
    *count = jv_dec_left;
}

static void jv_node_clear(void)
{
    JVIO_NODE *node;
    int i;
    int j;
    int k;

    jv_board_num = 0;
    jv_req_len = 0;
    jv_dec_step = 0;
    jv_dec_node = 0;
    jv_dec_slot = 0;
    jv_dec_left = 0;
    node = jv_node;
    for (i = 0; i < JV_NODES; i++, node++) {
        node->present = 0;
        node->state = 0;
        node->status = 0;
        node->cmdrev = 0;
        node->jvsrev = 0;
        node->commver = 0;
        node->system = 0;
        node->sys_sw = 0;
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 4; k++) {
                node->sw[j][k] = 0;
                node->sw_up[j][k] = 0;
                node->sw_up_old[j][k] = 0;
            }
            node->credit[j] = 0;
            node->credit_dec[j] = 0;
            node->service_state[j] = 0;
            node->service_count[j] = 0;
        }
        for (j = 0; j < 4; j++) {
            node->coin[j] = 0;
            node->coin_stat[j] = 0;
            node->coin_dec[j] = 0;
            node->coin_rest[j] = 0;
            node->coin_rate[j] = 1;
            node->coin_used[j] = 0;
        }
        for (j = 0; j < 16; j++) {
            node->analog[j] = 0;
        }
        for (j = 0; j < 8; j++) {
            node->rotary[j] = 0;
        }
        for (j = 0; j < 2; j++) {
            node->screen_x[j] = 0;
            node->screen_y[j] = 0;
        }
        for (j = 0; j < 4; j++) {
            node->gpo[j] = 0;
        }
        node->gpo_out = jv_dummy;
        for (j = 0; j < 8; j++) {
            node->analog_out[j] = 0;
        }
        node->analog_out_buf = jv_dummy;
        for (j = 0; j < 8; j++) {
            node->led[j] = 0;
        }
        node->led_out = jv_dummy;
        for (j = 0; j < 2; j++) {
            node->namco_in[j] = 0;
        }
        for (j = 0; j < JVIO_ID_LEN; j++) {
            node->id[0] = 0;
        }
        node->spec.players = 0;
        node->spec.switches = 0;
        node->spec.coins = 0;
        node->spec.analogs = 0;
        node->spec.rotaries = 0;
        node->spec.keycode = 0;
        node->spec.screens = 0;
        node->spec.cards = 0;
        node->spec.hoppers = 0;
        node->spec.gpos = 0;
        node->spec.analog_outs = 0;
        node->spec.misc = 0;
        node->spec.cyber_lead = 0;
        node->spec.slotlink = 0;
        node->spec.pl_set = 0;
        node->spec.sys_sw = 0;
        node->spec.namco = 0;
        node->spec.backup = 0;
        node->spec.char_width = 0;
        node->spec.char_height = 0;
        node->spec.analog_bits = 0;
        node->spec.screen_x_bits = 0;
        node->spec.screen_y_bits = 0;
        node->spec.char_type = 0;
        node->req.players = 0;
        node->req.switches = 0;
        node->req.coins = 0;
        node->req.analogs = 0;
        node->req.rotaries = 0;
        node->req.keycode = 0;
        node->req.screens = 0;
        node->req.cards = 0;
        node->req.hoppers = 0;
        node->req.gpos = 0;
        node->req.analog_outs = 0;
        node->req.misc = 0;
        node->req.led = 0;
        node->req.namco_in = 0;
        node->req.spare = 0;
        node->req.sys_sw = 0;
    }
}


static void jv_wait(int frames)
{
    int i;

    for (i = 0; i < frames; i++) {
        jvio_vsync(0);
    }
    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
}

unsigned char *n246JvioWork(void)
{
    return (unsigned char *)&jv_work;
}

JV_RECV *n246JvioRecvWork(void)
{
    return &jv_work.recv;
}

JV_SEND *n246JvioSendWork(void)
{
    return &jv_work.send;
}

JVIO_NODE *n246JvioNode(unsigned char node)
{
    return &jv_node[node];
}

void n246JvioRecvSync(void)
{
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
}

unsigned char *n246JvioTxBuf(void)
{
    JV_SEND *send = &jv_work.send;

    return send->tx;
}

unsigned char *n246JvioRxBuf(void)
{
    JV_RECV *recv = &jv_work.recv;

    return recv->rx;
}

unsigned char *n246JvioTx2Buf(void)
{
    JV_SEND *send = &jv_work.send;

    return send->tx2;
}

unsigned char *n246JvioRx2Buf(void)
{
    JV_RECV *recv = &jv_work.recv;

    return recv->rx2;
}

unsigned char n246JvioBoardNum(void)
{
    return jv_board_num;
}

unsigned char n246JvioJammaMode(void)
{
    return jv_jamma;
}

void n246JvioBootReset(void)
{
    jv_boot_step = 0;
}

void n246JvioBootStep(void)
{
    jv_boot_step = n246JvioBoot(jv_boot_step);
}

int n246JvioBoot(int step)
{
    volatile JV_RECV *recv = &jv_work.recv;
    JVIO_NODE *node;
    int i;
    int r;

    switch (step) {
    case 0:
        jv_board_num = 0;
        jv_boot_node = 1;
        jv_node[0].status = 0;
        jv_log = 1;
        step = 1;
        break;
    case 1:
        if (++jv_node[0].status >= 30) {
            jv_reset();
            step = 2;
            jv_node[0].status = 0;
        }
        break;
    case 2:
        if (++jv_node[0].status >= 30) {
            jv_reset();
            step = 3;
            jv_node[0].status = 0;
        }
        break;
    case 3:
        step = 4;
        jv_setaddr(jv_boot_node);
        break;
    case 4:
        switch (jv_setaddr_check(jv_boot_node)) {
        case 1:
            jv_node[0].status = 0;
            step = 5;
            jv_boot_node++;
            break;
        case -1:
            jv_boot_node = 1;
            step = 6;
            jv_node[0].status = 0;
            break;
        }
        break;
    case 5:
        if (++jv_node[0].status < 2) {
            break;
        }
        jvio_recv();
        jvio_cache_sync(&jv_work.recv, &jv_work.send);
        if (recv->sense >= 0x46) {
            step = 3;
        } else {
            jv_board_num = jv_boot_node - 1;
            step = 9;
        }
        break;
    case 6:
        if (++jv_node[0].status >= 120) {
            jv_reset();
            step = 7;
            jv_node[0].status = 0;
        }
        break;
    case 7:
        if (++jv_node[0].status >= 120) {
            jv_reset();
            step = 8;
            jv_node[0].status = 0;
        }
        break;
    case 8:
        if (++jv_node[0].status >= 120) {
            step = 3;
        }
        break;
    case 9:
        if (n246JvioBoardNum() == 0) {
            step = 16;
        } else {
            jv_boot_node = 1;
            step = 10;
        }
        break;
    case 10:
        step = 11;
        jv_cmdrev(jv_boot_node);
        break;
    case 11:
        switch (jv_cmdrev_check(jv_boot_node)) {
        case 1:
            jv_boot_node++;
            if (n246JvioBoardNum() < jv_boot_node) {
                jv_boot_node = 1;
                step = 12;
            } else {
                step = 10;
            }
            break;
        case -1:
            step = 6;
            jv_node[0].status = 0;
            break;
        }
        break;
    case 12:
        step = 13;
        jv_ioident(jv_boot_node);
        break;
    case 13:
        switch (jv_ioident_check(jv_boot_node)) {
        case 1:
            jv_boot_node++;
            if (n246JvioBoardNum() < jv_boot_node) {
                jv_boot_node = 1;
                step = 14;
            } else {
                step = 12;
            }
            break;
        case -1:
            step = 6;
            jv_node[0].status = 0;
            break;
        }
        break;
    case 14:
        step = 15;
        jv_featchk(jv_boot_node);
        break;
    case 15:
        switch (jv_featchk_check(jv_boot_node)) {
        case 1:
            jv_boot_node++;
            if (n246JvioBoardNum() < jv_boot_node) {
                step = 16;
            } else {
                step = 14;
            }
            break;
        case -1:
            step = 6;
            jv_node[0].status = 0;
            break;
        }
        break;
    case 16:
        node = jv_node;
        node->state = 1;
        node++;
        for (i = 1; i < JV_NODES; i++, node++) {
            if (node->present) {
                node->state = 2;
            }
        }
        step = 0;
        jv_log = 0;
        break;
    }
    return step;
}


/* every board reset: twice, as JVS asks */
static void jv_reset(void)
{
    volatile JV_SEND *send = &jv_work.send;

    jv_node_clear();
    send->tx[0] = JVS_SYNC;
    send->tx[1] = JVS_BROADCAST;
    send->tx[2] = 3;
    send->tx[3] = JVS_RESET;
    send->tx[4] = JVS_RESET_ARG;
    jv_tx_close(jv_work.send.tx);
    jv_tx_send(0, 0);
}

static void jv_setaddr(unsigned char node)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = JVS_BROADCAST;
    send->tx[2] = 3;
    send->tx[3] = JVS_SETADDR;
    send->tx[4] = node;
    jv_tx_close(jv_work.send.tx);
    jv_tx_send(0, 1);
}

/* the boards' answer to JVS_SETADDR: 1 once the board at node has its address, -1 when it failed, else 0 */
static int jv_setaddr_check(unsigned char node)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        jv_rx_log(jv_work.recv.rx);
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_node[node].state = 1;
        jv_node[node].present = 1;
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

/* ask the board at node its command format, JVS and communication revisions */
static void jv_cmdrev(unsigned char node)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = node;
    send->tx[2] = 4;
    send->tx[3] = JVS_CMDREV;
    send->tx[4] = JVS_JVSREV;
    send->tx[5] = JVS_COMMVER;
    jv_tx_close(jv_work.send.tx);
    jv_tx_send(0, 1);
}

static int jv_cmdrev_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    JVIO_NODE *node;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        jv_rx_log(jv_work.recv.rx);
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        node = &jv_node[n];
        node->cmdrev = recv->rx[5];
        if (recv->rx[6] != 1) {
            return -1;
        }
        node->jvsrev = recv->rx[7];
        if (recv->rx[8] != 1) {
            return -1;
        }
        node->commver = recv->rx[9];
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

static void jv_ioident(unsigned char node)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = node;
    send->tx[2] = 2;
    send->tx[3] = JVS_IOIDENT;
    jv_tx_close(jv_work.send.tx);
    jv_tx_send(0, 1);
}

/* Namco's boards, by the name in their ID string: which answer the board switch read (0x70 3) */
static JV_BOARD jv_boards[] = {
    { "I/O CYBER LEAD", 1, 0 },
    { "ASCA-1", 1, 0 },
    { "ASCA-3", 1, 1 },
    { "ASCA-5", 1, 1 },
    { "TSS-I/O", 1, 0 },
    { "MIU-I/O", 1, 1 },
    { "TMIU-I/O", 1, 1 },
    { "RAYS PCB", 1, 1 },
    { "Jamma I/O", 1, 1 },
    { "EM I/O1-01", 1, 0 },
    { "EM I/O1-02", 1, 0 },
    { "FCA-1", 1, 1 },
    { "FCB", 1, 1 },
    { "P-DRIVE PCB", 1, 1 },
    { ";", 0, 0 },
};

static int jv_ioident_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    JVIO_NODE *node;
    volatile unsigned char *src;
    char *dst;
    unsigned char sys_sw;
    unsigned char pl_set;
    char field[JV_FIELD_LEN];
    int i;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_rx_log(jv_work.recv.rx);
        node = &jv_node[n];
        src = &recv->rx[5];
        dst = jv_node[n].id;
        for (i = 0; i < JV_ID_MAX && *src != '\0'; i++) {
            *dst++ = *src++;
        }
        *dst = '\0';
        jv_id_field(n, 'M', field);
        if (memcmp(field, "namco ltd.", 10) == 0) {
            node->spec.namco = 1;
            jv_id_field(n, 'I', field);
            if (strcmp(field, "I/O CYBER LEAD") == 0) {
                node->spec.cyber_lead = 1;
            }
            sys_sw = 0;
            pl_set = 0;
            for (i = 0; jv_boards[i].name[0] != ';'; i++) {
                if (strcmp(field, jv_boards[i].name) == 0) {
                    sys_sw = jv_boards[i].sys_sw;
                    pl_set = jv_boards[i].pl_set;
                    break;
                }
            }
            node->spec.sys_sw = sys_sw;
            node->spec.pl_set = pl_set;
            jv_id_field(n, 'D', field);
            for (i = 0; i < JV_FIELD_LEN; i++) {
                if (field[i] == '\0') {
                    break;
                }
                if (field[i] == 'S' && memcmp(&field[i], "SlotLink", 8) == 0) {
                    node->spec.slotlink = 2;
                    break;
                }
            }
        }
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

static void jv_featchk(unsigned char node)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = node;
    send->tx[2] = 2;
    send->tx[3] = JVS_FEATCHK;
    jv_tx_close(jv_work.send.tx);
    jv_tx_send(0, 1);
}

static int jv_featchk_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    JVIO_NODE *node;
    volatile unsigned char *p;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_rx_log(jv_work.recv.rx);
        p = &recv->rx[5];
        node = &jv_node[n];
        for (; *p != JVS_FEAT_END; p += 4) {
            switch (*p) {
            case JVS_FEAT_SWITCH:
                node->spec.players = p[1];
                node->spec.switches = p[2];
                break;
            case JVS_FEAT_COIN:
                node->spec.coins = p[1];
                break;
            case JVS_FEAT_ANALOG:
                node->spec.analogs = p[1];
                if (jv_jvs_rev(n) >= 3) {
                    node->spec.analog_bits = p[2];
                } else {
                    node->spec.analog_bits = 0;
                }
                break;
            case JVS_FEAT_ROTARY:
                node->spec.rotaries = p[1];
                break;
            case JVS_FEAT_KEYCODE:
                node->spec.keycode = 1;
                break;
            case JVS_FEAT_SCREEN:
                node->spec.screen_x_bits = p[1];
                node->spec.screen_y_bits = p[2];
                node->spec.screens = p[3];
                break;
            case JVS_FEAT_MISC:
                if (jv_jvs_rev(n) >= 3) {
                    node->spec.misc = (p[1] << 8) | p[2];
                }
                break;
            case JVS_FEAT_CARD:
                node->spec.cards = p[1];
                break;
            case JVS_FEAT_HOPPER:
                node->spec.hoppers = p[1];
                break;
            case JVS_FEAT_GPO:
                node->spec.gpos = p[1];
                break;
            case JVS_FEAT_ANALOG_OUT:
                node->spec.analog_outs = p[1];
                break;
            case JVS_FEAT_CHAR:
                node->spec.char_width = p[1];
                node->spec.char_height = p[2];
                if (jv_jvs_rev(n) >= 3) {
                    node->spec.char_type = p[3];
                } else {
                    node->spec.char_type = 0;
                }
                break;
            case JVS_FEAT_BACKUP:
                node->spec.backup = 1;
                break;
            }
        }
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

/* how many of kind node is read for each frame, as far as the board has them: the number taken */
unsigned char n246JvioInputSet(unsigned char n, char kind, unsigned char num)
{
    JVIO_NODE *node;

    if (n > jv_board_num) {
        return 0;
    }
    node = &jv_node[n];
    switch (kind) {
    case 'P':
        if (num > node->spec.players) {
            num = node->spec.players;
        }
        if (num > 4) {
            num = 4;
        }
        node->req.players = num;
        break;
    case 'B':
        if (num > node->spec.switches) {
            num = node->spec.switches;
        }
        if (num > 64) {
            num = 64;
        }
        node->req.switches = num;
        break;
    case 'C':
        if (num > node->spec.coins) {
            num = node->spec.coins;
        }
        if (num > 4) {
            num = 4;
        }
        node->req.coins = num;
        break;
    case 'A':
        if (num > node->spec.analogs) {
            num = node->spec.analogs;
        }
        if (num > 16) {
            num = 16;
        }
        node->req.analogs = num;
        break;
    case 'R':
        if (num > node->spec.rotaries) {
            num = node->spec.rotaries;
        }
        if (num > 8) {
            num = 8;
        }
        node->req.rotaries = num;
        break;
    case 'K':
        if (node->spec.keycode != 0 && num != 0) {
            num = 1;
        } else {
            num = 0;
        }
        node->req.keycode = num;
        break;
    case 'S':
        if (num > node->spec.screens) {
            num = node->spec.screens;
        }
        if (num > 2) {
            num = 2;
        }
        node->req.screens = num;
        break;
    case 'D':
        if (num > node->spec.cards) {
            num = node->spec.cards;
        }
        node->req.cards = num;
        break;
    case 'H':
        if (num > node->spec.hoppers) {
            num = node->spec.hoppers;
        }
        node->req.hoppers = num;
        break;
    case 'G':
        if (num > node->spec.gpos) {
            num = node->spec.gpos;
        }
        if (num > 32) {
            num = 32;
        }
        node->req.gpos = num;
        break;
    case 'O':
        if (num > node->spec.analog_outs) {
            num = node->spec.analog_outs;
        }
        if (num > 8) {
            num = 8;
        }
        node->req.analog_outs = num;
        break;
    case 'W':
        if (num > node->spec.misc) {
            num = node->spec.misc;
        }
        if (num > 64) {
            num = 64;
        }
        node->req.misc = num;
        break;
    }
    return num;
}

/* Namco's own inputs: 'L' the LEDs of the I/O CYBER LEAD, 'D' the board switches */
unsigned char n246JvioNamcoInputSet(unsigned char n, char kind, unsigned char num)
{
    JVIO_NODE *node;

    if (n > jv_board_num) {
        return 0;
    }
    node = &jv_node[n];
    switch (kind) {
    case 'L':
        if (node->spec.cyber_lead != 0 && num != 0) {
            num = 1;
        } else {
            num = 0;
        }
        node->req.led = num;
        break;
    case 'D':
        if (node->spec.sys_sw != 0 && num != 0) {
            num = 1;
        } else {
            num = 0;
        }
        node->req.sys_sw = num;
        break;
    }
    return num;
}

/* the main board's ID string to each Namco board, each tried up to eight times */
void n246JvioMainIdSet(unsigned char *id)
{
    int n;
    int i;
    int r;

    for (n = 1; n <= jv_board_num; n++) {
        if (jv_node[n].spec.namco == 0 && jv_namco_unlock != JV_NAMCO_UNLOCK) {
            continue;
        }
        for (i = 0; i < 8; i++) {
            jv_mainid(n, id);
            do {
                jvio_vsync(0);
                r = jv_mainid_check(n);
            } while (r == 0);
            if (r > 0) {
                break;
            }
        }
    }
}

/* JVS_MAINID to the board at n, the ID kept as node 0's */
static void jv_mainid(unsigned char n, unsigned char *id)
{
    volatile JV_SEND *send;
    volatile unsigned char *pkt;
    unsigned char len;
    volatile unsigned char *tx;
    char *own;
    int i;

    if (jv_node[n].spec.namco == 0 && jv_namco_unlock != JV_NAMCO_UNLOCK) {
        return;
    }
    send = &jv_work.send;
    pkt = send->tx;
    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[3] = JVS_MAINID;
    tx = &send->tx[4];
    own = jv_node[0].id;
    len = 2;
    for (i = 0; i < JV_ID_MAX && *id != '\0'; i++) {
        *own++ = *id;
        len++;
        *tx++ = *id++;
    }
    *tx = '\0';
    len++;
    *own = '\0';
    send->tx[2] = len;
    jv_tx_close(pkt);
    jv_tx_send(0, 1);
}

static int jv_mainid_check(unsigned char n)
{
    volatile JV_RECV *recv;
    volatile JV_SEND *send;

    if (jv_node[n].spec.namco == 0 && jv_namco_unlock != JV_NAMCO_UNLOCK) {
        return 1;
    }
    recv = &jv_work.recv;
    send = &jv_work.send;
    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        jv_rx_log(jv_work.recv.rx);
        if (recv->rx[3] != 1) {
            return -1;
        }
        if (recv->rx[4] != 1) {
            return -1;
        }
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

/* Namco's own commands to every board, not only those that name Namco */
void n246JvioNamcoUnlock(void)
{
    jv_namco_unlock = JV_NAMCO_UNLOCK;
}

/* JVS_COININ to the board at n */
static void jv_coin_read(unsigned char n)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 3;
    send->tx[3] = JVS_COININ;
    send->tx[4] = jv_node[n].req.coins;
    jv_tx_close(jv_work.send.tx);
    jv_tx_send(0, 1);
}

static int jv_coin_read_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    volatile unsigned char *p;
    JVIO_NODE *node;
    unsigned short coin;
    int i;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        jv_rx_log(jv_work.recv.rx);
        if (recv->rx[3] != 1) {
            return -1;
        }
        p = &recv->rx[4];
        if (*p++ != 1) {
            return -1;
        }
        node = &jv_node[n];
        for (i = 0; i < node->req.coins; i++) {
            node->coin_stat[i] = *p >> 6;
            coin = (*p++ << 8) & 0x3F00;
            node->coin[i] = coin | *p++;
        }
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

/* JVS_COINDEC of num from slot of the board at n, and JVS_COININ */
static void jv_coin_dec(unsigned char n, unsigned char slot, unsigned short num)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 7;
    send->tx[3] = JVS_COINDEC;
    send->tx[4] = slot + 1;
    send->tx[5] = num >> 8;
    send->tx[6] = num;
    send->tx[7] = JVS_COININ;
    send->tx[8] = jv_node[n].req.coins;
    jv_tx_close(jv_work.send.tx);
    jv_tx_send(0, 1);
}

static int jv_coin_dec_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    volatile unsigned char *p;
    JVIO_NODE *node;
    unsigned short coin;
    int i;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        jv_rx_log(jv_work.recv.rx);
        if (recv->rx[3] != 1) {
            return -1;
        }
        p = &recv->rx[4];
        if (*p++ != 1) {
            return -1;
        }
        if (*p++ != 1) {
            return -1;
        }
        node = &jv_node[n];
        for (i = 0; i < node->req.coins; i++) {
            node->coin_stat[i] = *p >> 6;
            coin = (*p++ << 8) & 0x3F00;
            node->coin[i] = coin | *p++;
        }
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

/* the checksum after a packet's data: its node, length and data summed */
void n246JvioSumSet(volatile unsigned char *pkt)
{
    volatile unsigned char len;
    volatile unsigned char sum;
    volatile unsigned char i;

    len = pkt[2];
    sum = pkt[1];
    pkt += 2;
    for (i = 0; i < len; i++) {
        sum += *pkt++;
    }
    *pkt = sum;
}

/* the boot packet: 1 once answered, -1 when it failed, else 0 */
int n246JvioTxDone(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        return 1;
    }
    if (send->seq == recv->error) {
        return -1;
    }
    return 0;
}

/* the checksum on a packet, and the packet in the log */
static void jv_tx_close(volatile unsigned char *pkt)
{
    volatile unsigned char len;
    volatile unsigned char sum;
    volatile unsigned char i;
    volatile unsigned char *p;

    len = pkt[2];
    sum = pkt[1];
    p = pkt + 2;
    for (i = 0; i < len; i++) {
        sum += *p++;
    }
    *p = sum;
    if (jv_log) {
        printf("Tx ");
        len = pkt[2] + 3;
        for (i = 0; i < len; i++) {
            printf("%02X ", *pkt++);
        }
        printf("\n");
    }
}

/* the packet to the IOP: the boot packet in tx, else the frame's requests in tx2; reply when it wants an answer */
static void jv_tx_send(int frame, int reply)
{
    volatile JV_SEND *send = &jv_work.send;
    volatile unsigned char wait;
    volatile unsigned char seq;

    wait = reply;
    if (frame == 0) {
        send->reply = wait;
        seq = send->seq;
        seq++;
        send->seq = seq | JV_SEQ;
    } else {
        send->reply2 = wait;
        send->seq2 = JV_SEQ;
    }
    jvio_send();
}

/* as n246JvioTxDone, 1 at once when skip */
int n246JvioTxCheck(int skip)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (!skip && send->seq != recv->done) {
        if (send->seq == recv->error) {
            return -1;
        }
        return 0;
    }
    return 1;
}

/* no board asked for this frame */
void n246JvioReqClear(void)
{
    int i;

    for (i = 0; i < JV_NODES; i++) {
        jv_req[i] = 0;
    }
    jv_req_len = 0;
}

/* node's reads for each frame, as InputSet asked, put in the frame's packet: its length so far, -1 on an error */
int n246JvioReqAdd(unsigned char n)
{
    volatile JV_SEND *send;
    JVIO_NODE *node;
    volatile unsigned char *p;
    unsigned char len;
    int bytes;
    int i;

    if (n > jv_board_num) {
        if (jv_board_num == 0) {
            printf("n246Jvio Err: Not Connect I/O Board\n");
            return -1;
        }
        return jv_req_len;
    }
    for (i = 0; i < JV_NODES; i++) {
        if (jv_req[i] == 0) {
            jv_req[i] = n;
            break;
        }
    }
    send = &jv_work.send;
    p = &send->tx2[jv_req_len];
    *p++ = JVS_SYNC;
    *p++ = n;
    p++;
    len = 0;
    node = &jv_node[n];
    if (node->req.players != 0 && node->req.switches != 0) {
        *p++ = JVS_SWINP;
        *p++ = node->req.players;
        *p++ = (node->req.switches + 7) >> 3;
        len += 3;
    }
    if (node->req.coins != 0) {
        *p++ = JVS_COININ;
        *p++ = node->req.coins;
        len += 2;
    }
    if (node->req.analogs != 0) {
        *p++ = JVS_ANLINP;
        *p++ = node->req.analogs;
        len += 2;
    }
    if (node->req.rotaries != 0) {
        *p++ = JVS_ROTINP;
        *p++ = node->req.rotaries;
        len += 2;
    }
    for (i = 0; i < node->req.screens; i++) {
        *p++ = JVS_SCRPOSINP;
        *p++ = i + 1;
        len += 2;
    }
    if (node->req.misc != 0) {
        *p++ = JVS_MISCSWINP;
        *p++ = (node->req.misc + 7) >> 3;
        len += 2;
    }
    if (node->req.namco_in != 0) {
        *p++ = JVN_IN;
        *p++ = 0x80;
        *p++ = node->req.namco_in;
        len += 3;
    }
    if (node->req.sys_sw != 0) {
        *p++ = JVN_SYSSW;
        *p++ = 3;
        len += 2;
    }
    if (node->req.gpos != 0) {
        *p++ = JVS_GENOUT1;
        bytes = (node->req.gpos + 7) >> 3;
        *p++ = bytes;
        node->gpo_out = p;
        for (i = 0; i < bytes; i++) {
            *p++ = node->gpo[i];
        }
        len += bytes + 2;
        send->out_mode = 0x40;
    }
    if (node->req.analog_outs != 0) {
        *p++ = JVS_ANLOUT;
        *p++ = node->req.analog_outs;
        node->analog_out_buf = p;
        for (i = 0; i < node->req.analog_outs; i++) {
            *p++ = node->analog_out[i] >> 8;
            *p++ = node->analog_out[i];
        }
        len += node->req.analog_outs * 2 + 2;
        send->out_mode = 0x40;
    }
    if (node->req.led != 0) {
        *p++ = JVN_LED;
        *p++ = 1;
        node->led_out = p;
        for (i = 0; i < 8; i++) {
            *p++ = node->led[i];
        }
        len += 10;
    }
    send->tx2[jv_req_len + 2] = len + 1;
    jv_log = 1;
    jv_tx_close(&send->tx2[jv_req_len]);
    jv_log = 0;
    jv_req_len += len + 4;
    if (jv_req_len >= 0x100) {
        printf("n246Jvio Err: Overflow Packet on TxVsync Buffer\n");
        return -1;
    }
    return jv_req_len;
}

/* the frame's packet sent, and its answer waited for: -1 on an error */
int n246JvioReqSend(void)
{
    volatile JV_SEND *send;

    if (jv_board_num == 0) {
        printf("n246Jvio Err: Not Connect I/O Board\n");
        return -1;
    }
    if (jv_req_len >= 0x100) {
        printf("n246Jvio Err: Overflow Packet on TxVsync Buffer\n");
        return -1;
    }
    send = &jv_work.send;
    send->tx2[jv_req_len] = 0;
    send->tx2_ready = 1;
    jv_tx_send(1, 1);
    jv_frame_sync();
    return 0;
}

/* the frame's packet out and its answer in, then the next frame's ready */
static void jv_frame_sync(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    unsigned short seq;

    jvio_vsync(0);
    seq = send->seq2;
    send->seq2 = (seq & 0xFF00) | ((seq + 1) & 0xFF);
    jvio_send();
    do {
        jvio_vsync(0);
        jvio_recv();
    } while (recv->done2 == 0 || recv->done2 != send->seq2);
    jvio_recv();
    n246JvioRecvFrame();
    n246JvioSendFrame();
    jvio_send();
}

/* the frame packet's answers read into the nodes, one per request sent: -1 when a report isn't the one asked for */
static int jv_rx_frame(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile unsigned char *p = recv->rx2;
    JVIO_NODE *node;
    unsigned char len;
    unsigned int w;
    int bytes;
    int k;
    int i;
    int j;

    for (k = 0; k < 0x100 && *p == JVS_SYNC; k++) {
        node = &jv_node[jv_req[k]];
        len = p[2] + 3;
        if (p[3] != 1) {
            p += len;
            continue;
        }
        p += 4;
        if (node->req.players != 0 && node->req.switches != 0) {
            if (*p++ != 1) {
                return -1;
            }
            node->system = *p++;
            bytes = (node->req.switches + 7U) >> 3;
            for (i = 0; i < node->req.players; i++) {
                for (j = 0; j < bytes; j++) {
                    w = *p++ << 8;
                    if (++j < bytes) {
                        node->sw[i][j / 2] = w | *p++;
                    } else {
                        node->sw[i][j / 2] = w;
                        break;
                    }
                }
            }
        }
        if (node->req.coins != 0) {
            if (*p++ != 1) {
                return -1;
            }
            for (i = 0; i < node->req.coins; i++) {
                node->coin_stat[i] = *p >> 6;
                w = (*p++ << 8) & 0x3F00;
                node->coin[i] = *p++ | w;
                node->coin_rest[i] = node->coin[i] * node->coin_rate[i] - node->coin_used[i];
            }
        }
        if (node->req.analogs != 0) {
            if (*p++ != 1) {
                return -1;
            }
            for (i = 0; i < node->req.analogs; i++) {
                w = *p++ << 8;
                node->analog[i] = w | *p++;
            }
        }
        if (node->req.rotaries != 0) {
            if (*p++ != 1) {
                return -1;
            }
            for (i = 0; i < node->req.rotaries; i++) {
                w = *p++ << 8;
                node->rotary[i] = w | *p++;
            }
        }
        if (node->req.screens != 0) {
            for (i = 0; i < node->req.screens; i++) {
                if (*p++ != 1) {
                    return -1;
                }
                w = *p++ << 8;
                node->screen_x[i] = w | *p++;
                w = *p++ << 8;
                node->screen_y[i] = w | *p++;
            }
        }
        if (node->req.misc != 0) {
            if (*p++ != 1) {
                return -1;
            }
            bytes = (node->req.misc + 7U) >> 3;
            for (j = 0; j < bytes; j++) {
                w = *p++ << 8;
                if (++j < bytes) {
                    node->sw[0][j / 2] = w | *p++;
                } else {
                    node->sw[0][j / 2] = w;
                    break;
                }
            }
        }
        if (node->req.namco_in != 0) {
            if (*p++ != 1) {
                return -1;
            }
            for (i = 0; i < node->req.namco_in; i++) {
                w = *p++ << 8;
                node->namco_in[i] = w | *p++;
            }
        }
        if (node->req.sys_sw != 0) {
            if (*p++ != 1) {
                return -1;
            }
            node->sys_sw = *p++;
        }
        if (node->req.gpos != 0) {
            p++;
        }
        if (node->req.analog_outs != 0) {
            p++;
        }
        if (node->req.led != 0) {
            p++;
        }
        p++;
    }
    return 0;
}

/* the Jamma side's switches and counters into node 0 */
static void jv_jamma_read(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    JVIO_NODE *node = &jv_node[0];
    unsigned short count;

    node->system = recv->jamma_system;
    node->sw[0][0] = recv->jamma_sw[0] & 0xFFFC;
    node->sw[1][0] = recv->jamma_sw[1] & 0xBFFC;
    if (recv->jamma_sw[0] & 2) {
        node->sw[2][0] = 0x8000;
    } else {
        node->sw[2][0] = 0;
    }
    if (recv->jamma_sw[1] & 2) {
        node->sw[3][0] = 0x8000;
    } else {
        node->sw[3][0] = 0;
    }
    jv_jamma_system = 0;
    if (recv->jamma_sw[0] & 1) {
        jv_jamma_system = 0x80;
    }
    if (recv->jamma_sw[1] & 1) {
        jv_jamma_system |= 0x40;
    }
    count = recv->jamma_coin[0][0];
    if (count == recv->jamma_coin[0][1]) {
        jv_jamma_count[0] = count;
    }
    if (jv_jamma_count[0] < jv_jamma_taken[0]) {
        node->coin[0] = 0;
    } else {
        node->coin[0] = jv_jamma_count[0] - jv_jamma_taken[0];
        node->coin_rest[0] = node->coin[0] * node->coin_rate[0] - node->coin_used[0];
    }
    count = recv->jamma_coin[1][0];
    if (count == recv->jamma_coin[1][1]) {
        jv_jamma_count[1] = count;
    }
    if (jv_jamma_count[1] < jv_jamma_taken[1]) {
        node->coin[1] = 0;
    } else {
        node->coin[1] = jv_jamma_count[1] - jv_jamma_taken[1];
        node->coin_rest[1] = node->coin[1] * node->coin_rate[1] - node->coin_used[1];
    }
    jv_jamma_count[2] = recv->jamma_service;
    if (jv_jamma_count[2] < jv_jamma_taken[2]) {
        node->credit[0] = 0;
    } else {
        node->credit[0] = jv_jamma_count[2] - jv_jamma_taken[2];
    }
}

/* each board's outputs into the frame's packet */
static void jv_out_set(void)
{
    JVIO_NODE *node;
    int bytes;
    int n;
    int i;
    volatile unsigned char *out;

    for (n = 1, node = &jv_node[1]; n < JV_NODES; n++, node++) {
        if (node->req.gpos != 0) {
            bytes = (node->req.gpos + 7U) >> 3;
            out = node->gpo_out;
            for (i = 0; i < bytes; i++) {
                *out++ = node->gpo[i];
            }
        }
        if (node->req.analog_outs != 0) {
            out = node->analog_out_buf;
            for (i = 0; i < node->req.analog_outs; i++) {
                *out++ = node->analog_out[i] >> 8;
                *out++ = node->analog_out[i];
            }
        }
        if (node->req.led != 0) {
            out = node->led_out;
            for (i = 0; i < 8; i++) {
                *out++ = node->led[i];
            }
        }
    }
}

/* the field of node's ID string ("maker;name;version;comment") that letter names, 'A' for all of it, into out */
static char *jv_id_field(unsigned char n, char letter, char *out)
{
    char *id = jv_node[n].id;
    char *o = out;
    int field;
    int i;

    *out = '\0';
    switch (letter) {
    case 'A':
    case 'a':
        for (i = 0; i < JV_ID_MAX - 1 && *id != '\0'; i++) {
            *o++ = *id++;
        }
        *o = '\0';
        return out;
    case 'M':
    case 'm':
        field = 0;
        break;
    case 'I':
    case 'i':
        field = 1;
        break;
    case 'V':
    case 'v':
        field = 2;
        break;
    case 'D':
    case 'd':
        field = 3;
        break;
    default:
        return out;
    }
    i = 0;
    for (; field != 0; field--) {
        while (*id++ != ';') {
            if (++i >= JV_ID_MAX - 1) {
                return out;
            }
        }
    }
    for (; i < JV_ID_MAX - 1 && *id != '\0' && *id != ';'; i++) {
        *o++ = *id++;
    }
    *o = '\0';
    return out;
}

/* the boards' coin takes, a step a frame: one slot at a time, its counter read back to see it was taken */
static void jv_coin_take_step(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    JVIO_NODE *node;
    unsigned short num;
    int r;
    int n;
    int i;

    switch (jv_dec_step) {
    case 0:
        if (send->seq != recv->done) {
            break;
        }
        for (n = 1, node = &jv_node[1]; n < JV_NODES; n++, node++) {
            for (i = 0; i < 4; i++) {
                if (node->coin_dec[i] != 0) {
                    if (node->present == 0) {
                        node->coin_dec[i] = 0;
                    } else if (i < node->req.coins) {
                        if (node->coin[i] >= node->coin_dec[i]) {
                            jv_dec_left = node->coin[i] - node->coin_dec[i];
                            num = node->coin_dec[i];
                        } else {
                            num = node->coin[i];
                            jv_dec_left = 0;
                        }
                        jv_dec_node = n;
                        jv_dec_slot = i;
                        jv_coin_dec(n, i, num);
                        jv_dec_step++;
                        break;
                    } else {
                        node->coin_dec[i] = 0;
                    }
                }
            }
            if (jv_dec_step != 0) {
                break;
            }
        }
        break;
    case 1:
        r = jv_coin_dec_check(jv_dec_node);
        if (r == 0) {
            break;
        }
        if (r == 1) {
            jv_dec_frame = recv->frame;
            jv_dec_step++;
            break;
        }
        printf("DecErr1\n");
        jv_coin_read(jv_dec_node);
        jv_dec_step += 2;
        break;
    case 2:
        if (jv_dec_frame != recv->frame) {
            jv_coin_take_done();
        }
        break;
    case 3:
        r = jv_coin_read_check(jv_dec_node);
        if (r == 0) {
            break;
        }
        if (r == 1) {
            node = &jv_node[jv_dec_node];
            if (jv_dec_left == node->coin[jv_dec_slot]) {
                jv_dec_frame = recv->frame;
                jv_dec_step--;
                break;
            }
            printf("DecErr1 retry\n");
            jv_coin_dec(jv_dec_node, jv_dec_slot, node->coin_dec[jv_dec_slot]);
            jv_dec_step++;
            break;
        }
        printf("DecErr1 err\n");
        jv_coin_take_done();
        break;
    case 4:
        r = jv_coin_dec_check(jv_dec_node);
        if (r == 0) {
            break;
        }
        if (r == 1) {
            jv_dec_frame = recv->frame;
            jv_dec_step -= 2;
            break;
        }
        printf("DecErr2\n");
        jv_coin_take_done();
        break;
    }
}

/* the slot's take over, done or given up */
static void jv_coin_take_done(void)
{
    jv_dec_step = 0;
    jv_node[jv_dec_node].coin_dec[jv_dec_slot] = 0;
}

/* node 0's coins and credits taken off, as asked: the Jamma side has no board to tell */
static void jv_jamma_take(void)
{
    JVIO_NODE *node = &jv_node[0];
    int i = 0;

    if (jv_jamma != 0) {
        for (i = 0; i < 2; i++) {
            if (node->coin_dec[i] != 0) {
                jv_jamma_taken[i] += node->coin_dec[i];
                if (jv_jamma_taken[i] > jv_jamma_count[i]) {
                    jv_jamma_taken[i] = jv_jamma_count[i];
                }
                node->coin[i] = jv_jamma_count[i] - jv_jamma_taken[i];
                node->coin_rest[i] = node->coin[i] * node->coin_rate[i] - node->coin_used[i];
            }
            node->coin_dec[i] = 0;
        }
    }
    for (; i < 4; i++) {
        node->coin_dec[i] = 0;
    }
    i = 0;
    if (jv_jamma != 0) {
        if (node->credit_dec[0] != 0) {
            jv_jamma_taken[2] += node->credit_dec[0];
            if (jv_jamma_taken[2] > jv_jamma_count[2]) {
                jv_jamma_taken[2] = jv_jamma_count[2];
            }
            node->credit[0] = jv_jamma_count[2] - jv_jamma_taken[2];
        }
        node->credit_dec[i++] = 0;
    }
    for (; i < 4; i++) {
        node->credit_dec[i] = 0;
    }
}

/* the boards' credits taken off, as asked: the boards keep no credits themselves */
static void jv_credit_take(void)
{
    JVIO_NODE *node;
    int n;
    int i;

    for (n = 1, node = &jv_node[1]; n < JV_NODES; n++, node++) {
        for (i = 0; i < 4; i++) {
            if (node->credit_dec[i] != 0) {
                if (node->credit[i] < node->credit_dec[i]) {
                    node->credit[i] = 0;
                } else {
                    node->credit[i] -= node->credit_dec[i];
                }
                node->credit_dec[i] = 0;
            }
        }
    }
}

/* the JVS generation node's revisions put it in: 1, 2 or 3 */
static int jv_jvs_rev(unsigned char n)
{
    if (jv_node[n].cmdrev >= 0x13 && jv_node[n].jvsrev >= 0x30) {
        return 3;
    }
    if (jv_node[n].jvsrev >= 0x20) {
        return 2;
    }
    return 1;
}

static void jv_rx_log(volatile unsigned char *pkt)
{
    unsigned char len;
    unsigned char i;

    if (jv_log) {
        printf("Rx ");
        len = pkt[2] + 3;
        for (i = 0; i < len; i++) {
            printf("%02X ", *pkt++);
        }
        printf("\n");
    }
}

char *n246JvioNodeInfo(unsigned char n, int no, char *work)
{
    volatile JV_RECV *recv = &jv_work.recv;
    JVIO_NODE *node = &jv_node[n];
    char *ver;

    if (n == 0) {
        if (no == 0) {
            ver = jv_version;
            while (ver[0] != 'V' || ver[1] != 'e' || ver[2] != 'r') {
                ver++;
            }
            if (recv->sense >= 0xCF) {
                sprintf(work, "JV Master (%c.%c%c):  Not Connect Cable", ver[3], ver[5], ver[6]);
            } else if (node->state == 0) {
                sprintf(work, "JV Master (%c.%c%c):  Reset %d", ver[3], ver[5], ver[6], node->status);
            } else {
                sprintf(work, "JV Master (%c.%c%c):  %d", ver[3], ver[5], ver[6], node->status);
            }
        } else {
            sprintf(work, "%s", node->id);
        }
    } else {
        switch (no) {
        case 0:
            switch (node->state) {
            case 0:
                sprintf(work, "I/O Board %d:  Nothing", n);
                break;
            case 1:
                sprintf(work, "I/O Board %d:  Address", n);
                break;
            default:
                if (node->status < 0x40) {
                    sprintf(work, "I/O Board %d:  Link OK", n);
                } else {
                    sprintf(work, "I/O Board %d:  Link Error %d", n, node->status);
                }
                break;
            }
            break;
        case 1:
            if (node->state < 2) {
                work[0] = '\0';
            } else {
                sprintf(work, "%s", node->id);
            }
            break;
        default:
            if (node->state >= 2) {
                sprintf(work, "%dPlayer-%dSw: %dCoin: %dAnalog", node->spec.players, node->spec.switches,
                        node->spec.coins, node->spec.analogs);
            } else {
                work[0] = '\0';
            }
            break;
        }
    }
    return work;
}

unsigned char n246JvioPlBoard(int pl)
{
    switch (jv_board_num) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
    default:
        return pl == 0 ? 2 : 1;
    }
}

unsigned char n246JvioPlSlot(int pl)
{
    switch (jv_board_num) {
    case 0:
    case 1:
        return pl != 0;
    case 2:
    default:
        return 0;
    }
}

unsigned char n246JvioTestSw(void)
{
    unsigned char test = 0;

    if (jv_node[0].sys_sw & 0x80) {
        test = 0x80;
    }
    switch (jv_board_num) {
    case 0:
        return jv_node[0].system | test;
    case 1:
        return jv_node[1].system | test;
    case 2:
    default:
        return test | jv_node[1].system | jv_node[2].system;
    }
}

/* every coin and credit counted taken off, a frame at a time while a board is busy */
void n246JvioCoinClear(void)
{
    JVIO_NODE *node;
    unsigned short num;
    int n;
    int i;

    node = jv_node;
    for (n = 0; n <= jv_board_num; node++, n++) {
        for (i = 0; i < 4; i++) {
            if (node->coin_rate[i] >= 2) {
                num = node->coin_rest[i];
                if (num != 0) {
                    while (n246JvioCoinDec(n, i, num) != 0) {
                        jvio_vsync(0);
                    }
                }
            } else {
                num = node->coin[i];
                if (num != 0) {
                    while (n246JvioCoinSub(n, i, num) != 0) {
                        jvio_vsync(0);
                    }
                }
            }
        }
        for (i = 0; i < 4; i++) {
            num = node->credit[i];
            if (num != 0) {
                while (n246JvioCreditDec(n, i, num) != 0) {
                    jvio_vsync(0);
                }
            }
        }
    }
}

/* num coins taken off board's slot by the next frame: -1 while the last are still going */
int n246JvioCoinSub(int board, int slot, unsigned short num)
{
    JVIO_NODE *node;

    if (num == 0) {
        return 0;
    }
    node = n246JvioNode(board);
    if (node->coin_dec[slot] == 0) {
        if (node->coin[slot] != 0) {
            node->coin_dec[slot] = num;
        }
        return 0;
    }
    n246JvioSendFrame();
    n246JvioRecvFrame();
    jvio_send();
    jvio_recv();
    return -1;
}

int n246JvioCreditDec(int board, int slot, unsigned short num)
{
    JVIO_NODE *node;

    if (num == 0) {
        return 0;
    }
    node = n246JvioNode(board);
    if (node->credit_dec[slot] == 0) {
        if (node->credit[slot] != 0) {
            node->credit_dec[slot] = num;
        }
        return 0;
    }
    n246JvioSendFrame();
    n246JvioRecvFrame();
    jvio_send();
    jvio_recv();
    return -1;
}

int n246JvioCoinDec(int board, int slot, unsigned short num)
{
    JVIO_NODE *node;
    unsigned short coins;

    if (num == 0) {
        return 0;
    }
    node = n246JvioNode(board);
    num += node->coin_used[slot];
    if (num < node->coin_rate[slot]) {
        node->coin_used[slot] = num;
        node->coin_rest[slot] = node->coin[slot] * node->coin_rate[slot] - num;
        return 0;
    }
    if (node->coin_dec[slot] != 0) {
        n246JvioSendFrame();
        n246JvioRecvFrame();
        jvio_send();
        jvio_recv();
        return -1;
    }
    coins = 0;
    do {
        num -= node->coin_rate[slot];
        coins++;
    } while (num >= node->coin_rate[slot]);
    node->coin_used[slot] = num;
    return n246JvioCoinSub(board, slot, coins);
}

void n246JvioCoinMechSet(int board, int slot, unsigned short mech)
{
    n246JvioNode(board)->coin_rate[slot] = mech;
}

/* the library started over: the I/O's monitor at its default and the normal mode */
void n246JvioReinit(void)
{
    n246JvioInit();
    n246JvioMonitorSet(0x4A, 0x3A, 0x3A, 0x3A, 0xFF, 0xFF, 0xFF);
    n246JvioModeSet(0);
    jv_setup_step = 0;
}

int n246JvioSetup(int kind, char *text, unsigned char *id)
{
    int mismatch;
    int i;
    int r;

    text[0] = '\0';
    switch (jv_setup_step) {
    case 0:
        switch (kind) {
        case 0x20:
        case 0x30:
            break;
        case 0x40:
            jv_jamma = 0;
            break;
        case 0xF0:
            jv_jamma = 0;
            return 0;
        default:
            if (n246JvioJammaMode() != 0) {
                return 0;
            }
            break;
        }
        jv_setup_boot = 0;
        jv_setup_step++;
        break;
    case 1:
        sprintf(text, "Jv Monitor");
        jv_setup_boot = n246JvioBoot(jv_setup_boot);
        if (jv_setup_boot != 0) {
            break;
        }
        mismatch = 0;
        for (i = 1; i <= jv_board_num; i++) {
            if (jv_node[i].jvsrev == 0x10 && jv_node[i].cmdrev == 0x10) {
                mismatch = 1;
                break;
            }
        }
        if (mismatch) {
            jv_setup_step++;
        } else {
            jv_setup_step += 2;
        }
        break;
    case 2:
        sprintf(text, "Command Revision Mismatch Error");
        break;
    case 3:
        jv_setup_errors = 0;
        jv_setup_step++;
        jv_setup_node = 1;
        break;
    case 4:
        if (n246JvioBoardNum() < jv_setup_node || jv_setup_errors >= 9) {
            jv_setup_step += 2;
        } else if (jv_node[jv_setup_node].spec.namco != 0 || jv_namco_unlock == JV_NAMCO_UNLOCK) {
            printf("Tx Master ID %02X\n", jv_setup_node);
            jv_mainid(jv_setup_node, id);
            jv_setup_step++;
        } else {
            jv_setup_node++;
        }
        break;
    case 5:
        sprintf(text, "Tx Master ID %02X", jv_setup_node);
        r = jv_mainid_check(jv_setup_node);
        if (r > 0) {
            printf("Tx Master ID ack OK\n");
            jv_setup_node++;
            jv_setup_errors = 0;
            jv_setup_step--;
        } else if (r < 0) {
            printf("Tx Master ID ack Err\n");
            jv_setup_step--;
            jv_setup_errors++;
        }
        break;
    case 6:
        jv_setup_node = 1;
        jv_setup_step++;
        break;
    case 7:
        if (n246JvioBoardNum() < jv_setup_node) {
            jv_setup_step += 2;
        } else if (jv_node[jv_setup_node].spec.pl_set != 0 && kind != 0x20) {
            printf("Tx PL %02X\n", jv_setup_node);
            jv_pl_set(jv_setup_node, 0x14, 0x40);
            jv_setup_step++;
        } else {
            jv_setup_node++;
        }
        break;
    case 8:
        sprintf(text, "Tx PL %02X", jv_setup_node);
        r = jv_pl_set_check(jv_setup_node);
        if (r > 0) {
            printf("Tx PL ack OK\n");
            jv_setup_node++;
            jv_setup_step--;
        } else if (r < 0) {
            jv_setup_step--;
            printf("Tx PL ack Err\n");
        }
        break;
    case 9:
        n246JvioReqClear();
        switch (kind) {
        case 0:
            if (jv_node[1].spec.players != 0 && jv_node[1].spec.switches != 0) {
                n246JvioInputSet(1, 'P', 2);
                n246JvioInputSet(1, 'B', 0x10);
            }
            if (jv_node[1].spec.coins != 0) {
                n246JvioInputSet(1, 'C', 2);
            }
            if (jv_node[1].spec.analogs != 0) {
                n246JvioInputSet(1, 'A', 8);
            }
            if (jv_node[1].spec.gpos != 0) {
                n246JvioInputSet(1, 'G', 8);
            }
            if (jv_node[1].spec.analog_outs != 0) {
                n246JvioInputSet(1, 'O', 4);
            }
            if (jv_node[1].spec.cyber_lead != 0) {
                n246JvioNamcoInputSet(1, 'L', 1);
            }
            n246JvioReqAdd(1);
            if (jv_node[2].spec.players != 0 && jv_node[2].spec.switches != 0) {
                n246JvioInputSet(2, 'P', 2);
                n246JvioInputSet(2, 'B', 0x10);
            }
            if (jv_node[2].spec.coins != 0) {
                n246JvioInputSet(2, 'C', 2);
            }
            if (jv_node[2].spec.analogs != 0) {
                n246JvioInputSet(2, 'A', 8);
            }
            if (jv_node[2].spec.gpos != 0) {
                n246JvioInputSet(2, 'G', 8);
            }
            if (jv_node[2].spec.analog_outs != 0) {
                n246JvioInputSet(2, 'O', 4);
            }
            if (jv_node[2].spec.cyber_lead != 0) {
                n246JvioNamcoInputSet(2, 'L', 1);
            }
            n246JvioReqAdd(2);
            break;
        case 0x40:
            n246JvioNamcoInputSet(1, 'D', 1);
            n246JvioNamcoInputSet(2, 'D', 1);
            /* fall through */
        case 0x10:
            n246JvioInputSet(1, 'P', 2);
            n246JvioInputSet(1, 'B', 0xC);
            n246JvioInputSet(1, 'C', 2);
            n246JvioNamcoInputSet(1, 'L', 1);
            n246JvioReqAdd(1);
            n246JvioInputSet(2, 'P', 2);
            n246JvioInputSet(2, 'B', 0xC);
            n246JvioInputSet(2, 'C', 2);
            n246JvioNamcoInputSet(2, 'L', 1);
            n246JvioReqAdd(2);
            break;
        case 0x20:
            n246JvioInputSet(1, 'P', 1);
            n246JvioInputSet(1, 'B', 0x10);
            n246JvioInputSet(1, 'C', 2);
            n246JvioInputSet(1, 'S', 2);
            n246JvioInputSet(1, 'G', 8);
            n246JvioInputSet(1, 'O', 1);
            n246JvioReqAdd(1);
            jv_out_mode_set(0xFF);
            break;
        case 0x30:
            if (jv_node[1].spec.players != 0 && jv_node[1].spec.switches != 0) {
                n246JvioInputSet(1, 'P', jv_node[1].spec.players);
                n246JvioInputSet(1, 'B', jv_node[1].spec.switches);
            }
            if (jv_node[1].spec.coins != 0) {
                n246JvioInputSet(1, 'C', jv_node[1].spec.coins);
            }
            if (jv_node[1].spec.analogs != 0) {
                n246JvioInputSet(1, 'A', jv_node[1].spec.analogs);
            }
            if (jv_node[1].spec.rotaries != 0) {
                n246JvioInputSet(1, 'R', jv_node[1].spec.rotaries);
            }
            if (jv_node[1].spec.gpos != 0) {
                n246JvioInputSet(1, 'G', jv_node[1].spec.gpos);
            }
            if (jv_node[1].spec.analog_outs != 0) {
                n246JvioInputSet(1, 'O', jv_node[1].spec.analog_outs);
            }
            n246JvioReqAdd(1);
            break;
        }
        n246JvioReqSend();
        jv_setup_step = 0;
        break;
    }
    return jv_setup_step;
}
void n246JvioCounterSet(unsigned char num)
{
    volatile JV_SEND *send = &jv_work.send;

    send->counter = num;
    jvio_send();
}

/* each board's first service button: held six frames and let go four, a credit */
static void jv_service_read(void)
{
    JVIO_NODE *node;
    int n;
    int side;

    for (n = 1, node = &jv_node[1]; n < JV_NODES; n++, node++) {
        if (node->present == 0) {
            continue;
        }
        side = 0;
        switch (node->service_state[side]) {
        case 0:
            if (node->sw[side][0] & JVS_SW_SERVICE) {
                node->service_count[side] = 1;
                node->service_state[side] = 1;
            }
            break;
        case 1:
            if (node->sw[side][0] & JVS_SW_SERVICE) {
                if (++node->service_count[side] > 0x7000) {
                    node->service_count[side] = 0x7000;
                }
            } else if (node->service_count[side] < 6) {
                node->service_state[side] = 0;
            } else {
                node->service_count[side] = 1;
                node->service_state[side] = 2;
            }
            break;
        case 2:
            if (node->sw[side][0] & JVS_SW_SERVICE) {
                node->service_count[side] = 0;
            } else if (++node->service_count[side] >= 4) {
                node->service_state[side] = 0;
                node->credit[side]++;
            }
            break;
        case 3:
            if (node->sw[side][0] & JVS_SW_SERVICE) {
                node->service_count[side] = 0;
            } else if (++node->service_count[side] >= 60) {
                node->service_state[side] = 0;
            }
            break;
        default:
            node->service_state[side] = 0;
            break;
        }
    }
}

/* the LED boards' download, zeroed by hand so that they sit in .data */
static unsigned char *jv_led_list = 0; /* address and data byte pairs, ended by 0xFF 0xFF */
static unsigned char *jv_led_data = 0; /* the download, 64 bytes a block */
static unsigned char jv_led_node = 0;
static unsigned char jv_led_pass = 0; /* rounds over the boards, up to four */
static unsigned char jv_led_mode = 0; /* the high nibble a board's status should answer with */
static unsigned char jv_led_retry = 0;
static unsigned char jv_led_found[JV_NODES] = { 0 }; /* each board's answer to the version: 2 takes the download */
static unsigned char jv_led_todo[JV_NODES] = { 0 };  /* jv_led_found for the block being sent */
static int jv_led_step = 0;
static int jv_led_wait = 0;
static int jv_led_busy = 0; /* busy answers to the version check */
static int jv_led_nolist = 0;
static int jv_led_check = 0; /* check only: stop once the boards are found, sending nothing */
static int jv_led_total = 0; /* the list's pairs */
static int jv_led_done = 0;

/* the LED boards' download set going: list's pairs counted, the boards with no LED request marked as done.
   check stops it once the boards are found */
void n246JvioLedStart(unsigned char *list, unsigned char *data, int check, unsigned char mode)
{
    unsigned char *p;
    int i;

    jv_led_done = 0;
    jv_led_total = 0;
    if (list != NULL) {
        for (p = list; p[0] != 0xFF || p[1] != 0xFF; p += 2) {
            jv_led_total++;
        }
    }
    for (i = 0; i < JV_NODES; i++) {
        if (jv_node[i].req.led == 0) {
            jv_led_found[i] = 1;
        } else {
            jv_led_found[i] = 0;
        }
    }
    jv_led_node = 1;
    jv_led_list = list;
    jv_led_data = data;
    jv_led_seq = 0;
    jv_led_retry = 0;
    jv_led_mode = mode;
    jv_led_check = check;
    jv_led_pass = 0;
    jv_led_wait = 0;
    jv_led_busy = 0;
    if (list == NULL) {
        jv_led_nolist = 1;
    } else {
        jv_led_nolist = 0;
    }
    jv_led_step = 0;
}

/* a step of the download a frame: 0 while it runs, 1 once done, 2 when the check finds a board, -1 when a board fails */
int n246JvioLedStep(void)
{
    int ret = 0;
    int i;

    switch (jv_led_step) {
    case 1:
        if (jv_led_node > jv_board_num) {
            for (i = 1; i <= jv_board_num; i++) {
                if (jv_led_found[i] == 2) {
                    break;
                }
            }
            if (i > jv_board_num) {
                jv_led_step += 12;
            } else if (jv_led_check) {
                ret = 2;
            } else if (jv_led_nolist) {
                jv_led_step += 15;
            } else {
                jv_led_step += 3;
            }
        } else if (jv_led_found[jv_led_node] != 0) {
            jv_led_busy = 0;
            jv_led_node++;
        } else {
            ret = jv_led_version(jv_led_node) == -1 ? -1 : 0;
            jv_led_step++;
        }
        break;
    case 2:
        switch (jv_led_version_check(jv_led_node)) {
        case 0:
            break;
        case 1:
            jv_led_found[jv_led_node] = 1;
            jv_led_seq++;
            jv_led_node++;
            jv_led_step--;
            break;
        case 2:
            jv_led_found[jv_led_node] = 2;
            jv_led_seq++;
            jv_led_node++;
            jv_led_step--;
            break;
        case 3:
            if (++jv_led_busy >= 41) {
                jv_led_found[jv_led_node] = 1;
                jv_led_seq++;
                jv_led_node++;
                jv_led_step--;
            } else {
                jv_led_wait = 0;
                jv_led_step++;
            }
            break;
        default:
            if (++jv_led_retry >= 8) {
                ret = -1;
            } else {
                jv_led_step--;
            }
            break;
        }
        break;
    case 3:
        if (++jv_led_wait >= 7) {
            jv_led_step -= 2;
        }
        break;
    case 4:
        if (jv_led_list[0] == 0xFF && jv_led_list[1] == 0xFF) {
            jv_led_step += 9;
        } else {
            jv_led_pass = 0;
            jv_led_step++;
        }
        break;
    case 5:
        for (i = 0; i < JV_NODES; i++) {
            jv_led_todo[i] = jv_led_found[i];
        }
        jv_led_node = 1;
        jv_led_step++;
        jv_led_retry = 0;
        break;
    case 6:
        for (i = 1; i <= jv_board_num; i++) {
            if (jv_led_todo[i] == 2) {
                break;
            }
        }
        if (i > jv_board_num) {
            for (i = 0; i < JV_NODES; i++) {
                jv_led_todo[i] = jv_led_found[i];
            }
            jv_led_node = 1;
            jv_led_seq++;
            if (++jv_led_pass >= 4) {
                jv_led_step += 3;
                break;
            }
        }
        if (jv_board_num < jv_led_node) {
            jv_led_node = 1;
        }
        if (jv_led_todo[jv_led_node] != 2) {
            jv_led_node++;
        } else {
            jv_led_block(jv_led_node, jv_led_pass, jv_led_list, jv_led_data);
            jv_led_step++;
        }
        break;
    case 7:
        switch (jv_led_block_check(jv_led_node, jv_led_mode)) {
        case 0:
            break;
        case 1:
            jv_led_todo[jv_led_node] = 1;
            jv_led_node++;
            jv_led_step--;
            break;
        case 2:
            jv_led_step += 9;
            break;
        case 3:
            jv_led_node++;
            jv_led_step--;
            break;
        default:
            if (++jv_led_retry >= 8) {
                ret = -1;
            } else {
                jv_led_step--;
            }
            break;
        }
        break;
    case 8:
        if (++jv_led_wait > 0) {
            jv_led_step -= 2;
        }
        break;
    case 10:
        if (jv_led_node > jv_board_num) {
            jv_led_list += 2;
            jv_led_data += 0x100;
            jv_led_done++;
            jv_led_step -= 6;
        } else if (jv_led_found[jv_led_node] == 2) {
            jv_led_store(jv_led_node);
            jv_led_step++;
        } else {
            jv_led_node++;
        }
        break;
    case 11:
        switch (jv_led_store_check(jv_led_node, jv_led_mode)) {
        case 0:
            break;
        case 1:
            jv_led_node++;
            jv_led_seq++;
            jv_led_step--;
            break;
        case 2:
            jv_led_step += 5;
            break;
        case 3:
            jv_led_wait = 0;
            jv_led_step++;
            break;
        default:
            if (++jv_led_retry >= 8) {
                ret = -1;
            } else {
                jv_led_step--;
            }
            break;
        }
        break;
    case 12:
        if (++jv_led_wait >= 6) {
            jv_led_step -= 2;
        }
        break;
    case 9:
    case 13:
        jv_led_step++;
        jv_led_node = 1;
        jv_led_retry = 0;
        break;
    case 14:
        if (jv_led_node > jv_board_num) {
            ret = 1;
        } else if (jv_led_found[jv_led_node] == 2) {
            jv_led_finish(jv_led_node);
            jv_led_step++;
        } else {
            jv_led_node++;
        }
        break;
    case 15:
        switch (jv_led_finish_check(jv_led_node)) {
        case 0:
            break;
        case 1:
            jv_led_node++;
            jv_led_step--;
            break;
        default:
            if (++jv_led_retry >= 8) {
                ret = -1;
            } else {
                jv_led_step--;
            }
            break;
        }
        break;
    case 0:
    case 16:
        jv_led_node = 1;
        jv_led_step++;
        jv_led_retry = 0;
        ret = jv_board_num == 0;
        break;
    case 17:
        if (jv_led_node > jv_board_num) {
            ret = 1;
        } else if (jv_led_found[jv_led_node] != 2) {
            jv_led_node++;
        } else {
            jv_led_restart(jv_led_node);
            jv_led_step++;
        }
        break;
    case 18:
        switch (jv_led_restart_check(jv_led_node)) {
        case 0:
            break;
        case 1:
            jv_led_node++;
            jv_led_step--;
            break;
        default:
            if (++jv_led_retry >= 8) {
                ret = -1;
            } else {
                jv_led_step--;
            }
            break;
        }
        break;
    default:
        ret = -1;
        break;
    }
    return ret;
}
/* JVN_LED's version to the board at n: the main ID's name (three letters) and version, eight bytes */
static int jv_led_version(unsigned char n)
{
    volatile JV_SEND *send = &jv_work.send;
    volatile unsigned char *pkt = send->tx;
    volatile unsigned char *id;
    volatile unsigned char *ver;
    JVIO_NODE *node;
    int i;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 12;
    send->tx[3] = JVN_LED;
    send->tx[4] = JVN_LED_VERSION;
    send->tx[5] = jv_led_seq;
    ver = &send->tx[6];
    node = jv_node;
    id = node->id;
    do {
        if (*id == '\0') {
            return -1;
        }
    } while (*id++ != ';');
    for (i = 0; i < 8; i++) {
        ver[i] = ' ';
    }
    for (i = 0;; i++) {
        if (*id == '\0') {
            return -1;
        }
        if (*id == ';') {
            break;
        }
        if (i < 3) {
            ver[i] = *id;
        }
        id++;
    }
    id++;
    ver += 3;
    for (i = 0; i < 3; i++) {
        if (*id++ == '\0') {
            return -1;
        }
    }
    for (i = 0;; i++) {
        if (*id == '\0') {
            return -1;
        }
        if (*id == ';') {
            break;
        }
        if (i < 2) {
            *ver++ = *id;
        }
        id++;
    }
    printf("LED Ver = ");
    for (i = 6; i < 14; i++) {
        printf("%c", pkt[i]);
    }
    printf("\n");
    jv_tx_close(pkt);
    jv_tx_send(0, 1);
    return 0;
}

static int jv_led_version_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_rx_log(jv_work.recv.rx);
        switch (recv->rx[5]) {
        case 0:
            return 3;
        case 1:
            return 1;
        case 2:
            return 2;
        }
        return -1;
    }
    return send->seq == recv->error ? -1 : 0;
}
/* JVN_LED's block pass of the download: 64 bytes of data under the list's address pair */
static void jv_led_block(unsigned char n, unsigned char pass, unsigned char *list, unsigned char *data)
{
    volatile JV_SEND *send = &jv_work.send;
    volatile unsigned char *p;
    unsigned char sum;
    unsigned char x;
    int i;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 0x49;
    send->tx[3] = JVN_LED;
    send->tx[4] = JVN_LED_BLOCK;
    send->tx[5] = jv_led_seq;
    send->tx[6] = pass;
    send->tx[7] = list[0];
    send->tx[8] = list[1];
    p = &send->tx[9];
    data += pass * 64;
    for (i = 0; i < 64; i++) {
        *p++ = *data++;
    }
    p = &send->tx[5];
    sum = 0;
    x = 0;
    for (i = 0; i < 68; i++) {
        sum += *p;
        x ^= *p;
        p++;
    }
    *p++ = sum;
    *p = x;
    jv_tx_close(send->tx);
    jv_tx_send(0, 1);
}
static int jv_led_block_check(unsigned char n, unsigned char mode)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_rx_log(jv_work.recv.rx);
        if (mode == (recv->rx[5] & 0xF0)) {
            return 2;
        }
        switch (recv->rx[5] & 0x0F) {
        case 0:
            return 3;
        case 1:
            return 1;
        }
        return -1;
    }
    return send->seq == recv->error ? -1 : 0;
}
static void jv_led_store(unsigned char n)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 4;
    send->tx[3] = JVN_LED;
    send->tx[4] = JVN_LED_STORE;
    send->tx[5] = jv_led_seq;
    jv_tx_close(send->tx);
    jv_tx_send(0, 1);
}
static int jv_led_store_check(unsigned char n, unsigned char mode)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_rx_log(jv_work.recv.rx);
        if (mode == (recv->rx[5] & 0xF0)) {
            return 2;
        }
        switch (recv->rx[5] & 0x0F) {
        case 0:
            return 3;
        case 1:
            return 1;
        }
        return -1;
    }
    return send->seq == recv->error ? -1 : 0;
}
static void jv_led_finish(unsigned char n)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 3;
    send->tx[3] = JVN_LED;
    send->tx[4] = JVN_LED_FINISH;
    jv_tx_close(send->tx);
    jv_tx_send(0, 1);
}
static int jv_led_finish_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_rx_log(jv_work.recv.rx);
        return 1;
    }
    return send->seq == recv->error ? -1 : 0;
}
static void jv_led_restart(unsigned char n)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 3;
    send->tx[3] = JVN_LED;
    send->tx[4] = JVN_LED_RESTART;
    jv_tx_close(send->tx);
    jv_tx_send(0, 1);
}
static int jv_led_restart_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        if (recv->rx[3] != 1 || recv->rx[4] != 1) {
            return -1;
        }
        jv_rx_log(jv_work.recv.rx);
        return 1;
    }
    return send->seq == recv->error ? -1 : 0;
}
int n246JvioLedDone(void)
{
    if (jv_led_total == 0) {
        return 0;
    }
    if (jv_led_done == 0) {
        return 1;
    }
    return jv_led_done;
}
int n246JvioLedTotal(void)
{
    return jv_led_total;
}
/* Namco's PL to the board at n: two bytes */
static void jv_pl_set(unsigned char n, unsigned char data0, unsigned char data1)
{
    volatile JV_SEND *send = &jv_work.send;

    send->tx[0] = JVS_SYNC;
    send->tx[1] = n;
    send->tx[2] = 7;
    send->tx[3] = JVN_SYSSW;
    send->tx[4] = JVN_SYSSW_PL;
    send->tx[5] = 'P';
    send->tx[6] = 'L';
    send->tx[7] = data0;
    send->tx[8] = data1;
    jv_tx_close(send->tx);
    jv_tx_send(0, 1);
}
static int jv_pl_set_check(unsigned char n)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;

    jvio_recv();
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    if (send->seq == recv->done) {
        jv_rx_log(jv_work.recv.rx);
        if (recv->rx[3] != 1) {
            return -1;
        }
        return recv->rx[4] == 1 ? 1 : -1;
    }
    return send->seq == recv->error ? -1 : 0;
}
static void jv_out_mode_set(unsigned char mode)
{
    volatile JV_SEND *send = &jv_work.send;

    send->out_mode = mode;
    jvio_send();
}
/* the monitor's settings, sent as a packet of their own */
void n246JvioMonitorSet(unsigned short contrast, unsigned short bright_r, unsigned short bright_g, unsigned short bright_b,
                        unsigned short sub_r, unsigned short sub_g, unsigned short sub_b)
{
    volatile JV_SEND *send = &jv_work.send;
    volatile unsigned short seq;

    send->monitor[0] = contrast;
    send->monitor[1] = bright_r;
    send->monitor[2] = bright_g;
    send->monitor[3] = bright_b;
    send->monitor[4] = sub_r;
    send->monitor[5] = sub_g;
    send->monitor[6] = sub_b;
    send->monitor_read = 0;
    seq = send->monitor_seq;
    seq++;
    seq &= 0xFF;
    send->monitor_seq = seq + JV_SEQ;
    jvio_send();
}
int n246JvioReady(int read_first)
{
    volatile JV_RECV *recv;
    volatile JV_SEND *send;

    if (read_first) {
        jvio_recv();
    }
    recv = &jv_work.recv;
    send = &jv_work.send;
    jvio_cache_sync(&jv_work.recv, &jv_work.send);
    return recv->monitor_done == send->monitor_seq;
}
/* the monitor's levels read back into recv.monitor_level */
static void jv_monitor_read(void)
{
    volatile JV_RECV *recv = &jv_work.recv;
    volatile JV_SEND *send = &jv_work.send;
    volatile unsigned short seq;

    do {
        jvio_vsync(0);
        jvio_recv();
        jvio_cache_sync(&jv_work.recv, &jv_work.send);
    } while (recv->monitor_done != send->monitor_seq);
    send->monitor_read = 1;
    seq = send->monitor_seq;
    seq++;
    seq &= 0xFF;
    send->monitor_seq = seq + JV_SEQ;
    jvio_send();
    do {
        jvio_vsync(0);
        jvio_recv();
        jvio_cache_sync(&jv_work.recv, &jv_work.send);
    } while (recv->monitor_done != send->monitor_seq);
}
void n246JvioVolClear(void)
{
    jv_vol_r = 0;
    jv_vol_g = 0;
    jv_vol_b = 0;
}
/* the red, green and blue brightness (jv_vol_r..b): each turned down from 0x3F until its level is within 17/16 of
   the three's average at brightness 0 */
void n246JvioVolAdjust(void)
{
    volatile JV_RECV *recv;
    unsigned long r;
    unsigned long g;
    unsigned long b;
    unsigned short target;
    unsigned char vol_r;
    unsigned char vol_g;
    unsigned char vol_b;
    int done;
    int i;

    for (i = 0; i < 3; i++) {
        jvio_vsync(0);
    }
    recv = &jv_work.recv;
    r = 0;
    g = 0;
    b = 0;
    for (i = 0; i < 4; i++) {
        n246JvioMonitorSet(0x40, 0, 0, 0, 0xFF, 0xFF, 0xFF);
        jv_monitor_read();
        r += recv->monitor_level[0];
        g += recv->monitor_level[1];
        b += recv->monitor_level[2];
    }
    target = (r + g + b) * 17 / 0xC0;
    vol_r = 0x3F;
    vol_g = 0x3F;
    vol_b = 0x3F;
    for (;;) {
        n246JvioMonitorSet(0x40, vol_r, vol_g, vol_b, 0xFF, 0xFF, 0xFF);
        done = 0;
        jv_monitor_read();
        if (recv->monitor_level[0] > target && vol_r != 0) {
            vol_r--;
        } else {
            done++;
        }
        if (recv->monitor_level[1] > target && vol_g != 0) {
            vol_g--;
        } else {
            done++;
        }
        if (recv->monitor_level[2] > target && vol_b != 0) {
            vol_b--;
        } else {
            done++;
        }
        if (done >= 3) {
            break;
        }
        kprintf("%02x %02x %02x: Vol %04x %04x %04x\n", vol_r, vol_g, vol_b, recv->monitor_level[0],
                recv->monitor_level[1], recv->monitor_level[2]);
        kprintf("%04x %04x %04x %2x: rgbvolflag \n", target, target, target, done);
    }
    jv_vol_r = vol_r;
    jv_vol_g = vol_g;
    jv_vol_b = vol_b;
}
/* the contrast raised from 0x20 until the red, green and blue levels add up to 0xE7B7 */
void n246JvioLevelLow(void)
{
    volatile JV_RECV *recv;
    unsigned long target;
    unsigned long sum;
    unsigned char level;
    unsigned char step;
    int i;

    for (i = 0; i < 3; i++) {
        jvio_vsync(0);
    }
    recv = &jv_work.recv;
    n246JvioMonitorSet(0x20, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
    target = 0xE7B7;
    level = 0x20;
    sum = 0;
    for (i = 0; i < 4; i++) {
        jv_monitor_read();
        sum += recv->monitor_level[0];
        sum += recv->monitor_level[1];
        sum += recv->monitor_level[2];
    }
    sum /= 4;
    if (sum < target) {
        step = (target - sum) / 0x1A00;
        if (step == 0) {
            step = 1;
        } else if (step > 8) {
            step = 8;
        }
        for (;;) {
            n246JvioMonitorSet(level, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
            jv_monitor_read();
            sum = 0;
            sum += recv->monitor_level[0];
            sum += recv->monitor_level[1];
            sum += recv->monitor_level[2];
            if (sum > 0xD72B) {
                step = 1;
            }
            if (sum >= target) {
                jv_monitor_read();
                sum = 0;
                sum += recv->monitor_level[0];
                sum += recv->monitor_level[1];
                sum += recv->monitor_level[2];
                if (sum >= target) {
                    return;
                }
            }
            level += step;
        }
    }
}
/* as n246JvioLevelLow, each setting tried kept in log: the contrast, then the three brightnesses */
void n246JvioLevelLowLog(unsigned short *log)
{
    volatile JV_RECV *recv;
    unsigned long target;
    unsigned long sum;
    unsigned char level;
    unsigned char step;
    int i;

    for (i = 0; i < 3; i++) {
        jvio_vsync(0);
    }
    recv = &jv_work.recv;
    n246JvioMonitorSet(0x20, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
    target = 0xE7B7;
    level = 0x20;
    sum = 0;
    for (i = 0; i < 4; i++) {
        jv_monitor_read();
        sum += recv->monitor_level[0];
        sum += recv->monitor_level[1];
        sum += recv->monitor_level[2];
    }
    sum /= 4;
    if (sum < target) {
        step = (target - sum) / 0x1A00;
        if (step == 0) {
            step = 1;
        } else if (step > 8) {
            step = 8;
        }
        for (;;) {
            n246JvioMonitorSet(level, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
            log[0] = level;
            log[1] = jv_vol_r;
            log[2] = jv_vol_g;
            log[3] = jv_vol_b;
            jv_monitor_read();
            sum = 0;
            sum += recv->monitor_level[0];
            sum += recv->monitor_level[1];
            sum += recv->monitor_level[2];
            if (sum > 0xD72B) {
                step = 1;
            }
            if (sum >= target) {
                jv_monitor_read();
                sum = 0;
                sum += recv->monitor_level[0];
                sum += recv->monitor_level[1];
                sum += recv->monitor_level[2];
                if (sum >= target) {
                    return;
                }
            }
            level += step;
        }
    }
}
/* the contrast raised from 0x20 until the red, green and blue levels add up to 0x1D2BF */
void n246JvioLevelHigh(void)
{
    volatile JV_RECV *recv;
    unsigned long target;
    unsigned long sum;
    unsigned char level;
    unsigned char step;
    int i;

    for (i = 0; i < 3; i++) {
        jvio_vsync(0);
    }
    recv = &jv_work.recv;
    n246JvioMonitorSet(0x20, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
    target = 0x1D2BF;
    level = 0x20;
    sum = 0;
    for (i = 0; i < 4; i++) {
        jv_monitor_read();
        sum += recv->monitor_level[0];
        sum += recv->monitor_level[1];
        sum += recv->monitor_level[2];
    }
    sum /= 4;
    if (sum < target) {
        step = (target - sum) / 0x1A00;
        if (step == 0) {
            step = 1;
        } else if (step > 8) {
            step = 8;
        }
        for (;;) {
            n246JvioMonitorSet(level, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
            jv_monitor_read();
            sum = 0;
            sum += recv->monitor_level[0];
            sum += recv->monitor_level[1];
            sum += recv->monitor_level[2];
            if (sum > 0x1B1A4) {
                step = 1;
            }
            if (sum >= target) {
                jv_monitor_read();
                sum = 0;
                sum += recv->monitor_level[0];
                sum += recv->monitor_level[1];
                sum += recv->monitor_level[2];
                if (sum >= target) {
                    return;
                }
            }
            level += step;
        }
    }
}
/* the contrast raised from 0x20 until the red, green and blue levels add up to 0x16C20 */
void n246JvioLevelMid(void)
{
    volatile JV_RECV *recv;
    unsigned long target;
    unsigned long sum;
    unsigned char level;
    unsigned char step;
    int i;

    for (i = 0; i < 3; i++) {
        jvio_vsync(0);
    }
    recv = &jv_work.recv;
    n246JvioMonitorSet(0x20, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
    target = 0x16C20;
    level = 0x20;
    sum = 0;
    for (i = 0; i < 4; i++) {
        jv_monitor_read();
        sum += recv->monitor_level[0];
        sum += recv->monitor_level[1];
        sum += recv->monitor_level[2];
    }
    sum /= 4;
    if (sum < target) {
        step = (target - sum) / 0x1A00;
        if (step == 0) {
            step = 1;
        } else if (step > 8) {
            step = 8;
        }
        for (;;) {
            n246JvioMonitorSet(level, jv_vol_r, jv_vol_g, jv_vol_b, 0xFF, 0xFF, 0xFF);
            jv_monitor_read();
            sum = 0;
            sum += recv->monitor_level[0];
            sum += recv->monitor_level[1];
            sum += recv->monitor_level[2];
            if (sum > 0x14B05) {
                step = 1;
            }
            if (sum >= target) {
                jv_monitor_read();
                sum = 0;
                sum += recv->monitor_level[0];
                sum += recv->monitor_level[1];
                sum += recv->monitor_level[2];
                if (sum >= target) {
                    return;
                }
            }
            level += step;
        }
    }
}
void n246JvioModeSet(int mode)
{
    volatile JV_SEND *send = &jv_work.send;

    if (mode == 0) {
        send->mode = 0x31;
    } else {
        send->mode = 0x33;
    }
    jvio_send();
}
/* the Jamma side's test and tilt, as a JVS system byte */
unsigned char n246JvioJammaSystem(void)
{
    return jv_jamma_system;
}

/* switch word i of side on board n: the switches down now that were up at the last two calls */
unsigned short n246JvioSwTrigger(int n, int side, int i)
{
    JVIO_NODE *node = &jv_node[n];
    unsigned short down = node->sw[side][i];
    unsigned short up = node->sw_up[side][i];
    unsigned short up_old = node->sw_up_old[side][i];

    node->sw_up_old[side][i] = up;
    node->sw_up[side][i] = ~node->sw[side][i];
    return down & up & up_old;
}
char *n246JvioIopText(int kind)
{
    volatile JV_RECV *recv = &jv_work.recv;
    char *text = jv_text;

    switch (kind) {
    case 1:
        sprintf(text, "RP%04X TC%04X TX%02X RX%02X EE%02X", recv->flags, recv->tc, recv->link0, recv->rx_count, recv->ee);
        break;
    case 0:
    default:
        text[0] = '\0';
        break;
    }
    return text;
}
