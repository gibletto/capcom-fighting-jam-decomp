/* libcdvd's last error: the drive's code for the command that failed. */
#include "eekernel.h"
#include "libcdvd.h"
#include "libcdvd_rpc.h"
#include "stddef.h"

int sceCdGetError(void)
{
    int ret;

    if (_sceCd_scmd_prechk(3) == 0) {
        return SCECdErFAIL;
    }
    if (sceSifCallRpc(&_sceCd_cd_scmd, 4, 0, NULL, 0, _sceCd_scmdrdata, 4, NULL, NULL) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return SCECdErFAIL;
    }
    ret = *(int *)UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}
