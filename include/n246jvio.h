/* Namco's System 246 JVS I/O library (n246Jvio): the I/O boards' switches, coin slots and counters. */
#ifndef N246JVIO_H
#define N246JVIO_H

#define JVIO_ID_LEN 102 /* a board's ID string, its terminator included */

/* a player's switch word, the first byte high */
#define JVS_SW_START 0x8000
#define JVS_SW_SERVICE 0x4000
#define JVS_SW_UP 0x2000
#define JVS_SW_DOWN 0x1000
#define JVS_SW_LEFT 0x0800
#define JVS_SW_RIGHT 0x0400
#define JVS_SW_B1 0x0200
#define JVS_SW_B2 0x0100
#define JVS_SW_B3 0x0080
#define JVS_SW_B4 0x0040
#define JVS_SW_B5 0x0020
#define JVS_SW_B6 0x0010
#define JVS_SW_B7 0x0008
#define JVS_SW_B8 0x0004

/* the system byte */
#define JVS_SYS_TEST 0x80
#define JVS_SYS_TILT 0x40

unsigned char n246JvioJammaMode(void); /* nonzero when the switches come from a Jamma I/O, not JVS boards */
int n246JvioCreditDec(int board, int slot, unsigned short num); /* 0 once taken off, else busy */
int n246JvioCoinDec(int board, int slot, unsigned short num);   /* 0 once taken off, else busy */
void n246JvioCoinMechSet(int board, int slot, unsigned short mech); /* coins to a unit */
void n246JvioCounterSet(unsigned char num); /* the coin counters to step */
int n246JvioCoinSub(int board, int slot, unsigned short num); /* 0 once taken off, else busy */
void n246JvioCoinClear(void);
unsigned char *n246JvioWork(void); /* the library's work, which the packets go through */
/* node 0 the library, else an I/O board: its name, version or specification, as no picks it */
char *n246JvioNodeInfo(unsigned char node, int no, char *work);
int n246JvioReady(int read_first); /* 1 once the IOP has taken the last monitor settings; its report read first when read_first */

/* what an I/O board has (its JVS feature check) */
typedef struct {
    unsigned char players;     /* 0x00 */
    unsigned char switches;    /* 0x01: per player */
    unsigned char coins;       /* 0x02: slots */
    unsigned char analogs;     /* 0x03: channels */
    unsigned char rotaries;    /* 0x04 */
    unsigned char keycode;     /* 0x05 */
    unsigned char screens;     /* 0x06 */
    unsigned char cards;       /* 0x07 */
    unsigned char hoppers;     /* 0x08 */
    unsigned char gpos;        /* 0x09: general outputs */
    unsigned char analog_outs; /* 0x0A */
    unsigned char misc;        /* 0x0B: misc switch bits */
    unsigned char cyber_lead;  /* 0x0C */
    unsigned char slotlink;    /* 0x0D */
    unsigned char pl_set;      /* 0x0E: takes Namco's "PL" setting */
    unsigned char sys_sw;      /* 0x0F: answers Namco's board switch read */
    unsigned char namco;       /* 0x10 */
    unsigned char backup;      /* 0x11 */
    unsigned char char_width;  /* 0x12 */
    unsigned char char_height; /* 0x13 */
    unsigned char analog_bits; /* 0x14 */
    unsigned char screen_x_bits;
    unsigned char screen_y_bits;
    unsigned char char_type; /* 0x17 */
} JVIO_SPEC;

/* what is read from or written to a board each frame (n246JvioInputSet) */
typedef struct {
    unsigned char players;  /* 0x00 */
    unsigned char switches; /* 0x01: bits per player */
    unsigned char coins;
    unsigned char analogs;
    unsigned char rotaries;
    unsigned char keycode;
    unsigned char screens;
    unsigned char cards;
    unsigned char hoppers;
    unsigned char gpos; /* 0x09: bits */
    unsigned char analog_outs;
    unsigned char misc; /* 0x0B: bits */
    unsigned char led;  /* 0x0C */
    unsigned char namco_in; /* 0x0D: words read by Namco's JVN_IN (0x73) */
    unsigned char spare;    /* cleared, never read */
    unsigned char sys_sw; /* 0x0F: the board switches (InputSet's 'D') */
} JVIO_REQ;

/* a node's state: node 0 the library, else an I/O board */
typedef struct {
    int present;
    int state;
    int status;
    unsigned char cmdrev;
    unsigned char jvsrev;
    unsigned char commver;
    unsigned char unused;
    unsigned char system;          /* 0x010: the JVS system switches, test 0x80 */
    unsigned char sys_sw;          /* 0x011: the test and tilt switches */
    unsigned short sw[4][4];       /* 0x012: each side's switches */
    unsigned short coin[4];        /* 0x032: each slot's coins counted */
    unsigned char coin_stat[4];    /* 0x03A */
    unsigned short coin_dec[4];    /* 0x03E: coins to take off in the next frame */
    unsigned short credit[4];      /* 0x046 */
    unsigned short credit_dec[4];  /* 0x04E: credits to take off in the next frame */
    unsigned short service_state[4]; /* 0x056: each side's service button, credited once let go */
    unsigned short service_count[4]; /* 0x05E: frames in that state */
    unsigned short analog[16]; /* 0x066 */
    unsigned short rotary[8];  /* 0x086 */
    unsigned short screen_x[2]; /* 0x096 */
    unsigned short screen_y[2]; /* 0x09A */
    unsigned char gpo[4];       /* 0x09E */
    unsigned short analog_out[8]; /* 0x0A2 */
    unsigned char led[8];         /* 0x0B2 */
    unsigned short namco_in[2]; /* 0x0BA: those words */
    char id[JVIO_ID_LEN];        /* 0x0BE: "maker;name;version;comment" */
    unsigned short coin_rest[4]; /* 0x124: the units the coins give, less those used */
    unsigned short coin_rate[4]; /* CoinMechSet's units to a coin */
    unsigned short coin_used[4]; /* the units used of the coin in hand */
    volatile unsigned char *gpo_out; /* where the frame's packet takes gpo */
    volatile unsigned char *analog_out_buf;
    volatile unsigned char *led_out;
    JVIO_SPEC spec; /* 0x148 */
    JVIO_REQ req;   /* 0x160 */
    unsigned short sw_up[4][4];     /* 0x170: n246JvioSwTrigger's: the switches up at its last call */
    unsigned short sw_up_old[4][4]; /* 0x190: and at the call before */
} JVIO_NODE;

void n246JvioInit(void);
void n246JvioRecvFrame(void); /* this frame's replies read */
void n246JvioSendFrame(void); /* this frame's packets sent */
JVIO_NODE *n246JvioNode(unsigned char node);
unsigned char n246JvioBoardNum(void); /* the I/O boards found */
int n246JvioBoot(int step);           /* the boards' start-up, a step a frame: 0 once done */
/* the boards set up for a kind of cabinet, a step a call, its progress in text: 0 once done */
int n246JvioSetup(int kind, char *text, unsigned char *id);
unsigned char n246JvioTestSw(void);
unsigned char n246JvioPlBoard(int pl); /* the board side pl's switches are on */
unsigned char n246JvioPlSlot(int pl);  /* side pl's slot on that board */
void n246JvioMonitorSet(unsigned short contrast, unsigned short bright_r, unsigned short bright_g, unsigned short bright_b,
                        unsigned short sub_r, unsigned short sub_g, unsigned short sub_b);
void n246JvioVolClear(void);
void n246JvioVolAdjust(void); /* the red, green and blue brightness calibrated */
void n246JvioLevelLow(void);  /* the contrast calibrated to a low, middle or high level */
void n246JvioLevelLowLog(unsigned short *log);
void n246JvioLevelMid(void);
void n246JvioLevelHigh(void);
unsigned char n246JvioInputSet(unsigned char node, char kind, unsigned char num); /* how many of kind ('P'layers, 'B'uttons, 'C'oins...) to read */
void n246JvioReqClear(void);
int n246JvioReqAdd(unsigned char node);
int n246JvioReqSend(void);
void n246JvioModeSet(int mode);
unsigned short n246JvioSwTrigger(int node, int side, int i);
char *n246JvioIopText(int kind); /* the IOP's counters as text when kind is 1, else "" */
/* the LED boards' download: Start with the address and data pairs and the blocks, then a Step a frame until it is not 0 */
void n246JvioLedStart(unsigned char *list, unsigned char *data, int check, unsigned char mode);
int n246JvioLedStep(void);
int n246JvioLedTotal(void); /* the LED download's address pairs */
int n246JvioLedDone(void);
void n246JvioCountGet(int *count); /* the coin decrement under way: its step, node, slot and coins left */
void n246JvioRecvSync(void);       /* the replies' work read past the data cache */
unsigned char *n246JvioTxBuf(void);  /* the packet buffers in the library's work */
unsigned char *n246JvioRxBuf(void);
unsigned char *n246JvioTx2Buf(void);
unsigned char *n246JvioRx2Buf(void);
void n246JvioBootReset(void); /* n246JvioBoot from its first step, a step a call */
void n246JvioBootStep(void);
unsigned char n246JvioNamcoInputSet(unsigned char n, char kind, unsigned char num); /* 'L' LEDs, 'D' board switches */
void n246JvioMainIdSet(unsigned char *id); /* the main board's ID string to each Namco board */
void n246JvioNamcoUnlock(void);            /* Namco's own commands to every board */
void n246JvioSumSet(volatile unsigned char *pkt); /* a packet's checksum */
int n246JvioTxDone(void);          /* the boot packet: 1 once answered, -1 when it failed, else 0 */
int n246JvioTxCheck(int skip);     /* as n246JvioTxDone, 1 at once when skip */
void n246JvioReinit(void);         /* the library started over */
unsigned char n246JvioJammaSystem(void); /* the Jamma side's test and tilt, as a JVS system byte */

/* the routines the library calls, which the game provides */
void jvio_recv(void);                         /* the I/O's replies read into the library's work */
void jvio_send(void);                         /* the library's packets sent to the I/O */
void jvio_vsync(int mode);                    /* sceGsSyncV */
void jvio_cache_sync(void *start, void *end); /* the data cache written back over start to end */

#endif
