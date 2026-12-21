/* ctr_gpu.c  The GS's batches drawn by the 3DS's GPU: gpu_gs.c's back end (gpu_gs.h) on citro3d.

   The images. A target (the frame and its Z buffer) is a 512 by 256 texture in VRAM (in the linear memory when VRAM
   is full), drawn into as a frame buffer and sampled for the picture. The CPU never writes or reads VRAM (on a 3DS
   that is a fault; Azahar allows it): a target in VRAM is cleared by the GPU's memory fill, and what the CPU uploads
   into it or reads back goes through a copy in the linear memory that the GPU's transfer engine moves. It is at the screen's scale, not the GS's: the
   GS's 640 by 448 picture is its first 320 by 240 pixels (4:3), or 400 by 240 when stretched, so the picture is shown
   as it is and a frame's fill is a quarter of the GS's. The vertices and scissors are scaled onto it; what is
   uploaded into a target or read back from it (the pages the CPU writes or reads), and a target sampled as a texture
   (EU's flip copy), are scaled here, nearest. A texture is a texture in the linear memory: RGBA8, or L8 for a CLUT
   format's indices. The CPU writes and reads them in the GPU's tiles (8 by 8 pixels in Morton order), the GS's row 0 the
   tiles' last: the GPU's y = -1 and t = 0. A texture written
   again while the frame's commands may still read it gets new memory (a version), the old freed once the GPU has
   finished with it, so that each draw samples the texels it was given.

   The frames. The commands are a frame of citro3d's from the first upload or pass to the picture (ctr_frame_end),
   handed to the GPU after each batch (C3D_FrameSplit); a download waits for all of them. The GPU's registers keep
   what they were set to across frames.

   The draws. gpu_gs.c's draw is the blend, the Z test and the channels written (citro3d's), the alpha test as its
   passing or failing pixels, and the shading in the texture combiners. The GS's alpha 128 is the GPU's 1: the
   vertices' and textures' alpha bytes are over 255, so the combiners scale them by 2 (one of them) or 4 (a product
   of two), and the frame's alpha (min(A, 128) / 128, as gpu_gs.c keeps it) is the GPU's alpha. MODULATE's colour,
   texel times vertex over 128, is the GPU's product scaled by 2. A CLUT format's texel is its palette's colour by
   the fragment lighting: the L8 texture is a bump map whose normal's x (the index, as a signed number) reads the
   palette from the lighting's tables (RR, RG and RB for the colour, FR for the alpha), uploaded when the palette
   changes. Z is the GS's over its range (0 to 1), the depth buffer 24 bits.

   What it draws otherwise than gpu_gs.c's shaders (gpu_gs_report and ctr_gpu_report count them): a CLUT texture is
   sampled nearest (the palette's tables take one index); region clamping and repeating, fog and FBA aren't drawn;
   the combiners round to 8 bits at each step, so a colour or alpha can be 1 off; the bits FBMSK keeps aren't cleared
   in the picture. */
#include <stdlib.h>
#include <string.h>

#include <3ds.h>
#include <citro3d.h>

#include "ctr_gpu.h"
#include "ctr_video.h"
/* (gpu_gs.h's image kind GPU_RGBA8 is GPU_GS_RGBA8 here: libctru's texture format has the name) */
#define GPU_RGBA8 GPU_GS_RGBA8
#include "gpu_gs.h"
#undef GPU_RGBA8
#include "host.h"
#include "prof.h"

#define VERTS_BYTES (1u << 20) /* a frame's vertices */
#define RETIRED_MAX 256
#ifdef CTR_TARGETS_FULL /* (a test build: targets at the GS's size, the picture scaled when shown) */
#define TARGET_W 1024
#define TARGET_TH 512
#define SCREEN_H 448
#define HALF_ON 0.0f
#else
#define TARGET_W 512           /* a target's texture */
#define TARGET_TH 256
#define SCREEN_H 240           /* the picture's rows in a target */
#define HALF_ON 0.5f           /* the GS's pixels half a pixel on in a target (below) */
#endif
#define FRAME_H 448            /* the GS's rows the screen shows */
#define TARGETS_MAX 64

struct GpuImage {
    C3D_Tex tex;  /* the colour or the texels (the depth's buffer in tex.data) */
    int kind;
    int w, h;     /* as made */
    int vram;
    int target;    /* at the screen's scale */
    int fresh;     /* as made (all 0): not yet drawn into or uploaded into */
    uint32_t used; /* the frame that last drew with it or into it */
    int dirty;     /* written by the CPU since the GPU's cache was flushed */
};

/* a vertex as the shader takes it */
typedef struct {
    float x, y, z, w;
    float s, t;
    uint32_t rgba;
} Vert;

enum { ODD_CLUT_FILTER, ODD_REGION, ODD_FOG, ODD_FBA, ODD_SIZE, ODD_VRAM, ODD_N };
static const char *const odd_names[ODD_N] = {
    "CLUT textures sampled nearest, not filtered", "region clamping or repeating", "fog", "FBA",
    "images past the GPU's 1024 by 1024", "targets in the linear memory, VRAM full",
};
static unsigned odd[ODD_N];
static unsigned stat_syncs, stat_versions, stat_luts, stat_splits, stat_clears, stat_unseen;
static unsigned stat_target_reads, stat_target_writes, stat_target_skips; /* the VRAM copies */
static u64 ticks_pass, ticks_sync, ticks_upload; /* the time in each, for the report */

static int started, in_frame;
static uint32_t frame_now = 1;
static Vert *verts;          /* VERTS_BYTES, in the linear memory */
static unsigned verts_n;     /* used this frame */
static void *retired[RETIRED_MAX]; /* memory freed when the frame's commands are done */
static int retired_vram[RETIRED_MAX], retired_n;
static GpuImage *dirty_list[512];
static int dirty_n;
static const uint32_t (*pal_rows)[256];
static int pal_n;
static C3D_LightEnv light_env;
static C3D_Light light;
static C3D_LightLut light_lut;
static C3D_FrameBuf fb;
static C3D_Mtx proj;
#ifdef CTR_TARGETS_FULL
static int pic_w = 640;
#else
static int pic_w = 320;      /* the GS's 640 columns' in a target: 320 (4:3) or 400 (stretched) */
#endif
static GpuImage *targets[TARGETS_MAX];
static int targets_n;

/* what the GPU was last given, to skip what's unchanged (reset when a frame begins) */
static struct {
    int valid;
    uint32_t lut[256];
    int lut_valid;
    uint32_t combine;
    GpuImage *colour, *depth;
} cur;

/* ---- the GPU's tiles ---- */

static uint8_t morton[64];

/* the pixel (x, y)'s index in an image w by h (its rows from the last) */
static inline uint32_t tiled(int x, int y, int w, int h)
{
    y = h - 1 - y;
    return (uint32_t)(((y >> 3) * (w >> 3) + (x >> 3)) << 6) + morton[(y & 7) << 3 | (x & 7)];
}

static int pow2(int n)
{
    int p = 8;

    while (p < n) {
        p <<= 1;
    }
    return p;
}

/* ---- the GS's pixels in a target ---- */

/* The GS's x is the target's (x + 1/2) * pic_w / 640, and its y the target's (y + 1/2) * 240 / 448: half a GS pixel
   on, so that no target pixel's centre falls on a GS pixel's edge (at 320 columns each would, and every 7th row),
   where a texture drawn a texel to a GS pixel would be sampled on its texels' edges, the texel either side by the
   GPU's rounding. A target pixel's centre is then within a GS pixel, as the PC's would be. */

static float scale_x(void)
{
    return (float)pic_w / 640.0f;
}

static float scale_y(void)
{
    return (float)SCREEN_H / (float)FRAME_H;
}

#ifdef CTR_TARGETS_FULL
static int edge_x(int x)
{
    return x < 0 ? 0 : x > TARGET_W ? TARGET_W : x;
}

static int edge_y(int y)
{
    return y < 0 ? 0 : y > TARGET_TH ? TARGET_TH : y;
}

static int pixel_x(int x)
{
    return x < 0 ? 0 : x >= TARGET_W ? TARGET_W - 1 : x;
}

static int pixel_y(int y)
{
    return y < 0 ? 0 : y >= TARGET_TH ? TARGET_TH - 1 : y;
}

static int gs_x(int i)
{
    return i;
}

static int gs_y(int j)
{
    return j;
}
#else
/* the first target pixel whose centre is at or past the GS's column x (or row y): a scissor's or a box's edge */
static int edge_x(int x)
{
    int e = ((2 * x + 1) * pic_w - 640 + 2 * 1280 - 1) / 1280 - 1;

    return e < 0 ? 0 : e > TARGET_W ? TARGET_W : e;
}

static int edge_y(int y)
{
    int e = ((2 * y + 1) * SCREEN_H - FRAME_H + 2 * 2 * FRAME_H - 1) / (2 * FRAME_H) - 1;

    return e < 0 ? 0 : e > TARGET_TH ? TARGET_TH : e;
}

/* the target pixel a GS pixel's centre is in */
static int pixel_x(int x)
{
    int t = (x + 1) * pic_w / 640;

    return t < 0 ? 0 : t >= TARGET_W ? TARGET_W - 1 : t;
}

static int pixel_y(int y)
{
    int t = (y + 1) * SCREEN_H / FRAME_H;

    return t < 0 ? 0 : t >= TARGET_TH ? TARGET_TH - 1 : t;
}

/* the GS pixel a target pixel's centre is in */
static int gs_x(int i)
{
    return ((2 * i + 1) * 640 - pic_w) / (2 * pic_w);
}

static int gs_y(int j)
{
    return ((2 * j + 1) * FRAME_H - SCREEN_H) / (2 * SCREEN_H);
}
#endif

/* ---- the frames ---- */

static void retire(void *mem, int vram)
{
    if (mem == NULL) {
        return;
    }
    if (retired_n == RETIRED_MAX) {
        ctr_frame_end();
        ctr_frame_begin();
    }
    retired[retired_n] = mem;
    retired_vram[retired_n++] = vram;
}

static void flush_dirty(void)
{
    int i;

    for (i = 0; i < dirty_n; i++) {
        GpuImage *im = dirty_list[i];

        GSPGPU_FlushDataCache(im->tex.data, im->tex.size);
        im->dirty = 0;
    }
    dirty_n = 0;
}

void ctr_frame_begin(void)
{
    int i;

    if (in_frame) {
        return;
    }
    prof_in(PROF_WAIT);
    C3D_FrameBegin(0); /* (which waits for the GPU) */
    prof_out(PROF_WAIT);
    in_frame = 1;
    frame_now++;
    verts_n = 0;
    for (i = 0; i < retired_n; i++) {
        if (retired_vram[i]) {
            vramFree(retired[i]);
        } else {
            linearFree(retired[i]);
        }
    }
    retired_n = 0;
    cur.valid = 0;
    cur.lut_valid = 0;
}

void ctr_frame_end(void)
{
    if (!in_frame) {
        return;
    }
    flush_dirty();
    C3D_FrameEnd(0);
    in_frame = 0;
}

/* all the commands so far done */
static void sync_all(void)
{
    u64 t = svcGetSystemTick();

    stat_syncs++;
    ctr_frame_end();
    ctr_frame_begin();
    ticks_sync += svcGetSystemTick() - t;
}

static void dirty(GpuImage *im)
{
    if (im->vram) {
        host_fatal("gpu: a VRAM image marked as written by the CPU");
    }
    if (!im->dirty) {
        if (dirty_n == (int)(sizeof dirty_list / sizeof dirty_list[0])) {
            flush_dirty();
        }
        im->dirty = 1;
        dirty_list[dirty_n++] = im;
    }
}

/* ---- the images ---- */

static void *mem_new(size_t bytes, int want_vram, int *vram)
{
    void *p = want_vram ? vramAlloc(bytes) : NULL;

    *vram = p != NULL;
    if (p == NULL) {
        p = linearAlloc(bytes);
    }
    return p;
}

static void mem_free(void *p, int vram)
{
    if (vram) {
        vramFree(p);
    } else {
        linearFree(p);
    }
}

/* ---- the CPU and VRAM ---- */

#define VRAM_START 0x1F000000u
#define VRAM_END 0x1F600000u

/* memory the CPU is about to write or read: never VRAM (Azahar lets the CPU write it, a 3DS faults) */
static void *cpu_mem(void *p, size_t bytes, const char *what)
{
    uint32_t a = (uint32_t)p;

    if (a < VRAM_END && a + bytes > VRAM_START) {
        host_fatal("gpu: the CPU would touch VRAM at %08lX, %lu bytes (%s)", (unsigned long)a, (unsigned long)bytes,
                   what);
    }
    return p;
}

/* a target's texels for the CPU, once the commands so far are done: its own memory when that's linear, else a copy
   in the linear memory, the target's texels when read is set (target_put or target_done after) */
static uint32_t *target_cpu(GpuImage *im, int read)
{
    uint32_t *copy;

    if (!im->vram) {
        sync_all();
        GSPGPU_InvalidateDataCache(im->tex.data, im->tex.size);
        return cpu_mem(im->tex.data, im->tex.size, "a linear target");
    }
    copy = linearAlloc(im->tex.size);
    if (copy == NULL) {
        host_fatal("gpu: no linear memory for a copy of a target");
    }
    GSPGPU_FlushDataCache(copy, im->tex.size); /* (no line of it left in the cache to be written over the copy) */
    if (read) {
        stat_target_reads++;
        ctr_frame_begin();
        C3D_SyncTextureCopy(im->tex.data, 0, copy, 0, im->tex.size, GX_TRANSFER_RAW_COPY(1));
        sync_all();
        GSPGPU_InvalidateDataCache(copy, im->tex.size);
    }
    return cpu_mem(copy, im->tex.size, "a target's copy");
}

/* the CPU's texels from target_cpu into the target, after the commands so far */
static void target_put(GpuImage *im, uint32_t *copy)
{
    if (!im->vram) {
        dirty(im);
        return;
    }
    stat_target_writes++;
    GSPGPU_FlushDataCache(copy, im->tex.size);
    ctr_frame_begin();
    C3D_SyncTextureCopy(copy, 0, im->tex.data, 0, im->tex.size, GX_TRANSFER_RAW_COPY(1));
    im->used = frame_now;
    retire(copy, 0); /* (freed once the copy is done) */
}

/* target_cpu's texels only read */
static void target_done(GpuImage *im, uint32_t *copy)
{
    if (im->vram) {
        linearFree(copy);
    }
}

static GpuImage *image_new(int w, int h, int kind)
{
    GpuImage *im = calloc(1, sizeof *im);
    int tw = pow2(w), th = pow2(h), target = kind == GPU_DEPTH || (kind == GPU_GS_RGBA8 && h == GPU_TARGET_H);
    size_t bytes;

    if (im == NULL) {
        return NULL;
    }
    if (target) {
        tw = TARGET_W;
        th = TARGET_TH;
    }
    if (tw > 1024 || th > 1024) {
        odd[ODD_SIZE]++;
        tw = tw > 1024 ? 1024 : tw;
        th = th > 1024 ? 1024 : th;
    }
    im->kind = kind;
    im->w = w;
    im->h = h;
    bytes = (size_t)tw * (size_t)th * (kind == GPU_R8 ? 1 : 4);
    memset(&im->tex, 0, sizeof im->tex);
    im->tex.data = mem_new(bytes, target, &im->vram);
    if (im->tex.data == NULL) {
        free(im);
        return NULL;
    }
    if (target && !im->vram) {
        odd[ODD_VRAM]++;
    }
    im->target = target;
    if (target && targets_n < TARGETS_MAX) {
        targets[targets_n++] = im;
    }
    im->tex.fmt = kind == GPU_R8 ? GPU_L8 : GPU_RGBA8;
    im->tex.size = bytes;
    im->tex.width = (u16)tw;
    im->tex.height = (u16)th;
    im->tex.param = GPU_TEXTURE_MAG_FILTER(GPU_NEAREST) | GPU_TEXTURE_MIN_FILTER(GPU_NEAREST) |
                    GPU_TEXTURE_WRAP_S(GPU_CLAMP_TO_EDGE) | GPU_TEXTURE_WRAP_T(GPU_CLAMP_TO_EDGE);
    im->tex.border = 0;
    im->tex.lodParam = 0;
    /* new images start clear (a Z buffer at 0, as the GS's memory starts): VRAM by the GPU's fill */
    im->fresh = 1;
    if (im->vram) {
        ctr_frame_begin();
        C3D_SyncMemoryFill(im->tex.data, 0, (u32 *)((uint8_t *)im->tex.data + bytes),
                           GX_FILL_TRIGGER | GX_FILL_32BIT_DEPTH, NULL, 0, NULL, 0);
        im->used = frame_now;
    } else {
        memset(cpu_mem(im->tex.data, bytes, "a new image"), 0, bytes);
        GSPGPU_FlushDataCache(im->tex.data, bytes);
    }
    return im;
}

static void image_free(GpuImage *im)
{
    int i;

    if (im == NULL) {
        return;
    }
    for (i = 0; i < dirty_n; i++) {
        if (dirty_list[i] == im) {
            dirty_list[i] = dirty_list[--dirty_n];
            break;
        }
    }
    for (i = 0; i < targets_n; i++) {
        if (targets[i] == im) {
            targets[i] = targets[--targets_n];
            break;
        }
    }
    if (im->used == frame_now && in_frame) {
        retire(im->tex.data, im->vram);
    } else {
        mem_free(im->tex.data, im->vram);
    }
    if (cur.colour == im || cur.depth == im) {
        cur.valid = 0;
    }
    free(im);
}

/* a texture the frame's commands may still read, given new memory with the same texels before it's written */
static void new_version(GpuImage *im)
{
    int vram;
    void *p;

    if (im->used != frame_now || !in_frame || im->target) {
        return;
    }
    p = mem_new(im->tex.size, im->vram, &vram);
    if (p == NULL) {
        sync_all();
        return;
    }
    memcpy(cpu_mem(p, im->tex.size, "a texture's version"), cpu_mem(im->tex.data, im->tex.size, "a texture"),
           im->tex.size);
    retire(im->tex.data, im->vram);
    im->tex.data = p;
    im->vram = vram;
    im->used = 0;
    stat_versions++;
}

static void image_upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    int tw = im->tex.width, th = im->tex.height, i, j;
    u64 t0 = svcGetSystemTick();

    prof_in(PROF_SUBMIT);
    prof_count(PROF_UPLOADS, 1);
    prof_count(PROF_UP_BYTES, (uint64_t)w * (uint64_t)h * (im->kind == GPU_R8 ? 1u : 4u));
    ctr_frame_begin();
    new_version(im);
    if (im->target) {
        /* each target pixel the box covers given the GS pixel at its centre: in a copy, unless the target is linear,
           read back first unless the box covers all it holds; nothing when the target is as made and the box all
           0 (a new target's first picture) */
        int x0 = edge_x(x), x1 = edge_x(x + w), y0 = edge_y(y), y1 = edge_y(y + h), whole, zero = 1;
        uint32_t *out;

        if (im->kind == GPU_DEPTH) {
            ticks_upload += svcGetSystemTick() - t0;
            prof_out(PROF_SUBMIT);
            return;
        }
        for (j = 0; j < h && im->fresh && zero; j++) {
            const uint32_t *in = (const uint32_t *)((const uint8_t *)pixels + (size_t)j * (size_t)stride);

            for (i = 0; i < w && zero; i++) {
                zero = in[i] == 0;
            }
        }
        if (im->fresh && zero) {
            stat_target_skips++;
            ticks_upload += svcGetSystemTick() - t0;
            prof_out(PROF_SUBMIT);
            return;
        }
        whole = x0 == 0 && y0 == 0 && x1 >= edge_x(im->w) && y1 >= edge_y(im->h);
        out = target_cpu(im, !whole && !im->fresh);
        if (im->vram && (whole || im->fresh)) {
            memset(out, 0, im->tex.size); /* (as made, or all of it written below) */
        }
        im->fresh = 0;
        for (j = y0; j < y1; j++) {
            int sy = gs_y(j) - y;
            const uint32_t *in = (const uint32_t *)((const uint8_t *)pixels +
                                                    (size_t)(sy < 0 ? 0 : sy >= h ? h - 1 : sy) * (size_t)stride);

            for (i = x0; i < x1; i++) {
                int sx = gs_x(i) - x;

                out[tiled(i, j, tw, th)] = __builtin_bswap32(in[sx < 0 ? 0 : sx >= w ? w - 1 : sx]);
            }
        }
        target_put(im, out);
        ticks_upload += svcGetSystemTick() - t0;
        prof_out(PROF_SUBMIT);
        return;
    }
    cpu_mem(im->tex.data, im->tex.size, "a texture's upload");
    if (x + w > tw) {
        w = tw - x;
    }
    if (y + h > im->tex.height) {
        h = im->tex.height - y;
    }
    if (((x | y | w | h) & 7) == 0) { /* whole tiles: each tile's place once, its rows' from the table */
        int bx, by, r;

        for (by = y; by < y + h; by += 8) {
            for (bx = x; bx < x + w; bx += 8) {
                uint32_t base = tiled(bx, by + 7, tw, th);

                for (r = 0; r < 8; r++) {
                    const uint8_t *row = morton + (7 - r) * 8, *in = (const uint8_t *)pixels +
                                                                      (size_t)(by - y + r) * (size_t)stride;

                    if (im->kind == GPU_R8) {
                        uint8_t *out = (uint8_t *)im->tex.data + base;

                        in += bx - x;
                        for (i = 0; i < 8; i++) {
                            out[row[i]] = in[i];
                        }
                    } else {
                        uint32_t *out = (uint32_t *)im->tex.data + base;
                        const uint32_t *in32 = (const uint32_t *)in + (bx - x);

                        for (i = 0; i < 8; i++) {
                            out[row[i]] = __builtin_bswap32(in32[i]);
                        }
                    }
                }
            }
        }
    } else if (im->kind == GPU_R8) {
        uint8_t *out = im->tex.data;

        for (j = 0; j < h; j++) {
            const uint8_t *in = (const uint8_t *)pixels + (size_t)j * (size_t)stride;

            for (i = 0; i < w; i++) {
                out[tiled(x + i, y + j, tw, th)] = in[i];
            }
        }
    } else {
        uint32_t *out = im->tex.data;

        for (j = 0; j < h; j++) {
            const uint32_t *in = (const uint32_t *)((const uint8_t *)pixels + (size_t)j * (size_t)stride);

            for (i = 0; i < w; i++) {
                out[tiled(x + i, y + j, tw, th)] = __builtin_bswap32(in[i]); /* the GPU's A, B, G, R bytes */
            }
        }
    }
    dirty(im);
    ticks_upload += svcGetSystemTick() - t0;
    prof_out(PROF_SUBMIT);
}

static void image_download(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    const uint32_t *in;
    int tw = im->tex.width, th = im->tex.height, i, j;

    if (im->target) {
        uint32_t *copy = target_cpu(im, 1);

        for (j = 0; j < h; j++) {
            for (i = 0; i < w; i++) {
                rgba[j * w + i] = __builtin_bswap32(copy[tiled(pixel_x(x + i), pixel_y(y + j), tw, th)]);
            }
        }
        target_done(im, copy);
        return;
    }
    sync_all();
    GSPGPU_InvalidateDataCache(im->tex.data, im->tex.size);
    in = cpu_mem(im->tex.data, im->tex.size, "a texture's read-back");
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            rgba[j * w + i] = __builtin_bswap32(in[tiled(x + i, y + j, tw, th)]);
        }
    }
}

static void palettes(const uint32_t (*p)[256], int n)
{
    pal_rows = p;
    pal_n = n;
}

/* ---- the palettes in the lighting's tables ---- */

static uint32_t lut12(uint32_t v)
{
    return v << 4 | v >> 4; /* 0..255 to 0..4095 */
}

/* texel c reads entry c ^ 0x80 (the normal's x, -1 to 1, as a signed index) */
static void lut_palette(const uint32_t *row)
{
    static const GPU_LIGHTLUTID ids[4] = { GPU_LUT_RR, GPU_LUT_RG, GPU_LUT_RB, GPU_LUT_FR };
    static uint32_t data[4][256];
    int i, k;

    if (cur.lut_valid && memcmp(cur.lut, row, sizeof cur.lut) == 0) {
        return;
    }
    memcpy(cur.lut, row, sizeof cur.lut);
    cur.lut_valid = 1;
    stat_luts++;
    for (k = 0; k < 256; k++) {
        uint32_t c = row[k];

        data[0][k] = lut12(c & 255);
        data[1][k] = lut12(c >> 8 & 255);
        data[2][k] = lut12(c >> 16 & 255);
        data[3][k] = lut12(c >> 24);
    }
    for (i = 0; i < 4; i++) {
        GPUCMD_AddWrite(GPUREG_LIGHTING_LUT_INDEX, (u32)ids[i] << 8);
        GPUCMD_AddWrites(GPUREG_LIGHTING_LUT_DATA0, data[i] + 128, 128);
        GPUCMD_AddWrite(GPUREG_LIGHTING_LUT_INDEX, (u32)ids[i] << 8 | 0x80);
        GPUCMD_AddWrites(GPUREG_LIGHTING_LUT_DATA0, data[i], 128);
    }
}

static void light_setup(void)
{
    static const C3D_Material mtl = {
        { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 1, 1, 1 }, { 0, 0, 0 },
    };
    static float zero[512];
    C3D_FVec pos = FVec4_New(1.0f, 0.0f, 0.0f, 0.0f); /* L.N is the normal's x */

    LightLut_FromArray(&light_lut, zero);
    C3D_LightEnvInit(&light_env);
    C3D_LightEnvMaterial(&light_env, &mtl);
    C3D_LightEnvAmbient(&light_env, 0, 0, 0);
    C3D_LightEnvLut(&light_env, GPU_LUT_D0, GPU_LUTINPUT_NH, false, NULL);
    C3D_LightEnvLut(&light_env, GPU_LUT_D1, GPU_LUTINPUT_NH, false, NULL);
    C3D_LightEnvLut(&light_env, GPU_LUT_FR, GPU_LUTINPUT_LN, true, &light_lut);
    C3D_LightEnvLut(&light_env, GPU_LUT_RR, GPU_LUTINPUT_LN, true, &light_lut);
    C3D_LightEnvLut(&light_env, GPU_LUT_RG, GPU_LUTINPUT_LN, true, &light_lut);
    C3D_LightEnvLut(&light_env, GPU_LUT_RB, GPU_LUTINPUT_LN, true, &light_lut);
    C3D_LightEnvFresnel(&light_env, GPU_SEC_ALPHA_FRESNEL);
    C3D_LightEnvBumpMode(&light_env, GPU_BUMP_AS_BUMP);
    C3D_LightEnvBumpSel(&light_env, 0);
    C3D_LightEnvBumpNormalZ(&light_env, false);
    C3D_LightEnvClampHighlights(&light_env, false);
    C3D_LightInit(&light, &light_env);
    C3D_LightColor(&light, 0, 0, 0);
    C3D_LightSpecular0(&light, 0, 0, 0);
    C3D_LightSpecular1(&light, 1, 1, 1);
    C3D_LightPosition(&light, &pos);
    C3D_LightShadowEnable(&light, false);
    C3D_LightSpotEnable(&light, false);
    C3D_LightDistAttnEnable(&light, false);
    C3D_LightGeoFactor(&light, 0, false);
    C3D_LightGeoFactor(&light, 1, false);
    /* layer configuration 5, for the Fresnel table (the alpha) */
    light_env.conf.config[0] = (light_env.conf.config[0] & ~(0xFu << 4)) | (GPU_LIGHT_ENV_LAYER_CONFIG(5) << 4);
    light_env.flags |= C3DF_LightEnv_Dirty;
}

/* ---- the draws ---- */

static const GPU_TESTFUNC alpha_func[8] = { GPU_NEVER, GPU_ALWAYS, GPU_LESS, GPU_LEQUAL,
                                            GPU_EQUAL, GPU_GEQUAL, GPU_GREATER, GPU_NOTEQUAL };
static const GPU_TESTFUNC alpha_inverse[8] = { GPU_ALWAYS, GPU_NEVER, GPU_GEQUAL, GPU_GREATER,
                                               GPU_NOTEQUAL, GPU_LESS, GPU_LEQUAL, GPU_EQUAL };
static const GPU_BLENDFACTOR factor[8] = { GPU_ZERO, GPU_ONE, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA,
                                           GPU_DST_ALPHA, GPU_ONE_MINUS_DST_ALPHA, GPU_CONSTANT_ALPHA,
                                           GPU_ONE_MINUS_CONSTANT_ALPHA };
static const GPU_BLENDEQUATION equation[3] = { GPU_BLEND_ADD, GPU_BLEND_SUBTRACT, GPU_BLEND_REVERSE_SUBTRACT };

/* the combiners for a draw: TFX, TCC, textured, a palette's */
static void combine(const GpuConsts *c)
{
    int tme = (c->tex[0] & GPU_TME) != 0, tcc = (c->tex[0] & GPU_TCC) != 0, tfx = c->tex[0] / GPU_TFX & 3;
    int pal = (c->tex[0] & GPU_INDEXED) != 0;
    uint32_t key = (uint32_t)(tme | tcc << 1 | tfx << 2 | pal << 4);
    GPU_TEVSRC t = pal ? GPU_FRAGMENT_SECONDARY_COLOR : GPU_TEXTURE0;
    C3D_TexEnv *e;

    if (cur.valid && cur.combine == key) {
        return;
    }
    cur.combine = key;
    e = C3D_GetTexEnv(0);
    C3D_TexEnvInit(e);
    if (!tme) {
        C3D_TexEnvSrc(e, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
        C3D_TexEnvFunc(e, C3D_Both, GPU_REPLACE);
        C3D_TexEnvScale(e, C3D_Alpha, GPU_TEVSCALE_2);
    } else {
        if (tfx == 1) { /* DECAL */
            C3D_TexEnvSrc(e, C3D_RGB, t, 0, 0);
            C3D_TexEnvFunc(e, C3D_RGB, GPU_REPLACE);
        } else { /* MODULATE, and HIGHLIGHT's product */
            C3D_TexEnvSrc(e, C3D_RGB, t, GPU_PRIMARY_COLOR, 0);
            C3D_TexEnvFunc(e, C3D_RGB, GPU_MODULATE);
            C3D_TexEnvScale(e, C3D_RGB, GPU_TEVSCALE_2);
        }
        if (!tcc) {
            C3D_TexEnvSrc(e, C3D_Alpha, GPU_PRIMARY_COLOR, 0, 0);
            C3D_TexEnvFunc(e, C3D_Alpha, GPU_REPLACE);
            C3D_TexEnvScale(e, C3D_Alpha, GPU_TEVSCALE_2);
        } else if (tfx == 0) {
            C3D_TexEnvSrc(e, C3D_Alpha, t, GPU_PRIMARY_COLOR, 0);
            C3D_TexEnvFunc(e, C3D_Alpha, GPU_MODULATE);
            C3D_TexEnvScale(e, C3D_Alpha, GPU_TEVSCALE_4);
        } else if (tfx == 2) { /* HIGHLIGHT: At + Av */
            C3D_TexEnvSrc(e, C3D_Alpha, t, GPU_PRIMARY_COLOR, 0);
            C3D_TexEnvFunc(e, C3D_Alpha, GPU_ADD);
            C3D_TexEnvScale(e, C3D_Alpha, GPU_TEVSCALE_2);
        } else {
            C3D_TexEnvSrc(e, C3D_Alpha, t, 0, 0);
            C3D_TexEnvFunc(e, C3D_Alpha, GPU_REPLACE);
            C3D_TexEnvScale(e, C3D_Alpha, GPU_TEVSCALE_2);
        }
    }
    e = C3D_GetTexEnv(1);
    C3D_TexEnvInit(e);
    if (tme && tfx >= 2) { /* HIGHLIGHT and HIGHLIGHT2 add the vertex's alpha to the colour */
        C3D_TexEnvSrc(e, C3D_RGB, GPU_PREVIOUS, GPU_PRIMARY_COLOR, 0);
        C3D_TexEnvOpRgb(e, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA, GPU_TEVOP_RGB_SRC_COLOR);
        C3D_TexEnvFunc(e, C3D_RGB, GPU_ADD);
        C3D_TexEnvSrc(e, C3D_Alpha, GPU_PREVIOUS, 0, 0);
        C3D_TexEnvFunc(e, C3D_Alpha, GPU_REPLACE);
    }
}

/* the texture's sampling for a draw */
static void sampling(GpuImage *im, const GpuConsts *c)
{
    static const GPU_TEXTURE_WRAP_PARAM wrap[4] = { GPU_REPEAT, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE, GPU_REPEAT };
    int f = c->tex[0] / GPU_FILTER & 3, linear = f == 1 || (f == 2 && (c->fog[3] & 1));
    GPU_TEXTURE_FILTER_PARAM filter;

    if (c->tex[0] & GPU_INDEXED) {
        odd[ODD_CLUT_FILTER] += linear;
        linear = 0;
    }
    if (c->wrap[0] >= 2 || c->wrap[1] >= 2) {
        int n = 1 << c->tex[1], m = 1 << c->tex[2];

        if (!((c->wrap[0] == 2 && (c->wrap[2] & 0xFFFF) == 0 && c->wrap[2] >> 16 == n - 1) || c->wrap[0] < 2) ||
            !((c->wrap[1] == 2 && (c->wrap[3] & 0xFFFF) == 0 && c->wrap[3] >> 16 == m - 1) || c->wrap[1] < 2)) {
            odd[ODD_REGION]++;
        }
    }
    filter = linear ? GPU_LINEAR : GPU_NEAREST;
    C3D_TexSetFilter(&im->tex, filter, filter);
    C3D_TexSetWrap(&im->tex, wrap[c->wrap[0] & 3], wrap[c->wrap[1] & 3]);
    C3D_TexBind(0, &im->tex);
    im->used = frame_now;
}

static Vert *more_verts(unsigned n)
{
    if ((verts_n + n) * sizeof(Vert) > VERTS_BYTES) {
        sync_all();
    }
    verts_n += n;
    return verts + verts_n - n;
}

/* a clear op: its box drawn with its colour and Z, every channel written (citro3d clears a whole target only) */
static void clear_op(const GpuDraw *d, const GpuImage *depth)
{
    static const GpuConsts plain; /* (untextured, no alpha test) */
    int what = d->clear & (depth != NULL ? GPU_CLEAR_COLOUR | GPU_CLEAR_Z : GPU_CLEAR_COLOUR);
    float x0 = (float)d->sx0, y0 = (float)d->sy0, x1 = (float)d->sx1, y1 = (float)d->sy1;
    const float cx[6] = { x0, x1, x0, x1, x0, x1 }, cy[6] = { y0, y0, y1, y0, y1, y1 };
    C3D_BufInfo *buf;
    Vert *o;
    int i;

    if (what == 0) {
        return;
    }
    stat_clears++;
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    C3D_DepthTest(depth != NULL, GPU_ALWAYS,
                  (GPU_WRITEMASK)((what & GPU_CLEAR_COLOUR ? GPU_WRITE_COLOR : 0) |
                                  (what & GPU_CLEAR_Z ? GPU_WRITE_DEPTH : 0)));
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    C3D_SetScissor(GPU_SCISSOR_NORMAL, (u32)edge_x(d->sx0), (u32)edge_y(d->sy0), (u32)edge_x(d->sx1),
                   (u32)edge_y(d->sy1));
    C3D_TexBind(0, NULL);
    combine(&plain);
    cur.valid = 1;
    o = more_verts(6);
    for (i = 0; i < 6; i++) {
        o[i].x = cx[i];
        o[i].y = cy[i];
        o[i].z = d->clear_z;
        o[i].w = 1.0f;
        o[i].s = o[i].t = 0.0f;
        o[i].rgba = d->clear_rgba;
    }
    buf = C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf, verts, sizeof(Vert), 3, 0x210);
    C3D_DrawArrays(GPU_TRIANGLES, (int)(o - verts), 6);
}

static void pass(const GpuPass *p)
{
    GpuImage *colour = p->colour, *depth = p->depth;
    C3D_BufInfo *buf;
    int k, i;
    u64 t0 = svcGetSystemTick();

    prof_in(PROF_SUBMIT);
    prof_count(PROF_PASSES, 1);
    prof_count(PROF_DRAWS, (uint64_t)p->nd);
    if (colour == NULL || !colour->target) {
        prof_out(PROF_SUBMIT);
        return;
    }
    ctr_frame_begin();
    if (depth != NULL && (depth->tex.width != colour->tex.width || depth->tex.height != colour->tex.height)) {
        depth = NULL;
    }
    C3D_FrameBufAttrib(&fb, colour->tex.width, colour->tex.height, false);
    C3D_FrameBufColor(&fb, colour->tex.data, GPU_RB_RGBA8);
    C3D_FrameBufDepth(&fb, depth != NULL ? depth->tex.data : NULL, GPU_RB_DEPTH24_STENCIL8);
    C3D_SetFrameBuf(&fb);
    C3D_SetViewport(0, 0, colour->tex.width, colour->tex.height);
    colour->used = frame_now;
    colour->fresh = 0;
    if (depth != NULL) {
        depth->used = frame_now;
        depth->fresh = 0;
    }
    /* the GS's pixels to the GPU's: x and y scaled onto the target and over its size (the GS's row 0 the GPU's
       y = -1 and its first row), Z kept just inside the clip volume's 0 to -1 */
    Mtx_Zeros(&proj);
    proj.r[0].x = 2.0f * scale_x() / colour->tex.width;
    proj.r[0].w = -1.0f + 2.0f * HALF_ON * scale_x() / colour->tex.width; /* (half a GS pixel on) */
    proj.r[1].y = 2.0f * scale_y() / colour->tex.height;
    proj.r[1].w = -1.0f + 2.0f * HALF_ON * scale_y() / colour->tex.height;
    proj.r[2].z = -(1.0f - 2.0f / 65536.0f);
    proj.r[2].w = -1.0f / 65536.0f;
    proj.r[3].w = 1.0f;
    C3D_BindProgram(&ctr_program);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, ctr_u_proj, &proj);
    C3D_DepthMap(true, -1.0f / (1.0f - 2.0f / 65536.0f), -(1.0f / 65536.0f) / (1.0f - 2.0f / 65536.0f));
    C3D_CullFace(GPU_CULL_NONE);
    for (k = 0; k < p->nd; k++) {
        const GpuDraw *d = &p->d[k];
        const GpuConsts *c = &d->c;
        uint32_t key = d->key;
        int tme = (c->tex[0] & GPU_TME) != 0, fst = (c->tex[0] & GPU_FST) != 0;
        float su = 1.0f, sv = 1.0f, s_on = 0.0f, t_on = 0.0f;
        Vert *o;

        if (edge_x(d->sx0) >= edge_x(d->sx1) || edge_y(d->sy0) >= edge_y(d->sy1)) {
            stat_unseen++; /* (its scissor has no pixel's centre at this scale) */
            continue;
        }
        if (d->kind == GPU_DRAW_CLEAR) {
            clear_op(d, depth);
            continue;
        }
        o = more_verts((unsigned)d->count);
        /* the blend, the Z test, the alpha test */
        if (key & GPU_KEY_BLEND) {
            GPU_BLENDEQUATION eq = equation[GPU_KEY_OP(key)];

            C3D_AlphaBlend(eq, GPU_BLEND_ADD, factor[GPU_KEY_SRC(key)], factor[GPU_KEY_DST(key)], GPU_ONE, GPU_ZERO);
            if (GPU_KEY_SRC(key) >= GPU_F_CONST || GPU_KEY_DST(key) >= GPU_F_CONST) {
                C3D_BlendingColor((u32)(d->blend_const * 255.0f + 0.5f) << 24);
            }
        } else {
            C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
        }
        {
            static const GPU_TESTFUNC ztest[4] = { GPU_NEVER, GPU_ALWAYS, GPU_GEQUAL, GPU_GREATER };
            GPU_WRITEMASK mask = (GPU_WRITEMASK)GPU_KEY_MASK(key);

            if (depth != NULL) {
                C3D_DepthTest(true, ztest[GPU_KEY_ZTST(key)],
                              (GPU_WRITEMASK)(mask | (key & GPU_KEY_ZWRITE ? GPU_WRITE_DEPTH : 0)));
            } else {
                C3D_DepthTest(false, GPU_ALWAYS, mask);
            }
        }
        if (c->test[2] == GPU_PASS_ALL) {
            C3D_AlphaTest(false, GPU_ALWAYS, 0);
        } else {
            int ref = c->test[1] * 2 > 255 ? 255 : c->test[1] * 2;

            C3D_AlphaTest(true, (c->test[2] == GPU_PASS_PASSING ? alpha_func : alpha_inverse)[c->test[0] & 7], ref);
        }
        odd[ODD_FOG] += (c->tex[0] & GPU_FGE) != 0;
        odd[ODD_FBA] += (c->tex[0] & GPU_FBA) != 0;
        C3D_SetScissor(GPU_SCISSOR_NORMAL, (u32)edge_x(d->sx0), (u32)edge_y(d->sy0), (u32)edge_x(d->sx1),
                       (u32)edge_y(d->sy1));
        /* the texture and its palette */
        if (tme && d->texture != NULL) {
            sampling(d->texture, c);
            if (c->tex[0] & GPU_INDEXED) {
                lut_palette(c->test[3] < pal_n ? pal_rows[c->test[3]] : pal_rows[0]);
            }
            if (fst) {
                su = 1.0f / d->texture->tex.width;
                sv = 1.0f / d->texture->tex.height;
            } else {
                su = (float)(1 << c->tex[1]) / d->texture->tex.width;
                sv = (float)(1 << c->tex[2]) / d->texture->tex.height;
            }
            if (d->texture->target) { /* (the GS's texels to the target's pixels, half a GS pixel on) */
                su *= scale_x();
                sv *= scale_y();
                s_on = HALF_ON * scale_x() / d->texture->tex.width;
                t_on = HALF_ON * scale_y() / d->texture->tex.height;
            }
        } else {
            C3D_TexBind(0, NULL);
            tme = 0;
        }
        combine(c);
        cur.valid = 1;
        /* the vertices */
        for (i = 0; i < d->count; i++) {
            const GpuVertex *v = &p->v[d->first + i];

            o[i].x = v->x;
            o[i].y = v->y;
            o[i].z = v->z;
            o[i].rgba = v->rgba;
            if (tme && !fst) {
                float q = v->q > 1e-20f ? v->q : 1e-20f;

                o[i].w = 1.0f / q;
                o[i].s = v->s / q * su + s_on;
                o[i].t = v->t / q * sv + t_on;
            } else {
                o[i].w = 1.0f;
                o[i].s = v->s * su + s_on;
                o[i].t = v->t * sv + t_on;
            }
        }
        buf = C3D_GetBufInfo();
        BufInfo_Init(buf);
        BufInfo_Add(buf, verts, sizeof(Vert), 3, 0x210);
        C3D_DrawArrays(GPU_TRIANGLES, (int)(o - verts), d->count);
    }
    ticks_pass += svcGetSystemTick() - t0;
    prof_out(PROF_SUBMIT);
}

static void flush(void)
{
    if (in_frame) {
        stat_splits++;
        flush_dirty();
        C3D_FrameSplit(0);
    }
}

static const GpuApi ctr_api = { image_new, image_free, image_upload, image_download, palettes, pass, flush };

/* ---- the start, the picture ---- */

/* where a draw's rows and a texture's rows land in the GPU's tiles, for the log: the GS's row 0 should be the
   tiles' first, in a target and in a texture. The boxes are 16 GS pixels and more, so that the target's scale keeps
   each test away from its pixels' edges */
static uint32_t test_pixel(GpuImage *im, int x, int y)
{
    uint32_t c;

    image_download(im, x, y, 1, 1, &c);
    return c & 0xFFFFFF;
}

static void self_test(void)
{
    static uint32_t texels[64];
    GpuImage *target = image_new(64, GPU_TARGET_H, GPU_GS_RGBA8), *tex = image_new(8, 8, GPU_GS_RGBA8);
    GpuVertex v[18];
    GpuDraw d[3];
    GpuPass p;
    int i, top_red, end_red, tex_green, scissored;

    for (i = 0; i < 64; i++) {
        texels[i] = i < 32 ? 0xFF00FF00u : 0xFFFF0000u; /* rows 0 to 3 green, the rest blue */
    }
    image_upload(tex, 0, 0, 8, 8, texels, 32);
    memset(v, 0, sizeof v);
    memset(d, 0, sizeof d);
    /* red over rows 0 to 15; the texture over rows 32 to 63 (its rows 0 to 3 in 32 to 47); red over rows 0 to 63
       on their right, scissored to rows 16 to 23 */
    for (i = 0; i < 18; i++) {
        static const int cx[6] = { 0, 1, 0, 1, 0, 1 }, cy[6] = { 0, 0, 1, 0, 1, 1 };
        int k = i % 6, y0 = i >= 6 && i < 12 ? 32 : 0, y1 = i < 6 ? 16 : 64, x0 = i >= 12 ? 32 : 0;

        v[i].x = (float)(x0 + (cx[k] ? 32 : 0)) + 0.5f;
        v[i].y = (float)(cy[k] ? y1 : y0) + 0.5f;
        v[i].z = 0.5f;
        v[i].s = cx[k] ? 8.0f : 0.0f;
        v[i].t = cy[k] ? 8.0f : 0.0f;
        v[i].q = 1.0f;
        v[i].rgba = 0x800000FFu; /* red */
    }
    for (i = 0; i < 3; i++) {
        d[i].first = i * 6;
        d[i].count = 6;
        d[i].key = (uint32_t)15 << 12 | 1u << 9;
        d[i].sx1 = 64;
        d[i].sy1 = GPU_TARGET_H;
    }
    d[2].sy0 = 16;
    d[2].sy1 = 24;
    d[1].texture = tex;
    d[1].c.tex[0] = GPU_TME | GPU_FST | GPU_TFX; /* DECAL */
    d[1].c.tex[1] = d[1].c.tex[2] = 3;
    d[1].c.tex[3] = 8;
    d[1].c.wrap[0] = d[1].c.wrap[1] = 1;
    memset(&p, 0, sizeof p);
    p.colour = target;
    p.w = 64;
    p.h = GPU_TARGET_H;
    p.v = v;
    p.nv = 18;
    p.d = d;
    p.nd = 3;
    pass(&p);
    top_red = test_pixel(target, 8, 2) == 0xFF && test_pixel(target, 8, 12) == 0xFF && test_pixel(target, 8, 22) == 0;
    end_red = test_pixel(target, 8, FRAME_H + 20) == 0xFF;
    tex_green = test_pixel(target, 8, 36) == 0xFF00 && test_pixel(target, 8, 60) == 0xFF0000;
    scissored = test_pixel(target, 48, 12) == 0 && test_pixel(target, 48, 18) == 0xFF &&
                test_pixel(target, 48, 22) == 0xFF && test_pixel(target, 48, 28) == 0;
    host_log("gpu: the GS's row 0 drawn %s; a texture's rows sampled %s; rows 16 to 23 scissored %s",
             top_red ? "at the image's start" : end_red ? "at the image's end" : "nowhere found",
             tex_green ? "in order" : "upside down", scissored ? "right" : "wrong");
    host_log("gpu: test %06lX %06lX %06lX %06lX %06lX %06lX", (unsigned long)test_pixel(target, 8, 2),
             (unsigned long)test_pixel(target, 8, 22), (unsigned long)test_pixel(target, 8, 36),
             (unsigned long)test_pixel(target, 8, 60), (unsigned long)test_pixel(target, 48, 18),
             (unsigned long)test_pixel(target, 48, 28));
    image_free(tex);
    image_free(target);
    cur.valid = 0;
}

void ctr_gpu_scale(int stretch)
{
    static uint32_t row[TARGET_W];
    int w = stretch ? 400 : 320, k, i, j;

#ifdef CTR_TARGETS_FULL
    w = pic_w; /* (the picture scaled when shown) */
#endif
    if (w == pic_w) {
        return;
    }
    if (started) {
        /* the targets' columns from the old scale to the new, nearest (the rows stay) */
        for (k = 0; k < targets_n; k++) {
            GpuImage *im = targets[k];
            uint32_t *px;

            if (im->kind == GPU_DEPTH || im->fresh) {
                continue;
            }
            px = target_cpu(im, 1);
            for (j = 0; j < TARGET_TH; j++) {
                for (i = 0; i < TARGET_W; i++) {
                    int from = i * pic_w / w;

                    row[i] = px[tiled(from < TARGET_W ? from : TARGET_W - 1, j, TARGET_W, TARGET_TH)];
                }
                for (i = 0; i < TARGET_W; i++) {
                    px[tiled(i, j, TARGET_W, TARGET_TH)] = row[i];
                }
            }
            target_put(im, px);
        }
    }
    pic_w = w;
}

void ctr_gpu_start(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        int x = i & 7, y = i >> 3;

        morton[i] = (uint8_t)((x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3);
    }
    verts = linearAlloc(VERTS_BYTES);
    if (verts == NULL) {
        host_fatal("gpu: no room for the vertices");
    }
    light_setup();
    C3D_LightEnvBind(&light_env);
    self_test();
    started = 1;
    gpu_gs_start(&ctr_api);
    /* shots of the GPU's picture, as on the other GPU hosts (the native path has no GS memory to take one from) */
    gs_host_shot_hook = gpu_gs_shot;
}

C3D_Tex *ctr_gpu_picture(float *s0, float *t0, float *s1, float *t1)
{
    GpuImage *im;
    int x, y, w, h;
    uint32_t cleared;

    if (!started || !gpu_gs_picture(&im, &x, &y, &w, &h, &cleared)) {
        return NULL;
    }
    im->used = frame_now;
    C3D_TexSetFilter(&im->tex, GPU_LINEAR, GPU_LINEAR);
    C3D_TexSetWrap(&im->tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
    *s0 = (float)edge_x(x) / im->tex.width; /* (the target's pixels whose centres the picture holds) */
    *s1 = (float)edge_x(x + w) / im->tex.width;
    *t0 = (float)edge_y(y) / im->tex.height;
    *t1 = (float)edge_y(y + h) / im->tex.height;
    return &im->tex;
}

void ctr_gpu_report(void)
{
    int i;

    if (!started) {
        return;
    }
    gpu_gs_report();
    host_log("gpu: %u waits for the GPU, %u texture versions, %u palettes, %u batches handed over, %u clears",
             stat_syncs, stat_versions, stat_luts, stat_splits, stat_clears);
    host_log("gpu: targets at %d by %d for the GS's 640 by %d; %u draws whose scissors hold no pixel at that scale",
             pic_w, SCREEN_H, FRAME_H, stat_unseen);
    host_log("gpu: VRAM targets through the linear memory: %u read back, %u written, %u new pictures of 0 skipped",
             stat_target_reads, stat_target_writes, stat_target_skips);
    host_log("gpu: a frame's %.2f ms in passes, %.2f ms uploading, %.2f ms waiting for the GPU (over %lu frames)",
             (double)ticks_pass / frame_now / (SYSCLOCK_ARM11 / 1000.0),
             (double)ticks_upload / frame_now / (SYSCLOCK_ARM11 / 1000.0),
             (double)ticks_sync / frame_now / (SYSCLOCK_ARM11 / 1000.0), (unsigned long)frame_now);
    for (i = 0; i < ODD_N; i++) {
        if (odd[i] != 0) {
            host_log("gpu: drawn otherwise on the 3DS: %s, %u", odd_names[i], odd[i]);
        }
    }
}
