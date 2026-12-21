/* The native renderer's copy of the decomp's acrsdk/ps2/flps2shader.c (NATIVE.md):
   what differs from it is the native path's. */
/* The foundation library's VU1 shaders: the shader a clay draws with, and the packet of colours and matrices each
   shader starts from. */
#include "eestruct.h"
#include "flps2d3d.h"
#include "flps2dma.h"
#include "flps2etc.h"
#include "flps2math.h"
#include "flps2shader.h"
#include "flps2vu0.h"
#include "foundaps2.h"
#include "stddef.h"

/* a packet's DMA tag and VIF codes */
typedef struct {
    QWORD data;
} FLPS2DMATag;

typedef struct {
    QWORD data;
} FLPS2VIFCode;

/* Each shader's first packet: the colours and matrices it starts from, unpacked to the start of VU1's memory, and
   the code starting VU1's program. */
typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
    QWORD system_ambient;
    QWORD fade_color;
    MTX world_screen_matrix;
    MTX world_clip_matrix;
    float tex_matrix[3][4];
    MTX viewport_matrix;
    FLPS2VIFCode VIFMscal;
} FLPS2Matrix_0051;

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
    QWORD system_ambient;
    MTX world_screen_matrix;
    MTX world_clip_matrix;
    float tex_matrix[3][4];
    MTX viewport_matrix;
    FLPS2VIFCode VIFMscal;
} FLPS2Matrix_0026;

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
    QWORD system_ambient;
    QWORD fade_color;
    MTX world_screen_matrix;
    MTX world_clip_matrix;
    MTX viewport_matrix;
    FLPS2VIFCode VIFMscal;
} FLPS2Matrix_001D;

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
    QWORD system_ambient;
    QWORD fade_color;
    MTX world_screen_matrix;
    MTX world_clip_matrix;
    float tex_matrix[3][4];
    FLPS2VIFCode VIFMscal;
} FLPS2Matrix_0013;

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
    QWORD system_ambient;
    QWORD fade_color;
    MTX world_screen_matrix;
    MTX world_clip_matrix;
    FLPS2VIFCode VIFMscal;
} FLPS2Matrix_000F;

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
    QWORD system_ambient;
    MTX world_screen_matrix;
    MTX world_clip_matrix;
    float tex_matrix[3][4];
    FLPS2VIFCode VIFMscal;
} FLPS2Matrix_0009;

typedef struct {
    FLPS2DMATag DMATag;
    FLPS2VIFCode VIFCode;
    QWORD system_ambient;
    MTX world_screen_matrix;
    MTX world_clip_matrix;
    FLPS2VIFCode VIFMscal;
} FLPS2Matrix_0005;

/* the DMA tag sending the qwc quadwords after it, then going on to the tag at next */
#define SET_DMATAG_NEXT(tag, qwc, next)                                                                             \
    ((tag).data.UI32[0] = (qwc) + DMA_TAG_NEXT, (tag).data.UI32[1] = (next), (tag).data.UI64[1] = 0)

/* the VIF codes waiting for the GIF, then unpacking num quadwords to the start of VU1's memory */
#define SET_VIFCODE_UNPACK(code, num)                                                                               \
    ((code).data.UI32[0] = SCE_VIF1_SET_FLUSHA(0), (code).data.UI32[1] = 0,                                         \
     (code).data.UI32[2] = SCE_VIF1_SET_STCYCL(4, 4, 0),                                                            \
     (code).data.UI32[3] = SCE_VIF1_SET_UNPACK(0, num, SCE_VIF_V4_32, 0))

/* the VIF code starting VU1's program at adrs */
#define SET_VIFCODE_MSCALF(code, adrs)                                                                              \
    ((code).data.UI32[0] = SCE_VIF1_SET_MSCALF(adrs, 0), (code).data.UI32[1] = 0, (code).data.UI32[2] = 0,          \
     (code).data.UI32[3] = 0)

/* the ambient light, scaled to the shader's colour range */
#define SET_AMBIENT(qw, lpflPS2Clay)                                                                                \
    ((qw).F32[0] = flPS2Ambient[0] * (lpflPS2Clay)->shader_ptr->max_color,                                          \
     (qw).F32[1] = flPS2Ambient[1] * (lpflPS2Clay)->shader_ptr->max_color,                                          \
     (qw).F32[2] = flPS2Ambient[2] * (lpflPS2Clay)->shader_ptr->max_color, (qw).F32[3] = flPS2Ambient[3])

/* the fade colour */
#define SET_FADE_COLOR(qw)                                                                                          \
    ((qw).F32[0] = flPS2FadeColor[0], (qw).F32[1] = flPS2FadeColor[1], (qw).F32[2] = flPS2FadeColor[2],             \
     (qw).F32[3] = flPS2FadeColor[3])

/* the texture matrix's rows 0, 1 and 3 */
#ifdef HOST_PORT /* a host's: the rows copied in C */
#define SET_TEX_MATRIX(tex_matrix)                                                                                  \
    (flMemcpy((tex_matrix)[0], flMATRIX[FLMAT_TEXTURE].a[0], 16), flMemcpy((tex_matrix)[1], flMATRIX[FLMAT_TEXTURE].a[1], 16), \
     flMemcpy((tex_matrix)[2], flMATRIX[FLMAT_TEXTURE].a[3], 16))
#else
#define SET_TEX_MATRIX(tex_matrix)                                                                                  \
    __asm__ __volatile__(".set noreorder\n"                                                                         \
                         "lqc2 vf4, 0x0(%0)\n"                                                                      \
                         "lqc2 vf5, 0x10(%0)\n"                                                                     \
                         "lqc2 vf6, 0x30(%0)\n"                                                                     \
                         "sqc2 vf4, 0x0(%1)\n"                                                                      \
                         "sqc2 vf5, 0x10(%1)\n"                                                                     \
                         "sqc2 vf6, 0x20(%1)\n"                                                                     \
                         ".set reorder\n"                                                                           \
                         :                                                                                          \
                         : "r"(&flMATRIX[FLMAT_TEXTURE]), "r"(tex_matrix))
#endif

/* a shader: its microcode and where its program ends, the routine building its first packet, the data it takes
   and gives, the VU1 memory it uses and its colour range */
#define SHADER_PARAM(code, end, matrix_func, material, input, output, vu_mem_size, max_color)                       \
    { (unsigned int)(code), 0, 0, (end), (unsigned int)(matrix_func), (material), (input), (output), (vu_mem_size), \
      (max_color), NULL }

static unsigned int flPS2AddMatrix_0051(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs,
                                        unsigned int material_adrs);
static unsigned int flPS2AddMatrix_0026(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs,
                                        unsigned int material_adrs);
static unsigned int flPS2AddMatrix_001D(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs,
                                        unsigned int material_adrs);
static unsigned int flPS2AddMatrix_0013(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs,
                                        unsigned int material_adrs);
static unsigned int flPS2AddMatrix_000F(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs,
                                        unsigned int material_adrs);
static unsigned int flPS2AddMatrix_0009(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs,
                                        unsigned int material_adrs);
static unsigned int flPS2AddMatrix_0005(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs,
                                        unsigned int material_adrs);

/* Picks the shader for lpflPS2Clay's render state and vertex format: micro_code_no and shader_ptr, or -1 and NULL
   when none fits. */
void flPS2SetShaderParam(FLPS2Clay *lpflPS2Clay)
{
    unsigned int shader;
    unsigned int desc;
    static FLPS2ShaderParam param_0006_0002[1] = {
        SHADER_PARAM(Vu1Code_0006_0002, 0xCC0, flPS2AddMatrix_001D, 3, 5, 0, 0xC80, 128.0f),
    };
    static FLPS2ShaderParam param_000f_0002[1] = {
        SHADER_PARAM(Vu1Code_000f_0002, 0x2C0, flPS2AddMatrix_0005, 3, 5, 0, 0xF80, 128.0f),
    };
    static FLPS2ShaderParam param_000f_0006[1] = {
        SHADER_PARAM(Vu1Code_000f_0006, 0x2A8, flPS2AddMatrix_0005, 4, 7, 1, 0xF80, 255.0f),
    };
    static FLPS2ShaderParam param_0010_0002[1] = {
        SHADER_PARAM(Vu1Code_0010_0002, 0x308, flPS2AddMatrix_0005, 0, 4, 0, 0xC80, 128.0f),
    };
    static FLPS2ShaderParam param_0010_0006[1] = {
        SHADER_PARAM(Vu1Code_0010_0006, 0x2E8, flPS2AddMatrix_0005, 1, 6, 1, 0xA00, 255.0f),
    };
    static FLPS2ShaderParam param_0011_0002[1] = {
        SHADER_PARAM(Vu1Code_0011_0002, 0x2D0, flPS2AddMatrix_000F, 3, 5, 0, 0xF80, 128.0f),
    };
    static FLPS2ShaderParam param_0011_0006[1] = {
        SHADER_PARAM(Vu1Code_0011_0006, 0x298, flPS2AddMatrix_000F, 4, 7, 1, 0xF80, 255.0f),
    };
    static FLPS2ShaderParam param_0012_0002[1] = {
        SHADER_PARAM(Vu1Code_0012_0002, 0x340, flPS2AddMatrix_000F, 0, 4, 0, 0xC80, 128.0f),
    };
    static FLPS2ShaderParam param_0012_0006[1] = {
        SHADER_PARAM(Vu1Code_0012_0006, 0x318, flPS2AddMatrix_000F, 1, 6, 1, 0xA00, 255.0f),
    };
    static FLPS2ShaderParam param_0022_0002[1] = {
        SHADER_PARAM(Vu1Code_0022_0002, 0x320, flPS2AddMatrix_0009, 0, 4, 0, 0xC80, 128.0f),
    };
    static FLPS2ShaderParam param_0023_0002[1] = {
        SHADER_PARAM(Vu1Code_0023_0002, 0x340, flPS2AddMatrix_0013, 0, 4, 0, 0xBE0, 128.0f),
    };
    static FLPS2ShaderParam param_0024_0002[1] = {
        SHADER_PARAM(Vu1Code_0024_0002, 0x2D8, flPS2AddMatrix_0009, 3, 5, 0, 0xFA0, 128.0f),
    };
    static FLPS2ShaderParam param_0025_0002[1] = {
        SHADER_PARAM(Vu1Code_0025_0002, 0x2E8, flPS2AddMatrix_0013, 3, 5, 0, 0xF00, 128.0f),
    };
    static FLPS2ShaderParam param_003e_0002[1] = {
        SHADER_PARAM(Vu1Code_003e_0002, 0xCD8, flPS2AddMatrix_0026, 3, 5, 0, 0xC80, 128.0f),
    };
    static FLPS2ShaderParam param_0057_0002[1] = {
        SHADER_PARAM(Vu1Code_0057_0002, 0xF88, flPS2AddMatrix_0051, 3, 5, 0, 0xB40, 128.0f),
    };

    lpflPS2Clay->micro_code_no = -1;
    lpflPS2Clay->shader_ptr = NULL;
    shader = lpflPS2Clay->render_state & 0xFFFFFF;
    desc = lpflPS2Clay->desc | lpflPS2Clay->ver_desc;
    switch (lpflPS2Clay->render_state & 0xFF000000) {
    case 0:
        switch (shader) {
        case 0x202:
        case 0x20202:
        case 0x222:
        case 0x20020:
        case 0x80:
        case 0x20080:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 0;
                lpflPS2Clay->shader_ptr = param_0006_0002;
                break;
            }
            break;
        case 0x20E:
        case 0x200:
        case 0x20200:
        case 0x8802:
        case 0x8702:
        case 0xC806:
        case 0xC70A:
        case 0x2C8A0:
        case 0:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 1;
                lpflPS2Clay->shader_ptr = param_000f_0002;
                break;
            case 0x21025:
            case 0x121025:
                lpflPS2Clay->micro_code_no = 2;
                lpflPS2Clay->shader_ptr = param_000f_0006;
                break;
            }
            break;
        case 2:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 3;
                lpflPS2Clay->shader_ptr = param_0010_0002;
                break;
            case 0x21025:
            case 0x121025:
                lpflPS2Clay->micro_code_no = 4;
                lpflPS2Clay->shader_ptr = param_0010_0006;
                break;
            }
            break;
        case 0x20000:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 5;
                lpflPS2Clay->shader_ptr = param_0011_0002;
                break;
            case 0x21025:
            case 0x121025:
                lpflPS2Clay->micro_code_no = 6;
                lpflPS2Clay->shader_ptr = param_0011_0006;
                break;
            }
            break;
        case 0x20002:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 7;
                lpflPS2Clay->shader_ptr = param_0012_0002;
                break;
            case 0x21025:
            case 0x121025:
                lpflPS2Clay->micro_code_no = 8;
                lpflPS2Clay->shader_ptr = param_0012_0006;
                break;
            }
            break;
        case 0x8222:
        case 0x2A2:
        case 0x282:
        case 0x8202:
        case 0x28202:
        case 0x8200:
        case 0x8000:
        case 0x8002:
        case 0x28200:
        case 0x28000:
        case 0x28002:
        case 0x4202:
        case 0x24202:
        case 0x4200:
        case 0x24200:
        case 0x4002:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 9;
                lpflPS2Clay->shader_ptr = param_0022_0002;
                break;
            }
            break;
        case 0x24002:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 10;
                lpflPS2Clay->shader_ptr = param_0023_0002;
                break;
            }
            break;
        case 0x4000:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 11;
                lpflPS2Clay->shader_ptr = param_0024_0002;
                break;
            }
            break;
        case 0x24000:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 12;
                lpflPS2Clay->shader_ptr = param_0025_0002;
                break;
            }
            break;
        case 0xC202:
        case 0x2C202:
        case 0xC200:
        case 0x2C200:
        case 0xC002:
        case 0x2C002:
        case 0xC000:
        case 0x2C000:
        case 0x28080:
        case 0x2C080:
        case 0x2C280:
        case 0x302:
        case 0x402:
        case 0x28022:
        case 0x4222:
        case 0x24020:
        case 0x240A0:
        case 0x200A0:
        case 0x28020:
        case 0x8080:
        case 0x4080:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 13;
                lpflPS2Clay->shader_ptr = param_003e_0002;
                break;
            }
            break;
        case 0xC080:
        case 0x878A:
        case 0x8782:
        case 0x870A:
        case 0x2C800:
        case 0xC886:
        case 0xC78A:
        case 0x28800:
        case 0x8882:
        case 0x802:
        case 0xC802:
        case 0x24300:
        case 0x2C8A6:
        case 0x2C822:
        case 0x2C802:
        case 0x28802:
        case 0x2C880:
        case 0x2C820:
        case 0x2C380:
        case 0x24380:
        case 0x2C480:
        case 0x24480:
        case 0x24080:
            switch (desc) {
            case 0x21035:
            case 0x121035:
                lpflPS2Clay->micro_code_no = 14;
                lpflPS2Clay->shader_ptr = param_0057_0002;
                break;
            }
            break;
        case 0x280A0:
            break;
        }
        break;
    case 0x28002:
    case 0x06000000:
    case 0x08000000:
        break;
    }
}

/* lpdst = lpsrc1 x lpsrc2 */
static void flPS2matMul(MTX *lpdst, MTX *lpsrc1, MTX *lpsrc2)
{
#ifdef HOST_PORT /* a host's: the library's own */
    flmatMul(lpdst, lpsrc1, lpsrc2);
#else
    __asm__ __volatile__(".set noreorder\n"
                         "lqc2 vf4, 0x0(%2)\n"
                         "lqc2 vf5, 0x10(%2)\n"
                         "lqc2 vf6, 0x20(%2)\n"
                         "lqc2 vf7, 0x30(%2)\n"
                         "lqc2 vf8, 0x0(%1)\n"
                         "lqc2 vf9, 0x10(%1)\n"
                         "lqc2 vf10, 0x20(%1)\n"
                         "lqc2 vf11, 0x30(%1)\n"
                         VU0_MUL44
                         ".set reorder\n"
                         :
                         : "r"(lpdst), "r"(lpsrc1), "r"(lpsrc2));
#endif
}

/* lpdst2 = lpsrc1 x lpsrc2, and lpdst1 = lpdst2 x lpsrc3 */
static void flPS2matMul2(MTX *lpdst1, MTX *lpdst2, MTX *lpsrc1, MTX *lpsrc2, MTX *lpsrc3)
{
#ifdef HOST_PORT /* a host's: the library's own */
    flmatMul(lpdst2, lpsrc1, lpsrc2);
    flmatMul(lpdst1, lpdst2, lpsrc3);
#else
    __asm__ __volatile__(".set noreorder\n"
                         "lqc2 vf4, 0x0(%3)\n"
                         "lqc2 vf5, 0x10(%3)\n"
                         "lqc2 vf6, 0x20(%3)\n"
                         "lqc2 vf7, 0x30(%3)\n"
                         "lqc2 vf8, 0x0(%2)\n"
                         "lqc2 vf9, 0x10(%2)\n"
                         "lqc2 vf10, 0x20(%2)\n"
                         "lqc2 vf11, 0x30(%2)\n"
                         "vmulax.xyzw ACC, vf4, vf8x\n"
                         "vmadday.xyzw ACC, vf5, vf8y\n"
                         "vmaddaz.xyzw ACC, vf6, vf8z\n"
                         "vmaddw.xyzw vf8, vf7, vf8w\n"
                         "vmulax.xyzw ACC, vf4, vf9x\n"
                         "vmadday.xyzw ACC, vf5, vf9y\n"
                         "vmaddaz.xyzw ACC, vf6, vf9z\n"
                         "vmaddw.xyzw vf9, vf7, vf9w\n"
                         "vmulax.xyzw ACC, vf4, vf10x\n"
                         "vmadday.xyzw ACC, vf5, vf10y\n"
                         "vmaddaz.xyzw ACC, vf6, vf10z\n"
                         "vmaddw.xyzw vf10, vf7, vf10w\n"
                         "vmulax.xyzw ACC, vf4, vf11x\n"
                         "vmadday.xyzw ACC, vf5, vf11y\n"
                         "vmaddaz.xyzw ACC, vf6, vf11z\n"
                         "vmaddw.xyzw vf11, vf7, vf11w\n"
                         "sqc2 vf8, 0x0(%1)\n"
                         "sqc2 vf9, 0x10(%1)\n"
                         "sqc2 vf10, 0x20(%1)\n"
                         "sqc2 vf11, 0x30(%1)\n"
                         "lqc2 vf4, 0x0(%4)\n"
                         "lqc2 vf5, 0x10(%4)\n"
                         "lqc2 vf6, 0x20(%4)\n"
                         "lqc2 vf7, 0x30(%4)\n"
                         VU0_MUL44
                         ".set reorder\n"
                         :
                         : "r"(lpdst1), "r"(lpdst2), "r"(lpsrc1), "r"(lpsrc2), "r"(lpsrc3));
#endif
}

static unsigned int flPS2AddMatrix_0005(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs)
{
    unsigned int ret_adrs;
    FLPS2Matrix_0005 *pkt;
    MTX mat;

    ret_adrs = flPS2GetSystemTmpBuff(sizeof(FLPS2Matrix_0005), 16);
    pkt = (FLPS2Matrix_0005 *)ret_adrs;
    SET_DMATAG_NEXT(pkt->DMATag, sizeof(FLPS2Matrix_0005) / 16 - 1, material_adrs);
    SET_VIFCODE_UNPACK(pkt->VIFCode, sizeof(FLPS2Matrix_0005) / 16 - 3);
    SET_AMBIENT(pkt->system_ambient, lpflPS2Clay);
    flPS2matMul2(&pkt->world_screen_matrix, &mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW], &flPS2VIEWPROJ);
    flPS2matMul(&pkt->world_clip_matrix, &mat, &flPS2CLIPPROJ);
    SET_VIFCODE_MSCALF(pkt->VIFMscal, vu1_start_adrs);
    return ret_adrs;
}

static unsigned int flPS2AddMatrix_0009(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs)
{
    unsigned int qwc;
    unsigned int ret_adrs;
    FLPS2Matrix_0009 *pkt;
    MTX mat;

    ret_adrs = flPS2GetSystemTmpBuff(sizeof(FLPS2Matrix_0009), 16);
    pkt = (FLPS2Matrix_0009 *)ret_adrs;
    qwc = sizeof(FLPS2Matrix_0009) / 16 - 1;
    SET_DMATAG_NEXT(pkt->DMATag, qwc, material_adrs);
    SET_VIFCODE_UNPACK(pkt->VIFCode, qwc - 2);
    SET_AMBIENT(pkt->system_ambient, lpflPS2Clay);
    flPS2matMul2(&pkt->world_screen_matrix, &mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW], &flPS2VIEWPROJ);
    flPS2matMul(&pkt->world_clip_matrix, &mat, &flPS2CLIPPROJ);
    SET_TEX_MATRIX(pkt->tex_matrix);
    SET_VIFCODE_MSCALF(pkt->VIFMscal, vu1_start_adrs);
    return ret_adrs;
}

static unsigned int flPS2AddMatrix_000F(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs)
{
    unsigned int ret_adrs;
    FLPS2Matrix_000F *pkt;
    MTX mat;

    ret_adrs = flPS2GetSystemTmpBuff(sizeof(FLPS2Matrix_000F), 16);
    pkt = (FLPS2Matrix_000F *)ret_adrs;
    SET_DMATAG_NEXT(pkt->DMATag, sizeof(FLPS2Matrix_000F) / 16 - 1, material_adrs);
    SET_VIFCODE_UNPACK(pkt->VIFCode, sizeof(FLPS2Matrix_000F) / 16 - 3);
    SET_AMBIENT(pkt->system_ambient, lpflPS2Clay);
    SET_FADE_COLOR(pkt->fade_color);
    flPS2matMul2(&pkt->world_screen_matrix, &mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW], &flPS2VIEWPROJ);
    flPS2matMul(&pkt->world_clip_matrix, &mat, &flPS2CLIPPROJ);
    SET_VIFCODE_MSCALF(pkt->VIFMscal, vu1_start_adrs);
    return ret_adrs;
}

static unsigned int flPS2AddMatrix_0013(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs)
{
    unsigned int qwc;
    unsigned int ret_adrs;
    FLPS2Matrix_0013 *pkt;
    MTX mat;

    ret_adrs = flPS2GetSystemTmpBuff(sizeof(FLPS2Matrix_0013), 16);
    pkt = (FLPS2Matrix_0013 *)ret_adrs;
    qwc = sizeof(FLPS2Matrix_0013) / 16 - 1;
    SET_DMATAG_NEXT(pkt->DMATag, qwc, material_adrs);
    SET_VIFCODE_UNPACK(pkt->VIFCode, qwc - 2);
    SET_AMBIENT(pkt->system_ambient, lpflPS2Clay);
    SET_FADE_COLOR(pkt->fade_color);
    flPS2matMul2(&pkt->world_screen_matrix, &mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW], &flPS2VIEWPROJ);
    flPS2matMul(&pkt->world_clip_matrix, &mat, &flPS2CLIPPROJ);
    SET_TEX_MATRIX(pkt->tex_matrix);
    SET_VIFCODE_MSCALF(pkt->VIFMscal, vu1_start_adrs);
    return ret_adrs;
}

static unsigned int flPS2AddMatrix_001D(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs)
{
    unsigned int ret_adrs;
    FLPS2Matrix_001D *pkt;
    MTX mat;

    ret_adrs = flPS2GetSystemTmpBuff(sizeof(FLPS2Matrix_001D), 16);
    pkt = (FLPS2Matrix_001D *)ret_adrs;
    SET_DMATAG_NEXT(pkt->DMATag, sizeof(FLPS2Matrix_001D) / 16 - 1, material_adrs);
    SET_VIFCODE_UNPACK(pkt->VIFCode, sizeof(FLPS2Matrix_001D) / 16 - 3);
    SET_AMBIENT(pkt->system_ambient, lpflPS2Clay);
    SET_FADE_COLOR(pkt->fade_color);
    flPS2matMul2(&pkt->world_screen_matrix, &mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW], &flPS2VIEWPROJ);
    flPS2matMul(&pkt->world_clip_matrix, &mat, &flPS2CLIPPROJ);
    pkt->viewport_matrix = flPS2VIEWPORT;
    SET_VIFCODE_MSCALF(pkt->VIFMscal, vu1_start_adrs);
    return ret_adrs;
}

static unsigned int flPS2AddMatrix_0026(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs)
{
    unsigned int qwc;
    unsigned int ret_adrs;
    FLPS2Matrix_0026 *pkt;
    MTX mat;

    ret_adrs = flPS2GetSystemTmpBuff(sizeof(FLPS2Matrix_0026), 16);
    pkt = (FLPS2Matrix_0026 *)ret_adrs;
    qwc = sizeof(FLPS2Matrix_0026) / 16 - 1;
    SET_DMATAG_NEXT(pkt->DMATag, qwc, material_adrs);
    SET_VIFCODE_UNPACK(pkt->VIFCode, qwc - 2);
    SET_AMBIENT(pkt->system_ambient, lpflPS2Clay);
    SET_TEX_MATRIX(pkt->tex_matrix);
    flPS2matMul2(&pkt->world_screen_matrix, &mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW], &flPS2VIEWPROJ);
    flPS2matMul(&pkt->world_clip_matrix, &mat, &flPS2CLIPPROJ);
    pkt->viewport_matrix = flPS2VIEWPORT;
    SET_VIFCODE_MSCALF(pkt->VIFMscal, vu1_start_adrs);
    return ret_adrs;
}

static unsigned int flPS2AddMatrix_0051(FLPS2Clay *lpflPS2Clay, unsigned int vu1_start_adrs, unsigned int material_adrs)
{
    unsigned int qwc;
    unsigned int ret_adrs;
    FLPS2Matrix_0051 *pkt;
    MTX mat;

    ret_adrs = flPS2GetSystemTmpBuff(sizeof(FLPS2Matrix_0051), 16);
    pkt = (FLPS2Matrix_0051 *)ret_adrs;
    qwc = sizeof(FLPS2Matrix_0051) / 16 - 1;
    SET_DMATAG_NEXT(pkt->DMATag, qwc, material_adrs);
    SET_VIFCODE_UNPACK(pkt->VIFCode, qwc - 2);
    SET_AMBIENT(pkt->system_ambient, lpflPS2Clay);
    SET_FADE_COLOR(pkt->fade_color);
    flPS2matMul2(&pkt->world_screen_matrix, &mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW], &flPS2VIEWPROJ);
    flPS2matMul(&pkt->world_clip_matrix, &mat, &flPS2CLIPPROJ);
    SET_TEX_MATRIX(pkt->tex_matrix);
    pkt->viewport_matrix = flPS2VIEWPORT;
    SET_VIFCODE_MSCALF(pkt->VIFMscal, vu1_start_adrs);
    return ret_adrs;
}
