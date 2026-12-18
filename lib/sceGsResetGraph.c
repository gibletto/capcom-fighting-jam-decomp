/* libgraph's reset: the GS reset and its video mode set, and the settings it keeps. */
#include "eekernel.h"
#include "eeregs.h"
#include "libgraph.h"

static char __ps2_libinfo__[16] = "PsIIlibgraph2800";

static sceGsGParam gparam = { SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME, 3, 0, 0 };

/* mode 0 resets the GS and sets its video mode, 1 flushes its drawing, 5 sets the video mode again */
void sceGsResetGraph(short mode, short inter, short omode, short ffmode)
{
    sceGsGParam *gp;

    switch (mode) {
    case SCE_GS_INIT_RESET:
        gp = sceGsGetGParam();
        *GS_CSR = GS_CSR_RESET;
        gp->sceGsInterMode = inter;
        gp->sceGsOutMode = omode;
        gp->sceGsVersion = (*GS_CSR >> 16) & 0xFF;
        GsPutIMR(0xFF00);
        gp->sceGsFFMode = ffmode != 0;
        if (gp->sceGsVSCfunc) {
            DisableIntc(INTC_VBLANK_S);
            RemoveIntcHandler(INTC_VBLANK_S, gp->sceGsVSCid);
            gp->sceGsVSCfunc = 0;
            gp->sceGsVSCid = 0;
        }
        SetGsCrt(inter & 1, omode & 0xFF, ffmode & 1);
        break;
    case 1:
        *GS_CSR = GS_CSR_FLUSH;
        break;
    case 5:
        gp = sceGsGetGParam();
        gp->sceGsFFMode = ffmode != 0;
        gp->sceGsInterMode = inter;
        gp->sceGsOutMode = omode;
        gp->sceGsVersion = (*GS_CSR >> 16) & 0xFF;
        SetGsCrt(inter & 1, omode & 0xFF, ffmode & 1);
        break;
    }
}

sceGsGParam *sceGsGetGParam(void)
{
    return &gparam;
}
