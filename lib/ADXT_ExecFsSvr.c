/* CRI ADXT: the file system server, run by ADXT_Init's callbacks or the game's main loop. */
#include "cri_adxf.h"
#include "cri_adxt.h"
#include "cri_cvfs.h"
#include "cri_srd.h"

volatile Sint32 adxt_fssvr_enter_cnt = 0;

void ADXT_ExecFsSvr(void)
{
    ADXCRS_Lock();
    if (adxt_fssvr_enter_cnt != 0) {
        ADXCRS_Unlock();
        return;
    }
    adxt_fssvr_enter_cnt = 1;
    ADXCRS_Unlock();
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 2;
    cvFsExecServer();
    adxt_fssvr_enter_cnt = 3;
    SRD_ExecServer();
    adxt_fssvr_enter_cnt = 4;
    cvFsExecServer();
    adxt_fssvr_enter_cnt = 5;
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 6;
    ADXF_ExecServer();
    adxt_fssvr_enter_cnt = 0;
}

void ADXT_ExecFsServer(void)
{
    ADXT_ExecFsSvr();
}

Sint32 ADXT_IsActiveFsSvr(void)
{
    return adxt_fssvr_enter_cnt != 0;
}
