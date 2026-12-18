/* CRI LSC's critical section: SJ's. */
#include "cri_lsc.h"

void LSC_LockCrs(LSC_CRS *crs)
{
    LSC_LOCK();
}

void LSC_UnlockCrs(LSC_CRS *crs)
{
    SJCRS_Unlock();
}
