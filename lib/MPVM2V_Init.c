/* CRI MPV's use of M2V: each MPV handle has an M2V handle, which reads the picture headers and hands its
   attributes back. */
#include "cri_mpv.h"
#include "stddef.h"

#define MPVM2V_NOBJ 8

static Sint8 mpvm2v_lib_work[MPVM2V_NOBJ * M2V_WKSIZ_OBJ + M2V_WKSIZ_ALIGN];

static void mpvm2v_CopyPicAtr(MPV mpv);

void MPVM2V_Init(void)
{
    M2V_Setup();
    M2V_Init(MPVM2V_NOBJ, mpvm2v_lib_work, sizeof(mpvm2v_lib_work));
}

void MPVM2V_Finish(void)
{
    M2V_Finish();
}

M2V MPVM2V_Create(MPV mpv)
{
    return M2V_Create();
}

void MPVM2V_Destroy(MPV mpv)
{
    M2V_Destroy(mpv->m2v);
}

Sint32 MPVM2V_DecodePicAtr(MPV mpv, SJ sj)
{
    MPV_USRSJ *usrsj;
    Sint32 i;

    if (M2V_IsSetup() != 0) {
        for (i = 0, usrsj = mpv->usrsj; i < MPV_LEVEL_NUM; i++, usrsj++) {
            M2V_SetUsrSj(mpv->m2v, i, usrsj->sj, usrsj->func, usrsj->obj);
        }
        M2V_SetPicUsrBuf(mpv->m2v, mpv->picusr.buf, mpv->picusr.bsize);
        M2V_DecodePicAtr(mpv->m2v, sj);
        M2V_GetPicUsr(mpv->m2v, NULL, &mpv->picusr.len);
        mpvm2v_CopyPicAtr(mpv);
        return 0;
    }
    return -1;
}

/* the picture attributes and the header figures M2V has, into the MPV handle */
static void mpvm2v_CopyPicAtr(MPV mpv)
{
    M2V_PICATR picatr;
    Sint32 bitrate;
    Sint32 bsize;
    Sint32 delay;
    Sint32 flag;
    Sint32 closed_gop;
    Sint32 broken_link;

    M2V_GetPicAtr(mpv->m2v, &picatr);
    M2V_GetBitRate(mpv->m2v, &bitrate);
    M2V_GetVbvBufSiz(mpv->m2v, &bsize, &delay, &flag);
    M2V_GetLinkFlg(mpv->m2v, &closed_gop, &broken_link);
    mpv->picatr.width = picatr.width;
    mpv->picatr.height = picatr.height;
    mpv->picatr.mb_width = picatr.mb_width;
    mpv->picatr.mb_height = picatr.mb_height;
    mpv->picatr.frame_rate_code = picatr.frame_rate_code;
    mpv->picatr.temporal_reference = picatr.temporal_reference;
    mpv->picatr.picture_coding_type = picatr.picture_coding_type;
    mpv->picatr.drop_frame_flag = picatr.drop_frame_flag;
    mpv->picatr.time_code_hours = picatr.time_code_hours;
    mpv->picatr.time_code_minutes = picatr.time_code_minutes;
    mpv->picatr.time_code_seconds = picatr.time_code_seconds;
    mpv->picatr.time_code_pictures = picatr.time_code_pictures;
    mpv->picatr.gop_count = picatr.gop_count;
    mpv->picatr.seq_count = picatr.seq_count;
    mpv->picatr.picture_structure = picatr.picture_structure;
    mpv->picatr.chroma_format = picatr.chroma_format;
    mpv->picatr.progressive_frame = picatr.progressive_frame;
    mpv->picatr.top_field_first = picatr.top_field_first;
    mpv->picatr.repeat_first_field = picatr.repeat_first_field;
    mpv->picatr.unused1 = picatr.unused1;
    mpv->picatr.unused2 = picatr.unused2;
    mpv->picatr.progressive_sequence = picatr.progressive_sequence;
    mpv->picatr.field_count = picatr.field_count;
    mpv->bit_rate = bitrate;
    mpv->vbv_buffer_size = bsize / 2048;
    mpv->vbv_delay = delay;
    mpv->closed_gop = closed_gop;
    mpv->broken_link = broken_link;
}
