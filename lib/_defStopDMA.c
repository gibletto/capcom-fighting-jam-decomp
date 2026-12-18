/* SCE's libmpeg: the callbacks a decoder starts with for stopping and restarting the IPU's DMA. */
#include "libipu.h"
#include "libmpeg.h"
#include "mpegsys.h"

int _defStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    MpegSys *sys = mp->sys;

    sceIpuStopDMA(&sys->dmaEnv);
    return 1;
}

int _defRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    MpegSys *sys = mp->sys;

    sceIpuRestartDMA(&sys->dmaEnv);
    return 1;
}
