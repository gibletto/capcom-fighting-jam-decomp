/* libgraph's wait for the vertical blank. */
#include "eekernel.h"
#include "eeregs.h"
#include "libgraph.h"

/* waits for the next vertical blank: in interlaced mode, the field then shown (0 even, 1 odd); else 1 */
int sceGsSyncV(int mode)
{
    sceGsGParam *gp = sceGsGetGParam();
    long field;

    if (gp->sceGsVSCfunc == 0) {
        VSync();
        if (gp->sceGsInterMode != SCE_GS_INTERLACE) {
            return 1;
        }
        return (*GS_CSR >> 13) & 1;
    }
    field = (VSync2() >> 13) & 1;
    if (gp->sceGsInterMode != SCE_GS_INTERLACE) {
        return 1;
    }
    return field;
}
