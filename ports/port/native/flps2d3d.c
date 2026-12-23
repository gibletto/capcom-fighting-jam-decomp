/* The native renderer's copy of the decomp's acrsdk/ps2/flps2d3d.c (NATIVE.md):
   what differs from it is the native path's. */
/* The foundation library's clays: a model's meshes converted to the packets VU1 draws, with their materials. */
#include "eestruct.h"
#include "flps2asm.h"
#include "flps2d3d.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2shader.h"
#include "flps2vram.h"
#include "foundaps2.h"
#include "native.h"
#include "prilay.h"

/* every loop here counts up (a file-wide setting) */
#pragma opt_reverseloops off

/* a packet's DMA tag, VIF codes and GIF tag */
typedef struct {
    QWORD data;
} FLPS2DMATag;

typedef struct {
    QWORD data;
} FLPS2VIFCode;

typedef struct {
    QWORD data;
} FLPS2GIFTag;

/* The packets a clay's materials are drawn with, one layout to each shader's material_data_type. Called from the
   clay's packets, each unpacks to VU1 a GIF tag setting the GS's texture registers and the colours the shader lights
   with, then starts it. */
typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode unpackr;
    QWORD head;
    FLPS2GIFTag giftag;
    QWORD texA;
    QWORD tex1;
    QWORD tex0;
    QWORD clamp;
    QWORD miptbp1;
    QWORD miptbp2;
    QWORD diffuse;
    QWORD ambient;
    FLPS2VIFCode mscnt;
} FLPS2MaterialData0; /* textured, lit */

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode unpackr;
    QWORD head;
    FLPS2GIFTag giftag;
    QWORD texA;
    QWORD tex1;
    QWORD tex0;
    QWORD clamp;
    QWORD miptbp1;
    QWORD miptbp2;
    QWORD diffuse;
    QWORD ambient;
    FLPS2VIFCode mscnt;
} FLPS2MaterialData1; /* untextured, lit */

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode unpackr;
    QWORD head;
    FLPS2GIFTag giftag;
    QWORD texA;
    QWORD tex1;
    QWORD tex0;
    QWORD clamp;
    QWORD miptbp1;
    QWORD miptbp2;
    QWORD diffuse;
    QWORD ambient;
    QWORD specular;
    QWORD power;
    FLPS2VIFCode mscnt;
} FLPS2MaterialData2; /* textured, lit with highlights */

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode unpackr;
    QWORD head;
    FLPS2GIFTag giftag;
    QWORD texA;
    QWORD tex1;
    QWORD tex0;
    QWORD clamp;
    QWORD miptbp1;
    QWORD miptbp2;
    FLPS2VIFCode mscnt;
} FLPS2MaterialData3; /* textured, unlit */

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode unpackr;
    QWORD head;
    FLPS2GIFTag giftag;
    QWORD texA;
    QWORD tex1;
    QWORD tex0;
    QWORD clamp;
    QWORD miptbp1;
    QWORD miptbp2;
    QWORD dummy;
    FLPS2VIFCode mscnt;
} FLPS2MaterialData4; /* untextured, unlit */

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode unpackr;
    QWORD head;
    FLPS2GIFTag giftag;
    QWORD texA;
    QWORD tex1;
    QWORD tex0;
    QWORD clamp;
    QWORD miptbp1;
    QWORD miptbp2;
    QWORD tex1_2;
    QWORD tex0_2;
    QWORD clamp_2;
    QWORD miptbp1_2;
    QWORD miptbp2_2;
    QWORD diffuse;
    FLPS2VIFCode mscnt;
} FLPS2MaterialData5; /* two textures (the second flTextureStage[1]), lit */

/* a shader's routine adding the matrices and colours it starts from to clay's packets */
typedef unsigned int (*FLPS2MatrixFunc)(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs);

/* the clay vertex layouts flPS2ConvClayData takes, by their ver.desc: position, normal and colour (0x25), with a
   texture coordinate (0x35), and with the matrices and weights that skin it (0x135) */
typedef struct {
    Vec3 vec;       /* 0x00 */
    Vec3 nor;       /* 0x0C */
    unsigned int c; /* 0x18 */
} FLClayVertex;

typedef struct {
    Vec3 vec;       /* 0x00 */
    Vec3 nor;       /* 0x0C */
    unsigned int c; /* 0x18 */
    FLTexCoordF t;  /* 0x1C */
} FLClayVertexT;

typedef struct {
    Vec3 vec;       /* 0x00 */
    Vec3 nor;       /* 0x0C */
    unsigned int c; /* 0x18 */
    FLTexCoordF t;  /* 0x1C */
    unsigned int m; /* 0x24: four matrix indices, a byte each */
    unsigned int w; /* 0x28: their four weights */
} FLClayVertexW;

/* the end of a clay's material packets */
typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
} FLPS2MaterialTerm;

static unsigned int material_data_size[6] = {
    sizeof(FLPS2MaterialData0), sizeof(FLPS2MaterialData1), sizeof(FLPS2MaterialData2),
    sizeof(FLPS2MaterialData3), sizeof(FLPS2MaterialData4), sizeof(FLPS2MaterialData5),
};

/* each vertex layout's size in VU1 memory, and the shaders' input formats */
static unsigned int mdl_input_data[24] = {
    0x30, 0x0B, 0x40, 0x0F, 0x20, 0x03, 0x30, 0x07, 0x20, 0x09, 0x30, 0x0D,
    0x10, 0x01, 0x20, 0x05, 0x50, 0x3B, 0x60, 0x3F, 0x40, 0x39, 0x50, 0x3D,
};

static unsigned int mdl_output_data[6] = { 0x5C, 0x412, 0x03, 0x4C, 0x41, 0x02 };


static void flPS2ClayMakeTextureList(FLPS2Clay *lpClay, int flag);
static void flPS2NativeMaterialBind(FLPS2DMATag *tag, unsigned int th);
static float flPS2HalfColorSub(unsigned int col, int type);
static void flPS2ClayRetouchMaterialTag_sub(FLPS2Clay *lpClay);
static void flPS2SetMaterialData(unsigned int vert_tag, unsigned int tag, unsigned int material_type,
                                 unsigned int material_no);
static void flPS2RetouchMaterialTexData(int material_num, unsigned int material_type, unsigned int tag,
                                        unsigned int *tex_list);
static void flPS2SetMaterialData_sub(unsigned int th, QWORD *texA, QWORD *tex1, QWORD *tex0, QWORD *clamp,
                                     QWORD *miptbp1, QWORD *miptbp2);
static void flPS2SetMaterialData_sub_mult(unsigned int th, QWORD *texA, QWORD *tex1, QWORD *tex0, QWORD *clamp,
                                          QWORD *miptbp1, QWORD *miptbp2, unsigned int th2, QWORD *tex1_2,
                                          QWORD *tex0_2, QWORD *clamp_2, QWORD *miptbp1_2, QWORD *miptbp2_2);

/* state.c's: n bytes about to be written, their pages logged at once, not one fault each */
void state_touch(void *p, __SIZE_TYPE__ n);
/* native_mesh.c's: a clay's packets written at p, or all of them moved */
void native_mesh_written(const void *p, unsigned int size);
void native_mesh_moved(void);

/* no clay handle below this one is free: a stage's hundreds of clays each looked from the first */
static unsigned int clay_first_free;

/* Copies the clay kept at handle to lpClay, pointing it at the copy's polygons and vertices. */
static inline void flPS2GetClayCopy(FLClay *lpClay, unsigned int handle)
{
    unsigned int model_ptr;
    FLClay *lpcopy;

    model_ptr = (unsigned int)flPS2GetSystemBuffAdrs(handle);
    lpcopy = (FLClay *)model_ptr;
    model_ptr += 0x30;
    flMemcpy(lpClay, lpcopy, sizeof(FLClay));
    lpClay->ptr = (void *)model_ptr;
    model_ptr += (lpcopy->total_size + 15) & ~15;
    lpClay->ver.ptr = (void *)model_ptr;
}

/* Sets up clay's shader and builds its packets from lpclay. Returns 0 if no shader draws its vertices. */
static inline int flPS2MakeClayData(FLPS2Clay *lpflPS2Clay, FLClay *lpclay)
{
    flPS2SetShaderParam(lpflPS2Clay);
    if (lpflPS2Clay->micro_code_no != -1) {
        flPS2GetClaySize(lpclay, lpflPS2Clay, 0);
        state_touch(flPS2GetSystemBuffAdrs(lpflPS2Clay->model_handle), lpflPS2Clay->model_size);
        flPS2ConvClayData(lpclay, lpflPS2Clay);
        native_mesh_written(flPS2GetSystemBuffAdrs(lpflPS2Clay->model_handle), lpflPS2Clay->model_size);
        flPS2ClayMakeTextureList(lpflPS2Clay, 0);
        flPS2MakeMaterialDmaData(lpflPS2Clay, lpflPS2Clay->material_list_num,
                                 lpflPS2Clay->shader_ptr->material_data_type,
                                 lpflPS2Clay->send_data_offset +
                                     (unsigned int)flPS2GetSystemBuffAdrs(lpflPS2Clay->model_handle),
                                 lpflPS2Clay->material_list);
    } else {
        return 0;
    }
    flClayNum++;
    return 1;
}

/* Makes a clay handle for lpclay, keeping a copy of it unless flag has FLCLAY_NOCOPY. Returns 0 if it can't be drawn. */
unsigned int flCreateClayHandle(FLClay *lpclay, unsigned int flag)
{
    unsigned int i;
    FLPS2Clay *lpflPS2Clay;
    unsigned int model_ptr;

    for (i = clay_first_free; i < FL_CLAY_MAX; i++) {
        if (flPS2Clay[i].desc == 0) {
            break;
        }
    }
    clay_first_free = i;
    lpflPS2Clay = &flPS2Clay[i];
    flMemset(lpflPS2Clay, 0, sizeof(FLPS2Clay));
    lpflPS2Clay->desc = lpclay->desc;
    lpflPS2Clay->ver_desc = lpclay->ver.desc;
    lpflPS2Clay->flag = flag;
    lpflPS2Clay->radius = 0;
    lpflPS2Clay->matrix_use_flag = 0;
    if (!(flag & FLCLAY_NOCOPY)) {
        lpflPS2Clay->mlclay_data_size = 0x30;
        lpflPS2Clay->mlclay_data_size += (lpclay->total_size + 15) & ~15;
        lpflPS2Clay->mlclay_data_size += (lpclay->ver.total_size + 15) & ~15;
        lpflPS2Clay->mlclay_handle = flPS2GetSystemMemoryHandle(lpflPS2Clay->mlclay_data_size, 3);
        model_ptr = (unsigned int)flPS2GetSystemBuffAdrs(lpflPS2Clay->mlclay_handle);
        state_touch((void *)model_ptr, lpflPS2Clay->mlclay_data_size);
        flMemcpy((void *)model_ptr, lpclay, sizeof(FLClay));
        model_ptr += 0x30;
        flMemcpy((void *)model_ptr, lpclay->ptr, lpclay->total_size);
        model_ptr += (lpclay->total_size + 15) & ~15;
        flMemcpy((void *)model_ptr, lpclay->ver.ptr, lpclay->ver.total_size);
    }
    lpflPS2Clay->render_state = flSystemRenderState;
    if (flPS2MakeClayData(lpflPS2Clay, lpclay) == 0) {
        flReleaseClayHandle(i + 1);
        return 0;
    }
    return i + 1;
}

/* Sizes lpClay's packets as flPS2ConvClayData will build them for lpflPS2Clay's shader, lists the materials it uses,
   and gets the memory for them. */
void flPS2GetClaySize(FLClay *lpClay, FLPS2Clay *lpflPS2Clay, int flag)
{
    int lp0;
    unsigned int total_size;
    unsigned int size;
    unsigned short poly_vert;
    unsigned int tmp_size;
    unsigned int vert_tmp_size;
    unsigned int max_data_size;
    int mat_idx;
    int now_mat_idx;
    int conv_vert_num;
    int weight_func;
    int now_weight_func;
    int prim_num;
    unsigned short *prim_ptr;
    FLPS2ShaderParam *shader_ptr;
    char mat_use[32];

    total_size = 0;
    size = 0;

    shader_ptr = lpflPS2Clay->shader_ptr;

    flMemset(mat_use, 0, sizeof(mat_use));

    prim_ptr = lpClay->ptr;
    prim_num = lpClay->count;

    mat_idx = -1;
    now_mat_idx = 0;
    weight_func = -1;
    now_weight_func = 0;
    tmp_size = 0;

    conv_vert_num = 0;

    lpflPS2Clay->all_vert_num = 0;
    lpflPS2Clay->all_poly_num = 0;
    lpflPS2Clay->all_material_num = 0;

    max_data_size = shader_ptr->vu_mem_size + 0x20;

    for (lp0 = 0; lp0 < prim_num; lp0++) {
        poly_vert = *prim_ptr;
        prim_ptr++;
        poly_vert &= CLAY_PRIM_VTX_NUM;

        lpflPS2Clay->all_vert_num += poly_vert;
        lpflPS2Clay->all_poly_num += poly_vert - 2;

        if (lpClay->desc & CLAY_MATERIALS) {
            now_mat_idx = *prim_ptr++;
        }
        if (lpClay->desc & CLAY_SKINNED) {
            now_weight_func = *prim_ptr++;
        }

        if (lpClay->desc & CLAY_INDEXED) {
            prim_ptr += poly_vert;
        }

        if (mat_idx != now_mat_idx) {
            if (conv_vert_num != 0) {

                size += tmp_size;

                total_size += size;

                conv_vert_num = 0;
            }

            mat_idx = now_mat_idx;
            weight_func = now_weight_func;

            mat_use[now_mat_idx] = 1;

            lpflPS2Clay->all_material_num++;

            size = 0x30;
            tmp_size = 0x20;
        } else if (weight_func != now_weight_func) {
            if (conv_vert_num != 0) {
                size += tmp_size;

                if (size + max_data_size >= 0x100000) {
                    total_size += size;
                    size = 0x10;
                }
                conv_vert_num = 0;
            }
            weight_func = now_weight_func;
            size += 0x20;
            tmp_size = 0x20;
        }

        if (poly_vert > 0) {
            vert_tmp_size = mdl_input_data[shader_ptr->input_vert_data_type * 2];
            do {

            if (tmp_size + vert_tmp_size >= shader_ptr->vu_mem_size) {
                size += tmp_size;

                if (size + max_data_size >= 0x100000) {
                    total_size += size;
                    size = 0x10;
                }
                size += 0x20;
                tmp_size = 0x20;
                conv_vert_num = 0;
            }
            conv_vert_num++;
            tmp_size += vert_tmp_size;
            } while (--poly_vert);
        }
    }

    size += tmp_size;
    total_size += size;

    lpflPS2Clay->model_size = total_size;

    lpflPS2Clay->material_list_num = 0;
    for (lp0 = 0; lp0 < 32; lp0++) {
        if (mat_use[lp0]) {
            lpflPS2Clay->material_list[lpflPS2Clay->material_list_num++] = lp0;
        }
    }

    lpflPS2Clay->vertex_tag_size = (lpflPS2Clay->material_list_num * 4 + 15) & ~15;
    lpflPS2Clay->send_data_size =
        (material_data_size[shader_ptr->material_data_type] * lpflPS2Clay->material_list_num + 15) & ~15;
    lpflPS2Clay->send_data_size += 0x20;
    lpflPS2Clay->vertex_tag_offset = (lpflPS2Clay->model_size + 15) & ~15;
    lpflPS2Clay->send_data_offset = lpflPS2Clay->vertex_tag_offset + ((lpflPS2Clay->vertex_tag_size + 15) & ~15);
    size = (total_size + 15) & ~15;
    size += (lpflPS2Clay->vertex_tag_size + 15) & ~15;
    size += (lpflPS2Clay->send_data_size + 15) & ~15;
    lpflPS2Clay->model_handle = flPS2GetSystemMemoryHandle(size, 3);
    lpflPS2Clay->model_data_adrs = (unsigned int)flPS2GetSystemBuffAdrs(lpflPS2Clay->model_handle);
}

/* flPS2ConvClayData's vertices with a normal, a texture coordinate and a colour: n of a primitive's, the first its
   lp1th, by the indices at index, as type (mdl_input_data's bits) has them; the place after them */
static inline __attribute__((always_inline)) unsigned int vertices_as(unsigned int lpout, const FLClayVertexT *vert,
                                                                      const unsigned short *index, int lp1, int n,
                                                                      unsigned int type, int scaled, int frame_tex)
{
    QWORD *q = (QWORD *)lpout;
    int i;

    for (i = 0; i < n; i++, lp1++) {
        const FLClayVertexT *v = &vert[index[i]];

        if (i + 4 < n) {
            __builtin_prefetch(&vert[index[i + 4]]);
        }
        if (type & 1) {
            q->F32[0] = v->vec.x;
            q->F32[1] = v->vec.y;
            q->F32[2] = v->vec.z;
            q->UI32[3] = lp1 < 2 ? 0x8000 : 0;
            q++;
        }
        if (type & 2) {
            q->F32[0] = v->nor.x;
            q->F32[1] = v->nor.y;
            q->F32[2] = v->nor.z;
            q->F32[3] = lp1 & 1 ? -1.0f : 1.0f;
            q++;
        }
        if (type & 4) {
            unsigned int c = v->c;

            q->F32[0] = flPS2HalfColorSub((c >> 16) & 0xFF, scaled);
            q->F32[1] = flPS2HalfColorSub((c >> 8) & 0xFF, scaled);
            q->F32[2] = flPS2HalfColorSub(c & 0xFF, scaled);
            q->F32[3] = flPS2HalfColorSub((c >> 24) & 0xFF, 0);
            q++;
        }
        if (type & 8) {
            q->F32[0] = v->t.s;
            q->F32[1] = v->t.t;
            q->F32[2] = 1.0f;
            q->UI32[3] = 0;
            if (frame_tex) {
                q->F32[0] *= flPS2FrameTexScaleX;
                q->F32[1] *= flPS2FrameTexScaleY;
            }
            q++;
        }
    }
    return (unsigned int)q;
}

static unsigned int vertices_out(unsigned int lpout, const FLClayVertexT *vert, const unsigned short *index, int lp1,
                                 int n, unsigned int type, int scaled, int frame_tex)
{
    if (!frame_tex && !scaled) {
        switch (type & 0xF) {
        case 0x9:
            return vertices_as(lpout, vert, index, lp1, n, 0x9, 0, 0);
        case 0xB:
            return vertices_as(lpout, vert, index, lp1, n, 0xB, 0, 0);
        case 0xD:
            return vertices_as(lpout, vert, index, lp1, n, 0xD, 0, 0);
        case 0xF:
            return vertices_as(lpout, vert, index, lp1, n, 0xF, 0, 0);
        }
    }
    return vertices_as(lpout, vert, index, lp1, n, type, scaled, frame_tex);
}

/* Converts srcClay's polygons to dstClay's packets: each material's strips as VIF1 unpacks of the vertices, in the
   layout dstClay's shader takes, with the GIF tags drawing them, chained by DMA tags. */
void flPS2ConvClayData(FLClay *srcClay, FLPS2Clay *dstClay)
{
    int lp0;
    int lp1;
    unsigned int model_data_ptr;
    unsigned int lpout;
    unsigned int keep_ptr;
    unsigned int keep_dmatag_ptr;
    int conv_vert_num;
    int mat_idx;
    int now_mat_idx;
    int weight_func;
    int now_weight_func;
    unsigned int tmp_size;
    unsigned int vert_tmp_size;
    QWORD *qword_ptr;
    QWORD *qword_ptr2;
    int prim_num;
    unsigned int poly_vert;
    unsigned int *vertex_tag_ptr;
    unsigned int prim_type;
    unsigned int regs_type;
    unsigned int regs_num;
    FLPS2ShaderParam *shader_ptr = dstClay->shader_ptr;
    unsigned int input_data_type = mdl_input_data[shader_ptr->input_vert_data_type * 2 + 1];
    int rl_flag;
    unsigned short *prim_ptr;
    unsigned int max_data_size;
    int matrix_index[4] = { 0 };
    int weight_info[4] = { 0 };
    unsigned int material_tag_adrs[32];

    for (lp0 = 0; lp0 < 32; lp0++) {
        material_tag_adrs[lp0] = 0;
    }

    prim_type = mdl_output_data[shader_ptr->output_vert_data_type * 3];
    regs_type = mdl_output_data[shader_ptr->output_vert_data_type * 3 + 1];
    regs_num = mdl_output_data[shader_ptr->output_vert_data_type * 3 + 2];

    if ((dstClay->render_state & 0x18000) == 0x8000) {
        prim_type |= 0x20;
    }

    model_data_ptr = (unsigned int)flPS2GetSystemBuffAdrs(dstClay->model_handle);
    lpout = model_data_ptr;
    prim_ptr = srcClay->ptr;
    prim_num = srcClay->count;

    max_data_size = shader_ptr->vu_mem_size + 0x20;

    mat_idx = -1;
    now_mat_idx = 0;
    weight_func = -1;
    now_weight_func = 0;
    conv_vert_num = 0;

    vertex_tag_ptr = (unsigned int *)(model_data_ptr + dstClay->vertex_tag_offset);

    for (lp0 = 0; lp0 < prim_num; lp0++) {
        poly_vert = *prim_ptr;
        prim_ptr++;

        rl_flag = 0;

        if (srcClay->desc & CLAY_MATERIALS) {
            now_mat_idx = *prim_ptr++;
        }
        if (srcClay->desc & CLAY_SKINNED) {
            now_weight_func = *prim_ptr++;
        }

        if (mat_idx != now_mat_idx) {
            if (conv_vert_num != 0) {
                keep_ptr = flPS2VIF1CodeAddUnpackr(keep_ptr, tmp_size >> 4, 0);
                switch (weight_func) {
                case 0:
                    ((QWORD *)keep_ptr)->UI32[0] = 1;
                    break;
                case 1:
                    ((QWORD *)keep_ptr)->UI32[0] = 2;
                    break;
                }
                ((QWORD *)keep_ptr)->UI32[1] = (regs_num << 4) * (conv_vert_num + 2) / sizeof(QWORD) + 1;
                ((QWORD *)keep_ptr)->UI64[1] = 0;
                ((QWORD *)keep_ptr)[1].UI64[0] = SCE_GIF_SET_TAG(conv_vert_num, 1, 1, prim_type, SCE_GIF_PACKED, regs_num);
                ((QWORD *)keep_ptr)[1].UI32[2] = regs_type;
                ((QWORD *)keep_ptr)[1].UI32[3] = 0;
                lpout = flPS2VIF1CodeAddMscnt(lpout);

                if (keep_dmatag_ptr == material_tag_adrs[mat_idx]) {
                    flPS2DmaAddRetTag(keep_dmatag_ptr, (lpout - keep_dmatag_ptr) / sizeof(QWORD) - 1, 0, 0);
                    vertex_tag_ptr[mat_idx] = keep_dmatag_ptr - model_data_ptr;
                } else {
                    qword_ptr = (QWORD *)material_tag_adrs[mat_idx];
                    do {
                        switch (qword_ptr->UI32[0] & DMA_TAG_ID) {
                        case DMA_TAG_CNT:
                        case DMA_TAG_NEXT:
                            qword_ptr += (qword_ptr->UI32[0] & 0xFFFF) + 1;
                            break;
                        case DMA_TAG_RET:
                            flPS2DmaAddNextTag((unsigned int)qword_ptr, qword_ptr->UI32[0] & 0xFFFF, keep_dmatag_ptr, 0,
                                               0);
                            qword_ptr = 0;
                            break;
                        }
                    } while (qword_ptr != 0);
                    flPS2DmaAddRetTag(keep_dmatag_ptr, (lpout - keep_dmatag_ptr) / sizeof(QWORD) - 1, 0, 0);
                }
                conv_vert_num = 0;
            }

            mat_idx = now_mat_idx;
            weight_func = now_weight_func;

            keep_dmatag_ptr = lpout;
            if (material_tag_adrs[now_mat_idx] == 0) {
                material_tag_adrs[now_mat_idx] = lpout;
            }

            keep_ptr = lpout + 0x10;
            lpout += 0x40;
            tmp_size = 0x20;
        } else if (weight_func != now_weight_func) {
            if (conv_vert_num != 0) {
                qword_ptr = (QWORD *)flPS2VIF1CodeAddUnpackr(keep_ptr, tmp_size >> 4, 0);
                switch (weight_func) {
                case 0:
                    qword_ptr->UI32[0] = 1;
                    break;
                case 1:
                    qword_ptr->UI32[0] = 2;
                    break;
                }
                qword_ptr->UI32[1] = (regs_num << 4) * (conv_vert_num + 2) / sizeof(QWORD) + 1;
                qword_ptr->UI64[1] = 0;
                qword_ptr[1].UI64[0] = SCE_GIF_SET_TAG(conv_vert_num, 1, 1, prim_type, SCE_GIF_PACKED, regs_num);
                qword_ptr[1].UI32[2] = regs_type;
                qword_ptr[1].UI32[3] = 0;
                lpout = flPS2VIF1CodeAddMscnt(lpout);

                if (lpout - keep_dmatag_ptr + max_data_size >= 0x100000) {
                    flPS2DmaAddCntTag(keep_dmatag_ptr, (lpout - keep_dmatag_ptr) / sizeof(QWORD) - 1, 0, 0);
                    keep_dmatag_ptr = lpout;
                    lpout += 0x10;
                }
                conv_vert_num = 0;
            }
            weight_func = now_weight_func;
            keep_ptr = lpout;
            lpout += 0x30;
            tmp_size = 0x20;
        }

        for (lp1 = 0; lp1 < (poly_vert & CLAY_PRIM_VTX_NUM); lp1++) {
            vert_tmp_size = mdl_input_data[shader_ptr->input_vert_data_type * 2];

            if (tmp_size + vert_tmp_size >= shader_ptr->vu_mem_size) {
                qword_ptr = (QWORD *)flPS2VIF1CodeAddUnpackr(keep_ptr, tmp_size >> 4, 0);
                switch (weight_func) {
                case 0:
                    qword_ptr->UI32[0] = 1;
                    break;
                case 1:
                    qword_ptr->UI32[0] = 2;
                    break;
                }
                qword_ptr->UI32[1] = (regs_num << 4) * (conv_vert_num + 2) / sizeof(QWORD) + 1;
                qword_ptr->UI64[1] = 0;
                qword_ptr[1].UI64[0] = SCE_GIF_SET_TAG(conv_vert_num, 1, 1, prim_type, SCE_GIF_PACKED, regs_num);
                qword_ptr[1].UI32[2] = regs_type;
                qword_ptr[1].UI32[3] = 0;
                lpout = flPS2VIF1CodeAddMscnt(lpout);

                if (lpout - keep_dmatag_ptr + max_data_size >= 0x100000) {
                    flPS2DmaAddCntTag(keep_dmatag_ptr, (lpout - keep_dmatag_ptr) / sizeof(QWORD) - 1, 0, 0);
                    keep_dmatag_ptr = lpout;
                    lpout += 0x10;
                }
                keep_ptr = lpout;
                lpout += 0x30;
                tmp_size = 0x20;
                conv_vert_num = 0;
            }
            if (srcClay->ver.desc == (CLAY_VTX_POS | CLAY_VTX_NORMAL | CLAY_VTX_ST | CLAY_VTX_COLOR) &&
                (srcClay->desc & CLAY_INDEXED)) {
                /* the primitive's vertices to its end or the packet's, at once */
                int n = (poly_vert & CLAY_PRIM_VTX_NUM) - lp1;
                int fits = ((int)shader_ptr->vu_mem_size - 1 - (int)tmp_size) / (int)vert_tmp_size;

                n = n > fits ? fits : n;
                n = n < 1 ? 1 : n;
                lpout = vertices_out(lpout, srcClay->ver.ptr, prim_ptr, lp1, n, input_data_type,
                                     (dstClay->render_state & 0xF00) != 0, dstClay->flag & FLCLAY_FRAMETEX);
                prim_ptr += n;
                tmp_size += n * vert_tmp_size;
                conv_vert_num += n;
                lp1 += n - 1;
                continue;
            }
            tmp_size += vert_tmp_size;
            conv_vert_num++;

            switch (srcClay->ver.desc) {
            case CLAY_VTX_POS | CLAY_VTX_NORMAL | CLAY_VTX_COLOR: {
                FLClayVertex *lpvert;

                if (srcClay->desc & CLAY_INDEXED) {
                    lpvert = &((FLClayVertex *)srcClay->ver.ptr)[*prim_ptr++];
                } else {
                    lpvert++;
                }

                if (input_data_type & 1) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->vec.x;
                    qword_ptr->F32[1] = lpvert->vec.y;
                    qword_ptr->F32[2] = lpvert->vec.z;
                    if (lp1 < 2) {
                        qword_ptr->UI32[3] = 0x8000;
                    } else {
                        qword_ptr->UI32[3] = 0;
                    }
                    lpout += 0x10;
                }

                if (input_data_type & 2) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->nor.x;
                    qword_ptr->F32[1] = lpvert->nor.y;
                    qword_ptr->F32[2] = lpvert->nor.z;
                    if (rl_flag == 0) {
                        qword_ptr->F32[3] = 1.0f;
                    } else {
                        qword_ptr->F32[3] = -1.0f;
                    }
                    lpout += 0x10;
                }

                if (input_data_type & 4) {
                    qword_ptr = (QWORD *)lpout;
                    if ((dstClay->render_state & 0xF00) == 0) {
                        qword_ptr->F32[0] = (lpvert->c >> 16) & 0xFF;
                        qword_ptr->F32[1] = (lpvert->c >> 8) & 0xFF;
                        qword_ptr->F32[2] = lpvert->c & 0xFF;
                    } else {
                        qword_ptr->F32[0] = flPS2HalfColorSub((lpvert->c >> 16) & 0xFF, 1);
                        qword_ptr->F32[1] = flPS2HalfColorSub((lpvert->c >> 8) & 0xFF, 1);
                        qword_ptr->F32[2] = flPS2HalfColorSub(lpvert->c & 0xFF, 1);
                    }
                    qword_ptr->F32[3] = flPS2HalfColorSub((lpvert->c >> 24) & 0xFF, 0);
                    lpout += 0x10;
                }
                break;
            }
            case CLAY_VTX_POS | CLAY_VTX_NORMAL | CLAY_VTX_ST | CLAY_VTX_COLOR: {
                FLClayVertexT *lpvert;

                if (srcClay->desc & CLAY_INDEXED) {
                    lpvert = &((FLClayVertexT *)srcClay->ver.ptr)[*prim_ptr++];
                } else {
                    lpvert++;
                }

                if (input_data_type & 1) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->vec.x;
                    qword_ptr->F32[1] = lpvert->vec.y;
                    qword_ptr->F32[2] = lpvert->vec.z;
                    if (lp1 < 2) {
                        qword_ptr->UI32[3] = 0x8000;
                    } else {
                        qword_ptr->UI32[3] = 0;
                    }
                    lpout += 0x10;
                }

                if (input_data_type & 2) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->nor.x;
                    qword_ptr->F32[1] = lpvert->nor.y;
                    qword_ptr->F32[2] = lpvert->nor.z;
                    if (rl_flag == 0) {
                        qword_ptr->F32[3] = 1.0f;
                    } else {
                        qword_ptr->F32[3] = -1.0f;
                    }
                    lpout += 0x10;
                }

                if (input_data_type & 4) {
                    qword_ptr = (QWORD *)lpout;
                    if ((dstClay->render_state & 0xF00) == 0) {
                        qword_ptr->F32[0] = flPS2HalfColorSub((lpvert->c >> 16) & 0xFF, 0);
                        qword_ptr->F32[1] = flPS2HalfColorSub((lpvert->c >> 8) & 0xFF, 0);
                        qword_ptr->F32[2] = flPS2HalfColorSub(lpvert->c & 0xFF, 0);
                    } else {
                        qword_ptr->F32[0] = flPS2HalfColorSub((lpvert->c >> 16) & 0xFF, 1);
                        qword_ptr->F32[1] = flPS2HalfColorSub((lpvert->c >> 8) & 0xFF, 1);
                        qword_ptr->F32[2] = flPS2HalfColorSub(lpvert->c & 0xFF, 1);
                    }
                    qword_ptr->F32[3] = flPS2HalfColorSub((lpvert->c >> 24) & 0xFF, 0);
                    lpout += 0x10;
                }

                if (input_data_type & 8) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->t.s;
                    qword_ptr->F32[1] = lpvert->t.t;
                    qword_ptr->F32[2] = 1.0f;
                    qword_ptr->UI32[3] = 0;
                    lpout += 0x10;
                    if (dstClay->flag & FLCLAY_FRAMETEX) {
                        qword_ptr->F32[0] *= flPS2FrameTexScaleX;
                        qword_ptr->F32[1] *= flPS2FrameTexScaleY;
                    }
                }
                break;
            }
            case CLAY_VTX_POS | CLAY_VTX_NORMAL | CLAY_VTX_ST | CLAY_VTX_COLOR | CLAY_VTX_WEIGHT: {
                FLClayVertexW *lpvert;

                if (srcClay->desc & CLAY_INDEXED) {
                    lpvert = &((FLClayVertexW *)srcClay->ver.ptr)[*prim_ptr++];
                } else {
                    lpvert++;
                }

                if (input_data_type & 1) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->vec.x;
                    qword_ptr->F32[1] = lpvert->vec.y;
                    qword_ptr->F32[2] = lpvert->vec.z;
                    if (lp1 < 2) {
                        qword_ptr->UI32[3] = 0x8000;
                    } else {
                        qword_ptr->UI32[3] = 0;
                    }
                    lpout += 0x10;
                }

                if (input_data_type & 2) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->nor.x;
                    qword_ptr->F32[1] = lpvert->nor.y;
                    qword_ptr->F32[2] = lpvert->nor.z;
                    if (rl_flag == 0) {
                        qword_ptr->F32[3] = 1.0f;
                    } else {
                        qword_ptr->F32[3] = -1.0f;
                    }
                    lpout += 0x10;
                }

                if (input_data_type & 4) {
                    qword_ptr = (QWORD *)lpout;
                    if ((dstClay->render_state & 0xF00) == 0) {
                        qword_ptr->F32[0] = flPS2HalfColorSub((lpvert->c >> 16) & 0xFF, 0);
                        qword_ptr->F32[1] = flPS2HalfColorSub((lpvert->c >> 8) & 0xFF, 0);
                        qword_ptr->F32[2] = flPS2HalfColorSub(lpvert->c & 0xFF, 0);
                    } else {
                        qword_ptr->F32[0] = flPS2HalfColorSub((lpvert->c >> 16) & 0xFF, 1);
                        qword_ptr->F32[1] = flPS2HalfColorSub((lpvert->c >> 8) & 0xFF, 1);
                        qword_ptr->F32[2] = flPS2HalfColorSub(lpvert->c & 0xFF, 1);
                    }
                    qword_ptr->F32[3] = flPS2HalfColorSub((lpvert->c >> 24) & 0xFF, 0);
                    lpout += 0x10;
                }

                if (input_data_type & 8) {
                    qword_ptr = (QWORD *)lpout;
                    qword_ptr->F32[0] = lpvert->t.s;
                    qword_ptr->F32[1] = lpvert->t.t;
                    qword_ptr->F32[2] = 1.0f;
                    qword_ptr->UI32[3] = 0;
                    lpout += 0x10;
                    if (dstClay->flag & FLCLAY_FRAMETEX) {
                        qword_ptr->F32[0] *= flPS2FrameTexScaleX;
                        qword_ptr->F32[1] *= flPS2FrameTexScaleY;
                    }
                }

                if ((input_data_type & 0x10) && (input_data_type & 0x20)) {
                    matrix_index[0] = (lpvert->m >> 24) & 0xFF;
                    matrix_index[1] = (lpvert->m >> 16) & 0xFF;
                    matrix_index[2] = (lpvert->m >> 8) & 0xFF;
                    matrix_index[3] = lpvert->m & 0xFF;

                    weight_info[0] = (lpvert->w >> 24) & 0xFF;
                    weight_info[1] = (lpvert->w >> 16) & 0xFF;
                    weight_info[2] = (lpvert->w >> 8) & 0xFF;
                    weight_info[3] = lpvert->w & 0xFF;

                    qword_ptr = (QWORD *)lpout;
                    qword_ptr2 = (QWORD *)(lpout + 0x10);
                    lpout += 0x20;
                    QWORD_CLEAR(qword_ptr->UI128);
                    QWORD_CLEAR(qword_ptr2->UI128);

                    switch (weight_func) {
                    case 0:
                        qword_ptr->UI32[0] = shader_ptr->weight_param->skeleton_idx + matrix_index[0] * 4;
                        dstClay->matrix_use_flag |= 1 << matrix_index[0];
                        qword_ptr->UI32[1] = shader_ptr->weight_param->skeleton_idx +
                                             shader_ptr->weight_param->max_skeleton * 4 +
                                             matrix_index[0] * shader_ptr->weight_param->param_100_size;
                        qword_ptr2->F32[0] = 100.0f;
                        break;
                    case 1: {
                        unsigned int lp2;

                        for (lp2 = 0; lp2 < 4; lp2++) {
                            qword_ptr->UI32[lp2] = shader_ptr->weight_param->skeleton_idx + matrix_index[lp2] * 4;
                            dstClay->matrix_use_flag |= 1 << matrix_index[lp2];
                            qword_ptr2->F32[lp2] = weight_info[lp2] / 255.0f;
                        }
                        break;
                    }
                    }
                }
                break;
            }
            }
            rl_flag ^= 1;
        }
    }

    if (conv_vert_num != 0) {
        qword_ptr = (QWORD *)flPS2VIF1CodeAddUnpackr(keep_ptr, tmp_size >> 4, 0);
        switch (weight_func) {
        case 0:
            qword_ptr->UI32[0] = 1;
            break;
        case 1:
            qword_ptr->UI32[0] = 2;
            break;
        }
        qword_ptr->UI32[1] = (regs_num << 4) * (conv_vert_num + 2) / sizeof(QWORD) + 1;
        qword_ptr->UI64[1] = 0;
        qword_ptr[1].UI64[0] = SCE_GIF_SET_TAG(conv_vert_num, 1, 1, prim_type, SCE_GIF_PACKED, regs_num);
        qword_ptr[1].UI32[2] = regs_type;
        qword_ptr[1].UI32[3] = 0;
        lpout = flPS2VIF1CodeAddMscnt(lpout);
    }

    if (keep_dmatag_ptr == material_tag_adrs[mat_idx]) {
        flPS2DmaAddRetTag(keep_dmatag_ptr, (lpout - keep_dmatag_ptr) / sizeof(QWORD) - 1, 0, 0);
        vertex_tag_ptr[mat_idx] = keep_dmatag_ptr - model_data_ptr;
    } else {
        qword_ptr = (QWORD *)material_tag_adrs[mat_idx];
        do {
            switch (qword_ptr->UI32[0] & DMA_TAG_ID) {
            case DMA_TAG_CNT:
            case DMA_TAG_NEXT:
                qword_ptr += (qword_ptr->UI32[0] & 0xFFFF) + 1;
                break;
            case DMA_TAG_RET:
                flPS2DmaAddNextTag((unsigned int)qword_ptr, qword_ptr->UI32[0] & 0xFFFF, keep_dmatag_ptr, 0, 0);
                qword_ptr = 0;
                break;
            }
        } while (qword_ptr != 0);
        flPS2DmaAddRetTag(keep_dmatag_ptr, (lpout - keep_dmatag_ptr) / sizeof(QWORD) - 1, 0, 0);
    }

    if (dstClay->model_size != lpout - model_data_ptr) {
        flLogOut("A = %x B = %x, %x @flPS2ConvClayData", model_data_ptr, lpout, dstClay->model_size);
    }
}

/* A colour channel col as the shaders take it: type 0 halves it for the GS (0xFF to 128), anything else scales it to
   0 to 1. */
static float flPS2HalfColorSub(unsigned int col, int type)
{
    float ret;

    ret = 0.0f;

    if (type == 0) {
        if (col == 0xFF) {
            ret = 128.0f;
        } else if (col != 0) {
            col >>= 1;
            if (col == 0) {
                col = 1;
            }
            ret = col;
        }
    } else {
        ret = col / 255.0f;
        if (ret > 1.0f) {
            ret = 1.0f;
        }
        if (ret < 0.0f) {
            ret = 0.0f;
        }
    }

    return ret;
}

/* Builds clay's material_num material packets at material_ptr, laid out as material_type, one to each material in
   material_list, and ends them. */
void flPS2MakeMaterialDmaData(FLPS2Clay *lpflPS2Clay, int material_num, unsigned int material_type,
                              unsigned int material_ptr, unsigned char *material_list)
{
    int lp0;
    unsigned int material_size;
    unsigned int model_data_ptr;
    unsigned int *vert_tag_ptr;
    FLPS2MaterialTerm *term_ptr;

    material_size = material_data_size[material_type];

    model_data_ptr = lpflPS2Clay->model_data_adrs;
    vert_tag_ptr = (unsigned int *)(model_data_ptr + lpflPS2Clay->vertex_tag_offset);

    for (lp0 = 0; lp0 < material_num; lp0++) {
        flPS2SetMaterialData(model_data_ptr + vert_tag_ptr[material_list[lp0]], material_ptr, material_type,
                             material_list[lp0]);
        material_ptr += material_size;
    }

    flPS2DmaAddEndTag(material_ptr, sizeof(FLPS2MaterialTerm) / sizeof(QWORD) - 1, 1, 0);
    term_ptr = (FLPS2MaterialTerm *)material_ptr;
    term_ptr->DMATag.data.UI32[2] = 0;
    term_ptr->DMATag.data.UI32[3] = 0;

    term_ptr->VIFCode.data.UI32[0] = 0;
    term_ptr->VIFCode.data.UI32[1] = 0;
    term_ptr->VIFCode.data.UI32[2] = 0;
    term_ptr->VIFCode.data.UI32[3] = 0;
}

/* Builds material material_no's packet at tag, laid out as material_type, calling the clay's vertices at vert_tag. */
static void flPS2SetMaterialData(unsigned int vert_tag, unsigned int tag, unsigned int material_type,
                                 unsigned int material_no)
{
    FLMaterial *lpflMaterial;
    int power;
    int pow_type;

    lpflMaterial = &flMATERIAL[material_no];

    switch (material_type) {
    case 0: {
        FLPS2MaterialData0 *material_ptr;

        material_ptr = (FLPS2MaterialData0 *)tag;

        flPS2DmaAddCallTag((unsigned int)&material_ptr->DMATag, sizeof(FLPS2MaterialData0) / sizeof(QWORD) - 1, vert_tag,
                           0, 0);
        flPS2NativeMaterialBind(&material_ptr->DMATag, lpflMaterial->tex);
        flPS2VIF1CodeAddUnpackr((unsigned int)&material_ptr->unpackr, sizeof(FLPS2MaterialData0) / sizeof(QWORD) - 3, 0);
        QWORD_CLEAR(material_ptr->head.UI128);
        material_ptr->giftag.data.UI64[0] = SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1);
        material_ptr->giftag.data.UI32[2] = SCE_GIF_PACKED_AD;
        material_ptr->giftag.data.UI32[3] = 0;
        flPS2SetMaterialData_sub(lpflMaterial->tex, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                 &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2);
        material_ptr->diffuse.F32[0] = lpflMaterial->diffuse.r;
        material_ptr->diffuse.F32[1] = lpflMaterial->diffuse.g;
        material_ptr->diffuse.F32[2] = lpflMaterial->diffuse.b;
        material_ptr->diffuse.F32[3] = lpflMaterial->diffuse.a * 128.0f;
        material_ptr->ambient.F32[0] = lpflMaterial->ambient.r;
        material_ptr->ambient.F32[1] = lpflMaterial->ambient.g;
        material_ptr->ambient.F32[2] = lpflMaterial->ambient.b;
        material_ptr->ambient.F32[3] = lpflMaterial->ambient.a;
        flPS2VIF1CodeAddMscnt((unsigned int)&material_ptr->mscnt);
        break;
    }
    case 1: {
        FLPS2MaterialData1 *material_ptr;

        material_ptr = (FLPS2MaterialData1 *)tag;

        flPS2DmaAddCallTag((unsigned int)&material_ptr->DMATag, sizeof(FLPS2MaterialData1) / sizeof(QWORD) - 1, vert_tag,
                           0, 0);
        flPS2NativeMaterialBind(&material_ptr->DMATag, 0);
        flPS2VIF1CodeAddUnpackr((unsigned int)&material_ptr->unpackr, sizeof(FLPS2MaterialData1) / sizeof(QWORD) - 3, 0);
        QWORD_CLEAR(material_ptr->head.UI128);
        material_ptr->giftag.data.UI64[0] = SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1);
        material_ptr->giftag.data.UI32[2] = SCE_GIF_PACKED_AD;
        material_ptr->giftag.data.UI32[3] = 0;
        material_ptr->texA.UI64[0] = 0;
        material_ptr->texA.UI64[1] = SCE_GS_TEXA;
        material_ptr->tex1.UI64[0] = 0;
        material_ptr->tex1.UI64[1] = SCE_GS_TEX1_1;
        material_ptr->tex0.UI64[0] = 0;
        material_ptr->tex0.UI64[1] = SCE_GS_TEX0_1;
        material_ptr->clamp.UI64[0] = 0;
        material_ptr->clamp.UI64[1] = SCE_GS_CLAMP_1;
        material_ptr->miptbp1.UI64[0] = 0;
        material_ptr->miptbp1.UI64[1] = SCE_GS_MIPTBP1_1;
        material_ptr->miptbp2.UI64[0] = 0;
        material_ptr->miptbp2.UI64[1] = SCE_GS_MIPTBP2_1;
        material_ptr->diffuse.F32[0] = lpflMaterial->diffuse.r;
        material_ptr->diffuse.F32[1] = lpflMaterial->diffuse.g;
        material_ptr->diffuse.F32[2] = lpflMaterial->diffuse.b;
        material_ptr->diffuse.F32[3] = lpflMaterial->diffuse.a * 128.0f;
        material_ptr->ambient.F32[0] = lpflMaterial->ambient.r;
        material_ptr->ambient.F32[1] = lpflMaterial->ambient.g;
        material_ptr->ambient.F32[2] = lpflMaterial->ambient.b;
        material_ptr->ambient.F32[3] = lpflMaterial->ambient.a;
        flPS2VIF1CodeAddMscnt((unsigned int)&material_ptr->mscnt);
        break;
    }
    case 2: {
        FLPS2MaterialData2 *material_ptr;

        material_ptr = (FLPS2MaterialData2 *)tag;

        flPS2DmaAddCallTag((unsigned int)&material_ptr->DMATag, sizeof(FLPS2MaterialData2) / sizeof(QWORD) - 1, vert_tag,
                           0, 0);
        flPS2NativeMaterialBind(&material_ptr->DMATag, lpflMaterial->tex);
        flPS2VIF1CodeAddUnpackr((unsigned int)&material_ptr->unpackr, sizeof(FLPS2MaterialData2) / sizeof(QWORD) - 3, 0);
        QWORD_CLEAR(material_ptr->head.UI128);
        material_ptr->giftag.data.UI64[0] = SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1);
        material_ptr->giftag.data.UI32[2] = SCE_GIF_PACKED_AD;
        material_ptr->giftag.data.UI32[3] = 0;
        flPS2SetMaterialData_sub(lpflMaterial->tex, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                 &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2);
        material_ptr->diffuse.F32[0] = lpflMaterial->diffuse.r;
        material_ptr->diffuse.F32[1] = lpflMaterial->diffuse.g;
        material_ptr->diffuse.F32[2] = lpflMaterial->diffuse.b;
        material_ptr->diffuse.F32[3] = lpflMaterial->diffuse.a * 128.0f;
        material_ptr->ambient.F32[0] = lpflMaterial->ambient.r;
        material_ptr->ambient.F32[1] = lpflMaterial->ambient.g;
        material_ptr->ambient.F32[2] = lpflMaterial->ambient.b;
        material_ptr->ambient.F32[3] = lpflMaterial->ambient.a;
        material_ptr->specular.F32[0] = lpflMaterial->specular.r;
        material_ptr->specular.F32[1] = lpflMaterial->specular.g;
        material_ptr->specular.F32[2] = lpflMaterial->specular.b;
        material_ptr->specular.F32[3] = lpflMaterial->specular.a;

        switch (lpflMaterial->power) {
        case 0:
        case 1:
        case 2:
            power = 1;
            pow_type = 1;
            break;
        case 4:
            power = 2;
            pow_type = 1;
            break;
        case 8:
            power = 3;
            pow_type = 1;
            break;
        case 16:
            power = 4;
            pow_type = 1;
            break;
        case 32:
            power = 5;
            pow_type = 1;
            break;
        case 64:
            power = 6;
            pow_type = 1;
            break;
        case 128:
            power = 7;
            pow_type = 1;
            break;
        case 256:
            power = 8;
            pow_type = 1;
            break;
        default:
            power = lpflMaterial->power - 1;
            pow_type = 0;
            break;
        }

        material_ptr->power.I32[0] = power;
        material_ptr->power.I32[1] = pow_type;
        material_ptr->power.I32[2] = 0;
        material_ptr->power.I32[3] = 0;
        flPS2VIF1CodeAddMscnt((unsigned int)&material_ptr->mscnt);
        break;
    }
    case 3: {
        FLPS2MaterialData3 *material_ptr;

        material_ptr = (FLPS2MaterialData3 *)tag;

        flPS2DmaAddCallTag((unsigned int)&material_ptr->DMATag, sizeof(FLPS2MaterialData3) / sizeof(QWORD) - 1, vert_tag,
                           0, 0);
        flPS2NativeMaterialBind(&material_ptr->DMATag, lpflMaterial->tex);
        flPS2VIF1CodeAddUnpackr((unsigned int)&material_ptr->unpackr, sizeof(FLPS2MaterialData3) / sizeof(QWORD) - 3, 0);
        QWORD_CLEAR(material_ptr->head.UI128);
        material_ptr->giftag.data.UI64[0] = SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1);
        material_ptr->giftag.data.UI32[2] = SCE_GIF_PACKED_AD;
        material_ptr->giftag.data.UI32[3] = 0;
        flPS2SetMaterialData_sub(lpflMaterial->tex, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                 &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2);
        flPS2VIF1CodeAddMscnt((unsigned int)&material_ptr->mscnt);
        break;
    }
    case 4: {
        FLPS2MaterialData4 *material_ptr;

        material_ptr = (FLPS2MaterialData4 *)tag;

        flPS2DmaAddCallTag((unsigned int)&material_ptr->DMATag, sizeof(FLPS2MaterialData4) / sizeof(QWORD) - 1, vert_tag,
                           0, 0);
        flPS2NativeMaterialBind(&material_ptr->DMATag, 0);
        flPS2VIF1CodeAddUnpackr((unsigned int)&material_ptr->unpackr, sizeof(FLPS2MaterialData4) / sizeof(QWORD) - 3, 0);
        QWORD_CLEAR(material_ptr->head.UI128);
        material_ptr->giftag.data.UI64[0] = SCE_GIF_SET_TAG(6, 1, 0, 0, SCE_GIF_PACKED, 1);
        material_ptr->giftag.data.UI32[2] = SCE_GIF_PACKED_AD;
        material_ptr->giftag.data.UI32[3] = 0;
        material_ptr->texA.UI64[0] = 0;
        material_ptr->texA.UI64[1] = SCE_GS_TEXA;
        material_ptr->tex1.UI64[0] = 0;
        material_ptr->tex1.UI64[1] = SCE_GS_TEX1_1;
        material_ptr->tex0.UI64[0] = 0;
        material_ptr->tex0.UI64[1] = SCE_GS_TEX0_1;
        material_ptr->clamp.UI64[0] = 0;
        material_ptr->clamp.UI64[1] = SCE_GS_CLAMP_1;
        material_ptr->miptbp1.UI64[0] = 0;
        material_ptr->miptbp1.UI64[1] = SCE_GS_MIPTBP1_1;
        material_ptr->miptbp2.UI64[0] = 0;
        material_ptr->miptbp2.UI64[1] = SCE_GS_MIPTBP2_1;
        QWORD_CLEAR(material_ptr->dummy.UI128);
        flPS2VIF1CodeAddMscnt((unsigned int)&material_ptr->mscnt);
        break;
    }
    case 5: {
        FLPS2MaterialData5 *material_ptr;

        material_ptr = (FLPS2MaterialData5 *)tag;

        flPS2DmaAddCallTag((unsigned int)&material_ptr->DMATag, sizeof(FLPS2MaterialData5) / sizeof(QWORD) - 1, vert_tag,
                           0, 0);
        flPS2NativeMaterialBind(&material_ptr->DMATag, lpflMaterial->tex);
        flPS2VIF1CodeAddUnpackr((unsigned int)&material_ptr->unpackr, sizeof(FLPS2MaterialData5) / sizeof(QWORD) - 3, 0);
        QWORD_CLEAR(material_ptr->head.UI128);
        material_ptr->giftag.data.UI64[0] = SCE_GIF_SET_TAG(11, 1, 0, 0, SCE_GIF_PACKED, 1);
        material_ptr->giftag.data.UI32[2] = SCE_GIF_PACKED_AD;
        material_ptr->giftag.data.UI32[3] = 0;
        flPS2SetMaterialData_sub_mult(lpflMaterial->tex, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                      &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2,
                                      flTextureStage[1], &material_ptr->tex1_2, &material_ptr->tex0_2,
                                      &material_ptr->clamp_2, &material_ptr->miptbp1_2, &material_ptr->miptbp2_2);
        material_ptr->diffuse.F32[0] = lpflMaterial->diffuse.r;
        material_ptr->diffuse.F32[1] = lpflMaterial->diffuse.g;
        material_ptr->diffuse.F32[2] = lpflMaterial->diffuse.b;
        material_ptr->diffuse.F32[3] = lpflMaterial->diffuse.a * 128.0f;
        flPS2VIF1CodeAddMscnt((unsigned int)&material_ptr->mscnt);
        break;
    }
    }
}

/* Points material_num packets of material_type at tag, one after another, at the textures in tex_list again. */
static void flPS2RetouchMaterialTexData(int material_num, unsigned int material_type, unsigned int tag,
                                        unsigned int *tex_list)
{
    int lp0;
    unsigned int material_size;

    material_size = material_data_size[material_type];

    switch (material_type) {
    case 0: {
        FLPS2MaterialData0 *material_ptr;

        for (lp0 = 0; lp0 < material_num; lp0++, tex_list++) {
            material_ptr = (FLPS2MaterialData0 *)tag;
            flPS2NativeMaterialBind(&material_ptr->DMATag, *tex_list);
            flPS2SetMaterialData_sub(*tex_list, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                     &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2);
            tag += material_size;
        }
        break;
    }
    case 1:
        break;
    case 2: {
        FLPS2MaterialData2 *material_ptr;

        for (lp0 = 0; lp0 < material_num; lp0++, tex_list++) {
            material_ptr = (FLPS2MaterialData2 *)tag;
            flPS2NativeMaterialBind(&material_ptr->DMATag, *tex_list);
            flPS2SetMaterialData_sub(*tex_list, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                     &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2);
            tag += material_size;
        }
        break;
    }
    case 3: {
        FLPS2MaterialData3 *material_ptr;

        for (lp0 = 0; lp0 < material_num; lp0++, tex_list++) {
            material_ptr = (FLPS2MaterialData3 *)tag;
            flPS2NativeMaterialBind(&material_ptr->DMATag, *tex_list);
            flPS2SetMaterialData_sub(*tex_list, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                     &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2);
            tag += material_size;
        }
        break;
    }
    case 4:
        break;
    case 5: {
        FLPS2MaterialData5 *material_ptr;

        for (lp0 = 0; lp0 < material_num; lp0++, tex_list++) {
            material_ptr = (FLPS2MaterialData5 *)tag;
            flPS2NativeMaterialBind(&material_ptr->DMATag, *tex_list);
            flPS2SetMaterialData_sub_mult(*tex_list, &material_ptr->texA, &material_ptr->tex1, &material_ptr->tex0,
                                          &material_ptr->clamp, &material_ptr->miptbp1, &material_ptr->miptbp2,
                                          flTextureStage[1], &material_ptr->tex1_2, &material_ptr->tex0_2,
                                          &material_ptr->clamp_2, &material_ptr->miptbp1_2, &material_ptr->miptbp2_2);
            tag += material_size;
        }
        break;
    }
    }
}

/* The port's: material texture th (0: none) named to the host in its packet's DMA tag (native.h's NATIVE_VIF_BIND_TEX) */
static void flPS2NativeMaterialBind(FLPS2DMATag *tag, unsigned int th)
{
    tag->data.UI32[2] = NATIVE_VIF_BIND_TEX | (th != 0 ? FL_TEXTURE_ID(th) : 0);
    tag->data.UI32[3] =
        NATIVE_VIF_BIND_PAL |
        (th != 0 && (flTexture[FL_TEXTURE_NO(th)].desc & PL_DESC_INDEXED) ? FL_PALETTE_ID(th) + FL_TEXTURE_MAX : 0);
}

/* Sets a material's texture registers for texture th, or clears them if it has none. */
static void flPS2SetMaterialData_sub(unsigned int th, QWORD *texA, QWORD *tex1, QWORD *tex0, QWORD *clamp,
                                     QWORD *miptbp1, QWORD *miptbp2)
{
    if (th != 0) {
        flPS2SetTextureRegister(th, texA->UI64, tex1->UI64, tex0->UI64, clamp->UI64, miptbp1->UI64, miptbp2->UI64,
                                flSystemRenderOperation);
        texA->UI64[1] = SCE_GS_TEXA;
        tex1->UI64[1] = SCE_GS_TEX1_1;
        tex0->UI64[1] = SCE_GS_TEX0_1;
        clamp->UI64[1] = SCE_GS_CLAMP_1;
        miptbp1->UI64[1] = SCE_GS_MIPTBP1_1;
        miptbp2->UI64[1] = SCE_GS_MIPTBP2_1;
    } else {
        texA->UI64[0] = 0;
        texA->UI64[1] = SCE_GS_TEXA;

        tex1->UI64[0] = 0;
        tex1->UI64[1] = SCE_GS_TEX1_1;

        tex0->UI64[0] = 0;
        tex0->UI64[1] = SCE_GS_TEX0_1;

        clamp->UI64[0] = 0;
        clamp->UI64[1] = SCE_GS_CLAMP_1;

        miptbp1->UI64[0] = 0;
        miptbp1->UI64[1] = SCE_GS_MIPTBP1_1;

        miptbp2->UI64[0] = 0;
        miptbp2->UI64[1] = SCE_GS_MIPTBP2_1;
    }
}

/* As flPS2SetMaterialData_sub, then the second context's registers for texture th2. */
static void flPS2SetMaterialData_sub_mult(unsigned int th, QWORD *texA, QWORD *tex1, QWORD *tex0, QWORD *clamp,
                                          QWORD *miptbp1, QWORD *miptbp2, unsigned int th2, QWORD *tex1_2,
                                          QWORD *tex0_2, QWORD *clamp_2, QWORD *miptbp1_2, QWORD *miptbp2_2)
{
    if (th != 0) {
        flPS2SetTextureRegister(th, texA->UI64, tex1->UI64, tex0->UI64, clamp->UI64, miptbp1->UI64, miptbp2->UI64,
                                flSystemRenderOperation);
        texA->UI64[1] = SCE_GS_TEXA;
        tex1->UI64[1] = SCE_GS_TEX1_1;
        tex0->UI64[1] = SCE_GS_TEX0_1;
        clamp->UI64[1] = SCE_GS_CLAMP_1;
        miptbp1->UI64[1] = SCE_GS_MIPTBP1_1;
        miptbp2->UI64[1] = SCE_GS_MIPTBP2_1;
    } else {
        texA->UI64[0] = 0;
        texA->UI64[1] = SCE_GS_TEXA;

        tex1->UI64[0] = 0;
        tex1->UI64[1] = SCE_GS_TEX1_1;

        tex0->UI64[0] = 0;
        tex0->UI64[1] = SCE_GS_TEX0_1;

        clamp->UI64[0] = 0;
        clamp->UI64[1] = SCE_GS_CLAMP_1;

        miptbp1->UI64[0] = 0;
        miptbp1->UI64[1] = SCE_GS_MIPTBP1_1;

        miptbp2->UI64[0] = 0;
        miptbp2->UI64[1] = SCE_GS_MIPTBP2_1;
    }

    if (th2 != 0) {
        flPS2SetTextureRegister(th2, texA->UI64, tex1_2->UI64, tex0_2->UI64, clamp_2->UI64, miptbp1_2->UI64,
                                miptbp2_2->UI64, flSystemRenderOperation);
        texA->UI64[1] = SCE_GS_TEXA;
        tex1_2->UI64[1] = SCE_GS_TEX1_2;
        tex0_2->UI64[1] = SCE_GS_TEX0_2;
        clamp_2->UI64[1] = SCE_GS_CLAMP_2;
        miptbp1_2->UI64[1] = SCE_GS_MIPTBP1_1;
        miptbp2_2->UI64[1] = SCE_GS_MIPTBP2_1;
    } else {
        texA->UI64[0] = 0;
        texA->UI64[1] = SCE_GS_TEXA;

        tex1_2->UI64[0] = 0;
        tex1_2->UI64[1] = SCE_GS_TEX1_2;

        tex0_2->UI64[0] = 0;
        tex0_2->UI64[1] = SCE_GS_TEX0_2;

        clamp_2->UI64[0] = 0;
        clamp_2->UI64[1] = SCE_GS_CLAMP_2;

        miptbp1_2->UI64[0] = 0;
        miptbp1_2->UI64[1] = SCE_GS_MIPTBP1_2;

        miptbp2_2->UI64[0] = 0;
        miptbp2_2->UI64[1] = SCE_GS_MIPTBP2_2;
    }
}

/* Lists the textures clay's materials draw with, each once. */
static void flPS2ClayMakeTextureList(FLPS2Clay *lpClay, int flag)
{
    int lp0;
    int lp1;
    FLMaterial *lpflMaterial;

    lpClay->texture_reload_num = 0;
    for (lp0 = 0; lp0 < lpClay->material_list_num; lp0++) {
        lpflMaterial = &flMATERIAL[lpClay->material_list[lp0]];
        lpClay->material_tex_list[lp0] = 0;
        if (lpflMaterial->tex == 0) {
            continue;
        }
        lpClay->material_tex_list[lp0] = lpflMaterial->tex;
        for (lp1 = 0; lp1 < lpClay->texture_reload_num; lp1++) {
            if (lpClay->texture_list[lp1] == lpflMaterial->tex) {
                goto next;
            }
        }
        lpClay->texture_list[lpClay->texture_reload_num++] = lpflMaterial->tex;
    next:;
    }
}

/* Points every clay's material packets at its textures again, after the textures have moved in VRAM. */
void flPS2ClayRetouchMaterialTag(void)
{
    int i;

    for (i = 0; i < FL_CLAY_MAX; i++) {
        if (flPS2Clay[i].desc != 0 && flPS2Clay[i].model_handle != 0) {
            flPS2ClayRetouchMaterialTag_sub(&flPS2Clay[i]);
        }
    }
    native_mesh_moved();
}

/* Points clay's packets at its model data again, after the model data has moved: the calls from its send data to its
   vertices' packets, and the next tags chaining each vertices' packets. */
static void flPS2ClayRetouchMaterialTag_sub(FLPS2Clay *lpClay)
{
    unsigned int lp0;
    unsigned int model_data_ptr;
    unsigned int model_data_ptr_old;
    unsigned int *vert_tag_ptr;
    unsigned int send_data_ptr;
    unsigned int model_tag;
    unsigned int next_adrs;
    QWORD *work_ptr;

    model_data_ptr_old = lpClay->model_data_adrs;
    lpClay->model_data_adrs = model_data_ptr = (unsigned int)flPS2GetSystemBuffAdrs(lpClay->model_handle);
    vert_tag_ptr = (unsigned int *)(model_data_ptr + lpClay->vertex_tag_offset);
    send_data_ptr = model_data_ptr + lpClay->send_data_offset;

    for (lp0 = 0; lp0 < lpClay->material_list_num; lp0++) {
        model_tag = model_data_ptr + vert_tag_ptr[lp0];
        work_ptr = (QWORD *)send_data_ptr;
        work_ptr->UI32[1] = model_tag;
        send_data_ptr += (work_ptr->UI16[0] + 1) * sizeof(QWORD);
        work_ptr = (QWORD *)model_tag;
        do {
            switch (work_ptr->UI32[0] & DMA_TAG_ID) {
            case DMA_TAG_CNT:
                work_ptr += (work_ptr->UI32[0] & 0xFFFF) + 1;
                break;
            case DMA_TAG_NEXT:
                next_adrs = work_ptr->UI32[1];
                next_adrs -= model_data_ptr_old;
                next_adrs += model_data_ptr;
                work_ptr->UI32[1] = next_adrs;
                work_ptr = (QWORD *)next_adrs;
                break;
            case DMA_TAG_RET:
                model_tag = 0;
                break;
            }
        } while (model_tag != 0);
    }
}

/* Draws clay handle ch: rebuilds its packets if the render states have changed since they were built (or its material
   packets each time, unless it keeps them), reloads its textures, and queues its packets for VIF1, after the shader's
   microcode unless that is already loaded. */
int flExecuteClay(unsigned int ch)
{
    FLPS2Clay *lpflPS2Clay;
    unsigned int matrix_pkt_adrs;
    unsigned int material_ptr;
    unsigned int send_endtag_ptr;
    FLClay mlclay;
    unsigned int model_data_ptr;
    unsigned int calltag;
    unsigned int endtag;

    lpflPS2Clay = &flPS2Clay[ch - 1];
    model_data_ptr = lpflPS2Clay->model_data_adrs;

    if (flPs2State.DrawDisable) {
        return 1;
    }

    if (!(lpflPS2Clay->flag & FLCLAY_NOCOPY)) {
        if (lpflPS2Clay->render_state != flSystemRenderState) {
            flPS2DmaTerminate();
            lpflPS2Clay->render_state = flSystemRenderState;
            if (lpflPS2Clay->model_handle != 0) {
                flPS2ReleaseSystemMemory(lpflPS2Clay->model_handle);
            }
            flPS2GetClayCopy(&mlclay, lpflPS2Clay->mlclay_handle);
            if (flPS2MakeClayData(lpflPS2Clay, &mlclay) == 0) {
                return 0;
            }
            flCompact();
            material_ptr = lpflPS2Clay->model_data_adrs + lpflPS2Clay->send_data_offset;
        } else if (lpflPS2Clay->flag & FLCLAY_KEEPMATERIAL) {
            material_ptr = model_data_ptr + lpflPS2Clay->send_data_offset;
        } else {
            material_ptr = flPS2GetSystemTmpBuff(lpflPS2Clay->send_data_size, 16);
            flPS2MakeMaterialDmaData(lpflPS2Clay, lpflPS2Clay->material_list_num,
                                     lpflPS2Clay->shader_ptr->material_data_type, material_ptr,
                                     lpflPS2Clay->material_list);
            flPS2ClayMakeTextureList(lpflPS2Clay, 0);
        }
        if (lpflPS2Clay->texture_reload_num != 0) {
            flPS2ReloadTexture(lpflPS2Clay->texture_reload_num, lpflPS2Clay->texture_list);
            flPS2RetouchMaterialTexData(lpflPS2Clay->material_list_num, lpflPS2Clay->shader_ptr->material_data_type,
                                        material_ptr, lpflPS2Clay->material_tex_list);
        }
    } else if (lpflPS2Clay->flag & FLCLAY_KEEPMATERIAL) {
        material_ptr = flPS2GetSystemTmpBuff(lpflPS2Clay->send_data_size, 16);
        flPS2_Mem_move16_16A((void *)(model_data_ptr + lpflPS2Clay->send_data_offset), (void *)material_ptr,
                             lpflPS2Clay->send_data_size >> 4);
        if (lpflPS2Clay->texture_reload_num != 0) {
            flPS2ReloadTexture(lpflPS2Clay->texture_reload_num, lpflPS2Clay->texture_list);
            flPS2RetouchMaterialTexData(lpflPS2Clay->material_list_num, lpflPS2Clay->shader_ptr->material_data_type,
                                        material_ptr, lpflPS2Clay->material_tex_list);
        }
    } else {
        material_ptr = flPS2GetSystemTmpBuff(lpflPS2Clay->send_data_size, 16);
        flPS2ClayMakeTextureList(lpflPS2Clay, 0);
        if (lpflPS2Clay->texture_reload_num != 0) {
            flPS2ReloadTexture(lpflPS2Clay->texture_reload_num, lpflPS2Clay->texture_list);
        }
        flPS2MakeMaterialDmaData(lpflPS2Clay, lpflPS2Clay->material_list_num, lpflPS2Clay->shader_ptr->material_data_type,
                                 material_ptr, lpflPS2Clay->material_list);
    }

    send_endtag_ptr = material_ptr +
                      material_data_size[lpflPS2Clay->shader_ptr->material_data_type] * lpflPS2Clay->material_list_num;
    flPs2State.NowVu1Size =
        (lpflPS2Clay->shader_ptr->micro_end_adrs - lpflPS2Clay->shader_ptr->micro_start_adrs) >> 3;
    matrix_pkt_adrs = ((FLPS2MatrixFunc)lpflPS2Clay->shader_ptr->matrix_func)(
        lpflPS2Clay, (lpflPS2Clay->shader_ptr->micro_prog_adrs - lpflPS2Clay->shader_ptr->micro_start_adrs) >> 3,
        material_ptr);

    if (flPs2State.NowVu1Code != lpflPS2Clay->micro_code_no) {
        flPs2State.NowVu1Code = lpflPS2Clay->micro_code_no;
        calltag = flPS2GetSystemTmpBuff(sizeof(QWORD) * 4, 16);
        endtag = calltag + sizeof(QWORD) * 2;
        ((QWORD *)calltag)->UI32[0] = DMA_TAG_CALL | 1;
        ((QWORD *)calltag)->UI32[1] = lpflPS2Clay->shader_ptr->micro_dma_adrs;
        ((QWORD *)calltag)->UI64[1] = 0;
        ((QWORD *)endtag)->UI32[0] = DMA_TAG_IRQ | DMA_TAG_END | 1;
        ((QWORD *)endtag)->UI32[1] = 0;
        ((QWORD *)endtag)->UI64[1] = 0;
        QWORD_CLEAR(((QWORD *)endtag)[1].UI128);
        QWORD_CLEAR(((QWORD *)calltag)[1].UI128);
        flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(calltag), endtag, &flPs2VIF1Control);
    }

    flPS2DmaAddQueue2(0, FL_QUEUE_ADRS(matrix_pkt_adrs) | (FL_QUEUE_CLAY << 28), send_endtag_ptr, &flPs2VIF1Control);
    return 1;
}

/* Frees clay handle's memory and the handle. */
int flReleaseClayHandle(unsigned int handle)
{
    FLPS2Clay *lpflPS2Clay;

    lpflPS2Clay = &flPS2Clay[handle - 1];
    if (handle == 0) {
        return 0;
    }
    if (handle > FL_CLAY_MAX) {
        return 0;
    }
    if (lpflPS2Clay->desc == 0) {
        return 0;
    }
    flPS2DmaTerminate();
    lpflPS2Clay->desc = 0;
    if (handle - 1 < clay_first_free) {
        clay_first_free = handle - 1;
    }
    if (lpflPS2Clay->mlclay_handle != 0) {
        flPS2ReleaseSystemMemory(lpflPS2Clay->mlclay_handle);
    }
    if (lpflPS2Clay->model_handle != 0) {
        flPS2ReleaseSystemMemory(lpflPS2Clay->model_handle);
    }
    flMemset(lpflPS2Clay, 0, sizeof(FLPS2Clay));
    flClayNum--;
    return 1;
}
