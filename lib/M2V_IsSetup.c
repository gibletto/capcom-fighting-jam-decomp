/* CRI M2V's interface: each call goes through the routine M2V_Setup puts in its table, and does nothing until
   then, so a program that never sets M2V up links without its decoder. */
#include "cri_m2v.h"
#include "stddef.h"

Sint32 m2vapi_issetup = 0;
const Char8 *(*m2vapi_GetVersionStr)(void) = NULL;
void (*m2vapi_Init)(Sint32 nobj, void *work, Sint32 wksize) = NULL;
void (*m2vapi_Finish)(void) = NULL;
M2V (*m2vapi_Create)(void) = NULL;
void (*m2vapi_Destroy)(M2V m2v) = NULL;
void (*m2vapi_SetCond)(M2V m2v, Sint32 id, Sint32 val) = NULL;
void (*m2vapi_MbCbFn)(void) = NULL;
void (*m2vapi_SetErrFunc)(M2V m2v, M2V_ERRFN func, void *obj) = NULL;
void (*m2vapi_GetErrInf)(M2V m2v, M2V_ERRINF *errinf) = NULL;
void (*m2vapi_DecodeFrm)(void) = NULL;
void (*m2vapi_SkipFrm)(M2V m2v, SJ sj) = NULL;
void (*m2vapi_SetUsrSj)(M2V m2v, Sint32 level, SJ sj, M2V_UDFN func, void *obj) = NULL;
void (*m2vapi_SetPicUsrBuf)(M2V m2v, Sint8 *buf, Sint32 bsize) = NULL;
void (*m2vapi_GetPicUsr)(M2V m2v, Sint8 **buf, Sint32 *len) = NULL;
void (*m2vapi_DecodePicAtr)(M2V m2v, SJ sj) = NULL;
void (*m2vapi_GetPicAtr)(M2V m2v, M2V_PICATR *picatr) = NULL;
void (*m2vapi_GetBitRate)(M2V m2v, Sint32 *bitrate) = NULL;
void (*m2vapi_GetVbvBufSiz)(M2V m2v, Sint32 *bsize, Sint32 *delay, Sint32 *flag) = NULL;
void (*m2vapi_GetLinkFlg)(M2V m2v, Sint32 *closed_gop, Sint32 *broken_link) = NULL;

Sint32 M2V_IsSetup(void)
{
    return m2vapi_issetup;
}

const Char8 *M2V_GetVersionStr(void)
{
    if (m2vapi_GetVersionStr != NULL) {
        return m2vapi_GetVersionStr();
    }
    return NULL;
}

void M2V_Init(Sint32 nobj, void *work, Sint32 wksize)
{
    if (m2vapi_Init != NULL) {
        m2vapi_Init(nobj, work, wksize);
    }
}

void M2V_Finish(void)
{
    if (m2vapi_Finish != NULL) {
        m2vapi_Finish();
    }
}

M2V M2V_Create(void)
{
    if (m2vapi_Create != NULL) {
        return m2vapi_Create();
    }
    return NULL;
}

void M2V_Destroy(M2V m2v)
{
    if (m2vapi_Destroy != NULL) {
        m2vapi_Destroy(m2v);
    }
}

void M2V_MbCbFn(void)
{
    if (m2vapi_MbCbFn != NULL) {
        m2vapi_MbCbFn();
    }
}

void M2V_SetCond(M2V m2v, Sint32 id, Sint32 val)
{
    if (m2vapi_SetCond != NULL) {
        m2vapi_SetCond(m2v, id, val);
    }
}

void M2V_SetErrFunc(M2V m2v, M2V_ERRFN func, void *obj)
{
    if (m2vapi_SetErrFunc != NULL) {
        m2vapi_SetErrFunc(m2v, func, obj);
    }
}

void M2V_GetErrInf(M2V m2v, M2V_ERRINF *errinf)
{
    if (m2vapi_GetErrInf != NULL) {
        m2vapi_GetErrInf(m2v, errinf);
    }
}

void M2V_DecodeFrm(void)
{
    if (m2vapi_DecodeFrm != NULL) {
        m2vapi_DecodeFrm();
    }
}

void M2V_SkipFrm(M2V m2v, SJ sj)
{
    if (m2vapi_SkipFrm != NULL) {
        m2vapi_SkipFrm(m2v, sj);
    }
}

void M2V_SetUsrSj(M2V m2v, Sint32 level, SJ sj, M2V_UDFN func, void *obj)
{
    if (m2vapi_SetUsrSj != NULL) {
        m2vapi_SetUsrSj(m2v, level, sj, func, obj);
    }
}

void M2V_SetPicUsrBuf(M2V m2v, Sint8 *buf, Sint32 bsize)
{
    if (m2vapi_SetPicUsrBuf != NULL) {
        m2vapi_SetPicUsrBuf(m2v, buf, bsize);
    }
}

void M2V_GetPicUsr(M2V m2v, Sint8 **buf, Sint32 *len)
{
    if (m2vapi_GetPicUsr != NULL) {
        m2vapi_GetPicUsr(m2v, buf, len);
    }
}

void M2V_DecodePicAtr(M2V m2v, SJ sj)
{
    if (m2vapi_DecodePicAtr != NULL) {
        m2vapi_DecodePicAtr(m2v, sj);
    }
}

void M2V_GetPicAtr(M2V m2v, M2V_PICATR *picatr)
{
    if (m2vapi_GetPicAtr != NULL) {
        m2vapi_GetPicAtr(m2v, picatr);
    }
}

void M2V_GetBitRate(M2V m2v, Sint32 *bitrate)
{
    if (m2vapi_GetBitRate != NULL) {
        m2vapi_GetBitRate(m2v, bitrate);
    }
}

void M2V_GetVbvBufSiz(M2V m2v, Sint32 *bsize, Sint32 *delay, Sint32 *flag)
{
    if (m2vapi_GetVbvBufSiz != NULL) {
        m2vapi_GetVbvBufSiz(m2v, bsize, delay, flag);
    }
}

void M2V_GetLinkFlg(M2V m2v, Sint32 *closed_gop, Sint32 *broken_link)
{
    if (m2vapi_GetLinkFlg != NULL) {
        m2vapi_GetLinkFlg(m2v, closed_gop, broken_link);
    }
}
