/* CRI MWSTM: a player's file stream, read through ADXSTM */
#include "cri_mwsfd.h"
#include "stddef.h"

Sint32 MWSTM_Init(void)
{
    return 0;
}

Sint32 MWSTM_InitStatic(void)
{
    return 0;
}

Sint32 MWSTM_Finish(void)
{
    return 0;
}

Sint32 MWSTM_FinishStatic(void)
{
    return 0;
}

Sint32 MWSTM_SetRdSct(ADXSTM stm, Sint32 nsct)
{
    if (stm == NULL) {
        return 0;
    }
    ADXSTM_SetReqRdSize(stm, nsct);
    return 0;
}

Sint32 MWSTM_SetTrSct(ADXSTM stm, Sint32 nsct)
{
    return 0;
}

Sint32 MWSTM_SeekSct(ADXSTM stm, Sint32 sct, Sint32 whence)
{
    if (whence == MWSTM_SEEK_SET) {
        ADXSTM_Seek(stm, sct);
    } else if (whence == MWSTM_SEEK_CUR) {
        ADXSTM_Seek(stm, ADXSTM_Tell(stm) + sct);
    } else if (whence == MWSTM_SEEK_END) {
        ADXSTM_Seek(stm, (ADXSTM_GetFileLen(stm) + ADXT_SCT_LEN - 1) / ADXT_SCT_LEN + sct);
    }
    return 0;
}

Sint32 MWSTM_Start(ADXSTM stm)
{
    ADXSTM_Start(stm);
    return 0;
}

Sint32 MWSTM_IsFsStatErr(ADXSTM stm)
{
    return ADXSTM_GetStat(stm) == ADXSTM_STAT_ERROR;
}

void MWSTM_ExecServer(void)
{
}

void MWSTM_SetFlowLimit(ADXSTM stm, Sint32 min, Sint32 max)
{
    if (stm != NULL) {
        ADXSTM_SetBufSize(stm, min, max);
    }
}

Sint32 MWSTM_GetFlowLimit(ADXSTM stm, Sint32 *min, Sint32 *max)
{
    return ADXSTM_GetBufSize(stm, min, max);
}

void MWSTM_GetFsizeByte(ADXSTM stm, Sint32 *nbyte)
{
    *nbyte = ADXSTM_GetFileLen(stm);
}

Sint32 MWSTM_GetReadFlg(ADXSTM stm)
{
    return ADXSTM_GetReadFlg(stm);
}

ADXSTM MWSTM_Create(SJ sj)
{
    return ADXSTM_Create(sj, 0);
}

void MWSTM_Destroy(ADXSTM stm)
{
    ADXSTM_Destroy(stm);
}

void MWSTM_SetFname(ADXSTM stm, Char8 *fname)
{
    ADXSTM_ReleaseFileNw(stm);
    ADXSTM_BindFileNw(stm, fname, NULL, 0, ADXSTM_NSCT_ALL);
    ADXSTM_SetEos(stm, ADXSTM_NSCT_ALL);
}

void MWSTM_SetFileRange(ADXSTM stm, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct)
{
    ADXSTM_ReleaseFileNw(stm);
    ADXSTM_BindFileNw(stm, fname, dir, ofst, nsct);
    ADXSTM_SetEos(stm, nsct);
}

Sint32 MWSTM_ReqStart(ADXSTM stm)
{
    return ADXSTM_Start(stm);
}

void MWSTM_ReqStop(ADXSTM stm)
{
    ADXSTM_StopNw(stm);
    ADXSTM_ReleaseFileNw(stm);
}

void MWSTM_Stop(ADXSTM stm)
{
    ADXSTM_Stop(stm);
    ADXSTM_ReleaseFile(stm);
}

Sint32 MWSTM_GetStat(ADXSTM stm)
{
    return ADXSTM_GetStat(stm);
}
