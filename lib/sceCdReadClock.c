/* libcdvd's clock read: the console's date and time, from the drive's controller. */
#include "eekernel.h"
#include "libcdvd.h"
#include "libcdvd_rpc.h"
#include "stddef.h"

int sceCdReadClock(sceCdCLOCK *rtc)
{
    int ret;

    if (_sceCd_scmd_prechk(0xF) == 0) {
        return 0;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("Libcdvd call Clock read 1\n");
    }
    if (sceSifCallRpc(&_sceCd_cd_scmd, 1, 0, NULL, 0, _sceCd_scmdrdata, 0x10, NULL, NULL) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    *rtc = *(sceCdCLOCK *)UNCACHED(&_sceCd_scmdrdata[1]);
    if (SCE_CD_debug > 0) {
        scePrintf("Libcdvd call Clock read 2\n");
    }
    ret = *(int *)UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}
