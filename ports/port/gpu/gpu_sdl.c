/* gpu_sdl.c  gpu_gs.c's back end on SDL_GPU (Vulkan, Direct3D 12, Metal): the images as GPU textures, the uploads
   kept in a staging buffer and run in a copy pass before the next pass or download, each pass a command buffer of
   its own. The shader is gpu_gs.hlsl, built into gpu_gs_shaders.h. */
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

#include "gpu_gs.h"
#include "gpu_gs_shaders.h"
#include "gpu_sdl.h"
#include "host.h"

struct GpuImage {
    SDL_GPUTexture *tex;
    int w, h, kind;
};

/* an upload waiting: a texture's rectangle, or (tex NULL) the vertices */
typedef struct {
    SDL_GPUTexture *tex;
    int x, y, w, h;
    uint32_t at, size;
} Upload;

#define PALETTE_ROWS 256

static SDL_GPUDevice *dev;
static SDL_GPUShader *vs, *ps;
static SDL_GPUGraphicsPipeline *present; /* the picture with the kept bits cleared */
static SDL_GPUTexture *picture;
static int picture_w, picture_h;
static SDL_GPUSampler *point;
static SDL_GPUTexture *pal_tex, *dummy;
static SDL_GPUTextureFormat depth_format;
static SDL_GPUBuffer *vbuf;
static uint32_t vbuf_size;
static uint8_t *stage;
static uint32_t stage_used, stage_cap;
static Upload *ups;
static int nups, ups_max;
static SDL_GPUTransferBuffer *up_tb, *down_tb;
static uint32_t up_size, down_size;

typedef struct {
    uint32_t key;
    SDL_GPUGraphicsPipeline *p;
} Pipe;
static Pipe pipes[512];
static int npipes;
static int started;

static void fail(const char *what)
{
    host_fatal("gpu: %s (%s)", what, SDL_GetError());
}

static SDL_GPUTexture *texture(SDL_GPUTextureFormat format, int w, int h, SDL_GPUTextureUsageFlags usage)
{
    SDL_GPUTextureCreateInfo ci;

    memset(&ci, 0, sizeof ci);
    ci.type = SDL_GPU_TEXTURETYPE_2D;
    ci.format = format;
    ci.usage = usage;
    ci.width = (Uint32)w;
    ci.height = (Uint32)h;
    ci.layer_count_or_depth = 1;
    ci.num_levels = 1;
    ci.sample_count = SDL_GPU_SAMPLECOUNT_1;
    return SDL_CreateGPUTexture(dev, &ci);
}

/* bytes into the staging buffer, at a multiple of 16 */
static uint32_t staged(uint32_t size)
{
    uint32_t at = (stage_used + 15) & ~15u;

    if (at + size > stage_cap) {
        stage_cap = (at + size) * 2;
        stage = realloc(stage, stage_cap);
        if (stage == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    stage_used = at + size;
    return at;
}

static void add_upload(SDL_GPUTexture *tex, int x, int y, int w, int h, uint32_t at, uint32_t size)
{
    if (nups == ups_max) {
        ups_max = ups_max ? ups_max * 2 : 256;
        ups = realloc(ups, sizeof *ups * (size_t)ups_max);
        if (ups == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    ups[nups].tex = tex;
    ups[nups].x = x;
    ups[nups].y = y;
    ups[nups].w = w;
    ups[nups].h = h;
    ups[nups].at = at;
    ups[nups].size = size;
    nups++;
}

/* the uploads waiting, as a copy pass of cmd */
static void run_uploads(SDL_GPUCommandBuffer *cmd)
{
    SDL_GPUCopyPass *cp;
    void *m;
    int i;

    if (nups == 0) {
        return;
    }
    if (stage_used > up_size) {
        SDL_GPUTransferBufferCreateInfo ti = { SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, 0, 0 };

        if (up_tb != NULL) {
            SDL_ReleaseGPUTransferBuffer(dev, up_tb);
        }
        up_size = stage_used * 2;
        ti.size = up_size;
        up_tb = SDL_CreateGPUTransferBuffer(dev, &ti);
        if (up_tb == NULL) {
            fail("no transfer buffer");
        }
    }
    m = SDL_MapGPUTransferBuffer(dev, up_tb, true);
    if (m == NULL) {
        fail("the transfer buffer can't be mapped");
    }
    memcpy(m, stage, stage_used);
    SDL_UnmapGPUTransferBuffer(dev, up_tb);
    cp = SDL_BeginGPUCopyPass(cmd);
    for (i = 0; i < nups; i++) {
        const Upload *u = &ups[i];

        if (u->tex != NULL) {
            SDL_GPUTextureTransferInfo src;
            SDL_GPUTextureRegion dst;

            memset(&src, 0, sizeof src);
            memset(&dst, 0, sizeof dst);
            src.transfer_buffer = up_tb;
            src.offset = u->at;
            src.pixels_per_row = (Uint32)u->w;
            src.rows_per_layer = (Uint32)u->h;
            dst.texture = u->tex;
            dst.x = (Uint32)u->x;
            dst.y = (Uint32)u->y;
            dst.w = (Uint32)u->w;
            dst.h = (Uint32)u->h;
            dst.d = 1;
            SDL_UploadToGPUTexture(cp, &src, &dst, false);
        } else {
            SDL_GPUTransferBufferLocation src = { up_tb, u->at };
            SDL_GPUBufferRegion dst = { vbuf, 0, u->size };

            SDL_UploadToGPUBuffer(cp, &src, &dst, true);
        }
    }
    SDL_EndGPUCopyPass(cp);
    nups = 0;
    stage_used = 0;
}

/* the command buffers in flight, at most IN_FLIGHT: a state's load and the frames run again (netplay) submit many at
   once with no picture shown between them, and each one in flight holds its own copy of the staging buffer */
#define IN_FLIGHT 16
static SDL_GPUFence *flight[IN_FLIGHT];
static int flight_at;

static void submit(SDL_GPUCommandBuffer *cmd)
{
    SDL_GPUFence *f = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);

    if (flight[flight_at] != NULL) {
        SDL_WaitForGPUFences(dev, true, &flight[flight_at], 1);
        SDL_ReleaseGPUFence(dev, flight[flight_at]);
    }
    flight[flight_at] = f;
    flight_at = (flight_at + 1) % IN_FLIGHT;
}

static SDL_GPUCommandBuffer *command(void)
{
    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(dev);

    if (cmd == NULL) {
        fail("no command buffer");
    }
    return cmd;
}

static GpuImage *image_new(int w, int h, int kind)
{
    GpuImage *im = calloc(1, sizeof *im);

    if (im == NULL) {
        return NULL;
    }
    im->w = w;
    im->h = h;
    im->kind = kind;
    if (kind == GPU_DEPTH) {
        im->tex = texture(depth_format, w, h, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
    } else if (kind == GPU_R8) {
        im->tex = texture(SDL_GPU_TEXTUREFORMAT_R8_UNORM, w, h, SDL_GPU_TEXTUREUSAGE_SAMPLER);
    } else {
        im->tex = texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, w, h,
                          SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET);
    }
    if (im->tex == NULL) {
        free(im);
        return NULL;
    }
    /* a target starts at 0, as the GS's memory does */
    if (kind != GPU_R8) {
        SDL_GPUCommandBuffer *cmd = command();
        SDL_GPUColorTargetInfo ct;
        SDL_GPUDepthStencilTargetInfo dt;
        SDL_GPURenderPass *rp;

        memset(&ct, 0, sizeof ct);
        memset(&dt, 0, sizeof dt);
        run_uploads(cmd);
        if (kind == GPU_DEPTH) {
            dt.texture = im->tex;
            dt.clear_depth = 0.0f;
            dt.load_op = SDL_GPU_LOADOP_CLEAR;
            dt.store_op = SDL_GPU_STOREOP_STORE;
            dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
            dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
            rp = SDL_BeginGPURenderPass(cmd, NULL, 0, &dt);
        } else {
            ct.texture = im->tex;
            ct.load_op = SDL_GPU_LOADOP_CLEAR;
            ct.store_op = SDL_GPU_STOREOP_STORE;
            rp = SDL_BeginGPURenderPass(cmd, &ct, 1, NULL);
        }
        SDL_EndGPURenderPass(rp);
        submit(cmd);
    }
    return im;
}

static void image_free(GpuImage *im)
{
    int i, n = 0;

    if (im != NULL) {
        for (i = 0; i < nups; i++) { /* its uploads still waiting, not made */
            if (ups[i].tex != im->tex) {
                ups[n++] = ups[i];
            }
        }
        nups = n;
        SDL_ReleaseGPUTexture(dev, im->tex);
        free(im);
    }
}

static void image_upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    int bpp = im->kind == GPU_R8 ? 1 : 4, row;
    uint32_t size = (uint32_t)(w * h * bpp), at = staged(size);

    for (row = 0; row < h; row++) {
        memcpy(stage + at + (size_t)row * w * bpp, (const uint8_t *)pixels + (size_t)row * stride, (size_t)w * bpp);
    }
    add_upload(im->tex, x, y, w, h, at, size);
}

static void image_download(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    SDL_GPUCommandBuffer *cmd = command();
    SDL_GPUCopyPass *cp;
    SDL_GPUTextureRegion src;
    SDL_GPUTextureTransferInfo dst;
    SDL_GPUFence *fence;
    uint32_t size = (uint32_t)(w * h * 4);
    void *m;

    run_uploads(cmd);
    if (size > down_size) {
        SDL_GPUTransferBufferCreateInfo ti = { SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, 0, 0 };

        if (down_tb != NULL) {
            SDL_ReleaseGPUTransferBuffer(dev, down_tb);
        }
        down_size = size < (1u << 20) ? 1u << 20 : size;
        ti.size = down_size;
        down_tb = SDL_CreateGPUTransferBuffer(dev, &ti);
        if (down_tb == NULL) {
            fail("no transfer buffer");
        }
    }
    memset(&src, 0, sizeof src);
    memset(&dst, 0, sizeof dst);
    src.texture = im->tex;
    src.x = (Uint32)x;
    src.y = (Uint32)y;
    src.w = (Uint32)w;
    src.h = (Uint32)h;
    src.d = 1;
    dst.transfer_buffer = down_tb;
    dst.pixels_per_row = (Uint32)w;
    dst.rows_per_layer = (Uint32)h;
    cp = SDL_BeginGPUCopyPass(cmd);
    SDL_DownloadFromGPUTexture(cp, &src, &dst);
    SDL_EndGPUCopyPass(cp);
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    if (fence == NULL) {
        fail("no fence");
    }
    SDL_WaitForGPUFences(dev, true, &fence, 1);
    SDL_ReleaseGPUFence(dev, fence);
    m = SDL_MapGPUTransferBuffer(dev, down_tb, false);
    if (m == NULL) {
        fail("the transfer buffer can't be mapped");
    }
    memcpy(rgba, m, size);
    SDL_UnmapGPUTransferBuffer(dev, down_tb);
}

static void palettes(const uint32_t (*p)[256], int n)
{
    uint32_t size, at;

    n = n > PALETTE_ROWS ? PALETTE_ROWS : n;
    size = (uint32_t)n * 256 * 4;
    at = staged(size);
    memcpy(stage + at, p, size);
    add_upload(pal_tex, 0, 0, 256, n, at, size);
}

static const SDL_GPUBlendFactor factors[8] = {
    SDL_GPU_BLENDFACTOR_ZERO,      SDL_GPU_BLENDFACTOR_ONE,
    SDL_GPU_BLENDFACTOR_SRC_ALPHA, SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
    SDL_GPU_BLENDFACTOR_DST_ALPHA, SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA,
    SDL_GPU_BLENDFACTOR_CONSTANT_COLOR, SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR,
};
static const SDL_GPUBlendOp ops[3] = { SDL_GPU_BLENDOP_ADD, SDL_GPU_BLENDOP_SUBTRACT, SDL_GPU_BLENDOP_REVERSE_SUBTRACT };
static const SDL_GPUCompareOp ztests[4] = { SDL_GPU_COMPAREOP_NEVER, SDL_GPU_COMPAREOP_ALWAYS,
                                            SDL_GPU_COMPAREOP_GREATER_OR_EQUAL, SDL_GPU_COMPAREOP_GREATER };

/* the pipeline for key, in a pass with a Z buffer or without */
static SDL_GPUGraphicsPipeline *pipeline(uint32_t key, int with_depth)
{
    SDL_GPUGraphicsPipelineCreateInfo ci;
    SDL_GPUColorTargetDescription cd;
    SDL_GPUVertexBufferDescription vb;
    SDL_GPUVertexAttribute va[4];
    uint32_t full = key | (with_depth ? 1u << 31 : 0);
    int i;

    for (i = 0; i < npipes; i++) {
        if (pipes[i].key == full) {
            return pipes[i].p;
        }
    }
    memset(&ci, 0, sizeof ci);
    memset(&cd, 0, sizeof cd);
    memset(&vb, 0, sizeof vb);
    memset(va, 0, sizeof va);
    vb.slot = 0;
    vb.pitch = sizeof(GpuVertex);
    vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    va[0].location = 0;
    va[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
    va[0].offset = 0;
    va[1].location = 1;
    va[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
    va[1].offset = 12;
    va[2].location = 2;
    va[2].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
    va[2].offset = 24;
    va[3].location = 3;
    va[3].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
    va[3].offset = 28;
    cd.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    if (key & GPU_KEY_BLEND) {
        cd.blend_state.enable_blend = true;
        cd.blend_state.src_color_blendfactor = factors[GPU_KEY_SRC(key)];
        cd.blend_state.dst_color_blendfactor = factors[GPU_KEY_DST(key)];
        cd.blend_state.color_blend_op = ops[GPU_KEY_OP(key)];
        cd.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE; /* the GS writes the source's alpha */
        cd.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        cd.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    }
    cd.blend_state.enable_color_write_mask = true;
    cd.blend_state.color_write_mask = (SDL_GPUColorComponentFlags)GPU_KEY_MASK(key);
    ci.vertex_shader = vs;
    ci.fragment_shader = ps;
    ci.vertex_input_state.vertex_buffer_descriptions = &vb;
    ci.vertex_input_state.num_vertex_buffers = 1;
    ci.vertex_input_state.vertex_attributes = va;
    ci.vertex_input_state.num_vertex_attributes = 4;
    ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    ci.rasterizer_state.enable_depth_clip = false;
    if (with_depth) {
        ci.depth_stencil_state.enable_depth_test = true;
        ci.depth_stencil_state.enable_depth_write = (key & GPU_KEY_ZWRITE) != 0;
        ci.depth_stencil_state.compare_op = ztests[GPU_KEY_ZTST(key)];
        ci.target_info.has_depth_stencil_target = true;
        ci.target_info.depth_stencil_format = depth_format;
    }
    ci.target_info.color_target_descriptions = &cd;
    ci.target_info.num_color_targets = 1;
    if (npipes == (int)(sizeof pipes / sizeof pipes[0])) {
        host_fatal("gpu: too many pipelines");
    }
    pipes[npipes].key = full;
    {
        Uint64 t0 = SDL_GetTicksNS();

        pipes[npipes].p = SDL_CreateGPUGraphicsPipeline(dev, &ci);
        if (started) { /* (one made at first use: a stall if it's slow) */
            host_log("gpu: pipeline %08X made at vsync %u in %.2f ms", full, host_vsyncs,
                     (double)(SDL_GetTicksNS() - t0) / 1e6);
        }
    }
    if (pipes[npipes].p == NULL) {
        fail("a pipeline can't be made");
    }
    return pipes[npipes++].p;
}

static void pass(const GpuPass *p)
{
    SDL_GPUCommandBuffer *cmd = command();
    SDL_GPUColorTargetInfo ct;
    SDL_GPUDepthStencilTargetInfo dt;
    SDL_GPURenderPass *rp;
    SDL_GPUBufferBinding vbind;
    SDL_GPUViewport vp;
    float size[4];
    uint32_t bytes = (uint32_t)p->nv * sizeof(GpuVertex), at;
    int i;

    if (bytes > vbuf_size) {
        SDL_GPUBufferCreateInfo bi = { SDL_GPU_BUFFERUSAGE_VERTEX, 0, 0 };

        if (vbuf != NULL) {
            SDL_ReleaseGPUBuffer(dev, vbuf);
        }
        vbuf_size = bytes * 2 > 1u << 20 ? bytes * 2 : 1u << 20;
        bi.size = vbuf_size;
        vbuf = SDL_CreateGPUBuffer(dev, &bi);
        if (vbuf == NULL) {
            fail("no vertex buffer");
        }
    }
    at = staged(bytes);
    memcpy(stage + at, p->v, bytes);
    add_upload(NULL, 0, 0, 0, 0, at, bytes);
    run_uploads(cmd);
    memset(&ct, 0, sizeof ct);
    memset(&dt, 0, sizeof dt);
    ct.texture = p->colour->tex;
    ct.load_op = SDL_GPU_LOADOP_LOAD;
    ct.store_op = SDL_GPU_STOREOP_STORE;
    if (p->depth != NULL) {
        dt.texture = p->depth->tex;
        dt.load_op = SDL_GPU_LOADOP_LOAD;
        dt.store_op = SDL_GPU_STOREOP_STORE;
        dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    }
    rp = SDL_BeginGPURenderPass(cmd, &ct, 1, p->depth != NULL ? &dt : NULL);
    vp.x = 0;
    vp.y = 0;
    vp.w = (float)p->w;
    vp.h = (float)p->h;
    vp.min_depth = 0;
    vp.max_depth = 1;
    SDL_SetGPUViewport(rp, &vp);
    size[0] = 2.0f / (float)p->w;
    size[1] = 2.0f / (float)p->h;
    size[2] = size[3] = 0;
    SDL_PushGPUVertexUniformData(cmd, 0, size, sizeof size);
    vbind.buffer = vbuf;
    vbind.offset = 0;
    SDL_BindGPUVertexBuffers(rp, 0, &vbind, 1);
    for (i = 0; i < p->nd; i++) {
        const GpuDraw *d = &p->d[i];
        SDL_GPUTextureSamplerBinding tb[2];
        SDL_Rect r;

        SDL_BindGPUGraphicsPipeline(rp, pipeline(d->key, p->depth != NULL));
        r.x = d->sx0;
        r.y = d->sy0;
        r.w = d->sx1 - d->sx0;
        r.h = d->sy1 - d->sy0;
        if (r.w <= 0 || r.h <= 0) {
            continue;
        }
        SDL_SetGPUScissor(rp, &r);
        if (d->key & GPU_KEY_BLEND) {
            SDL_FColor k = { d->blend_const, d->blend_const, d->blend_const, d->blend_const };

            SDL_SetGPUBlendConstants(rp, k);
        }
        tb[0].texture = d->texture != NULL ? d->texture->tex : dummy;
        tb[0].sampler = point;
        tb[1].texture = pal_tex;
        tb[1].sampler = point;
        SDL_BindGPUFragmentSamplers(rp, 0, tb, 2);
        SDL_PushGPUFragmentUniformData(cmd, 0, &d->c, sizeof d->c);
        SDL_DrawGPUPrimitives(rp, (Uint32)d->count, 1, (Uint32)d->first, 0);
    }
    SDL_EndGPURenderPass(rp);
    submit(cmd);
}

static void flush(void)
{
    if (nups > 0) {
        SDL_GPUCommandBuffer *cmd = command();

        run_uploads(cmd);
        submit(cmd);
    }
}

static const GpuApi sdl_api = { image_new, image_free, image_upload, image_download, palettes, pass, flush };

static SDL_GPUShader *shader(const unsigned char *code, size_t size, SDL_GPUShaderFormat format, const char *entry,
                             SDL_GPUShaderStage stage, int samplers, int uniforms)
{
    SDL_GPUShaderCreateInfo ci;

    memset(&ci, 0, sizeof ci);
    ci.code = code;
    ci.code_size = size;
    ci.entrypoint = entry;
    ci.format = format;
    ci.stage = stage;
    ci.num_samplers = (Uint32)samplers;
    ci.num_uniform_buffers = (Uint32)uniforms;
    return SDL_CreateGPUShader(dev, &ci);
}

/* the picture's pipeline: one triangle over it, no vertices */
static SDL_GPUGraphicsPipeline *present_pipeline(SDL_GPUShader *pvs, SDL_GPUShader *pps)
{
    SDL_GPUGraphicsPipelineCreateInfo ci;
    SDL_GPUColorTargetDescription cd;

    if (pvs == NULL || pps == NULL) {
        return NULL;
    }
    memset(&ci, 0, sizeof ci);
    memset(&cd, 0, sizeof cd);
    cd.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ci.vertex_shader = pvs;
    ci.fragment_shader = pps;
    ci.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    ci.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    ci.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    ci.target_info.color_target_descriptions = &cd;
    ci.target_info.num_color_targets = 1;
    return SDL_CreateGPUGraphicsPipeline(dev, &ci);
}

/* the pipelines both programs' draws were seen to use (gpu_gs.c's keys, bit 31 with a Z buffer), made at the start
   rather than at first use; others are made when met */
static const uint32_t known_keys[] = {
    0x0000F200, 0x0000F215, 0x0000F235, 0x80000A00, 0x8000F200, 0x8000F20D, 0x8000F215,
    0x8000F235, 0x8000F415, 0x8000F435, 0x8000FA00, 0x8000FA15, 0x8000FA35, 0x8000FC35,
};

int gpu_sdl_start(SDL_GPUDevice *device)
{
    SDL_GPUSamplerCreateInfo si;
    SDL_GPUShaderFormat f = SDL_GetGPUShaderFormats(device);
    SDL_GPUShader *pvs, *pps;
    Uint64 t0 = SDL_GetTicksNS();
    size_t i;

    dev = device;
    if (f & SDL_GPU_SHADERFORMAT_DXBC) {
        vs = shader(gpu_vs_dxbc, sizeof gpu_vs_dxbc, SDL_GPU_SHADERFORMAT_DXBC, "vs_main", SDL_GPU_SHADERSTAGE_VERTEX, 0,
                    1);
        ps = shader(gpu_ps_dxbc, sizeof gpu_ps_dxbc, SDL_GPU_SHADERFORMAT_DXBC, "ps_main", SDL_GPU_SHADERSTAGE_FRAGMENT,
                    2, 1);
        pvs = shader(gpu_present_vs_dxbc, sizeof gpu_present_vs_dxbc, SDL_GPU_SHADERFORMAT_DXBC, "vs_present",
                     SDL_GPU_SHADERSTAGE_VERTEX, 0, 0);
        pps = shader(gpu_present_ps_dxbc, sizeof gpu_present_ps_dxbc, SDL_GPU_SHADERFORMAT_DXBC, "ps_present",
                     SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
    } else if (f & SDL_GPU_SHADERFORMAT_SPIRV) {
        vs = shader(gpu_vs_spirv, sizeof gpu_vs_spirv, SDL_GPU_SHADERFORMAT_SPIRV, "vs_main",
                    SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
        ps = shader(gpu_ps_spirv, sizeof gpu_ps_spirv, SDL_GPU_SHADERFORMAT_SPIRV, "ps_main",
                    SDL_GPU_SHADERSTAGE_FRAGMENT, 2, 1);
        pvs = shader(gpu_present_vs_spirv, sizeof gpu_present_vs_spirv, SDL_GPU_SHADERFORMAT_SPIRV, "vs_present",
                     SDL_GPU_SHADERSTAGE_VERTEX, 0, 0);
        pps = shader(gpu_present_ps_spirv, sizeof gpu_present_ps_spirv, SDL_GPU_SHADERFORMAT_SPIRV, "ps_present",
                     SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
    } else {
        host_log("gpu: the device takes neither DXBC nor SPIR-V");
        return 0;
    }
    present = present_pipeline(pvs, pps);
    if (vs == NULL || ps == NULL || present == NULL) {
        host_log("gpu: the shaders can't be made (%s)", SDL_GetError());
        return 0;
    }
    depth_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    if (!SDL_GPUTextureSupportsFormat(dev, depth_format, SDL_GPU_TEXTURETYPE_2D,
                                      SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET)) {
        depth_format = SDL_GPU_TEXTUREFORMAT_D24_UNORM;
    }
    memset(&si, 0, sizeof si);
    si.min_filter = si.mag_filter = SDL_GPU_FILTER_NEAREST;
    si.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    si.address_mode_u = si.address_mode_v = si.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    point = SDL_CreateGPUSampler(dev, &si);
    pal_tex = texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 256, PALETTE_ROWS, SDL_GPU_TEXTUREUSAGE_SAMPLER);
    dummy = texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 1, 1, SDL_GPU_TEXTUREUSAGE_SAMPLER);
    if (point == NULL || pal_tex == NULL || dummy == NULL) {
        host_log("gpu: %s", SDL_GetError());
        return 0;
    }
    for (i = 0; i < sizeof known_keys / sizeof known_keys[0]; i++) {
        pipeline(known_keys[i] & ~(1u << 31), (int)(known_keys[i] >> 31));
    }
    host_log("gpu: %d pipelines made in %.1f ms", npipes, (double)(SDL_GetTicksNS() - t0) / 1e6);
    started = 1;
    gpu_gs_start(&sdl_api);
    return 1;
}

SDL_GPUTexture *gpu_sdl_picture(int *w, int *h)
{
    GpuImage *im;
    int x, y;
    uint32_t cleared;
    int32_t from[4];
    SDL_GPUCommandBuffer *cmd;
    SDL_GPUColorTargetInfo ct;
    SDL_GPURenderPass *rp;
    SDL_GPUTextureSamplerBinding tb;

    if (!gpu_gs_picture(&im, &x, &y, w, h, &cleared)) {
        return NULL;
    }
    if (picture == NULL || *w != picture_w || *h != picture_h) {
        if (picture != NULL) {
            SDL_ReleaseGPUTexture(dev, picture);
        }
        picture = texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, *w, *h,
                          SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET);
        if (picture == NULL) {
            fail("no picture");
        }
        picture_w = *w;
        picture_h = *h;
    }
    cmd = command();
    run_uploads(cmd);
    memset(&ct, 0, sizeof ct);
    ct.texture = picture;
    ct.load_op = SDL_GPU_LOADOP_DONT_CARE;
    ct.store_op = SDL_GPU_STOREOP_STORE;
    rp = SDL_BeginGPURenderPass(cmd, &ct, 1, NULL);
    SDL_BindGPUGraphicsPipeline(rp, present);
    tb.texture = im->tex;
    tb.sampler = point;
    SDL_BindGPUFragmentSamplers(rp, 0, &tb, 1);
    from[0] = x;
    from[1] = y;
    from[2] = (int32_t)cleared;
    from[3] = 0;
    SDL_PushGPUFragmentUniformData(cmd, 0, from, sizeof from);
    SDL_DrawGPUPrimitives(rp, 3, 1, 0, 0);
    SDL_EndGPURenderPass(rp);
    submit(cmd);
    return picture;
}

SDL_GPUTexture *gpu_sdl_texture(GpuImage *im, int *w, int *h)
{
    *w = im->w;
    *h = im->h;
    return im->tex;
}
