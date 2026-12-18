/* CRI ADXT: starting the library and putting its servers on SVM's. */
#include "cri_adxf.h"
#include "cri_adxm.h"
#include "cri_adxps2.h"
#include "cri_adxt.h"
#include "cri_dtx.h"
#include "cri_lsc.h"
#include "cri_sj.h"
#include "cri_svm.h"
#include "stddef.h"
#include "string.h"

#define ADXT_DEF_SVRFREQ 60 /* the servers run once a field */
#define ADXT_TSVR_ID 1      /* ADXT_ExecServer's place among the vsync servers */

Char8 *volatile adxt_build = "\nADXT/PS2EE Ver.9.00 Build:Sep 18 2003 10:00:00\n";
Char8 adxt_obj_mark[16] = "MARK:adxt_obj"; /* finds adxt_obj in a memory dump */
Sint32 adxt_init_cnt = 0;
Sint32 adxt_svr_id = 0;
Sint32 adxt_svr_main_id = 0;
Sint32 adxt_vsync_svr_flag = 1;
Sint32 adxt_svr_fs_id = 0;
volatile Sint32 adxt_vsync_cnt = 0; /* volatile here only: the other files read it as a plain Sint32 */
ADXT_OBJ adxt_obj[ADXT_MAX_OBJ] = {0};

/* 1: ADXT_Init gives the servers to SVM's threads, 0: the game calls ADXT_VsyncProc each field */
void ADXT_ConfigVsyncSvr(Sint32 flag)
{
    adxt_vsync_svr_flag = flag;
}

void adxini_rnaerr_cbfn(void *obj, Char8 *msg)
{
    ADXERR_CallErrFunc1(msg);
}

void adxini_lscerr_cbfn(void *obj, Char8 *msg)
{
    ADXERR_CallErrFunc1(msg);
}

void ADXT_VsyncProc(void)
{
    adxt_vsync_cnt++;
    ADXT_ExecServer();
}

Sint32 adxt_exec_main_thrd(void *obj)
{
    LSC_ExecServer();
    return 0;
}

Sint32 adxt_exec_tsvr(void *obj);
Sint32 adxt_exec_fssvr(void *obj);

/* without SVM's threads all three run from the main server */
Sint32 adxt_exec_main_nothrd(void *obj)
{
    adxt_exec_tsvr(NULL);
    adxt_exec_fssvr(NULL);
    adxt_exec_main_thrd(NULL);
    return 0;
}

Sint32 adxt_exec_tsvr(void *obj)
{
    ADXT_ExecServer();
    return 0;
}

Sint32 adxt_exec_fssvr(void *obj)
{
    ADXT_ExecFsSvr();
    return 0;
}

void ADXT_Init(void)
{
    adxt_build; /* keeps the version in the program */
    if (adxt_init_cnt == 0) {
        ADXCRS_Init();
        ADXCRS_Lock();
        SJUNI_Init();
        SJRBF_Init();
        SJMEM_Init();
        ADXERR_Init();
        ADXSTM_Init();
        ADXSJD_Init();
        ADXF_Init();
        ADXRNA_Init();
        LSC_Init();
        SVM_Init();
        ADXRNA_EntryErrFunc(adxini_rnaerr_cbfn, NULL);
        LSC_EntryErrFunc(adxini_lscerr_cbfn, NULL);
        memset(adxt_obj, 0, sizeof(adxt_obj));
        if (ADXM_IsSetupThrd() == 1 && adxt_vsync_svr_flag == 1) {
            SVM_SetCbSvrId(SVM_SVTYPE_VSYNC, ADXT_TSVR_ID, adxt_exec_tsvr, NULL);
            adxt_svr_fs_id = SVM_SetCbSvr(SVM_SVTYPE_FS, adxt_exec_fssvr, NULL);
            adxt_svr_main_id = SVM_SetCbSvr(SVM_SVTYPE_MAIN, adxt_exec_main_thrd, NULL);
        } else {
            adxt_svr_main_id = SVM_SetCbSvr(SVM_SVTYPE_MAIN, adxt_exec_main_nothrd, NULL);
        }
        adxt_vsync_cnt = 0;
        ADXT_SetDefSvrFreq(ADXT_DEF_SVRFREQ);
        ADXCRS_Unlock();
    }
    adxt_init_cnt++;
}

/* starts the library again however many times it was started */
void ADXT_ResetLibrary(void)
{
    adxt_init_cnt = 0;
    ADXT_Init();
}

void ADXT_Finish(void)
{
    if (--adxt_init_cnt != 0) {
        return;
    }
    dtx_send_sw = 0;
    ADXRNA_Finish();
    ADXF_Finish();
    ADXSTM_Finish();
    LSC_Finish();
    ADXCRS_Lock();
    SVM_DelCbSvr(SVM_SVTYPE_VSYNC, ADXT_TSVR_ID);
    SVM_DelCbSvr(SVM_SVTYPE_FS, adxt_svr_fs_id);
    SVM_DelCbSvr(SVM_SVTYPE_MAIN, adxt_svr_main_id);
    SVM_Finish();
    ADXSJD_Finish();
    ADXERR_Finish();
    SJMEM_Finish();
    SJRBF_Finish();
    SJUNI_Finish();
    ADXCRS_Unlock();
    dtx_send_sw = 1;
}
