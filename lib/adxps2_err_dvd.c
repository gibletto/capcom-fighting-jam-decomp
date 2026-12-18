/* CRI ADX's PS2 setup of the CD/DVD file system and its file cache. */
#include "cri_adxps2.h"
#include "cri_cvfs.h"
#include "cri_dvci.h"
#include "stddef.h"
#include "string.h"

volatile Char8 adxps2_rt_ver0[12] = "\nADXRT  Ver.";
volatile Uint8 adxps2_rt_ver1 = '2';
volatile Uint8 adxps2_rt_ver2 = '8';
volatile Uint8 adxps2_rt_ver3 = '1';
volatile Uint8 adxps2_rt_ver4 = '0';
volatile Char8 adxps2_rt_ver5[] = " Build:Sep 18 2003 10:00:02\n";

void adxps2_err_dvd(void *obj, Char8 *msg, void *arg)
{
    ADXERR_CallErrFunc1(msg);
}

void ADXPS2_SetupDvdFs(ADXPS2_SPRM_DVD *sprm)
{
    /* reads the version, so that it is linked */
    adxps2_rt_ver0;
    adxps2_rt_ver1;
    adxps2_rt_ver2;
    adxps2_rt_ver3;
    adxps2_rt_ver4;
    adxps2_rt_ver5;
    cvFsEntryErrFunc(adxps2_err_dvd, NULL);
    cvFsAddDev("CDV", dvCiGetInterface, NULL);
    cvFsSetDefDev("CDV");
    if (sprm != NULL) {
        dvCiSetRdMode(sprm->nrtry, sprm->speed, sprm->dtype, sprm->rdmode);
        dvCiSetRootDir(sprm->rtdir);
    } else {
        dvCiSetRdMode(0, 0, 0, 0);
        dvCiSetRootDir(NULL);
    }
}

Sint32 ADXPS2_LoadFcacheDvd(ADXPS2_FCPRM *fcprm)
{
    Sint32 ret = 0;

    if (fcprm != NULL) {
        ret = dvCiLoadFcache(fcprm->flist, fcprm->fcbuf, fcprm->fcsize, fcprm->maxflen);
    } else {
        dvCiLoadFcache(NULL, NULL, 0, 0);
    }
    return ret;
}

Sint32 ADXPS2_SetFcacheDvd(ADXPS2_FCPRM *fcprm, Char8 *text, Sint32 tsize)
{
    Sint32 ret = 0;

    if (fcprm != NULL) {
        ret = dvCiSetFcache(text, tsize, fcprm->fcbuf, fcprm->fcsize, fcprm->maxflen);
    } else {
        dvCiLoadFcache(NULL, NULL, 0, 0);
    }
    return ret;
}

void ADXPS2_SetRdModeDvd(ADXPS2_SPRM_DVD *sprm)
{
    if (sprm != NULL) {
        dvCiSetRdMode(sprm->nrtry, sprm->speed, sprm->dtype, sprm->rdmode);
        dvCiSetRootDir(sprm->rtdir);
    } else {
        dvCiSetRdMode(0, 0, 0, 0);
        dvCiSetRootDir(NULL);
    }
}

Sint32 ADXPS2_IsExistFcacheDvd(Char8 *fname)
{
    return dvCiIsExistFcache(fname);
}

void ADXPS2_SetDvdLayer(Sint32 layer)
{
    dvCiSetDvdLayer(layer);
}

Sint32 ADXPS2_GetDvdLayer(void)
{
    return dvCiGetDvdLayer();
}

void ADXPS2_SetDvdSeekPos(Sint32 pos)
{
    dvCiSetSeekPos(pos);
}
