/* The EE's SIF DMA to the IOP. */
#ifndef SIF_H
#define SIF_H

typedef struct {
    unsigned int data; /* 0x0: the EE address */
    unsigned int addr; /* 0x4: the IOP address */
    unsigned int size; /* 0x8 */
    unsigned int mode; /* 0xC */
} sceSifDmaData;

#define SIF_DMA_INT_O 0x04 /* an interrupt on the IOP once done */
#define SIF_DMA_ERT 0x40   /* the transfer's end tag */

/* the SIF's registers: the EE's and IOP's flags and the IOP's packet buffer; the system's, kept by sifcmd */
#define SIF_REG_SUBADDR 2
#define SIF_REG_SMFLAG 4
#define SIF_SYSREG_SUBADDR 0x80000000
#define SIF_SYSREG_MAINADDR 0x80000001
#define SIF_SYSREG_RPCINIT 0x80000002

/* SIF_REG_SMFLAG */
#define SIF_STAT_SIFINIT 0x10000 /* the SIF is up */
#define SIF_STAT_CMDINIT 0x20000 /* the IOP's commands are up */
#define SIF_STAT_BOOTEND 0x40000 /* the IOP is done booting */

unsigned int sceSifSetDma(sceSifDmaData *sdd, int len);
unsigned int isceSifSetDma(sceSifDmaData *sdd, int len);
void sceSifSetDChain(void);
int isceSifSetDChain(void); /* a syscall: its result is left in v0 */
unsigned int sceSifGetReg(unsigned int reg);
unsigned int sceSifSetReg(unsigned int reg, unsigned int value);
int sceSifDmaStat(unsigned int id);
void sceSifStopDma(void);

#endif
