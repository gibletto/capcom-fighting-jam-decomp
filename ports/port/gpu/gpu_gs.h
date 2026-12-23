/* gpu_gs.h  The GS's batches drawn by a GPU: the part every GPU back end shares (gpu_gs.c) and what each gives it.
   gpu_gs.c turns the primitives into triangles and draws, keeps the frames and Z buffers the game draws into as
   images of the GPU's (its targets), and keeps them and the GS's memory in step a page at a time. A back end
   (gpu_sdl.c, gpu_gl.c) makes the images, uploads and downloads them, and runs the draws with the shader
   (gpu_gs.hlsl, gpu_gs.glsl), which samples and shades each pixel as the software renderer does. */
#ifndef GPU_GS_H
#define GPU_GS_H

#include <stdint.h>

#include "gs_gpu.h"

/* the targets' rows (a back end with less room builds with fewer: the 3DS's 512) */
#ifndef GPU_TARGET_H
#define GPU_TARGET_H 1024
#endif
/* the most the internal resolution goes to (gpu_gs_set_scale): 1 where memory is short (the 3DS) */
#ifndef GPU_SCALE_MAX
#define GPU_SCALE_MAX 8
#endif

/* an image's kinds */
enum { GPU_RGBA8, GPU_R8, GPU_DEPTH };

typedef struct GpuImage GpuImage;

/* a vertex: its place in the target's pixels; Z, 0 to 1; S, T, Q (with FST, U and V in texels and Q 1); its colour
   and fog, a byte each */
typedef struct {
    float x, y, z;
    float s, t, q;
    uint32_t rgba;
    uint32_t fog;
} GpuVertex;

/* the shader's constants for a draw */
typedef struct {
    int32_t tex[4];  /* GPU_TME... flags, TW, TH, the decoded texture's width */
    int32_t wrap[4]; /* WMS, WMT, MINU | MAXU << 16, MINV | MAXV << 16 */
    int32_t test[4]; /* ATST, AREF, which pixels (GPU_PASS_), the palette's row */
    int32_t fog[4];  /* FOGCOL's R, G, B; MMAG | MMIN << 1 */
    float lod[4];    /* 2 to the L, K / 16 */
} GpuConsts;

enum {
    GPU_TME = 1,
    GPU_FST = 2,
    GPU_INDEXED = 4,
    GPU_TCC = 8,
    GPU_TFX = 16, /* 2 bits */
    GPU_FGE = 64,
    GPU_FBA = 128,
    GPU_FILTER = 256, /* 2 bits: nearest, bilinear, or by the level of detail */
    GPU_ATE = 1024,
};

/* the pixels a draw keeps, by the alpha test */
enum { GPU_PASS_ALL, GPU_PASS_PASSING, GPU_PASS_FAILING };

/* the blend's factors and operations, and a pipeline's key: the blend, the depth test, what's written */
enum { GPU_F_ZERO, GPU_F_ONE, GPU_F_SRC_A, GPU_F_INV_SRC_A, GPU_F_DST_A, GPU_F_INV_DST_A, GPU_F_CONST, GPU_F_INV_CONST };
enum { GPU_OP_ADD, GPU_OP_SUB, GPU_OP_REV_SUB };
#define GPU_KEY_BLEND 1u          /* blended */
#define GPU_KEY_SRC(k) ((k) >> 1 & 7)
#define GPU_KEY_DST(k) ((k) >> 4 & 7)
#define GPU_KEY_OP(k) ((k) >> 7 & 3)
#define GPU_KEY_ZTST(k) ((k) >> 9 & 3) /* the GS's: never, always, greater or equal, greater */
#define GPU_KEY_ZWRITE (1u << 11)
#define GPU_KEY_MASK(k) ((k) >> 12 & 15) /* the channels written: R 1, G 2, B 4, A 8 */
#define GPU_KEY(src, dst, op) (GPU_KEY_BLEND | (uint32_t)(src) << 1 | (uint32_t)(dst) << 4 | (uint32_t)(op) << 7)

/* a draw's kinds: triangles, or a clear of its scissor (colour, Z or both) */
enum { GPU_DRAW_TRIANGLES, GPU_DRAW_CLEAR };
enum { GPU_CLEAR_COLOUR = 1, GPU_CLEAR_Z = 2 };
/* a draw's flags: its triangles are rectangles with the GS's edges (sprites); a mesh's, each vertex any number of
   triangles' */
enum { GPU_DRAW_RECT = 1, GPU_DRAW_MESH = 2 };

typedef struct {
    int kind, flags;
    int clear;            /* GPU_CLEAR_ bits */
    uint32_t clear_rgba;  /* a clear's colour (the frame's, alpha 128 as 1) */
    float clear_z;        /* and Z, 0 to 1 as a vertex's */
    int first, count;     /* its vertices: a triangle list, or, with nx, those its corners name */
    int x0, nx;           /* its triangles' corners in the pass's x (nx 0: none, its vertices the list) */
    uint32_t key;
    float blend_const;    /* FIX / 128, for GPU_F_CONST */
    int sx0, sy0, sx1, sy1; /* the scissor, ends excluded */
    GpuImage *texture;    /* or NULL */
    GpuConsts c;
    /* a clear whose Z gpu_draw.c gave up for a later one: its count before, plus 1 (0: none), for the frame list's
       record (gpu_rec.c), which keeps the draw as the game asked for it */
    int z_dropped;
    /* a draw whose Z writes gpu_draw.c gave up, a Z clear covering it following before anything tested Z: 1, for
       the record as asked */
    int z_unwritten;
    /* a draw of an alpha test's passing (or failing) pixels, one alpha for all, that has none: made an empty clear
       by gpu_draw.c, its count before plus 1 (0: none), for the record as asked */
    int unlit;
} GpuDraw;

/* a run of draws into one target (and its Z buffer, if any draw tests or writes Z) */
typedef struct {
    GpuImage *colour, *depth;
    int w, h;
    const GpuVertex *v;
    int nv;
    const uint16_t *x; /* corners, each a vertex of v's (GpuApi's corners: else none) */
    int nx;
    const GpuDraw *d;
    int nd;
} GpuPass;

/* a back end. Uploads may be kept until the next pass or download, but run in the order given; a download waits
   for all before it */
typedef struct {
    GpuImage *(*image_new)(int w, int h, int kind);
    void (*image_free)(GpuImage *im);
    void (*image_upload)(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride);
    void (*image_download)(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba);
    /* the palettes for the passes from here: n rows of 256 colours */
    void (*palettes)(const uint32_t (*p)[256], int n);
    void (*pass)(const GpuPass *p);
    /* the uploads kept, run now */
    void (*flush)(void);
    /* or NULL: image im drawn from texels where they are, from now on: rows stride bytes apart, bits a texel (32 the
       colours as an upload has them; 8 or 4 indices, two a byte with the first in the low half). 1 if it is, and then
       nothing is uploaded to it; the texels change only between passes */
    int (*image_in_place)(GpuImage *im, const void *texels, int stride, int bits);
    /* or NULL (passes drawn before the next starts): until the passes given that drew from image im are drawn, as
       its texels where they are are about to change (a back end that draws beside the CPU) */
    void (*image_wait)(GpuImage *im);
    /* it takes draws whose triangles share vertices (GpuDraw's nx); without, each is given as a triangle list */
    int corners;
} GpuApi;

/* the batches drawn by back end api from now on */
void gpu_gs_start(const GpuApi *api);
/* the displayed picture: the target image it's in and where (a target made for it from the memory if it's had
   none), and the bits to clear in it (those every draw kept, which the GPU wrote: R in the low byte). 0 when
   nothing is shown */
int gpu_gs_picture(GpuImage **im, int *x, int *y, int *w, int *h, uint32_t *cleared);
/* the internal resolution: n (1 to 8) times the GS's pixels each way, 1 at the start. A change reads the targets
   back and makes them again */
void gpu_gs_set_scale(int n);
int gpu_gs_scale(void);
/* the displayed picture as the GPU has it, at the internal resolution, written as a BMP; 0 if there's none */
int gpu_gs_shot(const char *path);
/* what it couldn't do as the GS does, for the log */
void gpu_gs_report(void);

#endif
