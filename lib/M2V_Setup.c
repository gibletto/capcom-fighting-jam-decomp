/* CRI M2V's setup and handles: M2V_Setup fills the interface's table, M2V_Init lays the handles out in the work
   area the program gives, and each handle takes the library's conditions when it is made. */
#include "cri_m2v.h"
#include "cri_mpv.h"
#include "stddef.h"
#include "string.h"

/* a library built for the other byte order stops here for good, in a call to address -1 */
#define M2VLIB_CHK_ENDIAN()                                 \
    do {                                                    \
        static const Sint32 test_wrok = 0x01020304;         \
                                                            \
        if (*(Uint8 *)&test_wrok != 4) {                    \
            while (1) {                                     \
                ((void (*)(void))-1)();                     \
            }                                               \
        }                                                   \
    } while (0)

/* the library's conditions, and its handles in the work area */
typedef struct {
    Sint32 cond[M2V_COND_NUM];
    Sint32 nobj;
    M2V obj;
} M2VLIB_WORK;

const Char8 M2VLIB_version_str[] = "\nCRI M2V/PS2EE Ver.1.868 Build:Sep 18 2003 14:04:59\n\0Append: GCC2096 SCE2810\n";
static const Sint32 m2vlib_cond_dfl[M2V_COND_NUM + 1] = {
    0, 1, 1, 0, 0, 0, 2, 0x7FFFFFFF, (Sint32)MPV_MbCbFn, 0, 0, 0, 0, 0, 0, 0, 0x5A5A5A5A,
};
const Sint32 m2vlib_siz_m2vwork = sizeof(M2VLIB_WORK);
const Sint32 m2vlib_siz_m2vobj = offsetof(M2V_OBJ, hdr) + sizeof(M2V_HDR); /* up to the header's end */

static const Char8 *volatile cri_verstr_ptr;
static M2VLIB_WORK m2vlib_libwork;
static M2V m2vlib_m2vobj; /* the handle last checked */

static void m2vlib_InitObjTbl(void);
static void m2vlib_InitWork(Sint32 nobj, void *work, Sint32 wksize);
static void m2vlib_InitPicAtr(M2V_PICATR *picatr);
static M2V m2vlib_SearchFreeHn(void);
static M2V m2vlib_InitHn(M2V m2v);
static void m2vlib_SetCondAll(Sint32 id, Sint32 val);

void M2V_Setup(void)
{
    m2vapi_GetVersionStr = m2v_GetVersionStr;
    m2vapi_Init = m2v_Init;
    m2vapi_Finish = m2v_Finish;
    m2vapi_Create = m2v_Create;
    m2vapi_Destroy = m2v_Destroy;
    m2vapi_SetCond = m2v_SetCond;
    m2vapi_MbCbFn = m2v_MbCbFn;
    m2vapi_SetErrFunc = m2v_SetErrFunc;
    m2vapi_GetErrInf = m2v_GetErrInf;
    m2vapi_DecodeFrm = m2v_DecodeFrm;
    m2vapi_SkipFrm = m2v_SkipFrm;
    m2vapi_SetUsrSj = m2v_SetUsrSj;
    m2vapi_SetPicUsrBuf = m2v_SetPicUsrBuf;
    m2vapi_GetPicUsr = m2v_GetPicUsr;
    m2vapi_DecodePicAtr = m2v_DecodePicAtr;
    m2vapi_GetPicAtr = m2v_GetPicAtr;
    m2vapi_GetBitRate = m2v_GetBitRate;
    m2vapi_GetVbvBufSiz = m2v_GetVbvBufSiz;
    m2vapi_GetLinkFlg = m2v_GetLinkFlg;
    m2vapi_issetup = 1;
}

const Char8 *m2v_GetVersionStr(void)
{
    return M2VLIB_version_str;
}

void m2v_Init(Sint32 nobj, void *work, Sint32 wksize)
{
    M2VLIB_CHK_ENDIAN();
    cri_verstr_ptr = M2VLIB_version_str;
    M2VERR_Init();
    M2VHDEC_Init();
    m2vlib_InitWork(nobj, work, wksize);
    m2vlib_InitObjTbl();
}

static void m2vlib_InitObjTbl(void)
{
    Sint32 nobj;
    M2V m2v;
    Sint32 i;

    nobj = m2vlib_libwork.nobj;
    m2v = m2vlib_libwork.obj;
    for (i = 0; i < nobj; i++, m2v++) {
        m2v->stat = M2V_STAT_FREE;
    }
}

static void m2vlib_InitWork(Sint32 nobj, void *work, Sint32 wksize)
{
    while (wksize < nobj * M2V_WKSIZ_OBJ + M2V_WKSIZ_ALIGN) {
        nobj--;
    }
    work = (void *)(((Uint32)work + M2V_WKSIZ_ALIGN - 1) & ~(M2V_WKSIZ_ALIGN - 1));
    memset(work, 0, nobj * M2V_WKSIZ_OBJ);
    m2vlib_libwork.nobj = nobj;
    m2vlib_libwork.obj = work;
}

static void m2vlib_InitPicAtr(M2V_PICATR *picatr)
{
    picatr->width = 0;
    picatr->height = 0;
    picatr->mb_width = 0;
    picatr->mb_height = 0;
    picatr->frame_rate_code = 0;
    picatr->temporal_reference = 0;
    picatr->picture_coding_type = 0;
    picatr->drop_frame_flag = 0;
    picatr->time_code_hours = 0;
    picatr->time_code_minutes = 0;
    picatr->time_code_seconds = 0;
    picatr->time_code_pictures = 0;
    picatr->gop_count = 0;
    picatr->seq_count = 0;
    picatr->picture_structure = 3;
    picatr->chroma_format = 1;
    picatr->progressive_frame = 1;
    picatr->top_field_first = 0;
    picatr->repeat_first_field = 0;
    picatr->unused1 = 0;
    picatr->unused2 = 1;
    picatr->progressive_sequence = 0;
    picatr->field_count = 0;
}

void m2v_Finish(void)
{
}

M2V m2v_Create(void)
{
    M2V m2v;

    m2v = m2vlib_SearchFreeHn();
    if (m2v == NULL) {
        return NULL;
    }
    return m2vlib_InitHn(m2v);
}

static M2V m2vlib_SearchFreeHn(void)
{
    Sint32 nobj;
    M2V m2v;
    Sint32 i;

    nobj = m2vlib_libwork.nobj;
    m2v = m2vlib_libwork.obj;
    for (i = 0; i < nobj; i++, m2v++) {
        if (m2v->stat == M2V_STAT_FREE) {
            return m2v;
        }
    }
    return NULL;
}

static M2V m2vlib_InitHn(M2V m2v)
{
    memcpy(m2v->cond, m2vlib_libwork.cond, sizeof(m2v->cond));
    M2VHDEC_InitHn(m2v);
    m2vlib_InitPicAtr(&m2v->picatr);
    m2v->stat = M2V_STAT_USED;
    return m2v;
}

void m2v_Destroy(M2V m2v)
{
    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_DESTROY);
        return;
    }
    m2v->stat = M2V_STAT_FREE;
}

void m2v_MbCbFn(void)
{
}

void m2v_SetCond(M2V m2v, Sint32 id, Sint32 val)
{
    Sint32 *cond;

    if (id == M2V_COND_MBCBFN && val == 0) {
        val = (Sint32)M2V_MbCbFn;
    }
    if (m2v == NULL) {
        m2vlib_SetCondAll(id, val);
        cond = m2vlib_libwork.cond;
    } else {
        if (M2VLIB_CheckHn(m2v) != 0) {
            M2VERR_SetCode(NULL, M2V_ERR_SETCOND);
            return;
        }
        cond = m2v->cond;
    }
    cond[id] = val;
}

static void m2vlib_SetCondAll(Sint32 id, Sint32 val)
{
    Sint32 nobj;
    M2V m2v;
    Sint32 i;

    nobj = m2vlib_libwork.nobj;
    m2v = m2vlib_libwork.obj;
    for (i = 0; i < nobj; i++, m2v++) {
        if (m2v->stat == M2V_STAT_USED) {
            m2v->cond[id] = val;
        }
    }
}

Sint32 M2VLIB_CheckHn(M2V m2v)
{
    m2vlib_m2vobj = m2v;
    if (m2v == NULL) {
        return -1;
    }
    if (m2v->stat != M2V_STAT_USED) {
        return -1;
    }
    return 0;
}
