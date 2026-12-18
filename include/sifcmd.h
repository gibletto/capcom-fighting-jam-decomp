/* The EE's SIF commands: packets to and from the IOP, each run by the handler registered for its number. */
#ifndef SIFCMD_H
#define SIFCMD_H

typedef struct {
    unsigned int psize : 8;  /* the packet's size */
    unsigned int dsize : 24; /* the extra data's size */
    unsigned int daddr;      /* where the extra data goes */
    unsigned int fcode;      /* the command's number */
    unsigned int opt;
} sceSifCmdHdr;

typedef void (*sceSifCmdHandler)(void *pkt, void *data);

typedef struct {
    sceSifCmdHandler func;
    void *data;
    void *gp; /* the gp the handler runs with */
} sceSifCmdData;

#define SIF_CMDI_SYSTEM 0x80000000 /* the system's commands; the user's have the bit clear */

#define SIF_CMDC_CHANGE_SADDR (SIF_CMDI_SYSTEM | 0x00)
#define SIF_CMDC_SET_SREG (SIF_CMDI_SYSTEM | 0x01)
#define SIF_CMDC_INIT_CMD (SIF_CMDI_SYSTEM | 0x02)
#define SIF_CMDC_RESET_CMD (SIF_CMDI_SYSTEM | 0x03)
#define SIF_CMDC_RPC_END (SIF_CMDI_SYSTEM | 0x08)
#define SIF_CMDC_RPC_BIND (SIF_CMDI_SYSTEM | 0x09)
#define SIF_CMDC_RPC_CALL (SIF_CMDI_SYSTEM | 0x0A)
#define SIF_CMDC_RPC_RDATA (SIF_CMDI_SYSTEM | 0x0C)

/* SIF_CMDC_CHANGE_SADDR and SIF_CMDC_INIT_CMD: the other side's packet buffer */
typedef struct {
    sceSifCmdHdr chdr;
    void *newaddr;
} sceSifCmdCSData;

/* SIF_CMDC_SET_SREG */
typedef struct {
    sceSifCmdHdr chdr;
    int rno;
    unsigned int value;
} sceSifCmdSRData;

#define SIF_CMD_M_INTR 0x01 /* sent from an interrupt handler */
#define SIF_CMD_M_WBDC 0x04 /* the extra data written back from the data cache first */

void sceSifInitCmd(void);
void sceSifExitCmd(void);
int sceSifGetSreg(int rno);
int sceSifSetSreg(int rno, int value);
sceSifCmdData *sceSifSetCmdBuffer(sceSifCmdData *db, int size);
sceSifCmdData *sceSifSetSysCmdBuffer(sceSifCmdData *db, int size);
void sceSifAddCmdHandler(int cid, sceSifCmdHandler handler, void *data);
void sceSifRemoveCmdHandler(int cid);
unsigned int sceSifSendCmd(int cid, void *pkt, int pktsize, void *src, void *dest, int size);
unsigned int isceSifSendCmd(int cid, void *pkt, int pktsize, void *src, void *dest, int size);
void sceSifWriteBackDCache(void *addr, int size);

#endif
