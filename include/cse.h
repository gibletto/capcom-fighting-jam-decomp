/* The Capcom sound engine's driver. */
#ifndef CSE_H
#define CSE_H

/* cseCheckVTransStatus's result: the wave data transfers still under way, with CSE_VTRANS_BUSY (below 0) when
   any that the check type counts is */
#define CSE_VTRANS_QUEUED 0x1  /* requests waiting in the queue */
#define CSE_VTRANS_DMA 0x10    /* the IOP's DMA */
#define CSE_VTRANS_SIFDMA 0x100 /* the SIF's DMA */
#define CSE_VTRANS_SPU 0x1000  /* the transfer into SPU memory */
#define CSE_VTRANS_BUSY 0x80000000

int cseInitSndDrv(void);                   /* the IOP's sound driver started */
int cseGetBdSize(void *pPhd);              /* the wave data's size, from a bank's PHD */
int cseSendBd2SpuWithId(void *ee_addr, unsigned int size, unsigned int bank, unsigned int id); /* to the SPU */
int cseCheckVTransStatus(unsigned int vtrans_check_type); /* type 0 counts every transfer, 1 all but the SPU's */
int cseTsbRequest(unsigned short bank, unsigned short code, int NumArgSets, ...); /* a TSB request, its RTPC pairs */
int cseExecServer(void);                   /* a frame's queued requests sent to the IOP */

#endif
