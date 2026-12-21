/* The arcade's boot: the IOP's modules, the board's start-up and boot screen, the switches and coins each frame,
   and the system data's transfers to the backup memory. */
#include "acmem.h"
#include "boot.h"
#include "eekernel.h"
#include "n246jvio.h"
#include "sif.h"
#include "sifdev.h"
#include "sifrpc.h"
#include "stddef.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "sysdata.h"
#include "testmenu.h"

#ifdef HOST_PORT
/* the host's, in their places */
extern unsigned char host_backup_mem[0x8000], host_jvs_recv[0x300], host_jvs_send[0x300], host_iop_buf[0x80000];
#define BACKUP_MEM ((void *)host_backup_mem)
#define JVS_RECV_MEM ((void *)host_jvs_recv)
#define JVS_SEND_MEM ((void *)host_jvs_send)
#define IOP_LOAD_BUF ((void *)host_iop_buf)
#else
#define BACKUP_MEM ((void *)0x50000000) /* the board's backup memory */
#define JVS_RECV_MEM ((void *)0x60002000) /* the I/O's replies */
#define JVS_SEND_MEM ((void *)0x60002300) /* the packets to the I/O */
#define IOP_LOAD_BUF ((void *)0x500000) /* where an IOP module is read before it goes to the IOP */
#endif
#define JVS_PACKET_SIZE 0x300

/* a transfer's end, as mem_end_func reports it */
typedef struct {
    volatile int result;
    volatile int done;
} MEM_END;

/* the system data's transfer at the next chance */
enum { BACKUP_NONE, BACKUP_READ, BACKUP_WRITE };

/* an IOP module on the memory card, and its arguments */
typedef struct {
    char *name;    /* 0x0 */
    char *arg;     /* 0x4 */
    int arg_size;  /* 0x8 */
} IOP_MODULE;

typedef struct {
    unsigned char data[32];
} BOOT_KEY;

volatile BOOT_KEY boot_key0 = { { 0x43, 0xE6, 0xFC, 0xEE, 0xC7, 0x84, 0x5E, 0xFD, 0xE7, 0x92, 0x00, 0x4D, 0xFC, 0xC7, 0x53, 0x2E,
                         0x3C, 0x4A, 0xBC, 0xC7, 0x80, 0x9F, 0xAB, 0xC7, 0x8A, 0x9C, 0xDF, 0xE7, 0x34, 0x64, 0x25, 0xE6 } };
volatile BOOT_KEY boot_key1 = { { 0x4C, 0x02, 0xEA, 0xFA, 0xBB, 0xD2, 0x58, 0x50, 0x60, 0x86, 0x4E, 0xFC, 0xE3, 0x25, 0x12, 0x3C,
                         0xDF, 0xEE, 0xFC, 0xD2, 0xE8, 0xC6, 0x43, 0x22, 0x90, 0x8C, 0xE6, 0xC7, 0x10, 0xAA, 0xBF, 0xC3 } };
volatile BOOT_KEY boot_key2 = { { 0x43, 0x22, 0x88, 0x9C, 0xE8, 0xA6, 0x40, 0x62, 0x20, 0x3E, 0xF5, 0x41, 0x2C, 0xDE, 0xFA, 0xBD,
                         0xAF, 0xC7, 0x80, 0x9C, 0xDD, 0x82, 0x18, 0x63, 0x2C, 0xDA, 0xBC, 0xC8, 0xA4, 0xAA, 0x90, 0xA2 } };
volatile BOOT_KEY boot_key3 = { { 0xF4, 0xC8, 0x26, 0xEE, 0xC6, 0x3C, 0x2E, 0xF5, 0x4D, 0xA3, 0x25, 0x61, 0x8F, 0x9C, 0xD4, 0xE6,
                         0x2E, 0xFE, 0x82, 0xE6, 0xC2, 0x81, 0x9C, 0xC6, 0x4C, 0x3C, 0xE6, 0x2D, 0x3F, 0x81, 0x2C, 0x3C } };

unsigned short sw_bit[14] = { 0x0800, 0x0100, 0x1000, 0x4000, 0x8000, 0x2000, 0x0080,
                              0x0010, 0x0008, 0x0040, 0x0020, 0x0002, 0x0004, 0x0001 };

static IOP_MODULE iop_module[16] = {
    { "ACCORE", 0, 0 },
    { "ACFPGALD", "mc0:FPGA", 9 },
    { "ACJVLD", "mc0:JVFIRM", 11 },
    { "ACJV", 0, 0 },
    { "ACRAM", 0, 0 },
    { "ACSRAM", 0, 0 },
    { "ACMEM", 0, 0 },
    { "ACMEME", "-p 10", 6 },
    { "ACTIMER", 0, 0 },
    { "ACATA", 0, 0 },
    { "ACCDVD", 0, 0 },
    { "ACCDVDE", "-p 13", 6 },
    { "ACFLASH", 0, 0 },
    { "ACUART", 0, 0 },
    { "PADMAN", 0, 0 },
};

/* the JVS switch bits, in sw_bit's order */
static unsigned short jvs_sw_bit[14] = { JVS_SW_START, JVS_SW_SERVICE, JVS_SW_UP, JVS_SW_DOWN, JVS_SW_LEFT,
                                         JVS_SW_RIGHT, JVS_SW_B1, JVS_SW_B2, JVS_SW_B3, JVS_SW_B4, JVS_SW_B5,
                                         JVS_SW_B6, JVS_SW_B7, JVS_SW_B8 };

SYS_SET sys_set;
SYS_SET sys_set_def;
BOOKKEEP bookkeep;
BOOKKEEP bookkeep_total;
GAME_SET game_set;
GAME_SET game_set_def;
static int boot_no;
static int boot_unused;
static int boot_jv_step;
static int boot_retry;
static MEM_END mem_end;
static AC_MEM jvs_read_mem;
static AC_MEM jvs_write_mem;
static AC_MEM trans_mem;
static AC_MEM *jvs_read_md;
static AC_MEM *jvs_write_md;
static AC_MEM *trans_md;
static AC_MEM_REQ jvs_read_req __attribute__((aligned(64)));
static AC_MEM_REQ jvs_write_req __attribute__((aligned(64)));
static AC_MEM_REQ trans_req[3] __attribute__((aligned(64)));
static AC_MEM sys_mem;
static AC_MEM *sys_md;
static AC_MEM_REQ sys_req __attribute__((aligned(64)));
static int backup_req;
static int mem_error;

static void jvs_mem_trans(void);
static void mem_init(void);
static int file_read(char *path);
static int module_load(int size, int arg_size, char *arg);

int iop_boot(void)
{
    char rp_path[256];
    char path[256];
    char arg[256];
    int i;
    int size;
    int arg_size;
    char *argp;

    sceSifInitRpc(0);
    sceSifRebootIop("");
    while (sceSifSyncIop() == 0) {
    }
    sceSifInitRpc(0);
    sprintf(rp_path, "%s%s", "mc0:", "IOPRP280A");
    while (!sceSifRebootIop(rp_path)) {
    }
    while (!sceSifSyncIop()) {
    }
    sceSifInitRpc(0);
    sceSifLoadFileReset();
    sceFsReset();
    sceSifInitRpc(0);
    while (sceSifLoadModule("rom0:SIO2MAN", 0, 0) < 0) {
    }
    while (sceSifLoadModule("rom0:MCMAN", 0, 0) < 0) {
    }
    sprintf(path, "%sMCMANAC", "mc0:");
    size = file_read(path);
    if (size < 0) {
        printf("Error can not Read MCMANAC\n");
        return 0;
    }
    while (!sceSifRebootIop(rp_path)) {
    }
    while (!sceSifSyncIop()) {
    }
    sceSifInitRpc(0);
    sceSifLoadFileReset();
    sceFsReset();
    while (sceSifLoadModule("rom0:SIO2MAN", 0, 0) < 0) {
    }
    if (module_load(size, 0, 0) < 0) {
        printf("Error can not Load MCMANAC\n");
        return 0;
    }
    while (sceSifLoadModule("rom0:DAEMON", 0, 0) < 0) {
    }
    {
        IOP_MODULE *mod = iop_module;

        for (i = 0; i < 15; i++, mod++) {
            sprintf(path, "%s%s", "mc0:", mod->name);
            if (mod->arg != 0) {
                sprintf(arg, "%s", mod->arg);
                arg_size = strlen(arg);
                argp = arg;
            } else {
                argp = 0;
                arg_size = 0;
            }
            size = file_read(path);
            size = size < 0 ? size : module_load(size, arg_size, argp);
            if (size != 0) {
                printf("Can't Load Module %s ret = %d", path, size);
                exit(0);
            }
        }
    }
    boot_key0 = boot_key0;
    boot_key1 = boot_key1;
    boot_key2 = boot_key2;
    boot_key3 = boot_key3;
    return 1;
}

#pragma auto_inline on
/* a module read by file_read sent to the IOP and started: 0, or -4 */
static int module_load(int size, int arg_size, char *arg)
{
    sceSifDmaData dma;
    void *iop;
    unsigned int id;

    sceSifInitIopHeap();
    iop = sceSifAllocIopHeap(size);
    dma.data = (unsigned int)IOP_LOAD_BUF;
    dma.addr = (unsigned int)iop;
    dma.size = size;
    dma.mode = 0;
    FlushCache(WRITEBACK_DCACHE);
    id = sceSifSetDma(&dma, 1);
    while (sceSifDmaStat(id) >= 0) {
    }
    if (sceSifLoadModuleBuffer(iop, arg_size, arg) < 0) {
        printf("error load module buffer\n");
        return -4;
    }
    sceSifFreeIopHeap(iop);
    return 0;
}

/* a file read to IOP_LOAD_BUF: its size, or -1 and -3 */
static int file_read(char *path)
{
    int fd;
    int size;

    fd = sceOpen(path, SCE_RDONLY);
    if (fd < 0) {
        printf("open error\n");
        return -1;
    }
    size = sceLseek(fd, 0, SCE_SEEK_END);
    sceLseek(fd, 0, SCE_SEEK_SET);
    FlushCache(WRITEBACK_DCACHE);
    if (size != sceRead(fd, IOP_LOAD_BUF, size)) {
        printf("read error\n");
        return -3;
    }
    sceClose(fd);
    return size;
}
#pragma auto_inline reset

int boot_ck(void)
{
    int i;

    mem_init();
    n246JvioInit();
    n246JvioModeSet(0);
    boot_no = 0;
    mem_error = 0;
    for (i = 0; i < 2; i++) {
        memset(&coin_work[i], 0, sizeof(COIN_WORK));
    }
    memset(&sys_data, 0, sizeof(SYS_DATA));
    jvs_update();
    sys_save_flag = 0;
    sys_save_func = 0;
    return sys_data_load();
}

int boot_main(void)
{
    int ready;
    int i;

    if (mem_error == 1) {
        testmenu_error(0);
        return 0;
    }
    if (n246JvioJammaMode() == 0) {
        ready = 0;
        switch (boot_no) {
        case 0:
            boot_no++;
            boot_unused = 0;
            boot_jv_step = 0;
            boot_retry = 0;
        case 1:
            boot_jv_step = n246JvioBoot(boot_jv_step);
            if (boot_jv_step != 0) {
                break;
            }
            boot_no++;
        case 2:
        retry:
            boot_no++;
        case 3:
            boot_no++;
        case 4:
            boot_retry++;
            if (boot_retry < 2) {
                boot_no = 2;
                goto retry;
            }
            boot_no++;
        case 5:
            boot_retry = 0;
            boot_no++;
            n246JvioReqClear();
        case 6:
        set:
            n246JvioInputSet(boot_retry + 1, 'P', 2);
            n246JvioInputSet(boot_retry + 1, 'B', 12);
            n246JvioInputSet(boot_retry + 1, 'C', 2);
            n246JvioReqAdd(boot_retry + 1);
            boot_no++;
        case 7:
            boot_retry++;
            if (boot_retry < 2) {
                boot_no = 6;
                goto set;
            }
            n246JvioReqSend();
            ready = 1;
        }
        testmenu_jvs_disp();
        if (!ready) {
            return 0;
        }
    }
    io_board_num = n246JvioBoardNum();
    for (i = 0; i < 2; i++) {
        coin_board[i] = n246JvioPlBoard(i);
        coin_slot[i] = n246JvioPlSlot(i);
    }
    jvs_update();
    if ((pl_sw[0] & JVS_SW_START) && (pl_sw[0] & JVS_SW_B1) && (pl_sw[1] & JVS_SW_START) && (pl_sw[1] & JVS_SW_B1)) {
        bookkeep_total_clear();
        bookkeep_clear();
    } else if ((pl_sw[0] & JVS_SW_B2) && (pl_sw[0] & JVS_SW_B3)) {
        bookkeep_clear();
    }
    return 1;
}

void monitor_set(unsigned char m0, unsigned char m1, unsigned char m2, unsigned char m3, unsigned char m4,
                 unsigned char m5, unsigned char m6, unsigned char m7)
{
    sys_set.monitor[0] = m0;
    sys_set.monitor[1] = m1;
    sys_set.monitor[2] = m2;
    sys_set.monitor[3] = m3;
    sys_set.monitor[4] = m4;
    sys_set.monitor[5] = m5;
    sys_set.monitor[6] = m6;
    sys_set.monitor[7] = m7;
    n246JvioMonitorSet(m1, m2, m3, m4, m5, m6, m7);
}

/* sysdata's coin_chute_each, inlined */
static inline int chute_each(void)
{
    if (n246JvioJammaMode() == 0 && io_board_num >= 2) {
        return 1;
    }
    return sys_set.coin_chute_each;
}

static inline int sys_save_ck(void)
{
    if (sys_save_flag) {
        sys_save_flag = 0;
        if (sys_save_func != 0) {
            sys_save_func();
        }
        return 1;
    }
    return 0;
}

static inline int backup_req_set(int req)
{
    if (backup_req != BACKUP_NONE) {
        return 0;
    }
    backup_req = req;
    return 1;
}

int jvs_update(void)
{
    int i;
    int slot;
    int last;
    COIN_WORK *cw;
    int changed;
    int num;
    JVIO_NODE *node;
    int board;

    changed = 0;
    while (!mem_end.done) {
    }
    n246JvioRecvFrame();
    test_sw = n246JvioTestSw();
    node = n246JvioNode(0);
    sys_sw_old = sys_sw;
    sys_sw = node->sys_sw;
    sys_sw_trg = sys_sw & ~sys_sw_old;
    for (i = 0; i < 2; i++) {
        cw = &coin_work[i];
        board = coin_board[i];
        slot = coin_slot[i];
        node = n246JvioNode(board);
        pl_sw[i] = node->sw[slot][0];
        if (node->coin_dec[slot] == 0) {
            if (cw->coin_dec == 0) {
                last = cw->count;
                cw->count = node->coin[slot];
                cw->coin = node->coin_rest[slot];
                if (testmenu_active() == 0 && last < cw->count) {
                    num = cw->count - last;
                    bookkeep.coin += num;
                    bookkeep_total.coin += num;
                    changed = 1;
                }
            } else if (n246JvioCoinDec(board, slot, cw->coin_dec) == 0) {
                cw->coin_dec = 0;
            }
        }
        if (i == 0 || (io_board_num >= 2 && chute_each() == 1)) {
            if (node->credit_dec[slot] == 0) {
                if (cw->credit_dec == 0) {
                    last = cw->credit;
                    cw->credit = node->credit[slot];
                    if (testmenu_active() == 0 && last != cw->credit) {
                        num = cw->credit - last;
                        bookkeep.credit += num;
                        bookkeep_total.credit += num;
                        changed = 1;
                    }
                } else if (n246JvioCreditDec(board, slot, cw->credit_dec) == 0) {
                    cw->credit_dec = 0;
                }
            }
        }
    }
    if (testmenu_active() == 0 && sys_save_ck() == 1) {
        changed = 1;
    }
    n246JvioSendFrame();
    if (changed) {
        bookkeep_copy(1);
        bookkeep_total_copy(1);
        backup_req_set(BACKUP_WRITE);
    }
    jvs_mem_trans();
    return 1;
}

#pragma auto_inline on
static void mem_init(void)
{
    int ret;

    scePrintf("acMemInit()\n");
    ret = acMemInit(0x2000);
    if (ret < 0) {
        scePrintf("acMemInit: error %d\n", ret);
    }
    mem_end.result = 0;
    backup_req = BACKUP_NONE;
    mem_end.done = 1;
}
#pragma auto_inline reset

static void mem_end_func(void *arg, int result)
{
    MEM_END *end = arg;

    end->result = result;
    end->done = 1;
}

void jvs_mem_read(unsigned char *work)
{
    jvs_read_md = acMemSetup(&jvs_read_mem, mem_end_func, &mem_end, 0);
    while (!mem_end.done) {
    }
    jvs_read_req.dst = work;
    mem_end.result = 0;
    jvs_read_req.src = JVS_RECV_MEM;
    jvs_read_req.size = JVS_PACKET_SIZE;
    mem_end.done = 0;
    if (acMemRequest(jvs_read_md, &jvs_read_req, 1) < 0) {
        mem_error = 1;
        return;
    }
    while (!mem_end.done) {
    }
}

void jvs_mem_write(unsigned char *work)
{
    jvs_write_md = acMemSetup(&jvs_write_mem, mem_end_func, &mem_end, 0);
    while (!mem_end.done) {
    }
    mem_end.result = 0;
    jvs_write_req.src = work + JVS_PACKET_SIZE;
    mem_end.done = 0;
    jvs_write_req.dst = JVS_SEND_MEM;
    jvs_write_req.size = JVS_PACKET_SIZE;
    if (acMemRequest(jvs_write_md, &jvs_write_req, 1) < 0) {
        mem_error = 1;
        return;
    }
    while (!mem_end.done) {
    }
}

/* the frame's transfers: the I/O's replies in, the packets out, and the system data when it's asked for */
static void jvs_mem_trans(void)
{
    int backup;
    unsigned char *work;

    work = n246JvioWork();
    trans_md = acMemSetup(&trans_mem, mem_end_func, &mem_end, 1);
    while (!mem_end.done) {
    }
    mem_end.result = 0;
    mem_end.done = 0;
    trans_req[0].src = JVS_RECV_MEM;
    trans_req[0].dst = work;
    trans_req[0].size = JVS_PACKET_SIZE;
    trans_req[1].src = work + JVS_PACKET_SIZE;
    trans_req[1].dst = JVS_SEND_MEM;
    trans_req[1].size = JVS_PACKET_SIZE;
    switch (backup_req) {
    case BACKUP_NONE:
        backup = 0;
        break;
    case BACKUP_READ:
        backup = 1;
        backup_req = BACKUP_NONE;
        trans_req[2].src = BACKUP_MEM;
        trans_req[2].dst = &sys_data;
        trans_req[2].size = sizeof(SYS_DATA);
        break;
    case BACKUP_WRITE:
        backup_req = BACKUP_NONE;
        trans_req[2].src = &sys_data;
        backup = 1;
        trans_req[2].dst = BACKUP_MEM;
        trans_req[2].size = sizeof(SYS_DATA);
        break;
    }
    SyncDCache(work + JVS_PACKET_SIZE, work + JVS_PACKET_SIZE * 2);
    if (acMemRequest(trans_md, trans_req, backup + 2) < 0) {
        mem_error = 1;
    }
}

int sys_data_read(int req)
{
    if (req == 0) {
        sys_md = acMemSetup(&sys_mem, mem_end_func, &mem_end, 0);
        while (!mem_end.done) {
        }
        mem_end.result = 0;
        sys_req.src = BACKUP_MEM;
        sys_req.dst = &sys_data;
        sys_req.size = sizeof(SYS_DATA);
        mem_end.done = 0;
        while (acMemRequest(sys_md, &sys_req, 1) < 0) {
        }
        while (!mem_end.done) {
        }
    } else if (!backup_req_set(BACKUP_READ)) {
        return 0;
    }
    return 1;
}

int sys_data_write(int req)
{
    if (req == 0) {
        sys_md = acMemSetup(&sys_mem, mem_end_func, &mem_end, 0);
        while (!mem_end.done) {
        }
        mem_end.result = 0;
        sys_req.src = &sys_data;
        sys_req.dst = BACKUP_MEM;
        sys_req.size = sizeof(SYS_DATA);
        mem_end.done = 0;
        while (acMemRequest(sys_md, &sys_req, 1) < 0) {
        }
        while (!mem_end.done) {
        }
    } else if (!backup_req_set(BACKUP_WRITE)) {
        return 0;
    }
    return 1;
}

char *sys_data_adrs(void)
{
    return (char *)&sys_data;
}

int backup_ofs(void)
{
    return offsetof(SYS_DATA, backup);
}

unsigned int pl_sw_get(int pl)
{
    unsigned short sw;
    int i;
    unsigned short bits;

    if (pl >= 2) {
        return 0;
    }
    sw = pl_sw[pl];
    bits = 0;
    for (i = 0; i < 14; i++) {
        if (sw & jvs_sw_bit[i]) {
            bits |= sw_bit[i];
        }
    }
    return bits;
}
