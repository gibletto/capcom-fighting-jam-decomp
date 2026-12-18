/* CRI LSC's start-up. The PS2's loaders run from LSC_ExecServer, so there is no server interrupt to set up. */
#include "cri_lsc.h"
#include "stddef.h"
#include "string.h"

Char8 *volatile lsc_build = "\nLSC/PS2EE Ver.2.14 Build:Sep 18 2003 10:00:13\n";
Char8 lsc_obj_mark[16] = "MARK:lsc_obj";
Sint32 lsc_init_cnt = 0;
LSC_OBJ lsc_obj[LSC_MAX_OBJ] = { { 0 } };

void lsc_EntrySvrInt(void)
{
}

void lsc_DeleteSvrInt(void)
{
}

void LSC_Init(void)
{
    LSC_CRS crs;

    lsc_build;
    LSC_LockCrs(&crs);
    if (lsc_init_cnt == 0) {
        memset(lsc_obj, 0, sizeof(lsc_obj));
        lsc_EntrySvrInt();
        LSC_EntryErrFunc(NULL, NULL);
    }
    lsc_init_cnt++;
    LSC_UnlockCrs(&crs);
}

void LSC_Finish(void)
{
    Sint32 i;

    if (--lsc_init_cnt == 0) {
        for (i = 0; i < LSC_MAX_OBJ; i++) {
            if (lsc_obj[i].used == 1) {
                LSC_Destroy(&lsc_obj[i]);
            }
        }
        memset(lsc_obj, 0, sizeof(lsc_obj));
        lsc_DeleteSvrInt();
        LSC_EntryErrFunc(NULL, NULL);
    }
}
