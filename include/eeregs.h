/* The EE's hardware registers: the GS's privileged registers and the DMA channels' control. */
#ifndef EEREGS_H
#define EEREGS_H

#include "eetypes.h"

/* the GS's privileged registers: how the two read circuits merge, the video mode, each circuit's frame buffer and
   display area, and the write-back of the picture to memory */
#define I_STAT ((volatile unsigned int *)0x1000F000) /* the interrupts raised */

#define GS_PMODE ((volatile unsigned long *)0x12000000)
#define GS_SMODE2 ((volatile unsigned long *)0x12000020)
#define GS_DISPFB1 ((volatile unsigned long *)0x12000070)
#define GS_DISPLAY1 ((volatile unsigned long *)0x12000080)
#define GS_DISPFB2 ((volatile unsigned long *)0x12000090)
#define GS_DISPLAY2 ((volatile unsigned long *)0x120000A0)
#define GS_EXTWRITE ((volatile unsigned long *)0x120000D0)
#define GS_BGCOLOR ((volatile unsigned long *)0x120000E0)

/* the GS's status register; bit 13 is the field being shown */
#define GS_CSR ((volatile unsigned long *)0x12001000)
#define GS_CSR_FINISH (1 << 1) /* the FINISH event: written, it clears the event */
#define GS_CSR_FLUSH (1 << 8)  /* written, flushes the GS's drawing */
#define GS_CSR_RESET (1 << 9)  /* written, resets the GS */
/* the GS's interrupt mask: a set bit masks that event */
#define GS_IMR ((volatile unsigned long *)0x12001010)
#define GS_IMR_FINISHMSK (1 << 9)
/* the GS's bus direction: 1 reads the GS's memory back to the EE */
#define GS_BUSDIR ((volatile unsigned long *)0x12001040)

/* timers 0 to 3: the count, the mode (what clock it counts, whether it counts, its interrupts and their flags) and
   timer 2's compare value */
#define T0_COUNT ((volatile unsigned int *)0x10000000)
#define T0_MODE ((volatile unsigned int *)0x10000010)
#define T1_COUNT ((volatile unsigned int *)0x10000800)
#define T1_MODE ((volatile unsigned int *)0x10000810)
#define T2_COUNT ((volatile unsigned int *)0x10001000)
#define T2_MODE ((volatile unsigned int *)0x10001010)
#define T2_COMP ((volatile unsigned int *)0x10001020)
#define T3_COUNT ((volatile unsigned int *)0x10001800)
#define T3_MODE ((volatile unsigned int *)0x10001810)
#define T_MODE_CLKS_M 3      /* the clock: the bus clock, divided by 1, 16 or 256, or the horizontal blank */
#define T_MODE_CLKS_BUSCLK 0 /* counts the bus clock */
#define T_MODE_CLKS_HBLNK 3  /* counts the horizontal blanks */
#define T_MODE_CUE_M (1 << 7)
#define T_MODE_CMPE_M (1 << 8)  /* an interrupt when the count reaches the compare value */
#define T_MODE_OVFE_M (1 << 9)  /* an interrupt when the count overflows */
#define T_MODE_EQUF_M (1 << 10) /* the compare interrupt's flag: writing 1 clears it */
#define T_MODE_OVFF_M (1 << 11) /* the overflow interrupt's flag: writing 1 clears it */

/* VIF1's status; FDR, bit 23, turns the transfer round to read from the GS */
#define VIF1_STAT ((volatile unsigned int *)0x10003C00)
#define VIF1_STAT_FDR (1 << 23)
#define VIF1_STAT_VPS_M (3 << 0)    /* VIF1's packet state: busy unless idle */
#define VIF1_STAT_FQC_M (0x1F << 24) /* the quadwords in VIF1's FIFO */
#define VIF1_FIFO ((volatile long128 *)0x10005000)
/* VIF1's reset (RST, bit 0) and its error mask (ME0, bit 1: masks DMAtag mismatch errors) */
#define VIF1_FBRST ((volatile unsigned int *)0x10003C10)
#define VIF1_ERR ((volatile unsigned int *)0x10003C20)
#define VIF_FBRST_RST (1 << 0)
#define VIF_ERR_ME0 (1 << 1)
/* VIF0's reset, error mask, MARK and FIFO */
#define VIF0_FBRST ((volatile unsigned int *)0x10003810)
#define VIF0_ERR ((volatile unsigned int *)0x10003820)
#define VIF0_MARK ((volatile unsigned int *)0x10003830)
#define VIF0_FIFO ((volatile long128 *)0x10004000)

/* the GIF's control: RST, bit 0, resets it */
#define GIF_CTRL ((volatile unsigned int *)0x10003000)
#define GIF_CTRL_RST (1 << 0)
/* the GIF's status: APATH, bits 10-11, the path transferring (0 none) */
#define GIF_STAT ((volatile unsigned int *)0x10003020)
#define GIF_STAT_APATH_M (3 << 10)

/* a DMA channel's control: its mode (normal, chain), whether tags interrupt, whether it is running */
#define D_CHCR_DIR_M (1 << 0) /* from memory */
#define D_CHCR_MOD_M (3 << 2)
#define D_CHCR_MOD_NORMAL (0 << 2)
#define D_CHCR_MOD_CHAIN (1 << 2)
#define D_CHCR_TIE_M (1 << 7)
#define D_CHCR_STR_M (1 << 8)

/* the DMA controller's control: DMA enabled, release signal, the memory FIFO drain channel, the stall source and
   drain channels and the release cycle */
#define D_CTRL ((volatile unsigned int *)0x1000E000)
#define D_CTRL_DMAE_M (1 << 0)
#define D_CTRL_RELE_M (1 << 1)
#define D_CTRL_MFD_M (3 << 2)
#define D_CTRL_STS_M (3 << 4)
#define D_CTRL_STD_M (3 << 6)
#define D_CTRL_RCYC_M (3 << 8) /* as libdma masks it: two of the field's three bits */
/* its interrupt statuses and masks, the channels' priorities, the stall and the ring buffer */
#define D_STAT ((volatile unsigned int *)0x1000E010)
#define D_STAT_CIS3_M (1 << 3) /* channel 3's (from the IPU) interrupt status */
#define D_STAT_CIS4_M (1 << 4) /* channel 4's (to the IPU) interrupt status */
#define D_STAT_CIS5_M (1 << 5) /* channel 5's (SIF0's) interrupt status */
#define D_PCR ((volatile unsigned int *)0x1000E020)
#define D_SQWC ((volatile unsigned int *)0x1000E030)
#define D_RBSR ((volatile unsigned int *)0x1000E040)
#define D_RBOR ((volatile unsigned int *)0x1000E050)
#define D_STADR ((volatile unsigned int *)0x1000E060)
/* DMA held (CPND, bit 16): read through D_ENABLER, written through D_ENABLEW */
#define D_ENABLER ((volatile unsigned int *)0x1000F520)
#define D_ENABLEW ((volatile unsigned int *)0x1000F590)
#define D_ENABLE_CPND_M (1 << 16)

/* the ten DMA channels' control registers */
#define D0_CHCR ((volatile unsigned int *)0x10008000)
#define D1_CHCR ((volatile unsigned int *)0x10009000)
#define D2_CHCR ((volatile unsigned int *)0x1000A000)
#define D3_CHCR ((volatile unsigned int *)0x1000B000)
#define D4_CHCR ((volatile unsigned int *)0x1000B400)
#define D5_CHCR ((volatile unsigned int *)0x1000C000)
#define D6_CHCR ((volatile unsigned int *)0x1000C400)
#define D7_CHCR ((volatile unsigned int *)0x1000C800)
#define D8_CHCR ((volatile unsigned int *)0x1000D000)
#define D9_CHCR ((volatile unsigned int *)0x1000D400)
#define D_MADR_SPR_M (1 << 31) /* in a channel's address: the address is in the scratchpad */

/* channels 1 (VIF1), 2 (GIF), 3 (from the IPU), 4 (to the IPU), 8 (from the scratchpad) and 9 (to the
   scratchpad): the memory address, the quadwords left, the tag address and the scratchpad address */
#define D1_MADR ((volatile unsigned int *)0x10009010)
#define D1_QWC ((volatile unsigned int *)0x10009020)
#define D1_TADR ((volatile unsigned int *)0x10009030)
#define D2_MADR ((volatile unsigned int *)0x1000A010)
#define D2_QWC ((volatile unsigned int *)0x1000A020)
#define D2_TADR ((volatile unsigned int *)0x1000A030)
#define D3_MADR ((volatile unsigned int *)0x1000B010)
#define D3_QWC ((volatile unsigned int *)0x1000B020)
#define D4_MADR ((volatile unsigned int *)0x1000B410)
#define D4_QWC ((volatile unsigned int *)0x1000B420)
#define D4_TADR ((volatile unsigned int *)0x1000B430)
#define D8_MADR ((volatile unsigned int *)0x1000D010)
#define D8_QWC ((volatile unsigned int *)0x1000D020)
#define D8_SADR ((volatile unsigned int *)0x1000D080)
#define D9_MADR ((volatile unsigned int *)0x1000D410)
#define D9_QWC ((volatile unsigned int *)0x1000D420)
#define D9_TADR ((volatile unsigned int *)0x1000D430)
#define D9_SADR ((volatile unsigned int *)0x1000D480)

/* the IPU: its command (read: the command's result), its control and status, the bit stream's position, the bit
   stream's next 32 bits, and its two FIFOs */
#define IPU_CMD ((volatile unsigned int *)0x10002000)
#define IPU_CMD_RESULT ((volatile unsigned long *)0x10002000) /* read: a command's result, negative while it runs */
#define IPU_CTRL ((volatile unsigned int *)0x10002010)
#define IPU_BP ((volatile unsigned int *)0x10002020)
#define IPU_TOP ((long *)0x10002030) /* the bit stream's next 32 bits, negative while they are not all there */
#define IPU_out_FIFO ((volatile long128 *)0x10007000)
#define IPU_in_FIFO ((volatile long128 *)0x10007010)
#define IPU_CTRL_IFC_M (0xF << 4) /* the quadwords in the input FIFO */
#define IPU_CTRL_ECD_M (1 << 14) /* an error code in the bit stream */
#define IPU_CTRL_IDP_M (3 << 16) /* intra_dc_precision */
#define IPU_CTRL_AS_M (1 << 20)  /* alternate_scan */
#define IPU_CTRL_IVF_M (1 << 21) /* intra_vlc_format */
#define IPU_CTRL_QST_M (1 << 22) /* q_scale_type */
#define IPU_CTRL_MP1_M (1 << 23) /* an MPEG-1 stream */
#define IPU_CTRL_PCT_M (7 << 24) /* picture_coding_type */
#define IPU_CTRL_RST_M (1 << 30) /* written, resets the IPU */
#define IPU_CTRL_BUSY_M (1 << 31)
#define IPU_BP_BP_M (0x7F << 0)   /* the bit position in the first quadword */

typedef struct {
    unsigned int EN1 : 1;
    unsigned int EN2 : 1;
    unsigned int CRTMD : 3;
    unsigned int MMOD : 1;
    unsigned int AMOD : 1;
    unsigned int SLBG : 1;
    unsigned int ALP : 8;
    unsigned int p0 : 16;
    unsigned int p1;
} tGS_PMODE;

typedef struct {
    unsigned int INT : 1;
    unsigned int FFMD : 1;
    unsigned int DPMS : 2;
    unsigned int p0 : 28;
    unsigned int p1;
} tGS_SMODE2;

typedef struct {
    unsigned int FBP : 9;
    unsigned int FBW : 6;
    unsigned int PSM : 5;
    unsigned int p0 : 12;
    unsigned int DBX : 11;
    unsigned int DBY : 11;
    unsigned int p1 : 10;
} tGS_DISPFB2;

typedef struct {
    unsigned int DX : 12;
    unsigned int DY : 11;
    unsigned int MAGH : 4;
    unsigned int MAGV : 2;
    unsigned int p0 : 3;
    unsigned int DW : 12;
    unsigned int DH : 11;
    unsigned int p1 : 9;
} tGS_DISPLAY2;

typedef struct {
    unsigned int R : 8;
    unsigned int G : 8;
    unsigned int B : 8;
    unsigned int p0 : 8;
    unsigned int p1;
} tGS_BGCOLOR;

typedef struct {
    unsigned int DIR : 1;
    unsigned int p0 : 1;
    unsigned int MOD : 2;
    unsigned int ASP : 2;
    unsigned int TTE : 1;
    unsigned int TIE : 1;
    unsigned int STR : 1;
    unsigned int p1 : 7;
    unsigned int TAG : 16;
} tD_CHCR;

#endif
