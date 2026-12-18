/* libgraph's path reset: VIF1, VU1 and the GIF reset, then VIF1's registers cleared. */
#include "eeregs.h"
#include "libgraph.h"

void sceGsResetPath(void)
{
    /* STCYCL 4,4; STMASK 0; STMOD 0; MSKPATH3 off; BASE 0; OFFSET 0; ITOP 0 */
    static unsigned int init_vif_regs[8] __attribute__((aligned(16))) = {
        0x01000404, 0x20000000, 0x00000000, 0x05000000, 0x06000000, 0x03000000, 0x02000000, 0x04000000,
    };
    register int fbrst __asm__("$4") = 0;

    *VIF1_FBRST = VIF_FBRST_RST;
    *VIF1_ERR = VIF_ERR_ME0;
    /* VU1's reset: RS1 in VU0's FBRST */
    __asm__ volatile(
        "sync.l\n"
        "cfc2 %0, $vi28\n"
        "ori %0, %0, 0x200\n"
        "ctc2 %0, $vi28\n"
        "sync.p\n"
        : "+r"(fbrst));
    *VIF1_FIFO = *(long128 *)&init_vif_regs[0];
    *VIF1_FIFO = *(long128 *)&init_vif_regs[4];
    *GIF_CTRL = GIF_CTRL_RST;
}
