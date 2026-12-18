/* libcdvd's media mode: tells the drive whether a CD or a DVD is in. */
#include "eekernel.h"
#include "libcdvd.h"
#include "libcdvd_rpc.h"
#include "sifcmd.h"
#include "stddef.h"

static int rpc_mmode = 0x22;
static int outcnt_mmode = 4;
static int incnt_mmode = 4;

int sceCdMmode(int media)
{
    unsigned int *sdata = _sceCd_scmdsdata;
    int ret;

    if (_sceCd_scmd_prechk(0x22) == 0) {
        return 0;
    }
    sdata[0] = media;
    sceSifWriteBackDCache(sdata, 4);
    if (sceSifCallRpc(&_sceCd_cd_scmd, rpc_mmode, 0, sdata, outcnt_mmode, _sceCd_scmdrdata, incnt_mmode, NULL,
                      NULL) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    ret = *(int *)UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}
