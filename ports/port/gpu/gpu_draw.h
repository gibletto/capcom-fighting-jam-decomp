/* gpu_draw.h  The frame list a GPU back end draws (gpu_gs.h's GpuApi), made from primitives with the GS's meaning:
   each one's decoded state (GSSetup) and vertices become triangles, a pipeline's key and the shader's constants, and
   the draws gather in passes, one target (and Z buffer) a pass. The exact path (gpu_gs.c) feeds it from the GS's
   batches, keeping its targets in step with the GS's memory; the native path from the game's drawing calls. */
#ifndef GPU_DRAW_H
#define GPU_DRAW_H

#include "gpu_gs.h"

/* a frame or Z buffer drawn into: an image of the back end's, w GS pixels by GPU_TARGET_H, scale times each way */
typedef struct {
    GpuImage *im;
    int w;
    uint32_t kept; /* the FBMSK bits every draw into it kept */
} GpuTarget;

/* the cases drawn otherwise than the GS, counted for the report */
enum {
    GPU_ODD_BLEND,
    GPU_ODD_FIX,
    GPU_ODD_COLCLAMP,
    GPU_ODD_PABE,
    GPU_ODD_DATE,
    GPU_ODD_DITHER,
    GPU_ODD_FBMSK,
    GPU_ODD_PRIM,
    GPU_ODD_FORMAT,
    GPU_ODD_ROWS,
    GPU_ODD_ZUP,
    GPU_ODD_ZBACK,
    GPU_ODD_TEXTURE,
    GPU_ODD_TARGETS,
    GPU_ODD_N
};
extern unsigned gpu_odd[GPU_ODD_N];
extern unsigned gpu_stat_prims, gpu_stat_draws, gpu_stat_passes;

/* the back end, and the internal resolution (the target's pixels to a GS pixel, each way) */
extern const GpuApi *gpu_api;
extern int gpu_scale;
/* a back end that draws nothing: the host side's costs alone (--gpu-null; native_gs.c's until one is given) */
extern const GpuApi gpu_null_api;

/* primitive (type, s, v)'s pixels in its frame: x0, y0, x1, y1, the ends excluded. 0 when it draws none, or none
   that a GPU can (no_texture: it's textured, and its texture isn't to be had) */
int gpu_draw_box(int type, const GSSetup *s, const GSVertex *v, int no_texture, int box[4]);
/* a triangle strip's n vertices v: drawn[i] (from 2 on) whether the triangle ending at i, if kick[i] says it's
   kicked, draws, as gpu_draw_box says, its counts the same; whether any does */
int gpu_draw_strip_boxes(const GSSetup *s, const GSVertex *v, int n, const unsigned char *kick, int no_texture,
                         unsigned char *drawn);
/* the pass drawn into colour (and depth, if not NULL): the one being made ended first if it's another's */
void gpu_draw_pass(GpuTarget *colour, GpuTarget *depth);
/* whether t is the pass being made's */
int gpu_draw_in_pass(const GpuTarget *t);
/* whether a draw of the pass being made samples image im's texels x0, y0 to x1, y1 (ends excluded), by the cells of
   16 by 16 they're in: texels no draw samples may be written without ending the pass */
int gpu_draw_samples(const GpuImage *im, int x0, int y0, int x1, int y1);
/* primitive (type, s, v) drawn into the pass's targets (gpu_draw_pass) with texture (or NULL) */
void gpu_draw_prim(int type, const GSSetup *s, const GSVertex *v, GpuImage *texture);
/* from now on, the GSSetup gpu_draw_prim was last given has changed (or may have) since: a caller that says so each
   time has a primitive that follows its last in the same draw add only its vertices */
void gpu_draw_setup_changed(void);
/* a triangle strip's n vertices v drawn as gpu_draw_prim draws each triangle in turn, those ending at the vertices
   i (from 2 on) that drawn[i] says, each in the pass and inside gpu_draw_box: the draw's state worked out once and
   each vertex converted once */
void gpu_draw_strip(const GSSetup *s, const GSVertex *v, int n, const unsigned char *drawn, GpuImage *texture);
/* n triangles (three corners each in x, among the nv vertices v, as gpu_draw.c makes a GS vertex the GPU's; with
   gpu_scale and the setup's offset): drawn[i] whether triangle i draws, as gpu_draw_strip_boxes says of a strip's;
   whether any does */
int gpu_draw_triangle_boxes(const GSSetup *s, const GpuVertex *v, int nv, const uint16_t *x, int n, int no_texture,
                            unsigned char *drawn);
/* a strip's n triangles, as gpu_draw_triangle_boxes takes them, drawn as gpu_draw_strip draws the strip's: a vertex
   that several of them name in the draw once */
void gpu_draw_triangles(const GSSetup *s, const GpuVertex *v, int nv, const uint16_t *x, int n,
                        const unsigned char *drawn, GpuImage *texture);
/* a mesh: whether n triangles of setup s draw anything; then room for up to nv vertices and nx corners, *base the
   number the pass has for the first (0: no room below 65536); then those written, nv and nx of them, drawn into the
   pass's targets with texture (or NULL) as one draw, all of the vertices named by the corners */
int gpu_draw_mesh_takes(const GSSetup *s, int n);
int gpu_draw_mesh_room(int nv, int nx, GpuVertex **v, uint16_t **x, int *base);
void gpu_draw_mesh(const GSSetup *s, int nv, int nx, GpuImage *texture);
/* the pass being made handed to the back end */
void gpu_draw_end_pass(void);
/* image im freed once no draw being made uses it */
void gpu_draw_image_gone(GpuImage *im);
/* the bits of FBMSK m in bytes it doesn't mask whole (the whole ones are the GPU's write mask) */
uint32_t gpu_draw_partial(uint32_t m);
/* the cases counted, for the log */
void gpu_draw_report(void);

#endif
