/* The Capcom sound engine's links to the IOP: the SIF RPC channels, and the map of SPU memory. */
#ifndef EFL_H
#define EFL_H

#define SPUBANK_MAX 16

/* flSifRpcSend's command types, and the channel each goes through */
#define SIFRPC_SND 1       /* the sound driver's commands: 'Comm' */
#define SIFRPC_STAT 2      /* the driver's status: 'Stat' */
#define SIFRPC_VTRANS 3    /* wave data sent to the SPU: 'Comm' */
#define SIFRPC_THMON 0x63  /* the IOP's thread monitor: 'ThMon' */
#define SIFRPC_INIT 0x309  /* the driver's start-up: 'Comm' */

/* one page of the SPU memory map: each bank's size */
typedef struct {
    unsigned int BankSize[SPUBANK_MAX]; /* 0x00 */
} PSPUMAP_PAGE;

/* the SPU memory map, "SPUMAPDT" */
typedef struct {
    struct {
        char TagStrings[8];       /* 0x00 */
        unsigned int NumPages;    /* 0x08 */
        unsigned int ___dummy___; /* 0x0C */
    } Head;                       /* 0x00 */
    PSPUMAP_PAGE Page[1];         /* 0x10, NumPages of them */
} PSPUMAP;

int flSifRpcInit(void);
void *flSifRpcSend(unsigned int CmdType, void *pData, unsigned int DataSize);

int flSpuMapInit(PSPUMAP *pMap);
int flSpuMapChgPage(unsigned int page);
unsigned int flSpuMapGetBankAddr(unsigned int bank);

#endif
