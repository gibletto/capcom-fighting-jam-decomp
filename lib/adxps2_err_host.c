/* CRI ADX's PS2 setup of the host file system and its file cache. */
#include "cri_adxps2.h"
#include "cri_cvfs.h"
#include "stddef.h"
#include "cri_htci.h"

void adxps2_err_host(void *obj, Char8 *msg, void *arg)
{
    ADXERR_CallErrFunc1(msg);
}

void ADXPS2_SetupHostFs(ADXPS2_SPRM_HOST *sprm)
{
    cvFsEntryErrFunc(adxps2_err_host, NULL);
    cvFsAddDev("HST", htCiGetInterface, NULL);
    cvFsSetDefDev("HST");
    if (sprm != NULL) {
        htCiSetOpenMode(sprm->opmode);
        htCiSetRootDir(sprm->rtdir);
        if (sprm->fs64 == 0) {
            htCiSetFileSystem64(0);
        } else {
            htCiSetFileSystem64(1);
        }
        if (sprm->lockhost == 0) {
            htCiSetLockHost(0);
        } else {
            htCiSetLockHost(1);
        }
    } else {
        htCiSetOpenMode(0);
        htCiSetRootDir(NULL);
        htCiSetFileSystem64(0);
        htCiSetLockHost(0);
    }
}

Sint32 ADXPS2_LoadFcacheHost(ADXPS2_FCPRM *fcprm)
{
    Sint32 ret;

    if (fcprm != NULL) {
        ret = htCiLoadFcache(fcprm->flist, fcprm->fcbuf, fcprm->fcsize, fcprm->maxflen);
    } else {
        ret = htCiLoadFcache(NULL, NULL, 0, 0);
    }
    return ret;
}

Sint32 ADXPS2_IsExistFcacheHost(Char8 *fname)
{
    return htCiIsExistFcache(fname);
}

void ADXPS2_SetRdModeHost(ADXPS2_SPRM_HOST *sprm)
{
    if (sprm != NULL) {
        htCiSetOpenMode(sprm->opmode);
        htCiSetRootDir(sprm->rtdir);
    } else {
        htCiSetOpenMode(0);
        htCiSetRootDir(NULL);
    }
}
