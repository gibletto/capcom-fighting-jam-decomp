/* The foundation library's ADX setup: the file systems and cache, the threads, the voices and the IOP module. */
#include "cri_adxps2.h"
#include "fladx.h"
#include "flps2etc.h"
#include "sifdev.h"
#include "stdio.h"
#include "string.h"

ADXPS2_SPRM_DVD dv_sprm;
ADXPS2_FCPRM dv_fcprm;

/* Sets up ADX's voices and loads its IOP module, retrying until it loads. */
void flAdxModuleInit(void)
{
    ADXPS2_SetupVoice(2, 2);
    while (sceSifLoadModule("cdrom0:\\MODULES\\CRI_ADXI.IRX;1", 40, "thpri=40\0spucore=0\0sdinit=0") < 0) {
    }
}

/* Sets up the host and CD/DVD file systems with root as the root directory, the file cache and the threads. */
void flAdxInitialize(char *root)
{
    printf("Setup HOST file system.\n");
    ADXPS2_SetupHostFs(0);
    printf("Setup CD/DVD file system.\n");
    memset(&dv_sprm, 0, sizeof(dv_sprm));
    dv_sprm.rtdir = root;
    ADXPS2_SetupDvdFs(&dv_sprm);
    printf("Setup CD/DVD cache system.\n");
    memset(&dv_fcprm, 0, sizeof(dv_fcprm));
    dv_fcprm.flist = "0flist.dir";
    dv_fcprm.maxflen = 32;
    dv_fcprm.fcsize = (dv_fcprm.maxflen + 1) * 40 + 320;
    dv_fcprm.fcbuf = flAllocMemory(dv_fcprm.fcsize);
    ADXPS2_LoadFcacheDvd(&dv_fcprm);
    ADXPS2_SetupThrd(0);
}

/* Runs ADX's vsync work. */
void flAdxControll(int mode)
{
    ADXPS2_ExecVint(mode);
}
