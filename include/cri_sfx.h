/* CRI SFX: Sofdec's frame converter, from the decoded YCC planes to the frame formats the game draws, with
   alpha by luminance (SFXA) and by Z (SFXZ). */
#ifndef CRI_SFX_H
#define CRI_SFX_H

#include "cri_cft.h"
#include "cri_xpt.h"

/* a tag found in the stream's tags */
typedef struct {
    volatile Sint32 set;
    Sint8 *buf; /* NULL if there is none */
    Sint32 len;
    Sint32 unused;
} SFXZ_TAG;

/* a Z handle: the stream's tags, the Z header's and the frames', and the clip */
typedef struct {
    volatile Sint32 used;
    Sint32 unused1;
    SFXZ_TAG taginf;
    SFXZ_TAG hdr;
    SFXZ_TAG vfrm;
    Sint32 unused2;
    Float32 znear;
    Float32 zfar;
} SFXZ_OBJ;

typedef SFXZ_OBJ *SFXZ;

#define SFXZ_HN_NUM 8

/* SFXZ's handles */
typedef struct {
    Sint32 ncre;
    Sint32 zbuftype; /* 1: the Z buffer takes the Z's top bits */
    Sint32 nhn;
    SFXZ_OBJ hn[SFXZ_HN_NUM];
} SFXZ_WORK;

extern SFXZ_WORK sfxz_work;

/* the luminance alpha's parameters: the luminance from which a pixel is opaque, and where it is clear */
typedef struct {
    Sint32 lumi3; /* SFXA_SetLumiPrm's third */
    Sint32 lumi1;
    Sint32 lumi2;
} SFXA_LUMIPRM;

/* a luminance alpha handle */
typedef struct {
    volatile Sint32 used;
    Sint32 upd; /* its table must be made again */
    SFXA_LUMIPRM prm;
} SFXA_OBJ;

typedef SFXA_OBJ *SFXA;

#define SFX_CNVTBL_NUM 4

#define SFXA_HN_NUM 8

/* SFXA's handles */
typedef struct {
    Sint32 ncre;
    Sint32 nhn;
    SFXA_OBJ hn[SFXA_HN_NUM];
} SFXA_WORK;

extern SFXA_WORK sfxa_work;

void SFXA_Init(void);
void SFXA_Finish(void);
SFXA SFXA_Create(void);
void SFXA_Destroy(SFXA sfxa);
void SFXA_MakeAlpLumiTbl(SFXA sfxa, Sint32 unused, void *tbl);
void SFXA_MakeAlp3Tbl(SFXA sfxa, Sint32 unused, void *tbl);
Sint32 SFXA_IsNeedUpdateLumiTbl(SFXA sfxa);
void SFXA_SetLumiPrm(SFXA sfxa, Sint32 lumi1, Sint32 lumi2, Sint32 lumi3);
void SFXA_GetLumiPrm(SFXA sfxa, Sint32 *lumi1, Sint32 *lumi2, Sint32 *lumi3);

/* where a plane's rows are */
typedef struct {
    Uint8 *ptr;
    Sint32 pitch;
    Sint32 nrow; /* the rows left */
    Sint32 unused;
} SFX_BUFINF;

/* how a picture's frame is kept (MWSFD_BUFFMT_*) */
#define SFX_FRMFMT_YCC420MB 1
#define SFX_FRMFMT_ARGB8888MB 2
#define SFX_FRMFMT_YCC420PLN 3

/* its picture structure */
#define SFX_PSTRUCT_TOP 1
#define SFX_PSTRUCT_BOTTOM 2
#define SFX_PSTRUCT_FRAME 3

/* and chroma format */
typedef enum {
    SFX_CFMT_420 = 1,
    SFX_CFMT_422 = 2,
    SFX_CFMT_444 = 3,
} SfxCformat;

/* the picture's details, from its headers */
typedef struct {
    Sint32 pstruct; /* SFX_PSTRUCT_ */
    SfxCformat chroma_fmt;
    Sint32 progressive_frame;
    Sint32 top_field_first;
    Sint32 repeat_first_field;
    Sint32 chroma_pos_x; /* where the chroma samples are */
    Sint32 chroma_pos_y;
} SFX_FRMDTL;

/* a frame to convert, as MWSFD gives it */
typedef struct {
    Sint32 type; /* SFX_FRMFMT_* */
    SFX_BUFINF y; /* the YCC planes */
    SFX_BUFINF cb;
    SFX_BUFINF cr;
    Sint32 unused1[4];
    Sint32 width;
    Sint32 height;
    Sint32 nfrm; /* the frame's number */
    Sint8 *tag; /* the tags with its Z */
    Sint32 taglen;
    Sint32 unused2[2]; /* cleared */
    SFX_FRMDTL dtl;
    Sint32 unused3[5];
} SFX_FRMINF;

typedef void (*SFX_ERRFN)(void *obj, Char8 *msg);

/* who to tell of each error, and how many there were */
typedef struct {
    SFX_ERRFN func;
    void *obj;
    Sint32 cnt;
} SFX_ERRINF;

/* the stream's tags, set by SFX_SetTagInf */
typedef struct {
    Sint32 set;
    Sint8 *buf;
    Sint32 len;
} SFX_TAGINF;

/* the picture's user data */
typedef struct {
    Sint8 *buf;
    Sint32 len;
} SFX_PICUSR;

/* how the picture and its alpha or Z are put together (MWSFD_COMPO_*) */
#define SFX_COMPO_AUTO 0 /* as the stream says */
#define SFX_COMPO_OPAQ 0x11
#define SFX_COMPO_ALPHFULL 0x21 /* the alpha is the picture's lower half */
#define SFX_COMPO_ALPHLUMI 0x31 /* the alpha comes from the luminance */
#define SFX_COMPO_ALPH3 0x41 /* three levels of alpha */
#define SFX_COMPO_ALPHFULL2 0xF1
#define SFX_COMPO_Z 0x101 /* the Z is the picture's lower half */
#define SFX_COMPO_COLADJ 0x1001 /* opaque, through the colour table */

/* what a handle's conversion table holds */
#define SFX_TBLPTN_NONE 0
#define SFX_TBLPTN_ALPHFULL 1
#define SFX_TBLPTN_ALPHLUMI 2
#define SFX_TBLPTN_ALPH3 3
#define SFX_TBLPTN_Z16 11
#define SFX_TBLPTN_Z24 12
#define SFX_TBLPTN_Z32 13
#define SFX_TBLPTN_COLADJ 21
#define SFX_TBLPTN_YUV422COLADJ 22
#define SFX_TBLPTN_USER 100 /* SFX_SetCnvTable's */

/* a conversion handle */
typedef struct {
    volatile Sint32 used;
    Sint32 compo; /* SFX_COMPO_* */
    Sint32 obuf_wid; /* the output buffer's size */
    Sint32 obuf_hei;
    Sint32 unit_wid;
    SFX_TAGINF taginf;
    Sint32 unused1;
    SFXZ sfxz;
    Sint32 zscale; /* the output Z's scale and offset */
    Sint32 zoffset;
    SFXA sfxa;
    Sint32 coladj;
    Sint32 tblptn; /* SFX_TBLPTN_*: what the tables are made for */
    void *cnvtbl[SFX_CNVTBL_NUM]; /* the conversion tables, in the work */
    Sint32 unused2[2];
    Sint8 *work;
    Sint32 wksize;
    SFX_PICUSR picusr;
    Sint32 splitfield; /* -1: as the user data says */
    Sint32 progout;
    Sint32 unused3[9];
} SFX_OBJ;

typedef SFX_OBJ *SFX;

#define SFX_HN_NUM 8

/* SFX's handles */
typedef struct {
    Sint32 ncre;
    Sint32 nhn;
    SFX_ERRINF err;
    Sint32 ccirfx;
    SFX_OBJ hn[SFX_HN_NUM];
    Sint32 unused[4];
} SFX_WORK;

/* the work a handle needs: its tables, aligned to 32 bytes */
#define SFX_TBL_SIZE 0x400
#define SFX_HN_WKSIZE (0x1800 + 31)

extern Sint32 sfxcnv_forcesplit;
extern SFX_WORK sfx_libwork;

Sint32 SFXINF_GetStmInf(SFX_FRMINF *frm, const Char8 *key);

void SFX_Init(void);
void SFX_Finish(void);
void SFX_SetErrFn(SFX_ERRFN func, void *obj);
SFX SFX_Create(Sint8 *work, Sint32 wksize, Sint32 width, Sint32 height);
void SFX_Destroy(SFX sfx);
void SFXLIB_Error(SFX sfx, SFX_FRMINF *frm, Char8 *msg);
void SFX_SetCcirFx(Sint32 fx);
Sint32 SFX_GetCcirFx(void);
void SFX_SetForceSplitField(Sint32 sw);
Sint32 SFX_GetForceSplitField(void);

void SFX_SetCompoMode(SFX sfx, Sint32 mode);
Sint32 SFX_GetCompoMode(SFX sfx);
void SFX_SetOutBufSize(SFX sfx, Sint32 wid, Sint32 hei);
void SFX_GetOutBufSize(SFX sfx, Sint32 *wid, Sint32 *hei);
void SFX_SetUnitWidth(SFX sfx, Sint32 wid);
void SFX_SetCnvTable(SFX sfx, Sint32 no, void *tbl);
void *SFX_GetCnvTable(SFX sfx, Sint32 no);
void SFXSET_SetTblPtn(SFX sfx, Sint32 ptn);
Sint32 SFXSET_GetTblPtn(SFX sfx);
void SFX_SetTagInf(SFX sfx, Sint8 *buf, Sint32 len);
void SFX_GetTagInf(SFX sfx, Sint8 **buf, Sint32 *len);
void SFX_SetOutZscale(SFX sfx, Sint32 scale);
Sint32 SFX_GetOutZscale(SFX sfx);
void SFX_SetOutZoffset(SFX sfx, Sint32 ofst);
Sint32 SFX_GetOutZoffset(SFX sfx);
void SFX_SetZclip(SFX sfx, Float32 znear, Float32 zfar);
void SFX_GetZclip(SFX sfx, Float32 *znear, Float32 *zfar);
void SFX_GetZfrmRange(SFX sfx, SFX_FRMINF *frm, Sint32 *zmin, Sint32 *zmax);
void SFX_SetALumiPrm(SFX sfx, Sint32 lumi1, Sint32 lumi2, Sint32 lumi3);
void SFX_GetALumiPrm(SFX sfx, Sint32 *lumi1, Sint32 *lumi2, Sint32 *lumi3);
void SFX_SetColAdj(SFX sfx, Sint32 sw);
Sint32 SFX_GetColAdj(SFX sfx);
void SFX_SetSplitField(SFX sfx, Sint32 sw);
Sint32 SFX_GetSplitField(SFX sfx);
void SFX_SetProgOut(SFX sfx, Sint32 sw);
Sint32 SFX_GetProgOut(SFX sfx);
void SFX_ShiftYccPtrByLine(SFX_FRMINF *frm, Sint32 line);
void SFX_SetMaxRowToYccPln(SFX_FRMINF *frm, Sint32 nrow);
void SFX_ShiftYccPtrByPix(SFX_FRMINF *frm, Sint32 pix, Sint32 line);
void SFX_SetMaxAlpha(SFX sfx, Sint32 alpha);
Sint32 SFX_GetMaxAlpha(SFX sfx);

void SFXSUD_Init(void);
void SFXSUD_Finish(void);
void SFX_SetPicUsrDat(SFX sfx, Sint8 *buf, Sint32 len);
Sint32 SFX_IsEnablePicUsr(SFX sfx);
Sint32 SFX_GetTypeDivField(SFX sfx);
Sint32 SFX_GetTypeCcs(SFX sfx);
Sint32 SFX_GetTypeInterlace(SFX sfx);

void SFXZ_Init(void);
void SFXZ_Finish(void);
SFXZ SFXZ_Create(void);
void SFXZ_Destroy(SFXZ sfxz);
void SFXZ_SetTagInf(SFXZ sfxz, Sint8 *buf, Sint32 len);
void SFXZ_SetZclip(SFXZ sfxz, Float32 znear, Float32 zfar);
void SFXZ_GetZclip(SFXZ sfxz, Float32 *znear, Float32 *zfar);
void SFXZ_GetZfrmRange(SFXZ sfxz, Sint32 nfrm, Sint32 *zmin, Sint32 *zmax);
void SFXZ_GetTagInf(SFXZ sfxz, Sint8 **buf, Sint32 *len);
void SFXZ_MakeCnvZ16Tbl(SFXZ sfxz, Sint32 nfrm, Uint16 *tbl);
void SFXZ_MakeCnvZ32Tbl(SFXZ sfxz, Sint32 nfrm, Uint32 *tbl);
Sint32 SFXZ_IsSetZclip(SFXZ sfxz);
void SFXZ_SetZbufType(Sint32 type);
Sint32 SFXZ_GetZbufType(void);

void SFX_CnvFrmARGB8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
void SFX_CnvFrmARGB8888FromDivField(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
void SFX_CnvFrmClipARGB8888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 x, Sint32 y, Sint32 width, Sint32 height);
void SFX_CnvFrmARGB8888Mb(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
void SFX_CnvFrmYUV422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
void SFX_CnvFrmYUV420FromDivField(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
void SFX_CnvFrmClipYUV422(SFX sfx, SFX_FRMINF *frm, Uint8 *buf, Sint32 x, Sint32 y, Sint32 width, Sint32 height);
void SFX_CnvFrmY84C44(SFX sfx, SFX_FRMINF *frm, Uint8 *ybuf, Uint8 *cbuf);
void SFX_CnvFrmZ16(SFX sfx, SFX_FRMINF *frm, void *buf);
void SFX_CnvFrmZ24(SFX sfx, SFX_FRMINF *frm, void *buf);
void SFX_CnvFrmZ32(SFX sfx, SFX_FRMINF *frm, void *buf);
void SFXCNV_MakeCcirFromY(Uint8 *tbl);
void SFX_MakeTblZ16(SFX sfx, SFX_FRMINF *frm);
void SFX_MakeTblZ32(SFX sfx, SFX_FRMINF *frm);
void SFX_CnvFrmRGB888(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);
void SFX_CnvFrmRGB888FromDivField(SFX sfx, SFX_FRMINF *frm, Uint8 *buf);

#endif
