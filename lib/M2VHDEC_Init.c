/* CRI M2V's header decoder: it reads the sequence, GOP and picture headers, their extensions and user data off
   a stream joint, keeps them in the handle and works the picture's attributes out from them. */
#include "cri_m2v.h"
#include "cri_mpv.h"
#include "stddef.h"
#include "string.h"

/* The bit reader. p walks the stream four bytes at a time, big-endian; cur holds the bits still to read at its
   top, nxt the next four bytes, and pos how many bits of the word cur came from are used up. */
#define BS_LOAD(w)                          \
    w = *p++;                               \
    w <<= 8;                                \
    w |= (Uint8)*p++;                       \
    w <<= 8;                                \
    w |= (Uint8)*p++;                       \
    w <<= 8;                                \
    w |= (Uint8)*p++

#define BS_INIT(buf)                        \
    p = (Sint8 *)((Uint32)(buf) & ~3);      \
    pos = ((buf) - p) * 8;                  \
    BS_LOAD(cur);                           \
    BS_LOAD(nxt)

/* the next whole word, of n bits */
#define BS_GETWORD(dst, n)                              \
    cur <<= pos;                                        \
    if (pos != 0) {                                     \
        dst = cur | (nxt >> ((n) - pos));               \
        cur = nxt << pos;                               \
    } else {                                            \
        dst = cur;                                      \
        cur = nxt;                                      \
    }                                                   \
    BS_LOAD(nxt)

/* the 32-bit start code */
#define BS_GETCODE(dst) BS_GETWORD(dst, 32)

/* the next n bits, n under 32 */
#define BS_GET(dst, n)                                  \
    if (pos >= 32 - (n)) {                              \
        pos -= 32 - (n);                                \
        if (pos != 0) {                                 \
            cur |= nxt >> ((n) - pos);                  \
            dst = cur >> (32 - (n));                    \
            cur = nxt << pos;                           \
        } else {                                        \
            dst = cur >> (32 - (n));                    \
            cur = nxt;                                  \
        }                                               \
        BS_LOAD(nxt);                                   \
    } else {                                            \
        dst = cur >> (32 - (n));                        \
        cur <<= (n);                                    \
        pos += (n);                                     \
    }

/* past a byte */
#define BS_SKIP8()                                      \
    pos += 8;                                           \
    if (pos >= 32) {                                    \
        pos -= 32;                                      \
        cur = nxt << pos;                               \
        BS_LOAD(nxt);                                   \
    } else {                                            \
        cur <<= 8;                                      \
    }

/* where reading stopped, with the 64 bits cur and nxt hold given back */
#define BS_END(buf) ((buf) + (pos + (p - (buf)) * 8 - 64 + 7) / 8)

/* the extensions' identifiers */
#define M2VHDEC_EXT_SEQ 1
#define M2VHDEC_EXT_SEQDISP 2
#define M2VHDEC_EXT_QMAT 3
#define M2VHDEC_EXT_COPYRIGHT 4
#define M2VHDEC_EXT_SEQSCAL 5
#define M2VHDEC_EXT_PICDISP 7
#define M2VHDEC_EXT_PICCODING 8
#define M2VHDEC_EXT_PICSPSCAL 9
#define M2VHDEC_EXT_PICTMSCAL 10

static const Char8 space[] = "                                                            ";
static const double val_picrate[16] = {
    1.0, 23.976, 24.0, 25.0, 29.97, 30.0, 50.0, 59.94, 60.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
};
static const Sint32 tbl_block_count[4] = {0, 6, 8, 12};
static const double val_dar[16] = {
    1.0, 1.0, 3.0 / 4.0, 9.0 / 16.0, 1.0 / 2.21, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
};
static const Sint8 tbl_repeatfield_num[2][2][2] = {{{0, 0}, {1, 1}}, {{0, 0}, {2, 4}}};

static void m2vhdec_SetPicAtr(M2V m2v);
static void m2vhdec_ParseSj(M2V m2v, SJ sj);
static void resetQuantiserMatrix(M2V_HDR *hdr);
static void calcHvSize(M2V_HDR *hdr);
static void calcDarSar(M2V_HDR *hdr);
static void calcNumberOfFrameCentreOffsets(M2V_HDR *hdr);
static void calcPictureCodingExt(M2V_HDR *hdr);
static void calcQuantMatrix(M2V_HDR *hdr);
static Sint8 *parseShc(M2V m2v, Sint8 *buf);
static Sint8 *parseSec(M2V m2v, Sint8 *buf);
static Sint8 *parseUdsc(M2V m2v, Sint8 *buf);
static void m2vhdec_AnalyUd(M2V m2v, Sint8 *buf, Sint32 size);
static Sint8 *parseEsc(M2V m2v, Sint8 *buf);
static Sint8 *parseGsc(M2V m2v, Sint8 *buf);
static Sint8 *parsePsc(M2V m2v, Sint8 *buf);

void M2VHDEC_Init(void)
{
    Sint32 i;
    Sint32 sum;

    /* the sum is never used */
    sum = 0;
    for (i = 0; i < 64; i++) {
        sum += i;
    }
}

void M2VHDEC_InitHn(M2V m2v)
{
    M2V_HDR *hdr = &m2v->hdr;

    memset(hdr, 0, sizeof(M2V_HDR));
    hdr->unused15 = 0;
    hdr->unused16 = 0;
    hdr->unused17 = 0;
    hdr->unused18 = 0;
    hdr->unused19 = 0;
    hdr->level = 0;
    hdr->unused21 = 0;
    hdr->field_count = 0;
    hdr->closed_gop = 0;
    hdr->broken_link = 1;
}

void m2v_SetUsrSj(M2V m2v, Sint32 level, SJ sj, M2V_UDFN func, void *obj)
{
    M2V_USRSJ *usrsj = &m2v->usrsj[level];

    usrsj->sj = sj;
    usrsj->func = func;
    usrsj->obj = obj;
}

void m2v_SetPicUsrBuf(M2V m2v, Sint8 *buf, Sint32 bsize)
{
    M2V_PICUSR *picusr = &m2v->picusr;

    picusr->buf = buf;
    picusr->bsize = bsize;
    picusr->len = 0;
}

void m2v_GetPicUsr(M2V m2v, Sint8 **buf, Sint32 *len)
{
    M2V_PICUSR *picusr = &m2v->picusr;

    if (buf != NULL) {
        *buf = picusr->buf;
    }
    if (len != NULL) {
        *len = picusr->len;
    }
}

void m2v_DecodePicAtr(M2V m2v, SJ sj)
{
    if (M2VLIB_CheckHn(m2v) != 0) {
        M2VERR_SetCode(NULL, M2V_ERR_PICATR);
        return;
    }
    m2vhdec_ParseSj(m2v, sj);
    m2vhdec_SetPicAtr(m2v);
}

static void m2vhdec_SetPicAtr(M2V m2v)
{
    M2V_HDR *hdr = &m2v->hdr;
    M2V_PICATR *picatr = &m2v->picatr;

    picatr->width = hdr->horizontal_size;
    picatr->height = hdr->vertical_size;
    picatr->mb_width = hdr->mb_width;
    picatr->mb_height = hdr->mb_height;
    picatr->frame_rate_code = hdr->frame_rate_code;
    picatr->temporal_reference = hdr->temporal_reference;
    picatr->picture_coding_type = hdr->picture_coding_type;
    picatr->drop_frame_flag = hdr->drop_frame_flag;
    picatr->time_code_hours = hdr->time_code_hours;
    picatr->time_code_minutes = hdr->time_code_minutes;
    picatr->time_code_seconds = hdr->time_code_seconds;
    picatr->time_code_pictures = hdr->time_code_pictures;
    picatr->gop_count = hdr->gsc_count;
    picatr->seq_count = hdr->shc_count;
    picatr->picture_structure = hdr->picture_structure;
    picatr->chroma_format = hdr->chroma_format;
    picatr->progressive_frame = hdr->progressive_frame;
    picatr->top_field_first = hdr->top_field_first;
    picatr->repeat_first_field = hdr->repeat_first_field;
    picatr->progressive_sequence = hdr->progressive_sequence;
    picatr->field_count = tbl_repeatfield_num[hdr->progressive_sequence][hdr->repeat_first_field][hdr->top_field_first];
}

static void m2vhdec_ParseSj(M2V m2v, SJ sj)
{
    SJCK ck;
    SJCK ck2;
    Uint32 delim;
    Sint8 *end;

    while ((delim = MPV_GoNextDelimSj(sj)) != 0) {
        sj->vtbl->GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
        end = NULL;
        switch (delim) {
        case MPV_DLM_SHC:
            end = parseShc(m2v, ck.data);
            break;
        case MPV_DLM_SEC:
            end = parseSec(m2v, ck.data);
            break;
        case MPV_DLM_UDSC:
            end = parseUdsc(m2v, ck.data);
            break;
        case MPV_DLM_ESC:
            end = parseEsc(m2v, ck.data);
            break;
        case MPV_DLM_GSC:
            end = parseGsc(m2v, ck.data);
            break;
        case MPV_DLM_PSC:
            end = parsePsc(m2v, ck.data);
            break;
        }
        if (end == NULL) {
            sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck);
            return;
        }
        SJ_SplitChunk(&ck, end - ck.data, &ck, &ck2);
        sj->vtbl->PutChunk(sj, SJ_LIN_FREE, &ck);
        sj->vtbl->UngetChunk(sj, SJ_LIN_DATA, &ck2);
    }
}

static void resetQuantiserMatrix(M2V_HDR *hdr)
{
}

static void calcHvSize(M2V_HDR *hdr)
{
    Sint32 width;
    Sint32 height;

    hdr->horizontal_size = (hdr->horizontal_size_extension << 12) | hdr->horizontal_size_value;
    hdr->vertical_size = (hdr->vertical_size_extension << 12) | hdr->vertical_size_value;
    hdr->mb_width = (hdr->horizontal_size + 15) >> 4;
    if (hdr->progressive_sequence == 1) {
        hdr->mb_height = (hdr->vertical_size + 15) >> 4;
    } else if (hdr->picture_structure == 3) {
        hdr->mb_height = ((hdr->vertical_size + 31) >> 5) * 2;
    } else {
        hdr->mb_height = (hdr->vertical_size + 31) >> 5;
    }
    width = hdr->mb_width * 16;
    height = hdr->mb_height * 16;
    hdr->luma_width = width;
    hdr->luma_height = height;
    if (hdr->chroma_format != 3) {
        width >>= 1;
    }
    if (hdr->chroma_format == 1) {
        height >>= 1;
    }
    hdr->chroma_width = width;
    hdr->chroma_height = height;
}

static void calcDarSar(M2V_HDR *hdr)
{
    double dar;

    if (hdr->aspect_ratio_information == 1) {
        hdr->dar = (double)hdr->horizontal_size / (double)hdr->vertical_size;
        hdr->sar = 1.0;
        return;
    }
    dar = val_dar[hdr->aspect_ratio_information];
    hdr->dar = dar;
    if (hdr->display_horizontal_size != 0 && hdr->display_vertical_size != 0) {
        hdr->sar = dar * hdr->display_horizontal_size / hdr->display_vertical_size;
    } else {
        hdr->sar = hdr->dar * hdr->horizontal_size / hdr->vertical_size;
    }
}

static void calcNumberOfFrameCentreOffsets(M2V_HDR *hdr)
{
    if (hdr->progressive_sequence == 1 || hdr->picture_structure == 1 || hdr->picture_structure == 2) {
        hdr->number_of_frame_centre_offsets = 1;
    } else if (hdr->repeat_first_field == 1) {
        hdr->number_of_frame_centre_offsets = 3;
    } else {
        hdr->number_of_frame_centre_offsets = 2;
    }
}

static void calcPictureCodingExt(M2V_HDR *hdr)
{
    static const Sint32 tbl_dc_dct_pred_reset[4] = {128, 256, 512, 1024};
    static const Sint32 tbl_intra_dc_mult[4] = {8, 4, 2, 1};
    Sint32 n;

    if (hdr->picture_structure == 3) {
        hdr->field_count = 0;
        hdr->field_parity = 0;
    } else {
        n = hdr->field_count;
        hdr->field_count = n + 1;
        hdr->field_parity = n % 2;
    }
    hdr->dc_dct_pred_reset = tbl_dc_dct_pred_reset[hdr->intra_dc_precision];
    hdr->intra_dc_mult = tbl_intra_dc_mult[hdr->intra_dc_precision];
}

static void calcQuantMatrix(M2V_HDR *hdr)
{
}

static Sint8 *parseShc(M2V m2v, Sint8 *buf)
{
    M2V_HDR *hdr = &m2v->hdr;
    Sint8 *p;
    Sint32 pos;
    Uint32 cur;
    Uint32 nxt;
    Sint32 i;
    Sint32 j;

    hdr->level = M2V_LEVEL_SEQ;
    hdr->shc_count++;
    resetQuantiserMatrix(hdr);
    BS_INIT(buf);
    BS_GETCODE(hdr->sequence_header_code);
    BS_GET(hdr->horizontal_size_value, 12);
    BS_GET(hdr->vertical_size_value, 12);
    BS_GET(hdr->aspect_ratio_information, 4);
    BS_GET(hdr->frame_rate_code, 4);
    BS_GET(hdr->bit_rate_value, 18);
    BS_GET(hdr->marker_bit, 1);
    BS_GET(hdr->vbv_buffer_size_value, 10);
    BS_GET(hdr->constrained_parameters_flag, 1);
    BS_GET(hdr->load_intra_quantiser_matrix, 1);
    if (hdr->load_intra_quantiser_matrix != 0) {
        for (i = 0; i < 64; i++) {
            BS_SKIP8();
        }
    }
    BS_GET(hdr->load_non_intra_quantiser_matrix, 1);
    if (hdr->load_non_intra_quantiser_matrix != 0) {
        for (j = 0; j < 64; j++) {
            BS_SKIP8();
        }
    }
    calcHvSize(hdr);
    calcDarSar(hdr);
    calcQuantMatrix(hdr);
    hdr->next_delim = MPV_DLM_ESC;
    hdr->next_extid = M2VHDEC_EXT_SEQ;
    return BS_END(buf);
}

static Sint8 *parseSec(M2V m2v, Sint8 *buf)
{
    M2V_HDR *hdr = &m2v->hdr;
    Sint8 *p;
    Sint32 pos;
    Uint32 cur;
    Uint32 nxt;

    hdr->level = M2V_LEVEL_SEQ;
    hdr->sec_count++;
    BS_INIT(buf);
    BS_GETCODE(hdr->sequence_end_code);
    hdr->next_delim = 0;
    hdr->next_extid = 0;
    return BS_END(buf);
}

/* user data: its bytes up to the next start code prefix go to m2vhdec_AnalyUd */
static Sint8 *parseUdsc(M2V m2v, Sint8 *buf)
{
    M2V_HDR *hdr = &m2v->hdr;
    Sint8 *p;
    Sint32 pos;
    Uint32 cur;
    Uint32 nxt;
    Sint32 nbit;
    Sint32 len;
    Uint32 code;

    hdr->udsc_count++;
    nbit = 32;
    BS_INIT(buf);
    BS_GETWORD(hdr->user_data_start_code, nbit);
    for (len = 0; len <= 0xFFFFF; len++) {
        code = cur >> 8;
        if (pos > 8) {
            code |= nxt >> (40 - pos);
        }
        if (code == 1) {
            break;
        }
        BS_SKIP8();
    }
    m2vhdec_AnalyUd(m2v, buf, len + 4);
    return BS_END(buf);
}

static void m2vhdec_AnalyUd(M2V m2v, Sint8 *buf, Sint32 size)
{
    Sint32 level = m2v->hdr.level;
    SJ sj = m2v->usrsj[level].sj;
    SJCK ck;
    SJCK ck2;
    Sint32 len;

    if (sj != NULL) {
        sj->vtbl->GetChunk(sj, SJ_LIN_FREE, size, &ck);
        memcpy(ck.data, buf, ck.len);
        sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
        if (ck.len < size) {
            sj->vtbl->GetChunk(sj, SJ_LIN_FREE, size - ck.len, &ck2);
            memcpy(ck2.data, buf + ck.len, ck2.len);
            sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck2);
        }
        if (m2v->usrsj[level].func != NULL) {
            m2v->usrsj[level].func(m2v->usrsj[level].obj, level);
        }
    }
    if (level == M2V_LEVEL_PIC && m2v->picusr.buf != NULL) {
        len = m2v->picusr.bsize;
        if (size < len) {
            len = size;
        }
        m2v->picusr.len = len;
        memcpy(m2v->picusr.buf, buf, len);
    }
}

/* an extension: the fields of the one its identifier names */
static Sint8 *parseEsc(M2V m2v, Sint8 *buf)
{
    M2V_HDR *hdr = &m2v->hdr;
    Sint8 *p;
    Sint32 pos;
    Uint32 cur;
    Uint32 nxt;
    Sint32 i;
    Sint32 j;
    Sint32 k;
    Sint32 l;
    Sint32 m;

    hdr->esc_count++;
    BS_INIT(buf);
    BS_GETCODE(hdr->extension_start_code);
    BS_GET(hdr->extension_start_code_identifier, 4);
    /* nothing comes of these tests: what they set is not read */
    if (hdr->level != M2V_LEVEL_SEQ && (hdr->extension_start_code_identifier == M2VHDEC_EXT_SEQ ||
        hdr->extension_start_code_identifier == M2VHDEC_EXT_SEQDISP)) {
        i = 0;
        j = 0;
    } else if (hdr->level != M2V_LEVEL_SEQ && hdr->extension_start_code_identifier != M2VHDEC_EXT_SEQSCAL) {
        i = 0;
        j = 0;
    } else if (hdr->level == M2V_LEVEL_PIC && hdr->extension_start_code_identifier == M2VHDEC_EXT_SEQSCAL) {
        i = 0;
        j = 0;
    }
    switch (hdr->extension_start_code_identifier) {
    case M2VHDEC_EXT_SEQ:
        BS_GET(hdr->profile_and_level_indication, 8);
        BS_GET(hdr->progressive_sequence, 1);
        BS_GET(hdr->chroma_format, 2);
        BS_GET(hdr->horizontal_size_extension, 2);
        BS_GET(hdr->vertical_size_extension, 2);
        BS_GET(hdr->bit_rate_extension, 12);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->vbv_buffer_size_extension, 8);
        BS_GET(hdr->low_delay, 1);
        BS_GET(hdr->frame_rate_extension_n, 2);
        BS_GET(hdr->frame_rate_extension_d, 5);
        hdr->block_count = tbl_block_count[hdr->chroma_format];
        calcHvSize(hdr);
        calcDarSar(hdr);
        hdr->bit_rate = (hdr->bit_rate_extension << 18) | hdr->bit_rate_value;
        hdr->vbv_buffer_size = (hdr->vbv_buffer_size_extension << 10) | hdr->vbv_buffer_size_value;
        hdr->picture_rate = val_picrate[hdr->frame_rate_code];
        hdr->frame_rate = hdr->picture_rate * (hdr->frame_rate_extension_n + 1) / (hdr->frame_rate_extension_d + 1);
        break;
    case M2VHDEC_EXT_SEQDISP:
        BS_GET(hdr->video_format, 3);
        BS_GET(hdr->colour_description, 1);
        if (hdr->colour_description != 0) {
            BS_GET(hdr->colour_primaries, 8);
            BS_GET(hdr->transfer_characteristics, 8);
            BS_GET(hdr->matrix_coefficients, 8);
        }
        BS_GET(hdr->display_horizontal_size, 14);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->display_vertical_size, 14);
        calcDarSar(hdr);
        break;
    case M2VHDEC_EXT_QMAT:
        BS_GET(hdr->load_intra_quantiser_matrix, 1);
        if (hdr->load_intra_quantiser_matrix != 0) {
            for (i = 0; i < 64; i++) {
                BS_SKIP8();
            }
        }
        BS_GET(hdr->load_non_intra_quantiser_matrix, 1);
        if (hdr->load_non_intra_quantiser_matrix != 0) {
            for (j = 0; j < 64; j++) {
                BS_SKIP8();
            }
        }
        BS_GET(hdr->load_chroma_intra_quantiser_matrix, 1);
        if (hdr->load_chroma_intra_quantiser_matrix != 0) {
            for (k = 0; k < 64; k++) {
                BS_SKIP8();
            }
        }
        BS_GET(hdr->load_chroma_non_intra_quantiser_matrix, 1);
        if (hdr->load_chroma_non_intra_quantiser_matrix != 0) {
            for (l = 0; l < 64; l++) {
                BS_SKIP8();
            }
        }
        calcQuantMatrix(hdr);
        break;
    case M2VHDEC_EXT_COPYRIGHT:
        BS_GET(hdr->copyright_flag, 1);
        BS_GET(hdr->copyright_identifier, 8);
        BS_GET(hdr->original_or_copy, 1);
        BS_GET(hdr->reserved_data, 7);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->copyright_number_1, 20);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->copyright_number_2, 22);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->copyright_number_3, 22);
        break;
    case M2VHDEC_EXT_SEQSCAL:
        hdr->has_seq_scalable = 1;
        BS_GET(hdr->scalable_mode, 2);
        BS_GET(hdr->layer_id, 4);
        if (hdr->scalable_mode == 1) {
            BS_GET(hdr->lower_layer_prediction_horizontal_size, 14);
            BS_GET(hdr->marker_bit, 1);
            BS_GET(hdr->lower_layer_prediction_vertical_size, 14);
            BS_GET(hdr->horizontal_subsampling_factor_m, 5);
            BS_GET(hdr->horizontal_subsampling_factor_n, 5);
            BS_GET(hdr->vertical_subsampling_factor_m, 5);
            BS_GET(hdr->vertical_subsampling_factor_n, 5);
        } else if (hdr->scalable_mode == 3) {
            BS_GET(hdr->picture_mux_enable, 1);
            if (hdr->picture_mux_enable != 0) {
                BS_GET(hdr->mux_to_progressive_sequence, 1);
            }
            BS_GET(hdr->picture_mux_order, 3);
            BS_GET(hdr->picture_mux_factor, 3);
        }
        break;
    case M2VHDEC_EXT_PICDISP:
        calcNumberOfFrameCentreOffsets(hdr);
        for (m = 0; m < hdr->number_of_frame_centre_offsets; m++) {
            BS_GET(hdr->frame_centre_horizontal_offset[m], 16);
            BS_GET(hdr->marker_bit, 1);
            BS_GET(hdr->frame_centre_vertical_offset[m], 16);
            BS_GET(hdr->marker_bit, 1);
        }
        break;
    case M2VHDEC_EXT_PICCODING:
        BS_GET(hdr->f_code[0][0], 4);
        BS_GET(hdr->f_code[0][1], 4);
        BS_GET(hdr->f_code[1][0], 4);
        BS_GET(hdr->f_code[1][1], 4);
        BS_GET(hdr->intra_dc_precision, 2);
        BS_GET(hdr->picture_structure, 2);
        BS_GET(hdr->top_field_first, 1);
        BS_GET(hdr->frame_pred_frame_dct, 1);
        BS_GET(hdr->concealment_motion_vectors, 1);
        BS_GET(hdr->q_scale_type, 1);
        BS_GET(hdr->intra_vlc_format, 1);
        BS_GET(hdr->alternate_scan, 1);
        BS_GET(hdr->repeat_first_field, 1);
        BS_GET(hdr->chroma_420_type, 1);
        BS_GET(hdr->progressive_frame, 1);
        BS_GET(hdr->composite_display_flag, 1);
        if (hdr->composite_display_flag != 0) {
            BS_GET(hdr->v_axis, 1);
            BS_GET(hdr->field_sequence, 3);
            BS_GET(hdr->sub_carrier, 1);
            BS_GET(hdr->burst_amplitude, 7);
            BS_GET(hdr->sub_carrier_phase, 8);
        }
        calcHvSize(hdr);
        calcPictureCodingExt(hdr);
        break;
    case M2VHDEC_EXT_PICSPSCAL:
        hdr->has_pic_spatial_scalable = 1;
        BS_GET(hdr->lower_layer_temporal_reference, 10);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->lower_layer_horizontal_offset, 15);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->lower_layer_vertical_offset, 15);
        BS_GET(hdr->spatial_temporal_weight_code_table_index, 2);
        BS_GET(hdr->lower_layer_progressive_frame, 1);
        BS_GET(hdr->lower_layer_deinterlaced_field_select, 1);
        break;
    case M2VHDEC_EXT_PICTMSCAL:
        BS_GET(hdr->reference_select_code, 2);
        BS_GET(hdr->forward_temporal_reference, 10);
        BS_GET(hdr->marker_bit, 1);
        BS_GET(hdr->backward_temporal_reference, 10);
        break;
    }
    hdr->next_delim = 0;
    hdr->next_extid = 0;
    return BS_END(buf);
}

static Sint8 *parseGsc(M2V m2v, Sint8 *buf)
{
    M2V_HDR *hdr = &m2v->hdr;
    Sint8 *p;
    Sint32 pos;
    Uint32 cur;
    Uint32 nxt;

    hdr->level = M2V_LEVEL_GOP;
    hdr->gsc_count++;
    BS_INIT(buf);
    BS_GETCODE(hdr->group_start_code);
    BS_GET(hdr->drop_frame_flag, 1);
    BS_GET(hdr->time_code_hours, 5);
    BS_GET(hdr->time_code_minutes, 6);
    BS_GET(hdr->marker_bit, 1);
    BS_GET(hdr->time_code_seconds, 6);
    BS_GET(hdr->time_code_pictures, 6);
    BS_GET(hdr->closed_gop, 1);
    BS_GET(hdr->broken_link, 1);
    return BS_END(buf);
}

static Sint8 *parsePsc(M2V m2v, Sint8 *buf)
{
    M2V_HDR *hdr = &m2v->hdr;
    Sint8 *p;
    Sint32 pos;
    Uint32 cur;
    Uint32 nxt;
    Uint32 type;

    hdr->level = M2V_LEVEL_PIC;
    hdr->psc_count++;
    BS_INIT(buf);
    BS_GETCODE(hdr->picture_start_code);
    BS_GET(hdr->temporal_reference, 10);
    BS_GET(hdr->picture_coding_type, 3);
    BS_GET(hdr->vbv_delay, 16);
    type = hdr->picture_coding_type;
    if (type == 2 || type == 3) {
        BS_GET(hdr->full_pel_forward_vector, 1);
        BS_GET(hdr->forward_f_code, 3);
    }
    if (type == 3) {
        BS_GET(hdr->full_pel_backward_vector, 1);
        BS_GET(hdr->backward_f_code, 3);
    }
    for (;;) {
        BS_GET(hdr->extra_bit_picture, 1);
        if (hdr->extra_bit_picture == 0) {
            break;
        }
        BS_GET(hdr->extra_information_picture, 8);
    }
    hdr->pic_count[type]++;
    hdr->next_delim = MPV_DLM_ESC;
    hdr->next_extid = M2VHDEC_EXT_PICCODING;
    return BS_END(buf);
}
