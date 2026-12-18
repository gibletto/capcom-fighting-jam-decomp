/* libgraph's vertical blank callback. */
#include "eekernel.h"
#include "libgraph.h"

/* sets func to be called at each vertical blank's start (0 removes it): the one set before */
int (*sceGsSyncVCallback(int (*func)(int)))(int)
{
    sceGsGParam *gp = sceGsGetGParam();
    int (*old)(int) = gp->sceGsVSCfunc;

    if (func == 0) {
        DisableIntc(INTC_VBLANK_S);
        RemoveIntcHandler(INTC_VBLANK_S, gp->sceGsVSCid);
        gp->sceGsVSCid = 0;
        gp->sceGsVSCfunc = 0;
    } else {
        if (old != 0) {
            DisableIntc(INTC_VBLANK_S);
            RemoveIntcHandler(INTC_VBLANK_S, gp->sceGsVSCid);
        }
        gp->sceGsVSCfunc = func;
        gp->sceGsVSCid = AddIntcHandler(INTC_VBLANK_S, func, -1);
        EnableIntc(INTC_VBLANK_S);
    }
    return old;
}
