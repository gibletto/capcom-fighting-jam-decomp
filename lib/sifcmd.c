/* SCE's libkernl: the EE's SIF commands (sifcmd). */
#include "eekernel.h"
#include "eeregs.h"
#include "eetypes.h"
#include "sif.h"
#include "sifcmd.h"
#include "stddef.h"

#define UNCACHED(p) ((void *)((unsigned int)(p) | 0x20000000))

#define SYS_CMDS 32 /* the system's command handlers */
#define SREGS 32
#define PKT_MIN 16  /* a packet: its header */
#define PKT_MAX 112 /* and at most seven quadwords */

typedef struct {
    void *pktbuf;                      /* where the IOP's packets arrive, uncached */
    void *unused;                      /* set, never read here */
    void *iopbuf;                      /* the IOP's packet buffer */
    sceSifCmdData *sys_cmd_handlers;
    int nr_sys_handlers;
    sceSifCmdData *usr_cmd_handlers;
    int nr_usr_handlers;
    int *sregs;
} CMD_DATA;

static long128 _pckt_buffer[8] __attribute__((aligned(64)));
static long128 _send_buffer[4] __attribute__((aligned(64)));
static sceSifCmdCSData _csdata;
static int sif0_handleid;
static CMD_DATA _data_table;
static sceSifCmdData _sys_buffer[SYS_CMDS] __attribute__((aligned(16)));
static int soft_reg[SREGS];

int _sceSifCmdIntrHdlr(int ch);

static int _cmd_init_check = 0;

static void _set_sreg(void *data, void *arg)
{
    sceSifCmdSRData *pkt = data;
    CMD_DATA *cd = arg;

    cd->sregs[pkt->rno] = pkt->value;
}

static void _change_addr(void *data, void *arg)
{
    sceSifCmdCSData *pkt = data;
    CMD_DATA *cd = arg;

    cd->iopbuf = pkt->newaddr;
}

int sceSifGetSreg(int rno)
{
    return soft_reg[rno];
}

int sceSifSetSreg(int rno, int value)
{
    soft_reg[rno] = value;
    return value;
}

CMD_DATA *sceSifGetDataTable(void)
{
    return &_data_table;
}

void sceSifInitCmd(void)
{
    int i;

    DIntr();
    if (_cmd_init_check != 0) {
        EIntr();
        return;
    }
    _cmd_init_check = 1;
    _data_table.pktbuf = UNCACHED(_pckt_buffer);
    _data_table.unused = UNCACHED(_send_buffer);
    _data_table.iopbuf = NULL;
    _data_table.sys_cmd_handlers = _sys_buffer;
    _data_table.nr_sys_handlers = SYS_CMDS;
    _data_table.usr_cmd_handlers = NULL;
    _data_table.nr_usr_handlers = 0;
    _data_table.sregs = soft_reg;
    for (i = 0; i < SYS_CMDS; i++) {
        _sys_buffer[i].func = NULL;
        _sys_buffer[i].data = NULL;
    }
    for (i = 0; i < SREGS; i++) {
        soft_reg[i] = 0;
    }
    _sys_buffer[0].func = _change_addr;
    _sys_buffer[0].data = &_data_table;
    _sys_buffer[1].func = _set_sreg;
    _sys_buffer[1].data = &_data_table;
    EIntr();
    FlushCache(WRITEBACK_DCACHE);
    if (*D_STAT & D_STAT_CIS5_M) {
        *D_STAT = D_STAT_CIS5_M;
    }
    if (!(*D5_CHCR & D_CHCR_STR_M)) {
        sceSifSetDChain();
    }
    sif0_handleid = AddDmacHandler(DMAC_SIF0, _sceSifCmdIntrHdlr, 0);
    EnableDmac(DMAC_SIF0);
    _data_table.iopbuf = (void *)sceSifGetReg(SIF_SYSREG_SUBADDR);
    if (_data_table.iopbuf != NULL) {
        _csdata.newaddr = _pckt_buffer;
        sceSifSendCmd(SIF_CMDC_CHANGE_SADDR, &_csdata, sizeof(_csdata), NULL, NULL, 0);
        return;
    }
    while (!(sceSifGetReg(SIF_REG_SMFLAG) & SIF_STAT_CMDINIT)) {
    }
    _data_table.iopbuf = (void *)sceSifGetReg(SIF_REG_SUBADDR);
    sceSifSetReg(SIF_SYSREG_SUBADDR, (unsigned int)_data_table.iopbuf);
    sceSifSetReg(SIF_SYSREG_MAINADDR, (unsigned int)&_data_table);
    _csdata.newaddr = _pckt_buffer;
    _csdata.chdr.opt = 0;
    sceSifSendCmd(SIF_CMDC_INIT_CMD, &_csdata, sizeof(_csdata), NULL, NULL, 0);
}

void sceSifExitCmd(void)
{
    DisableDmac(DMAC_SIF0);
    RemoveDmacHandler(DMAC_SIF0, sif0_handleid);
    _cmd_init_check = 0;
}

sceSifCmdData *sceSifSetCmdBuffer(sceSifCmdData *db, int size)
{
    sceSifCmdData *old = _data_table.usr_cmd_handlers;

    _data_table.usr_cmd_handlers = db;
    _data_table.nr_usr_handlers = size;
    return old;
}

sceSifCmdData *sceSifSetSysCmdBuffer(sceSifCmdData *db, int size)
{
    sceSifCmdData *old = _data_table.sys_cmd_handlers;

    _data_table.sys_cmd_handlers = db;
    _data_table.nr_sys_handlers = size;
    return old;
}

void sceSifAddCmdHandler(int cid, sceSifCmdHandler handler, void *data)
{
    int id;

    if (cid < 0) {
        id = cid & ~SIF_CMDI_SYSTEM;
        _data_table.sys_cmd_handlers[id].func = handler;
        _data_table.sys_cmd_handlers[id].data = data;
        _data_table.sys_cmd_handlers[id].gp = GetGP();
    } else {
        _data_table.usr_cmd_handlers[cid].func = handler;
        _data_table.usr_cmd_handlers[cid].data = data;
        _data_table.usr_cmd_handlers[cid].gp = GetGP();
    }
}

void sceSifRemoveCmdHandler(int cid)
{
    if (cid < 0) {
        _data_table.sys_cmd_handlers[cid & ~SIF_CMDI_SYSTEM].func = NULL;
    } else {
        _data_table.usr_cmd_handlers[cid].func = NULL;
    }
}

unsigned int _sceSifSendCmd(int cid, int mode, sceSifCmdHdr *pkt, int pktsize, void *src, void *dest, int size)
{
    sceSifDmaData dmat[2];
    int n;

    if (pktsize < PKT_MIN || pktsize > PKT_MAX) {
        return 0;
    }
    n = 0;
    if (size > 0) {
        dmat[0].data = (unsigned int)src;
        dmat[0].addr = (unsigned int)dest;
        dmat[0].size = size;
        dmat[0].mode = 0;
        pkt->dsize = size;
        pkt->daddr = (unsigned int)dest;
        n = 1;
        if (mode & SIF_CMD_M_WBDC) {
            sceSifWriteBackDCache(src, size);
        }
    } else {
        pkt->dsize = 0;
        pkt->daddr = 0;
    }
    pkt->fcode = cid;
    pkt->psize = pktsize;
    dmat[n].data = (unsigned int)pkt;
    dmat[n].addr = (unsigned int)_data_table.iopbuf;
    dmat[n].size = pktsize;
    dmat[n].mode = SIF_DMA_INT_O | SIF_DMA_ERT;
    sceSifWriteBackDCache(pkt, pktsize);
    n++;
    if (mode & SIF_CMD_M_INTR) {
        return isceSifSetDma(dmat, n);
    }
    return sceSifSetDma(dmat, n);
}

unsigned int sceSifSendCmd(int cid, void *pkt, int pktsize, void *src, void *dest, int size)
{
    return _sceSifSendCmd(cid, 0, pkt, pktsize, src, dest, size);
}

unsigned int isceSifSendCmd(int cid, void *pkt, int pktsize, void *src, void *dest, int size)
{
    return _sceSifSendCmd(cid, SIF_CMD_M_INTR, pkt, pktsize, src, dest, size);
}

/* SIF0's DMA end: copy the command out of the receive buffer, restart the chain and call the command's handler */
int _sceSifCmdIntrHdlr(int ch)
{
    long128 pktbuf[7];
    CMD_DATA *cd = &_data_table;
    volatile sceSifCmdHdr *pkt = cd->pktbuf;
    volatile sceSifCmdHdr *hdr;
    sceSifCmdHandler func;
    long128 *src;
    int size;
    int i;

    size = pkt->psize;
    if (size == 0) {
        return 0;
    }
    size = (size + 15) / 16;
    pkt->psize = 0;
    src = (long128 *)pkt;
    for (i = 0; i < size; i++) {
        pktbuf[i] = *src++;
    }
    isceSifSetDChain();
    hdr = (sceSifCmdHdr *)pktbuf;
    if ((int)hdr->fcode < 0) {
        size = hdr->fcode & ~SIF_CMDI_SYSTEM; /* from here, the command's number */
        if (size < cd->nr_sys_handlers && (func = cd->sys_cmd_handlers[size].func) != NULL) {
            void *gp = SetGP(cd->sys_cmd_handlers[size].gp);

            func(pktbuf, cd->sys_cmd_handlers[size].data);
            SetGP(gp);
        }
    } else {
        size = hdr->fcode;
        if (size < cd->nr_usr_handlers && (func = cd->usr_cmd_handlers[size].func) != NULL) {
            void *gp = SetGP(cd->usr_cmd_handlers[size].gp);

            func(pktbuf, cd->usr_cmd_handlers[size].data);
            SetGP(gp);
        }
    }
    ExitHandler();
    return 0;
}
