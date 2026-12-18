/* CRI MWSFD: Sofdec's middleware layer. A player handle (the game's MWPLY) runs one SFD handle, fed from a file
   stream (MWSTM, or the stream loader LSC for queued files), memory or a joint, and gives out frames converted
   by SFX. */
#ifndef CRI_MWSFD_H
#define CRI_MWSFD_H

#include "cri_xpt.h"
#include "cri_adxt.h"
#include "cri_sj.h"
#include "cri_lsc.h"
#include "cri_svm.h"
#include "cri_sfd.h"
#include "cri_sfx.h"
#include "mwsfd.h"

#define MWSFD_HN_NUM 8 /* the player handles */
#define MWSFD_MEM_NUM 32 /* the blocks a handle can allocate */

/* a buffer for the pictures' user data, cut into units of size bytes */
typedef struct {
    Sint8 *buf;
    Sint32 bsize;
    Sint32 size;
} MWSFD_PICUSRBUF;

/* where a frame's chroma samples sit */
typedef enum {
    MWSFD_CHROMAPOS_0 = 0,
    MWSFD_CHROMAPOS_1 = 1,
} MwsfdChromaPos;

/* the luminance key's switch (mwPlyFxSetLumiPrm) */
typedef enum {
    MWSFD_LUMISW_OFF = 0,
    MWSFD_LUMISW_ON = 1,
} MwsfdLumiSw;

/* the picture attributes of the last frame given out, SFD_FRMINF's */
typedef struct {
    M2V_PS picture_structure;
    M2V_CF chroma_format;
    Sint32 progressive_frame;
    Sint32 top_field_first;
    Sint32 repeat_first_field;
    M2V_UNUSED chromapos[2]; /* SFD_FRMINF's unused2 */
    Sint32 unused;
} MWSFD_FRMDETAIL;

/* a buffer of the additional information's tags */
typedef struct {
    Sint8 *buf;
    Sint32 bsize;
} MWSFD_AINFBUF;

/* the additional information's tags last read from its joint */
typedef struct {
    Sint32 set; /* read for this file */
    Sint8 *buf; /* NULL if there were none */
    Sint32 len;
    Sint32 unused;
} MWSFD_AINF;

/* the colour adjustment a stream's Sofdec header asks for */
typedef struct {
    volatile Sint32 chk; /* the header has been checked */
    Sint32 on;
} MWSFD_COLADJ;

/* a handle's memory: its work area, allocated from in order, or the user's allocator */
typedef struct {
    Char8 *work; /* MwsfdCrePrm's: NULL to use the user's allocator */
    Sint32 wksize;
    Char8 *ptr;  /* the next free byte */
    Sint32 used;
} MWSFD_MEMMNG;

/* the seamless player's states */
#define MWSST_STAT_PLAYING 2

/* the seamless player's link: a handle plays the files LSC queues */
typedef struct {
    Sint32 used;
    Sint8 *buf; /* its work area: the core's work, then the joint's ring */
    Sint32 bsize;
    SJ sj; /* the joint the core reads */
    Sint32 ch; /* the audio stream SFD sends to sj */
    void *core; /* the decoder's handle */
    Sint32 unused[2];
    Sint32 stat;
} MWSST_OBJ;

/* the decoder MWSST_SetIfTbl attaches (Dolby Digital): each call may be missing */
typedef struct {
    void (*Init)(void);
    void (*Finish)(void);
    Sint32 (*CalcWorkSize)(Sint32 *wksize, Sint32 *bsize, Sint32 *xsize);
    void *(*CreateCoreHn)(Sint8 *work, Sint32 wksize);
    void (*DestroyCoreHn)(void *core);
    void (*StartSj)(void *core, SJ sj);
    void (*Stop)(void *core);
    Sint32 (*GetStat)(void *core);
    void (*GetTime)(void *core, Sint32 *time, Sint32 *tunit);
    void (*Pause)(void *core, Sint32 sw);
    void (*SetOutVol)(void *core, Sint32 vol);
    Sint32 (*GetOutVol)(void *core);
} MWSST_IF;

/* the decoder's table, and the players that use it */
typedef struct {
    MWSST_IF *iftbl;
    Sint32 init_cnt;
} MWSST_MNG;

/* a player handle, the game's MWPLY */
struct _mwply_obj {
    MwsfdIf *vtbl;
    volatile Sint32 used;
    Sint32 stat; /* MWSFD_STAT_ */
    MwsfdCrePrm cprm;
    Sint32 unused1;
    SFD sfd;
    ADXSTM stm;
    ADXT adxt; /* the audio decoder's */
    LSC lsc;
    Sint32 compo_mode;
    Sint32 frmsync; /* frames are taken in step with the decoder */
    Sint32 stmbuf_size;
    Sint32 reqsvrbdr; /* waiting at the server's border */
    Sint32 mwplysvr; /* in its server */
    Sint32 sfdsvr;   /* in SFD's server */
    Sint32 playing;
    Sint32 unused2;
    Sint8 concat;
    Sint8 lsc_term; /* the last queued file has been read */
    Sint8 pause;
    Sint8 unused3;
    Sint32 entry_cnt; /* the files queued for seamless play */
    SFD_FRMINF *frminf; /* the frame given out */
    Sint32 getfrm_cnt; /* the frames taken, */
    Sint32 relfrm_cnt; /* and released */
    Sint32 nskip_disp; /* frames dropped to keep the decoder's pace */
    MWSFD_FRMDETAIL frmdetail;
    SFX sfx;
    Sint8 *compo_work;
    Sint32 compo_wksize;
    MWSFD_COLADJ coladj;
    MWSFD_PICUSRBUF picusr_inner; /* the default picture user data buffer, in the handle's work */
    MWSFD_PICUSRBUF picusr_usr;   /* mwPlyAttachPicUsrBuf's */
    MWSFD_PICUSRBUF *picusr;      /* the one in use */
    Sint8 *pud_buf; /* the last picture's user data, copied out */
    Sint32 pud_bsize;
    Sint8 *pud;
    Sint32 pud_len;
    SJ ainf_sj; /* the additional information's joint, SFD's user stream 2 */
    Sint8 *ainf_buf;
    Sint32 ainf_bsize;
    MWSFD_AINFBUF ainf_usr; /* mwPlyAttachAddInfBuf's, the tags are copied to */
    Sint32 ainf_cnt;
    MWSFD_AINF ainf;
    Char8 *fname; /* the file being played */
    Sint32 fname_size;
    Sint32 reqstart; /* a file is waiting to be started */
    void *dir; /* its range in the AFS, or the whole file */
    Sint32 ofst;
    Sint32 nsct;
    SJ sj; /* the joint SFD reads from: one of the three below */
    SJ sjrbf; /* the file stream's ring */
    Sint8 *rbf_buf;
    Sint32 rbf_bsize;
    Sint32 rbf_xsize;
    Sint32 usr_type; /* SFBUF_SUPSJ's, for the user's joint */
    Sint8 *usr_buf;
    Sint32 usr_bsize;
    Sint32 usr_xsize;
    SJ sjmem; /* the memory's */
    Sint8 *mem_buf;
    Sint32 mem_bsize;
    MWSFD_MEMMNG memmng;
    Sint32 nmem;
    void *mem[MWSFD_MEM_NUM];
    MWSST_OBJ sst;
};

/* the user's allocator, mwPlySetMallocFn's */
typedef void *(*MWSFD_MALLOCFN)(void *obj, Uint32 size);
typedef void (*MWSFD_FREEFN)(void *obj, void *ptr);

/* the library's work */
typedef struct {
    Sint32 unused1;
    MwsfdInitPrm iprm;
    Sint32 reqsvrbdr; /* a handle waits at the server's border */
    MWSFD_MALLOCFN mallocfn;
    MWSFD_FREEFN freefn;
    void *mallocobj;
    Sint32 seekflg;
    Sint32 usepicusr; /* the pictures' user data is kept */
    Sint32 pausebdr;  /* a pause waits for the server's border */
    SVM_SVRFN decsvr_topfn; /* MWSFD_SetCbDecSvr's, called before and after the decode server */
    void *decsvr_topobj;
    SVM_SVRFN decsvr_endfn;
    void *decsvr_endobj;
    Sint32 unused2;
    Sint32 svrflg; /* the decode server is running */
    Sint32 vsyncflg; /* the vsync server is running */
    Sint32 unused3[2];
    Sint32 errcode;
    MWPLY_OBJ hn[MWSFD_HN_NUM];
} MWSFD_LIBWORK;

/* the error codes MWSFLIB_SetErrCode keeps */
#define MWSFD_ERR_NOHN -11 /* no free handle */
#define MWSFD_ERR_INVALIDHN -12
#define MWSFD_ERR_MWSTM_INIT -101
#define MWSFD_ERR_REQSTART -102 /* a file stream can't start */
#define MWSFD_ERR_SFD_INIT -301
#define MWSFD_ERR_SFD_SETERRFN -303
#define MWSFD_ERR_SFD_CREATE -305
#define MWSFD_ERR_SFD_DESTROY -306
#define MWSFD_ERR_SFD_START -307
#define MWSFD_ERR_SFD_STOP -308
#define MWSFD_ERR_SFD_GETTIME -309
#define MWSFD_ERR_SFD_PAUSE -310
#define MWSFD_ERR_SFD_STANDBY -311
#define MWSFD_ERR_SFD_SETSUPPLYSJ -312

extern Sint32 mwsfd_init_flag;

/* MWSFLIB: the library */
extern Sint32 mwsfd_init_cnt;
extern MWSFD_LIBWORK mwsfd_libwork;
extern MWPLY mwsfd_err_mwsfdhn;
extern SFD mwsfd_err_sfdhn;
extern const Char8 mwsfd_ver_str[];
extern const Sint32 mwsfd_siz_mwplyhn;
MWSFD_LIBWORK *MWSFLIB_GetLibWorkPtr(void);
void MWSFD_SetUsePicUsr(Sint32 sw);
Sint32 MWSFD_GetUsePicUsr(void);
void MWSFD_SetPauseBdr(Sint32 sw);
Sint32 MWSFD_GetPauseBdr(void);
void mwPlyResetSfdFx(MwsfdInitPrm *iprm);
void mwPlyFinishSfdFx(void);
Sint32 MWSFLIB_SetErrCode(Sint32 code);
Sint32 MWSFD_GetErrCode(void);
Sint32 mwPlySfdInit(Sint32 vhz);
Sint32 mwPlySfdFinish(void);
void MWSFLIB_SfdErrFunc(void *obj, Sint32 ecode);
MWPLY MWSFD_GetErrMwplyHn(void);
void MWSFLIB_SetSeekFlg(Sint32 flg);
Sint32 MWSFLIB_GetSeekFlg(void);

/* mwPlySfdStandby's module: SFD's calls on a handle, starting and stopping */
#define MWSFD_SUPSJ_USR 2 /* SFBUF_SUPSJ's type for the user's joint */
Sint32 mwPlySfdStandby(MWPLY mwply);
Sint32 mwPlySfdStart(MWPLY mwply);
void mwPlySfdGetWritePtr(MWPLY mwply, Sint8 **buf, Sint32 *len, Sint32 *len2);
void mwPlySfdAddWritePtr(MWPLY mwply, Sint32 nbyte, Sint32 unused);
Sint32 mwPlyIsPause(MWPLY mwply);
void mwPlyTermSupply(MWPLY mwply);
void mwSfdStartFname(MWPLY mwply, Char8 *fname);
void mwSfdStartFnameSub(MWPLY mwply, Char8 *fname, Sint32 seek, Sint32 pos);
void mwSfdStartMem(MWPLY mwply, Sint8 *buf, Sint32 len);
void mwSfdStartSj(MWPLY mwply, SJ sj);
void mwSfdStopDec(MWPLY mwply);
void mwSfdStop(MWPLY mwply);
void mwSfdPause(MWPLY mwply, Sint32 sw);
void mwPlyStartAfs(MWPLY mwply, Sint32 patid, Sint32 fid);
void MWSFPLY_SetFlowLimit(MWPLY mwply);
void mwPlyChkSupply(MWPLY mwply);
void MWSFPLY_RecordFname(MWPLY mwply, Char8 *fname);
void MWSFPLY_ReqStartFname(MWPLY mwply, Char8 *fname);
void MWSFPLY_ReqStartAfs(MWPLY mwply, Sint32 patid, Sint32 fid);

/* mwPlySetFrmSync's module: the frames given out */
void mwPlySetFrmSync(MWPLY mwply, Sint32 sw);
Sint32 mwPlyGetFrmSync(MWPLY mwply);
Sint32 mwPlyIsNextFrmReady(MWPLY mwply);
Sint32 mwPlyGetNumSkipDisp(MWPLY mwply);
Sint32 mwPlyGetTotalFrmNum(MWPLY mwply);
void mwPlyCalcYccPlane(Uint8 *bufadr, Sint32 width, Sint32 height, MwsfdYccPlane *ycc);
Sint32 MWSFD_GetFrmSync(MWPLY mwply);
void mwl_convFrmInfFromSFD(MWPLY mwply, SFD_FRMINF *frminf, MwsfdFrmInf *frm);
MwsfdBufFmt mwl_convBufFmtFromSFD(Uint32 buffmt);
Sint32 mwl_convPtypeFromSFD(Uint32 ptype);
Sint32 MWSFD_IsUseColAdj(MWPLY mwply);
void MWSFFRM_ClearColAdj(MWPLY mwply);
void MWSFD_GetPicUsrDat(MWPLY mwply, Sint8 **pud, Sint32 *len);
Sint32 MWSFD_IsEnablePicUsr(MWPLY mwply);
void mwl_convFrmInfToSFD(MwsfdFrmInf *frm, SFD_FRMINF *frminf);
Sint32 mwl_convBufFmtToSFD(MwsfdBufFmt buffmt);
Sint32 mwl_convPtypeToSFD(Uint32 ptype);
void mwl_convYccPlaneFromSFD(SFD_YCCPLANE *plane, MwsfdYccPlane *ycc);
Sint32 MWSFD_GetLastFrmCnt(MWPLY mwply);
void MWSFFRM_AnalyTotalFrmNum(Uint8 *buf, Sint32 size, MwsfdHdrInf *hdrinf);

/* mwPlySetAudioSw's module: settings and handles */
void mwPlySetAudioSw(MWPLY mwply, Sint32 sw);
SFD mwPlyGetSfdHn(MWPLY mwply);
ADXT mwPlyGetAdxtHn(MWPLY mwply);
Sint32 mwPlyGetNumDropFrm(MWPLY mwply);
Sint32 mwPlyGetNumSkipDec(MWPLY mwply);
void mwPlySetBpicSkip(MWPLY mwply, Sint32 sw);
void mwPlySetAudioCh(MWPLY mwply, Sint32 ch);
Sint32 mwPlyGetNumAudioCh(MWPLY mwply);
void mwPlySetVideoCh(MWPLY mwply, Sint32 ch);
Sint32 mwPlyGetNumVideoCh(MWPLY mwply);
Sint32 MWSFD_GetPlyInf(MWPLY mwply, SFD_PLYINF *plyinf);
Sint32 MWSFD_GetMvInf(MWPLY mwply, SFD_MVINF *mvinf);
void MWSFD_SetCond(MWPLY mwply, Sint32 id, Sint32 val);
void MWSFD_GetCond(MWPLY mwply, Sint32 id, Sint32 *val);
ADXSTM MWSFD_GetStmHn(MWPLY mwply);
Sint32 MWSFD_GetInputSjBufSize(MWPLY mwply);
void MWSFD_SetFlowLimit(MWPLY mwply, Sint32 min, Sint32 max);
Sint32 MWSFD_GetFlowLimit(MWPLY mwply, Sint32 *min, Sint32 *max);
Sint32 MWSFD_SetRdSct(MWPLY mwply, Sint32 nsct);
Sint32 MWSFD_SetTrSct(MWPLY mwply, Sint32 nsct);
void MWSFD_AdjustGetFrmTiming(MWPLY mwply, Sint32 nvsync);
Sint32 MWSFD_IsEnableHndl(MWPLY mwply);
LSC MWSFD_GetLscHn(MWPLY mwply);
ADXT MWSFD_GetAdxtHn(MWPLY mwply);
SFX MWSFD_GetSfxHn(MWPLY mwply);
void mwPlySetLimitTime(MWPLY mwply, Sint32 sec);
MwsfdStat mwSfdGetStat(MWPLY mwply);
void mwPlySetAsync(MWPLY mwply, Sint32 sw);
void mwPlySetSyncMode(MWPLY mwply, Sint32 mode);
Sint32 mwPlyGetSyncMode(MWPLY mwply);
Sint32 mwPlyGetNumDecPool(MWPLY mwply);
Sint32 mwPlyGetNumTotalDec(MWPLY mwply);
Sint32 mwPlyGetNumIbufRoom(MWPLY mwply);
void mwSfdGetTime(MWPLY mwply, Sint32 *time, Sint32 *tunit);
void mwPlySetFastHalfpel(MWPLY mwply, Sint32 sw);
void mwPlySetAdjustY16(MWPLY mwply, Sint32 sw);
void mwSfdSetOutVol(MWPLY mwply, Sint32 vol);
Sint32 mwSfdGetOutVol(MWPLY mwply);
void mwSfdSetOutPan(MWPLY mwply, Sint32 ch, Sint32 pan);
Sint32 mwSfdGetOutPan(MWPLY mwply, Sint32 ch);
void mwPlySetIpicOnly(MWPLY mwply, Sint32 sw);
void mwPlySetNeverSkip(MWPLY mwply, Sint32 sw);
void mwPlyEntryDecExecCb(MWPLY mwply, SFPLY_PICFN func);
void mwPlyEntryDecSkipCb(MWPLY mwply, SFPLY_PICFN func);
Sint32 mwPlyGetNumSkipEmptyB(MWPLY mwply);
void mwPlySetEmptyBpicSkip(MWPLY mwply, Sint32 sw);
SJ mwPlyGetInputSj(MWPLY mwply);
void mwPlyGetPlyInf(MWPLY mwply, MwsfdPlyInf *plyinf);
void mwPlySetReloadTime(MWPLY mwply, Float32 sec);
Sint32 mwPlyGetFsizeByte(MWPLY mwply);
Sint32 mwPlyGetStatRead(MWPLY mwply);
void mwPlySetSpeed(MWPLY mwply, Sint32 speed);
void mwPlySetFloatSpeed(MWPLY mwply, Float32 speed);
void mwPlyAttachMpa(MWPLY mwply);
void mwPlyDetachMpa(MWPLY mwply);
void MWSFD_SetElementOutSjd(MWPLY mwply, Sint32 id, SJ sj, SFMPS_ELEMFN fn, void *obj);
void mwPlySetTimerCh(Sint32 ch);
Sint32 mwPlyGetTimerCh(void);

/* SFD's calls only MWSFD makes */
Sint32 SFD_IsNextFrmReady(SFD sfd);
void SFD_CalcYccPlane(Sint8 *buf, Sint32 width, Sint32 height, SFD_YCCPLANE *ycc);
Sint32 SFD_SetMpvCond(SFD sfd, Sint32 id, Sint32 val);
Sint32 SFD_GetNumFrm(SFD sfd, Sint32 *nfrm);
void SFD_SetMpvParaTbl(SFD_MPVPARA *para, Sint8 **rfb, Sint8 **frm);
Sint32 SFD_SetPicUsrBuf(SFD sfd, Sint8 *buf, Sint32 nbuf, Sint32 size);

/* mwsfcre: creating and destroying handles, and their memory */
extern MwsfdIf mwsfd_if;
Sint32 mwPlyCalcWorkSfd(MwsfdCrePrm *cprm);
Sint32 mwPlyCalcWorkCompo(MwsfdCrePrm *cprm);
void MWSFCRE_SetSupplySj(MWPLY mwply);
void mwPlyAttachPicUsrBuf(MWPLY mwply, Sint8 *buf, Sint32 bsize, Sint32 size);
void MWSFCRE_DestroySfd(SFD sfd);
void MWSFCRE_SetCondSfd(MWPLY mwply, MwsfdCrePrm *cprm, Sint32 disp_cycle, Sint32 disp_latency);
Sint32 MWSFCRE_ResetSfdHn(MWPLY mwply);
void mwSfdDestroy(MWPLY mwply);
void mwPlyGetHdrInf(Uint8 *buf, Sint32 bsize, MwsfdHdrInf *hdrinf);
void mwPlySetMallocFn(MWSFD_MALLOCFN mallocfn, MWSFD_FREEFN freefn, void *obj);
void *MWSFD_Malloc(MWPLY mwply, Sint32 size);
void MWSFD_Free(MWPLY mwply, void *ptr);

/* mwPlyEntryFname's module: seamless play through the stream loader */
void mwPlySetSeamlessLp(MWPLY mwply, Sint32 flg);
void mwPlyStartFnameLp(MWPLY mwply, Char8 *fname);
void mwPlyReleaseLp(MWPLY mwply);
void mwPlyReleaseSeamless(MWPLY mwply);
Sint32 mwPlyGetNumSlFiles(MWPLY mwply);
Char8 *mwPlyGetSlFname(MWPLY mwply, Sint32 stm_no);
Sint32 MWSFLSC_GetStat(MWPLY mwply);
Sint32 MWSFLSC_GetStmId(MWPLY mwply, Sint32 no);
Char8 *MWSFLSC_GetStmFname(MWPLY mwply, Sint32 id);
Sint32 MWSFLSC_GetStmStat(MWPLY mwply, Sint32 id);
Sint32 MWSFLSC_GetStmRdSct(MWPLY mwply, Sint32 id);
Sint32 MWSFLSC_IsFsStatErr(LSC lsc);
void MWSFLSC_SetFlowLimit(MWPLY mwply, Sint32 min);
void MWSFLSC_GetFlowLimit(MWPLY mwply, Sint32 *min);
void mwPlyLinkStm(MWPLY mwply, Sint32 sw);

/* MWSFSFX: the frame converter, and the additional information's tags */
void MWSFSFX_Init(void);
void MWSFSFX_Finish(void);
Sint32 MWSFSFX_CalcHnWorkSiz(Sint32 width, Sint32 height);
SFX MWSFSFX_Create(Sint8 *work, Sint32 wksize, Sint32 width, Sint32 height);
void MWSFSFX_Destroy(SFX sfx);
SFX MWSFSFX_GetSfxHn(MWPLY mwply);
void MWSFSFX_SetSfxHn(MWPLY mwply, SFX sfx);
void MWSFD_CnvFrmInfToSfx(MWPLY mwply, MwsfdFrmInf *frm, SFX_FRMINF *sfxfrm);
void MWSFD_SetSfxCnvTbl(MWPLY mwply, Sint32 no, void *tbl);
void *MWSFD_GetSfxCnvTbl(MWPLY mwply, Sint32 no);
void mwPlyFxCnvFrmARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void mwPlyFxCnvFrmYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void mwPlyFxCnvFrmY84C44(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *yout, Uint8 *cout);
void mwPlyFxCnvFrmMbARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void mwPlyFxCnvFrmRGB888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void mwPlyFxCnvFrmZ16(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void mwPlyFxCnvFrmZ32(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void mwPlyFxSetCompoMode(MWPLY mwply, Sint32 mode);
void MWSFSFX_SetCompoMode(MWPLY mwply, Sint32 mode);
Sint32 mwPlyFxGetCompoMode(MWPLY mwply);
void MWSFSFX_SetColAdj(MWPLY mwply, Sint32 sw);
void MWSFD_SetColAdj(MWPLY mwply, Sint32 sw);
Sint32 MWSFD_GetColAdj(MWPLY mwply);
void mwPlyFxSetOutBufPitchHeight(MWPLY mwply, Sint32 pitch, Sint32 height);
void mwPlyFxGetOutBufPitchHeight(MWPLY mwply, Sint32 *pitch, Sint32 *height);
void mwPlyFxSetOutBufSize(MWPLY mwply, Sint32 width, Sint32 height);
void mwPlyFxGetOutBufSize(MWPLY mwply, Sint32 *width, Sint32 *height);
void mwPlyFxSetOutZscale(MWPLY mwply, Sint32 scale);
Sint32 mwPlyFxGetOutZscale(MWPLY mwply);
void mwPlyFxSetOutZoffset(MWPLY mwply, Sint32 ofst);
Sint32 mwPlyFxGetOutZoffset(MWPLY mwply);
Sint32 MWSFTAG_IsUseAinfSj(MwsfdCrePrm *cprm);
SJ MWSFTAG_CreateAinfSj(MWPLY mwply);
void MWSFTAG_DestroyAinfSj(MWPLY mwply);
Sint32 MWSFTAG_SetAinfSj(MWPLY mwply);
void MWSFTAG_InitTagInf(MWPLY mwply);
void MWSFTAG_ResetAinfSj(MWPLY mwply);
void MWSFTAG_SetTagInf(MWPLY mwply);
void MWSFTAG_UpdateTagInf(MWPLY mwply);
void mwPlyAttachAddInfBuf(MWPLY mwply, Sint8 *buf, Sint32 bsize);
Sint32 MWSFTAG_ClearUsrSj(MWPLY mwply);
void mwPlyFxSetZclip(MWPLY mwply, Float32 znear, Float32 zfar);
void mwPlyFxGetZclip(MWPLY mwply, Float32 *znear, Float32 *zfar);
void MWSFD_GetAinfAll(MWPLY mwply, Sint8 **buf, Sint32 *len);
void MWSFD_GetAinfFx(MWPLY mwply, Sint8 **buf, Sint32 *len);
void MWSFD_GetZfrmRange(MWPLY mwply, MwsfdFrmInf *frm, Sint32 *zmin, Sint32 *zmax);
void mwPlyFxSetLumiPrm(MWPLY mwply, Sint32 lumi1, Sint32 lumi2, MwsfdLumiSw sw);
void mwPlyFxGetLumiPrm(MWPLY mwply, Sint32 *lumi1, Sint32 *lumi2, MwsfdLumiSw *sw);
void MWSFD_MakeTblZ16(MWPLY mwply, MwsfdFrmInf *frm);
void MWSFD_MakeTblZ32(MWPLY mwply, MwsfdFrmInf *frm);
void MWSFSFX_SetPicUsrDat(MWPLY mwply, Sint8 *pud, Sint32 len);
Sint32 MWSFSFX_IsFrmCcs(MWPLY mwply);
Sint32 MWSFD_IsFrmDivField(MWPLY mwply);
Sint32 MWSFD_IsFrmCcs(MWPLY mwply);
Sint32 MWSFD_IsFrmInterlace(MWPLY mwply);
void MWSFD_SetSplitField(MWPLY mwply, Sint32 sw);
Sint32 MWSFD_GetSplitField(MWPLY mwply);
void MWSFD_SetProgOut(MWPLY mwply, Sint32 sw);
Sint32 MWSFD_GetProgOut(MWPLY mwply);
void MWSFD_SetCcirFx(Sint32 fx);
Sint32 MWSFD_GetCcirFx(void);
void MWSFD_CnvFrmUpHalfARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void MWSFD_CnvFrmLowHalfARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void MWSFD_CnvFrmClipARGB8888(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out, Sint32 x, Sint32 y, Sint32 width, Sint32 height);
void MWSFD_CnvFrmUpHalfYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void MWSFD_CnvFrmLowHalfYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out);
void MWSFD_CnvFrmClipYUV422(MWPLY mwply, MwsfdFrmInf *frm, Uint8 *out, Sint32 x, Sint32 y, Sint32 width, Sint32 height);
void MWSFD_SetMaxAlpha(MWPLY mwply, Sint32 alpha);
Sint32 MWSFD_GetMaxAlpha(MWPLY mwply);

/* MWSST: the seamless player */
Sint32 mwPlyGetDolbyDigitalWorkSize(void);
Sint32 mwPlyGetAdxWorkSize(void);
Sint32 mwPlyGetAixWorkSize(void);
Sint32 MWSST_CalcAdxWorkSize(Sint32 *wksize, Sint32 *bsize, Sint32 *xsize);
Sint32 MWSST_CalcAixWorkSize(Sint32 *wksize, Sint32 *bsize, Sint32 *xsize);
void mwPlySetDolbyDigitalCh(MWPLY mwply, Sint32 ch);
void MWSFD_SetSstCh(MWPLY mwply, Sint32 ch);
SJ mwPlyGetSstInputSj(MWPLY mwply);
void *mwPlyGetSstCoreHn(MWPLY mwply);
void MWSST_Init(void);
void MWSST_Finish(void);
Sint32 MWSST_CalcWorkSize(Sint32 *wksize, Sint32 *bsize, Sint32 *xsize);
void *MWSST_CreateCoreHn(Sint8 *work, Sint32 wksize);
void MWSST_DestroyCoreHn(void *core);
void MWSST_StartSj(MWSST_OBJ *sst);
void MWSST_Stop(MWSST_OBJ *sst);
Sint32 MWSST_GetStat(MWSST_OBJ *sst);
void MWSST_GetTime(MWSST_OBJ *sst, Sint32 *time, Sint32 *tunit);
void MWSST_Pause(MWSST_OBJ *sst, Sint32 sw);
void MWSST_SetOutVol(MWSST_OBJ *sst, Sint32 vol);
Sint32 MWSST_GetOutVol(MWSST_OBJ *sst);
void *MWSST_Create(MWPLY mwply, Sint8 *buf, Sint32 bsize, Sint32 ch);
void MWSST_Reset(MWPLY mwply);
void MWSST_Destroy(MWSST_OBJ *sst);
MWSST_MNG *MWSST_GetMngPtr(void);
MWSST_IF *MWSST_GetIfTbl(void);
void MWSST_SetIfTbl(MWSST_IF *iftbl);
Sint32 MWSST_IsEnable(MWSST_OBJ *sst);

/* MWSFRNA: the audio's volume and pan */
void MWSFRNA_SetOutVol(MWPLY mwply, Sint32 vol);
Sint32 MWSFRNA_GetOutVol(MWPLY mwply);
void MWSFRNA_SetOutPan(MWPLY mwply, Sint32 ch, Sint32 pan);
Sint32 MWSFRNA_GetOutPan(MWPLY mwply, Sint32 ch);

/* MWSFSEE: seeking, not in this build */
void MWSFSEE_StartFnameSub1(MWPLY mwply, Sint32 seek, Sint32 pos);
void MWSFSEE_StartFnameSub2(MWPLY mwply, Sint32 seek, Sint32 pos);
void MWSFSEE_ChkSupply(MWPLY mwply);

/* MWRSC: the scratchpad, saved while the decoder has it */
void MWRSC_SaveRsc(void);
void MWRSC_RestoreRsc(void);
Sint32 MWSPR_SaveSprMem(void *spr, Sint32 size, void *mem);
Sint32 MWSPR_RestoreSprMem(void *mem, Sint32 size, void *spr);
void MWDMA_WaitEnd(Sint32 ch);
void MWDMA_GetStat(Sint32 ch, Sint32 *stat);
void mwPlySaveRsc(void);
void mwPlyRestoreRsc(void);

/* MWSFSVM: the servers, the locks and the errors, through SVM */
void MWSFSVM_Init(void);
void MWSFSVM_Finish(void);
void MWSFSVM_EntryVint(SVM_SVRFN func, void *obj);
void MWSFSVM_DeleteVint(void);
void MWSFSVM_EntryVfunc(SVM_SVRFN func, void *obj);
void MWSFSVM_EntryIdVfunc(Sint32 id, SVM_SVRFN func, void *obj);
void MWSFSVM_DeleteVfunc(void);
void MWSFSVM_EntryIdleFunc(SVM_SVRFN func, void *obj);
void MWSFSVM_DeleteIdleFunc(void);
void MWSFSVM_EntryMainFunc(SVM_SVRFN func, void *obj);
void MWSFSVM_DeleteMainFunc(void);
Sint32 MWSFSVM_LockVar(void);
void MWSFSVM_UnlockVar(Sint32 lock);
Sint32 MWSFSVM_LockSync(void);
void MWSFSVM_UnlockSync(Sint32 lock);
Sint32 MWSFSVM_LockRsc(void);
void MWSFSVM_UnlockRsc(Sint32 lock);
Sint32 MWSFSVM_LockThrd(void);
void MWSFSVM_UnlockThrd(Sint32 lock);
Sint32 MWSFSVM_TestAndSet(Sint32 *flag);
void MWSFSVM_Error(const Char8 *fmt, ...);
void MWSFSVM_GotoIdleBorder(void);
void mwPlyEntryErrFn(SVM_ERRFN func, void *obj);
void mwl_callErrCb(const Char8 *msg);

/* MWSFSVR: the servers */
extern Sint32 mwg_field_no;
extern volatile Sint32 mwg_vcnt;
extern MWPLY mwsfd_hn_last;
Sint32 MWSFSVR_IsEndDec(void);
void MWSFSVR_CheckForceSvrBdr(MWPLY mwply);
Sint32 MWSFSVR_VsyncThrdProc(void *obj);
Sint32 MWSFSVR_MainThrdProc(void *obj);
Sint32 MWSFSVR_IdleThrdProc(void *obj);
Sint32 MWSFSVR_GetDecSvrFromIprm(void);
Sint32 MWSFSVR_TimeServer(void *obj);
void mwSfdVsync();
void MWSFD_SetCbDecSvr(SVM_SVRFN topfn, void *topobj, SVM_SVRFN endfn, void *endobj);
Sint32 MWSFSVR_DecodeServer(void *obj);
Sint32 mwSfdExecSvrHndl(MWPLY mwply);
Sint32 mwsfd_ExecSvrHndl(MWPLY mwply);
Sint32 mwPlyExecVsyncServer(void);
Sint32 mwPlyExecDecServer(void);
void MWSFSVR_SetMwsfdSvrFlg(Sint32 flg);
Sint32 MWSFSVR_GetMwsfdSvrFlg(void);
void MWSFSVR_SetHnMwplySvrFlg(MWPLY mwply, Sint32 flg);
Sint32 MWSFSVR_GetHnMwplySvrFlg(MWPLY mwply);
void MWSFSVR_SetHnSfdSvrFlg(MWPLY mwply, Sint32 flg);
Sint32 MWSFSVR_GetHnSfdSvrFlg(MWPLY mwply);
Sint32 MWSFSVR_IsSvrBdrHndl(MWPLY mwply);
void MWSFD_SetReqSvrBdrHn(MWPLY mwply, Sint32 flg);
Sint32 MWSFD_GetReqSvrBdrHn(MWPLY mwply);
Sint32 MWSFD_GetReqSvrBdrLib(void);
Sint32 mwPlyIsSvrBdr(void);
void mwlSfdSleepDecSvr(MWPLY mwply);

/* MWSTM: a player's file stream, an ADXSTM */
Sint32 MWSTM_Init(void);
Sint32 MWSTM_InitStatic(void);
Sint32 MWSTM_Finish(void);
Sint32 MWSTM_FinishStatic(void);
Sint32 MWSTM_SetRdSct(ADXSTM stm, Sint32 nsct);
Sint32 MWSTM_SetTrSct(ADXSTM stm, Sint32 nsct);
Sint32 MWSTM_SeekSct(ADXSTM stm, Sint32 sct, Sint32 whence);
Sint32 MWSTM_Start(ADXSTM stm);
Sint32 MWSTM_IsFsStatErr(ADXSTM stm);
void MWSTM_ExecServer(void);
void MWSTM_SetFlowLimit(ADXSTM stm, Sint32 min, Sint32 max);
Sint32 MWSTM_GetFlowLimit(ADXSTM stm, Sint32 *min, Sint32 *max);
void MWSTM_GetFsizeByte(ADXSTM stm, Sint32 *nbyte);
Sint32 MWSTM_GetReadFlg(ADXSTM stm);
ADXSTM MWSTM_Create(SJ sj);
void MWSTM_Destroy(ADXSTM stm);
void MWSTM_SetFname(ADXSTM stm, Char8 *fname);
void MWSTM_SetFileRange(ADXSTM stm, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
Sint32 MWSTM_ReqStart(ADXSTM stm);
void MWSTM_ReqStop(ADXSTM stm);
void MWSTM_Stop(ADXSTM stm);
Sint32 MWSTM_GetStat(ADXSTM stm);

/* MWSTM_SeekSct's origins */
#define MWSTM_SEEK_SET 0
#define MWSTM_SEEK_CUR 1
#define MWSTM_SEEK_END 2

#endif
