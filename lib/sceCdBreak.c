/* libcdvd's break: stops the N command under way, the callback told so. */
#include "eekernel.h"
#include "libcdvd.h"
#include "libcdvd_rpc.h"
#include "stddef.h"

int sceCdBreak(void)
{
    int ret;

    if (_sceCd_scmd_prechk(0x1E) == 0) {
        return 0;
    }
    sceCdCbfunc_num = SCECdFuncBreak;
    if (sceSifCallRpc(&_sceCd_cd_scmd, 0x16, 0, NULL, 0, _sceCd_scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(_sceCd_scmd_semid);
        sceCdCbfunc_num = 0;
        return 0;
    }
    sceCdCbfunc_num = 0;
    ret = *(int *)UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}
