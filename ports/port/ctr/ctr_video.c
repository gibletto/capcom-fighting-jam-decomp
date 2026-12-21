/* ctr_video.c  The 3DS's top screen: the game's picture drawn on it by citro3d, scaled from the GS's 640 by 448 to
   the screen's 240 rows (at 4:3, or stretched to its 400 columns), filtered. With the reference renderer the picture
   is read out of the GS's memory and copied into a texture by the GX's display transfer (linear rows to the GPU's
   tiles); with the GPU renderer (ctr_gpu.c) the target it drew into is the texture, already at the screen's scale
   (its targets follow the scale setting, changed here between frames). */
#include <stdlib.h>
#include <string.h>

#include <3ds.h>
#include <citro3d.h>

#include "ctr_gpu.h"
#include "ctr_video.h"
#include "ctr_video_shbin.h"
#include "host.h"

#define SCREEN_W 400
#define SCREEN_H 240
#define PIC_W 1024 /* the soft picture's texture */
#define PIC_H 512

#define SCREEN_TRANSFER_FLAGS                                                                                          \
    (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |                                  \
     GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |                    \
     GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
#define TEXTURE_TRANSFER_FLAGS                                                                                         \
    (GX_TRANSFER_FLIP_VERT(1) | GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_RAW_COPY(0) |                                  \
     GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGBA8) |                   \
     GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

shaderProgram_s ctr_program;
int ctr_u_proj;

static DVLB_s *dvlb;
static C3D_RenderTarget *top;
static C3D_Mtx screen_proj;
static int soft, scale;
static C3D_Tex pic_tex;
static uint32_t *pic_linear; /* the soft picture's rows, as the display transfer takes them */
static uint32_t *pic;
static u32 shown; /* the vertical blanks' count at the last picture */

void ctr_video_scale(int s)
{
    scale = s;
}

void ctr_video_start(int soft_picture)
{
    C3D_AttrInfo *attr;

    soft = soft_picture;
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 8);
    top = C3D_RenderTargetCreate(SCREEN_H, SCREEN_W, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (top == NULL) {
        host_fatal("video: no top screen target");
    }
    C3D_RenderTargetSetOutput(top, GFX_TOP, GFX_LEFT, SCREEN_TRANSFER_FLAGS);
    dvlb = DVLB_ParseFile((u32 *)ctr_video_shbin, ctr_video_shbin_size);
    shaderProgramInit(&ctr_program);
    shaderProgramSetVsh(&ctr_program, &dvlb->DVLE[0]);
    C3D_BindProgram(&ctr_program);
    ctr_u_proj = shaderInstanceGetUniformLocation(ctr_program.vertexShader, "projection");
    attr = C3D_GetAttrInfo();
    AttrInfo_Init(attr);
    AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 4);         /* x, y, z, w */
    AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 2);         /* s, t */
    AttrInfo_AddLoader(attr, 2, GPU_UNSIGNED_BYTE, 4); /* R, G, B, A */
    Mtx_OrthoTilt(&screen_proj, 0.0f, SCREEN_W, SCREEN_H, 0.0f, 0.0f, 1.0f, true);
    if (soft) {
        pic_linear = linearAlloc(PIC_W * PIC_H * 4);
        pic = malloc(PIC_W * PIC_H * 4);
        if (pic_linear == NULL || pic == NULL || !C3D_TexInit(&pic_tex, PIC_W, PIC_H, GPU_RGBA8)) {
            host_fatal("video: no room for the picture");
        }
        memset(pic_linear, 0, PIC_W * PIC_H * 4);
        C3D_TexSetFilter(&pic_tex, GPU_LINEAR, GPU_LINEAR);
    }
}

/* the soft picture into its texture: 0 when there's none */
static int soft_picture(float *s1, float *t1)
{
    int w, h, y;

    if (!gs_host_picture(pic, PIC_W, PIC_H, &w, &h)) {
        return 0;
    }
    for (y = 0; y < h; y++) {
        const uint32_t *in = pic + y * w;
        uint32_t *out = pic_linear + y * PIC_W;
        int x;

        for (x = 0; x < w; x++) {
            out[x] = in[x] << 8 | 0xFF;
        }
    }
    GSPGPU_FlushDataCache(pic_linear, PIC_W * PIC_H * 4);
    C3D_SyncDisplayTransfer(pic_linear, GX_BUFFER_DIM(PIC_W, PIC_H), pic_tex.data, GX_BUFFER_DIM(PIC_W, PIC_H),
                            TEXTURE_TRANSFER_FLAGS);
    *s1 = (float)w / PIC_W;
    *t1 = (float)h / PIC_H;
    return 1;
}

static void quad(float x0, float y0, float x1, float y1, float s0, float t0, float s1, float t1)
{
    C3D_ImmDrawBegin(GPU_TRIANGLE_STRIP);
    C3D_ImmSendAttrib(x0, y0, 0.5f, 1.0f);
    C3D_ImmSendAttrib(s0, t0, 0.0f, 0.0f);
    C3D_ImmSendAttrib(255.0f, 255.0f, 255.0f, 255.0f);
    C3D_ImmSendAttrib(x0, y1, 0.5f, 1.0f);
    C3D_ImmSendAttrib(s0, t1, 0.0f, 0.0f);
    C3D_ImmSendAttrib(255.0f, 255.0f, 255.0f, 255.0f);
    C3D_ImmSendAttrib(x1, y0, 0.5f, 1.0f);
    C3D_ImmSendAttrib(s1, t0, 0.0f, 0.0f);
    C3D_ImmSendAttrib(255.0f, 255.0f, 255.0f, 255.0f);
    C3D_ImmSendAttrib(x1, y1, 0.5f, 1.0f);
    C3D_ImmSendAttrib(s1, t1, 0.0f, 0.0f);
    C3D_ImmSendAttrib(255.0f, 255.0f, 255.0f, 255.0f);
    C3D_ImmDrawEnd();
}

void ctr_video_present(void)
{
    C3D_Tex *tex = NULL;
    float s0 = 0.0f, t0 = 1.0f, s1 = 1.0f, t1 = 0.0f, x0, x1;
    C3D_TexEnv *env;

    ctr_frame_begin();
    if (soft) {
        float sw, th;

        if (soft_picture(&sw, &th)) {
            tex = &pic_tex;
            s1 = sw;
            t1 = 1.0f - th;
        }
    } else {
        ctr_gpu_scale(scale == CTR_SCALE_STRETCH);
        tex = ctr_gpu_picture(&s0, &t0, &s1, &t1);
    }
    C3D_RenderTargetClear(top, C3D_CLEAR_ALL, 0x000000FF, 0);
    C3D_FrameDrawOn(top);
    if (tex != NULL) {
        C3D_BindProgram(&ctr_program);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, ctr_u_proj, &screen_proj);
        C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
        C3D_AlphaTest(false, GPU_ALWAYS, 0);
        C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
        C3D_CullFace(GPU_CULL_NONE);
        C3D_DepthMap(true, -1.0f, 0.0f);
        C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0);
        C3D_TexBind(0, tex);
        env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
        for (int i = 1; i < 6; i++) {
            C3D_TexEnvInit(C3D_GetTexEnv(i));
        }
        if (scale == CTR_SCALE_STRETCH) {
            x0 = 0.0f;
            x1 = SCREEN_W;
        } else {
            x0 = (SCREEN_W - SCREEN_H * 4 / 3) / 2;
            x1 = x0 + SCREEN_H * 4 / 3;
        }
        quad(x0, 0.0f, x1, SCREEN_H, s0, t0, s1, t1);
    }
    /* the next vertical blank, unless one has come since the last picture: no faster than the screen, and no wait
       for one when the frame took longer */
    if (C3D_FrameCounter(0) == shown) {
        C3D_FrameSync();
    }
    shown = C3D_FrameCounter(0);
    ctr_frame_end();
}

void ctr_video_end(void)
{
    ctr_frame_end();
    if (soft) {
        C3D_TexDelete(&pic_tex);
        linearFree(pic_linear);
        free(pic);
    }
    C3D_RenderTargetDelete(top);
    shaderProgramFree(&ctr_program);
    DVLB_Free(dvlb);
    C3D_Fini();
}
