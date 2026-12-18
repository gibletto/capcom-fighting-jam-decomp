/* CRI MPS's getters: copies of the headers a handle last read. */
#include "cri_mps.h"
#include "stddef.h"

void MPSGET_Init(void)
{
}

void MPSGET_Finish(void)
{
}

Sint32 MPS_GetPackHd(MPS mps, MPS_PACKHD *pack)
{
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, MPS_ERR_GETPACKHD);
    }
    *pack = mps->pack;
    return 0;
}

Sint32 MPS_GetSysHd(MPS mps, MPS_SYSHD *sys, Sint32 by)
{
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, MPS_ERR_GETSYSHD);
    }
    *sys = mps->sys_by[by];
    return 0;
}

Sint32 MPS_GetLastSysHd(MPS mps, MPS_SYSHD *sys)
{
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, MPS_ERR_GETSYSHD);
    }
    *sys = mps->sys;
    return 0;
}

Sint32 MPS_GetPketHd(MPS mps, MPS_PKETHD *pket)
{
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, MPS_ERR_GETPKETHD);
    }
    *pket = mps->pket;
    return 0;
}
