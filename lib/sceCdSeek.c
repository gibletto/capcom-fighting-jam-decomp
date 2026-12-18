/* libcdvd's seek: moves the drive's head to a sector, the callback told when it's there. */
#include "eekernel.h"
#include "libcdvd.h"
#include "libcdvd_rpc.h"
#include "sifcmd.h"
#include "stddef.h"

int sceCdSeek(unsigned int lsn)
{
    unsigned int *sdata = _sceCd_ncmdsdata;

    if (sceCdNcmdDiskReady() == SCECdNotReady) {
        return 0;
    }
    if (_sceCd_ncmd_prechk(9) == 0) {
        return 0;
    }
    sdata[0] = lsn;
    sceSifWriteBackDCache(sdata, 4);
    sceCdCbfunc_num = SCECdFuncSeek;
    _sceCd_c_cb_sem = 1;
    if (sceSifCallRpc(&_sceCd_cd_ncmd, 5, SIF_RPCM_NOWAIT, sdata, 4, NULL, 0, _sceCd_cd_callback,
                      &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        _sceCd_c_cb_sem = 0;
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    return 1;
}
