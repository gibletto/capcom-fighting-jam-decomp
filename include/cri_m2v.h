/* CRI M2V: the MPEG-2 video decoder MPV hands its streams to. Its calls go through a table of routines M2V_Setup
   fills, and each handle keeps the stream's headers as the decoder last read them. */
#ifndef CRI_M2V_H
#define CRI_M2V_H

#include "cri_xpt.h"
#include "cri_sj.h"

typedef void (*M2V_ERRFN)(void *obj, Sint32 ecode);

/* the last error, and who to tell */
typedef struct {
    M2V_ERRFN func;
    void *obj;
    Sint32 code;
    Sint32 unused1;
    Sint32 unused2;
} M2V_ERRINF;

/* MPEG-2's codes the attributes give as they are */
typedef enum {
    M2V_FRC_23_976 = 1,
    M2V_FRC_24 = 2,
    M2V_FRC_25 = 3,
    M2V_FRC_29_97 = 4,
    M2V_FRC_30 = 5,
    M2V_FRC_50 = 6,
    M2V_FRC_59_94 = 7,
    M2V_FRC_60 = 8
} M2V_FRC;
typedef enum {
    M2V_PCT_I = 1,
    M2V_PCT_P = 2,
    M2V_PCT_B = 3,
    M2V_PCT_D = 4
} M2V_PCT;
typedef enum {
    M2V_PS_TOP = 1,
    M2V_PS_BOTTOM = 2,
    M2V_PS_FRAME = 3
} M2V_PS;
typedef enum {
    M2V_CF_420 = 1,
    M2V_CF_422 = 2,
    M2V_CF_444 = 3
} M2V_CF;

/* the type of two attributes MWSFD reads as the chroma position: an enumeration, with these two values among its
   defaults */
typedef enum {
    M2V_UNUSED_0 = 0,
    M2V_UNUSED_1 = 1
} M2V_UNUSED;

/* a picture's attributes, from its sequence, GOP and picture headers */
typedef struct {
    Sint32 width;
    Sint32 height;
    Sint32 mb_width;
    Sint32 mb_height;
    M2V_FRC frame_rate_code;
    Sint32 temporal_reference;
    M2V_PCT picture_coding_type;
    Sint32 drop_frame_flag;
    Sint32 time_code_hours;
    Sint32 time_code_minutes;
    Sint32 time_code_seconds;
    Sint32 time_code_pictures;
    Sint32 gop_count; /* the GOP headers read so far */
    Sint32 seq_count; /* the sequence headers read so far */
    M2V_PS picture_structure;
    M2V_CF chroma_format;
    Sint32 progressive_frame;
    Sint32 top_field_first;
    Sint32 repeat_first_field;
    M2V_UNUSED unused1;
    M2V_UNUSED unused2;
    Sint32 progressive_sequence;
    Sint32 field_count; /* the fields the picture shows for */
} M2V_PICATR;

/* the conditions a handle decodes under */
#define M2V_COND_NUM 16
#define M2V_COND_MBCBFN 8 /* the routine called for each macroblock */

/* the stream's headers as last read: MPEG-2's own fields, then the decoder's figures from them */
typedef struct {
    Uint32 sequence_header_code;
    Uint32 horizontal_size_value;
    Uint32 vertical_size_value;
    Uint32 aspect_ratio_information;
    Uint32 frame_rate_code;
    Uint32 bit_rate_value;
    Uint32 marker_bit;
    Uint32 vbv_buffer_size_value;
    Uint32 constrained_parameters_flag;
    Uint32 load_intra_quantiser_matrix;
    Uint32 load_non_intra_quantiser_matrix;
    Uint32 sequence_end_code;
    Uint32 user_data_start_code;
    Uint32 extension_start_code;
    Sint32 number_of_frame_centre_offsets;
    Sint32 unused1;
    Uint32 extension_start_code_identifier;
    Uint32 profile_and_level_indication;
    Uint32 progressive_sequence;
    Uint32 chroma_format;
    Uint32 horizontal_size_extension;
    Uint32 vertical_size_extension;
    Uint32 bit_rate_extension;
    Uint32 vbv_buffer_size_extension;
    Uint32 low_delay;
    Uint32 frame_rate_extension_n;
    Uint32 frame_rate_extension_d;
    Uint32 video_format;
    Uint32 colour_description;
    Uint32 colour_primaries;
    Uint32 transfer_characteristics;
    Uint32 matrix_coefficients;
    Uint32 display_horizontal_size;
    Uint32 display_vertical_size;
    Uint32 scalable_mode;
    Uint32 layer_id;
    Uint32 lower_layer_prediction_horizontal_size;
    Uint32 lower_layer_prediction_vertical_size;
    Uint32 horizontal_subsampling_factor_m;
    Uint32 horizontal_subsampling_factor_n;
    Uint32 vertical_subsampling_factor_m;
    Uint32 vertical_subsampling_factor_n;
    Uint32 picture_mux_enable;
    Uint32 mux_to_progressive_sequence;
    Uint32 picture_mux_order;
    Uint32 picture_mux_factor;
    Uint32 group_start_code;
    Uint32 drop_frame_flag;
    Uint32 time_code_hours;
    Uint32 time_code_minutes;
    Uint32 time_code_seconds;
    Uint32 time_code_pictures;
    Uint32 closed_gop;
    Uint32 broken_link;
    Uint32 picture_start_code;
    Uint32 temporal_reference;
    Uint32 picture_coding_type;
    Uint32 vbv_delay;
    Uint32 full_pel_forward_vector;
    Uint32 forward_f_code;
    Uint32 full_pel_backward_vector;
    Uint32 backward_f_code;
    Uint32 extra_bit_picture;
    Uint32 extra_information_picture;
    Sint32 unused2;
    Uint32 f_code[2][2];
    Uint32 intra_dc_precision;
    Uint32 picture_structure;
    Uint32 top_field_first;
    Uint32 frame_pred_frame_dct;
    Uint32 concealment_motion_vectors;
    Uint32 q_scale_type;
    Uint32 intra_vlc_format;
    Uint32 alternate_scan;
    Uint32 repeat_first_field;
    Uint32 chroma_420_type;
    Uint32 progressive_frame;
    Uint32 composite_display_flag;
    Uint32 v_axis;
    Uint32 field_sequence;
    Uint32 sub_carrier;
    Uint32 burst_amplitude;
    Uint32 sub_carrier_phase;
    Uint32 load_chroma_intra_quantiser_matrix;
    Uint32 load_chroma_non_intra_quantiser_matrix;
    Uint32 frame_centre_horizontal_offset[3];
    Uint32 frame_centre_vertical_offset[3];
    Uint32 reference_select_code;
    Uint32 forward_temporal_reference;
    Uint32 backward_temporal_reference;
    Uint32 lower_layer_temporal_reference;
    Uint32 lower_layer_horizontal_offset;
    Uint32 lower_layer_vertical_offset;
    Uint32 spatial_temporal_weight_code_table_index;
    Uint32 lower_layer_progressive_frame;
    Uint32 lower_layer_deinterlaced_field_select;
    Uint32 copyright_flag;
    Uint32 copyright_identifier;
    Uint32 original_or_copy;
    Uint32 reserved_data;
    Uint32 copyright_number_1;
    Uint32 copyright_number_2;
    Uint32 copyright_number_3;
    Sint32 unused3[67];
    Uint32 horizontal_size;
    Uint32 vertical_size;
    Sint32 mb_width;
    Sint32 mb_height;
    double dar;
    double sar;
    double picture_rate;
    double frame_rate;
    Sint32 bit_rate;
    Sint32 vbv_buffer_size;
    Sint32 unused4[10];
    Sint32 next_delim;          /* the start code expected next: an extension after a sequence or picture header */
    Sint32 next_extid;          /* and which extension */
    Sint32 has_seq_scalable;    /* a sequence scalable extension came */
    Sint32 has_pic_spatial_scalable; /* a picture spatial scalable extension came */
    Sint32 block_count;
    Sint32 unused9[12];
    Sint32 dc_dct_pred_reset;
    Sint32 unused10[3];
    Sint32 intra_dc_mult;
    Sint32 unused11[36];
    Sint32 luma_width;
    Sint32 luma_height;
    Sint32 chroma_width;
    Sint32 chroma_height;
    Sint32 field_parity;
    Sint32 field_count;         /* field pictures since the last frame picture */
    Sint32 unused14[40];
    Sint32 unused15;
    Sint32 unused16;
    Sint32 unused17;
    Sint32 unused18;
    Sint32 unused19;
    Sint32 level;               /* M2V_LEVEL_*: the header last read, which user data belongs to */
    Sint32 unused21;
    Sint32 shc_count;
    Sint32 sec_count;
    Sint32 udsc_count;
    Sint32 esc_count;
    Sint32 gsc_count;
    Sint32 psc_count;
    Sint32 pic_count[4];        /* pictures read, by picture_coding_type */
    Sint32 unused22[21];
} M2V_HDR;

/* where the user data after one level of header goes: into a joint, and to a routine told the level */
typedef void (*M2V_UDFN)(void *obj, Sint32 level);

typedef struct {
    SJ sj;
    M2V_UDFN func;
    void *obj;
} M2V_USRSJ;

/* where a picture's user data goes */
typedef struct {
    Sint8 *buf;
    Sint32 bsize;
    Sint32 len;
} M2V_PICUSR;

/* the header levels user data can follow */
#define M2V_LEVEL_SEQ 1
#define M2V_LEVEL_GOP 2
#define M2V_LEVEL_PIC 3
#define M2V_LEVEL_NUM 4

/* handle states */
#define M2V_STAT_FREE 1
#define M2V_STAT_USED 2

/* a handle, on 16 bytes */
typedef struct __attribute__((aligned(16))) _m2v_obj {
    Sint32 stat;
    M2V_ERRINF errinf;
    Sint32 cond[M2V_COND_NUM];
    M2V_PICATR picatr;
    Sint32 unused1[16];
    M2V_USRSJ usrsj[M2V_LEVEL_NUM];
    M2V_PICUSR picusr;
    M2V_HDR hdr;
    Sint32 unused2[4];
} M2V_OBJ;

typedef M2V_OBJ *M2V;

/* the work area M2V_Init needs for each handle, after 64 bytes for its alignment */
#define M2V_WKSIZ_OBJ ((sizeof(M2V_OBJ) + 0xFF) & ~0xFF)
#define M2V_WKSIZ_ALIGN 64

/* error codes: a call made with a bad handle (one per call), or a stream that ended where a frame should be */
#define M2V_ERR_DESTROY 0xFF030201
#define M2V_ERR_SETCOND 0xFF030202
#define M2V_ERR_SETERRFUNC 0xFF030203
#define M2V_ERR_GETERRINF 0xFF030204
#define M2V_ERR_SKIPFRM 0xFF03020A
#define M2V_ERR_PICATR 0xFF03020C
#define M2V_ERR_GETBITRATE 0xFF03020D
#define M2V_ERR_GETLINKFLG 0xFF03020E
#define M2V_ERR_GETVBVBUFSIZ 0xFF03020F
#define M2V_ERR_NOFRM 0xFF030305

extern Sint32 m2vapi_issetup;
extern const Char8 *(*m2vapi_GetVersionStr)(void);
extern void (*m2vapi_Init)(Sint32 nobj, void *work, Sint32 wksize);
extern void (*m2vapi_Finish)(void);
extern M2V (*m2vapi_Create)(void);
extern void (*m2vapi_Destroy)(M2V m2v);
extern void (*m2vapi_SetCond)(M2V m2v, Sint32 id, Sint32 val);
extern void (*m2vapi_MbCbFn)(void);
extern void (*m2vapi_SetErrFunc)(M2V m2v, M2V_ERRFN func, void *obj);
extern void (*m2vapi_GetErrInf)(M2V m2v, M2V_ERRINF *errinf);
extern void (*m2vapi_DecodeFrm)(void);
extern void (*m2vapi_SkipFrm)(M2V m2v, SJ sj);
extern void (*m2vapi_SetUsrSj)(M2V m2v, Sint32 level, SJ sj, M2V_UDFN func, void *obj);
extern void (*m2vapi_SetPicUsrBuf)(M2V m2v, Sint8 *buf, Sint32 bsize);
extern void (*m2vapi_GetPicUsr)(M2V m2v, Sint8 **buf, Sint32 *len);
extern void (*m2vapi_DecodePicAtr)(M2V m2v, SJ sj);
extern void (*m2vapi_GetPicAtr)(M2V m2v, M2V_PICATR *picatr);
extern void (*m2vapi_GetBitRate)(M2V m2v, Sint32 *bitrate);
extern void (*m2vapi_GetVbvBufSiz)(M2V m2v, Sint32 *bsize, Sint32 *delay, Sint32 *flag);
extern void (*m2vapi_GetLinkFlg)(M2V m2v, Sint32 *closed_gop, Sint32 *broken_link);

Sint32 M2V_IsSetup(void);
const Char8 *M2V_GetVersionStr(void);
void M2V_Init(Sint32 nobj, void *work, Sint32 wksize);
void M2V_Finish(void);
M2V M2V_Create(void);
void M2V_Destroy(M2V m2v);
void M2V_MbCbFn(void);
void M2V_SetCond(M2V m2v, Sint32 id, Sint32 val);
void M2V_SetErrFunc(M2V m2v, M2V_ERRFN func, void *obj);
void M2V_GetErrInf(M2V m2v, M2V_ERRINF *errinf);
void M2V_DecodeFrm(void);
void M2V_SkipFrm(M2V m2v, SJ sj);
void M2V_SetUsrSj(M2V m2v, Sint32 level, SJ sj, M2V_UDFN func, void *obj);
void M2V_SetPicUsrBuf(M2V m2v, Sint8 *buf, Sint32 bsize);
void M2V_GetPicUsr(M2V m2v, Sint8 **buf, Sint32 *len);
void M2V_DecodePicAtr(M2V m2v, SJ sj);
void M2V_GetPicAtr(M2V m2v, M2V_PICATR *picatr);
void M2V_GetBitRate(M2V m2v, Sint32 *bitrate);
void M2V_GetVbvBufSiz(M2V m2v, Sint32 *bsize, Sint32 *delay, Sint32 *flag);
void M2V_GetLinkFlg(M2V m2v, Sint32 *closed_gop, Sint32 *broken_link);
void M2V_Setup(void);

/* M2V's own */
extern const Char8 M2VLIB_version_str[];
extern M2V_ERRINF m2verrinf;
void M2VERR_Init(void);
void M2VERR_InitErrInf(M2V_ERRINF *errinf);
Sint32 M2VERR_SetCode(M2V m2v, Sint32 ecode);
Sint32 M2VLIB_CheckHn(M2V m2v);
void M2VHDEC_Init(void);
void M2VHDEC_InitHn(M2V m2v);

/* the routines M2V_Setup puts in the table */
const Char8 *m2v_GetVersionStr(void);
void m2v_Init(Sint32 nobj, void *work, Sint32 wksize);
void m2v_Finish(void);
M2V m2v_Create(void);
void m2v_Destroy(M2V m2v);
void m2v_MbCbFn(void);
void m2v_SetCond(M2V m2v, Sint32 id, Sint32 val);
void m2v_SetErrFunc(M2V m2v, M2V_ERRFN func, void *obj);
void m2v_GetErrInf(M2V m2v, M2V_ERRINF *errinf);
void m2v_DecodeFrm(void);
void m2v_SkipFrm(M2V m2v, SJ sj);
void m2v_SetUsrSj(M2V m2v, Sint32 level, SJ sj, M2V_UDFN func, void *obj);
void m2v_SetPicUsrBuf(M2V m2v, Sint8 *buf, Sint32 bsize);
void m2v_GetPicUsr(M2V m2v, Sint8 **buf, Sint32 *len);
void m2v_DecodePicAtr(M2V m2v, SJ sj);
void m2v_GetPicAtr(M2V m2v, M2V_PICATR *picatr);
void m2v_GetBitRate(M2V m2v, Sint32 *bitrate);
void m2v_GetVbvBufSiz(M2V m2v, Sint32 *bsize, Sint32 *delay, Sint32 *flag);
void m2v_GetLinkFlg(M2V m2v, Sint32 *closed_gop, Sint32 *broken_link);

#endif
