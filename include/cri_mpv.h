/* CRI MPV: the MPEG video layer over M2V, which finds the start codes in a stream, moves its chunks, and keeps
   what the headers say about the pictures. */
#ifndef CRI_MPV_H
#define CRI_MPV_H

#include "cri_xpt.h"
#include "cri_sj.h"
#include "cri_m2v.h"

/* the start codes MPV_CheckDelim tells apart, one bit each */
typedef enum {
    MPV_DLM_SSC = 0x01,  /* slice */
    MPV_DLM_SSC1 = 0x02, /* the first row's slice */
    MPV_DLM_PSC = 0x04,  /* picture */
    MPV_DLM_GSC = 0x08,  /* group of pictures */
    MPV_DLM_ESC = 0x10,  /* extension */
    MPV_DLM_UDSC = 0x20, /* user data */
    MPV_DLM_SHC = 0x40,  /* sequence header */
    MPV_DLM_SEC = 0x80   /* sequence end */
} MPV_DLM;

typedef void (*MPV_ERRFN)(void *obj, Sint32 ecode);

/* the last error, and who to tell */
typedef struct {
    MPV_ERRFN func;
    void *obj;
    Sint32 code;
    Sint32 nerr;  /* the decoding errors met */
    Sint32 nrcvr; /* and the ones decoding went on after */
} MPV_ERRINF;

/* the type of the two attributes that nothing reads, as M2V_UNUSED is of M2V's */
typedef enum {
    MPV_UNUSED_0 = 0,
    MPV_UNUSED_1 = 1
} MPV_UNUSED;

/* a picture's attributes, as M2V gives them (M2V_PICATR's fields) */
typedef struct {
    Sint32 width;
    Sint32 height;
    Sint32 mb_width;
    Sint32 mb_height;
    Sint32 frame_rate_code;
    Sint32 temporal_reference;
    M2V_PCT picture_coding_type;
    Sint32 drop_frame_flag;
    Sint32 time_code_hours;
    Sint32 time_code_minutes;
    Sint32 time_code_seconds;
    Sint32 time_code_pictures;
    Sint32 gop_count;
    Sint32 seq_count;
    M2V_PS picture_structure;
    M2V_CF chroma_format;
    Sint32 progressive_frame; /* -1 until a picture coding extension says */
    Sint32 top_field_first;
    Sint32 repeat_first_field;
    MPV_UNUSED unused1;
    MPV_UNUSED unused2;
    Sint32 progressive_sequence;
    Sint32 field_count;
} MPV_PICATR;

/* the conditions a handle decodes under */
#define MPV_COND_NUM 16
#define MPV_COND_RECOVER 1 /* go on to the next picture after a decoding error */
#define MPV_COND_FASTHALFPEL 3 /* half-pel prediction done the fast way */
#define MPV_COND_IPIC_ONLY 4 /* only the I pictures are decoded */
#define MPV_COND_Y16 5     /* the luma's black is 16 */
#define MPV_COND_MBCBFN 8  /* the routine called for each macroblock */

typedef void (*MPV_UDFN)(void *obj, Sint32 level);

/* where the user data after one level of header goes */
typedef struct {
    SJ sj;
    MPV_UDFN func;
    void *obj;
} MPV_USRSJ;

/* where a picture's user data goes */
typedef struct {
    Sint8 *buf;
    Sint32 bsize;
    Sint32 len;
} MPV_PICUSR;

/* the header levels user data follows */
typedef enum {
    MPV_LEVEL_SEQ = 1,
    MPV_LEVEL_GOP = 2,
    MPV_LEVEL_PIC = 3,
    MPV_LEVEL_NUM = 4
} MPV_LEVEL;

/* the decoder's counts, two of which MPV_GetDctCnt gives */
typedef struct {
    Sint32 unused[6];
    Sint32 dct_cnt1;
    Sint32 dct_cnt2;
} MPV_DCTCNT;

/* picture coding types */
#define MPV_PTYPE_I 1
#define MPV_PTYPE_P 2
#define MPV_PTYPE_B 3
#define MPV_PTYPE_D 4 /* MPEG-1's DC-only pictures */

/* a picture's picture_structure */
#define MPV_PSTRUCT_TOP 1 /* the top field */
#define MPV_PSTRUCT_BOTTOM 2
#define MPV_PSTRUCT_FRAME 3

/* a picture's motion vector range, from its f_code */
typedef struct {
    Sint32 full_pel;
    Sint32 r_size; /* f_code less one */
    Sint32 shift;  /* 27 less r_size */
    Sint32 f;      /* 1 << r_size */
    Sint32 unused[5];
} MPV_MVINF;

/* what kind of stream a handle reads, as mpvhdec_GetCodec finds it */
#define MPV_CODEC_MPEG1 1
#define MPV_CODEC_MPEG2 2

/* handle states */
#define MPV_STAT_FREE 1
#define MPV_STAT_USED 2

/* a handle: the decoder's state, then the headers' figures, padded to 0x400 bytes */
typedef struct _mpv_obj {
    Sint32 unused1[11];
    Sint8 *ixtbl1; /* three of the decoder's tables, in the library's ixa area */
    Sint8 *ixtbl0;
    Sint8 *ixtbl2;
    Sint32 unused2[2];
    Uint8 *clip; /* mpv_clip_0_255_base */
    Sint32 unused3[13];
    MPV_DCTCNT cnt;
    Sint32 unused4[30];
    Uint8 *clip2; /* mpv_clip_0_255_base too */
    Sint32 unused5[29];
    Sint32 stat;
    Sint32 unused6;
    Sint32 cond[MPV_COND_NUM];
    MPV_PICATR picatr;
    MPV_ERRINF errinf;
    Sint32 unused7[16];
    Sint32 aspect_ratio_information;
    Sint32 bit_rate;
    Sint32 vbv_buffer_size;
    Sint32 constrained_parameters_flag;
    Sint32 closed_gop;
    Sint32 broken_link;
    Sint32 vbv_delay;
    Sint32 unused8[6];
    Sint32 pic_reset; /* set from pic_reset_val by each picture header */
    Sint32 unused12;
    Sint32 pic_reset_val;
    Sint32 unused13[3];
    MPV_MVINF fwd; /* the picture's forward motion vectors */
    MPV_MVINF bwd; /* and backward ones */
    Sint32 unused14;
    Sint32 last_mb; /* the picture's macroblocks less one */
    Sint32 unused15[17];
    Sint32 err_flag;  /* a decoding error not yet recovered from */
    Sint32 err_count; /* the decoding errors met */
    SJCK ck;          /* the chunk the headers are read from */
    Sint32 bitpos;
    Sint32 codec; /* MPV_CODEC_*, or 0 before a sequence header shows which */
    Sint32 stc_code[3]; /* the "STCCODE" sequence user data's figures */
    Sint32 idct_prec;   /* 3 if the "IDCPREC" sequence user data is not 0 */
    Sint32 unused9[3];
    Sint32 cond7; /* cond[7] as the handle was made */
    Sint32 unused10[2];
    M2V m2v; /* the M2V handle MPEG-2 streams go to */
    MPV_LEVEL level; /* the level of the last header read */
    MPV_USRSJ usrsj[MPV_LEVEL_NUM];
    MPV_PICUSR picusr;
    Sint32 unused11[7];
} MPV_OBJ;

typedef MPV_OBJ *MPV;

/* the decoder's tables after the handles: 0x420 bytes, then the ixa area */
#define MPV_SIZ_DECWORK 0x420
#define MPV_SIZ_IXA 0x1BE0

/* error codes: a call made with a bad handle (one per call), a stream that ended where a frame should be, and the
   library's fatal ones */
#define MPV_ERR_DESTROY 0xFF030201
#define MPV_ERR_SETCOND 0xFF030202
#define MPV_ERR_SETERRFUNC 0xFF030203
#define MPV_ERR_GETERRINF 0xFF030204
#define MPV_ERR_SKIPFRM 0xFF03020A
#define MPV_ERR_PICATR 0xFF03020C
#define MPV_ERR_GETBITRATE 0xFF03020D
#define MPV_ERR_GETLINKFLG 0xFF03020E
#define MPV_ERR_GETVBVBUFSIZ 0xFF03020F
#define MPV_ERR_NOFRM 0xFF030305
#define MPV_ERR_BROKEN 0xFF03FF02 /* mpvlib_cond_dfl's last word is not its guard */
#define MPV_ERR_INIT 0xFF03FF05   /* the one fatal error MPV_Init gives back instead of stopping */

const Char8 *MPV_GetVersionStr(void);
Sint32 MPV_Init(Sint32 nobj, void *work);
void MPV_Finish(void);
MPV MPV_Create(void);
Sint32 MPV_Destroy(MPV mpv);
void MPV_GetDctCnt(MPV mpv, Sint32 *cnt1, Sint32 *cnt2);
void MPV_MbCbFn(void);
Sint32 MPV_SetCond(MPV mpv, Sint32 id, Sint32 val);
Sint32 MPV_SetErrFunc(MPV mpv, MPV_ERRFN func, void *obj);
Sint32 MPV_GetErrInf(MPV mpv, MPV_ERRINF *errinf);
Sint32 MPV_DecodeFrm(MPV mpv, SJCK *ck, Sint32 *rbyte, void *frm);
Sint32 MPV_DecodePicAtr(MPV mpv, SJCK *ck, Sint32 *rbyte);
Sint32 MPV_SkipFrm(MPV mpv, SJCK *ck, Sint32 *rbyte);
Sint32 MPV_DecodeFrmSj(MPV mpv, SJ sj, void *frm);
Sint32 MPV_SkipFrmSj(MPV mpv, SJ sj);
Sint32 MPV_GetPicAtr(MPV mpv, MPV_PICATR *picatr);
void MPV_GetPicUsr(MPV mpv, Sint8 **adr, Sint32 *len);
Sint32 MPV_DecodePicAtrSj(MPV mpv, SJ sj);
Sint32 MPV_GetBitRate(MPV mpv, Sint32 *bitrate);
Sint32 MPV_GetVbvBufSiz(MPV mpv, Sint32 *bsize, Sint32 *delay, Sint32 *nbyte);
Sint32 MPV_GetLinkFlg(MPV mpv, Sint32 *closed_gop, Sint32 *broken_link);
Sint32 MPV_IsEmptyBpic(Sint8 *adr, Sint32 len, Sint32 nmb); /* a B picture of nmb macroblocks that are all skipped */
void MPV_SetUsrSj(MPV mpv, Sint32 level, SJ sj, MPV_UDFN func, void *obj);
void MPV_SetPicUsrBuf(MPV mpv, Sint8 *buf, Sint32 bsize);
MPV_DLM MPV_CheckDelim(Sint8 *buf);
Sint8 *MPV_BsearchDelim(Sint8 *buf, Sint32 len, Sint32 mask);
Sint8 *MPV_SearchDelim(Sint8 *buf, Sint32 len, Sint32 mask);
Sint8 *MPV_CopyStm(Sint8 *dst, Sint8 *src, Sint32 len, Sint32 mask);
Sint32 MPV_GoNextDelimSj(SJ sj);
Sint32 MPV_MoveChunk(SJ sj, Sint32 id, Sint32 nbyte);

/* MPV's own */
extern const Char8 MPVLIB_version_str[];
extern MPV_ERRINF mpverrinf;
void MPVERR_Init(void);
void MPVERR_InitErrInf(MPV_ERRINF *errinf);
Sint32 MPVERR_SetCode(MPV mpv, Sint32 ecode);
void MPVFRM_Init(void);
void MPVHDEC_Init(void);
void *MPVLIB_ConvIix(void *adr);
void *MPVLIB_ConvOix(void *adr);
Sint32 MPVLIB_CheckHn(MPV mpv);
void MPVM2V_Init(void);
void MPVM2V_Finish(void);
M2V MPVM2V_Create(MPV mpv);
void MPVM2V_Destroy(MPV mpv);
Sint32 MPVM2V_DecodePicAtr(MPV mpv, SJ sj);

#endif
