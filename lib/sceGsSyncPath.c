/* libgraph's wait for the paths to the GS: DMA channels 1 and 2, VIF1, VU1 and the GIF. */
#include "eekernel.h"
#include "eeregs.h"
#include "libgraph.h"

#define SYNC_TIMEOUT 0x1000000 /* polls before a path is taken to be stuck */

/* VU0's VPU_STAT: VBS1, bit 8, is VU1 running */
#define VPU_STAT_VBS1 (1 << 8)

/* stat = VU0's VPU_STAT */
#define GET_VPU_STAT(stat) __asm__ volatile("cfc2 %0, $vi29" : "=r"(stat))

/* prints the paths' registers */
#define DUMP_PATHS()                                                                                               \
    (scePrintf("\t<D1_CHCR=%08x:", *D1_CHCR), scePrintf("D1_TADR=%08x:", *D1_TADR),                               \
     scePrintf("D1_MADR=%08x:", *D1_MADR), scePrintf("D1_QWC=%08x>\r\n", *D1_QWC),                                \
     scePrintf("\t<D2_CHCR=%08x:", *D2_CHCR), scePrintf("D2_TADR=%08x:", *D2_TADR),                               \
     scePrintf("D2_MADR=%08x:", *D2_MADR), scePrintf("D2_QWC=%08x>\r\n", *D2_QWC),                                \
     scePrintf("\t<VIF1_STAT=%08x:", *VIF1_STAT), scePrintf("GIF_STAT=%08x>\r\n", *GIF_STAT))

/* mode 0: waits for every path to finish, 0, or -1 and a dump of their registers if one does not.
   Else the paths busy: 1 channel 1, 2 channel 2, 4 VIF1, 8 VU1, 0x10 the GIF. */
int sceGsSyncPath(int mode, unsigned short timeout)
{
    unsigned int count = 0;
    unsigned int stat;
    int busy;

    if (mode == 0) {
        while (*D1_CHCR & D_CHCR_STR_M) {
            if (count++ > SYNC_TIMEOUT) {
                scePrintf("sceGsSyncPath: DMA Ch.1 does not terminate\r\n");
                DUMP_PATHS();
                return -1;
            }
        }
        while (*D2_CHCR & D_CHCR_STR_M) {
            if (count++ > SYNC_TIMEOUT) {
                scePrintf("sceGsSyncPath: DMA Ch.2 does not terminate\r\n");
                DUMP_PATHS();
                return -1;
            }
        }
        while (*VIF1_STAT & (VIF1_STAT_FQC_M | VIF1_STAT_VPS_M)) {
            if (count++ > SYNC_TIMEOUT) {
                scePrintf("sceGsSyncPath: VIF1 does not terminate\r\n");
                DUMP_PATHS();
                return -1;
            }
        }
        GET_VPU_STAT(stat);
        while (stat & VPU_STAT_VBS1) {
            if (count++ > SYNC_TIMEOUT) {
                scePrintf("sceGsSyncPath: VU1 does not terminate\r\n");
                DUMP_PATHS();
                return -1;
            }
            GET_VPU_STAT(stat);
        }
        while (*GIF_STAT & GIF_STAT_APATH_M) {
            if (count++ > SYNC_TIMEOUT) {
                scePrintf("sceGsSyncPath: GIF does not terminate\r\n");
                DUMP_PATHS();
                return -1;
            }
        }
        return 0;
    }
    busy = 0;
    if (*D1_CHCR & D_CHCR_STR_M) {
        busy |= 1;
    }
    if (*D2_CHCR & D_CHCR_STR_M) {
        busy |= 2;
    }
    if (*VIF1_STAT & (VIF1_STAT_FQC_M | VIF1_STAT_VPS_M)) {
        busy |= 4;
    }
    GET_VPU_STAT(stat);
    if (stat & VPU_STAT_VBS1) {
        busy |= 8;
    }
    if (*GIF_STAT & GIF_STAT_APATH_M) {
        busy |= 0x10;
    }
    return busy;
}
