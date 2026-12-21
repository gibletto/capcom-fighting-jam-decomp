/* gpu_rec.c  The frame list written down (gpu_rec.h).

   The list is text, a line a record:
     F vsync                          a frame's draws start (the vsync when its first pass came; a run of draws
                                      that goes on past it is listed whole, where it started)
     D target depth key scissor state textured n content
   target and depth are the images drawn into, numbered as they're first drawn into (depth -1: the draw neither
   tests nor writes Z, whatever buffer its pass has); key the pipeline's (gpu_gs.h); scissor its four numbers; state
   a hash of the blend's constant and the shader's constants (but the palette's row); textured 1 or 0; n the
   vertices; content a hash of, primitive by primitive, its vertices, the texels it samples (its vertices' box) and
   the palette colours they reach, the same however the run was cut in draws (one renderer's pass may end where the
   other's goes on). The exact path's textures are decoded a tile at a time as draws reach them
   and the native path's whole: only what's sampled compares. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gpu_rec.h"
#include "host.h"

struct GpuImage {
    int w, h, kind;
    uint8_t *texels; /* (none for a Z buffer) */
    int id;          /* its number as a target, -1 until it's drawn into */
};

static FILE *out;
static uint32_t palettes[256][256];
static int npalettes;
static int targets_n;
static unsigned frame = ~0u;

/* the draw being gathered: the consecutive ones with its target and state */
static struct {
    int on;
    int target, depth;
    uint32_t key;
    int sx0, sy0, sx1, sy1;
    uint64_t state, verts;
    int texture;
    int n;
} run;

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    size_t i;

    for (i = 0; i < n; i++) {
        h = (h ^ b[i]) * 0x100000001B3ull;
    }
    return h;
}

#define FNV0 0xCBF29CE484222325ull

static int bpp(int kind)
{
    return kind == GPU_RGBA8 ? 4 : kind == GPU_R8 ? 1 : 0;
}

static GpuImage *r_new(int w, int h, int kind)
{
    GpuImage *im = calloc(1, sizeof *im);

    if (im == NULL) {
        return NULL;
    }
    im->w = w;
    im->h = h;
    im->kind = kind;
    im->id = -1;
    if (bpp(kind) != 0) {
        im->texels = calloc((size_t)w * h, (size_t)bpp(kind));
        if (im->texels == NULL) {
            free(im);
            return NULL;
        }
    }
    return im;
}

static void r_free(GpuImage *im)
{
    if (im == NULL) {
        return;
    }
    free(im->texels);
    free(im);
}

static void r_upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    int b = bpp(im->kind), i;

    if (b != 0) {
        for (i = 0; i < h; i++) {
            memcpy(im->texels + ((size_t)(y + i) * im->w + x) * b, (const uint8_t *)pixels + (size_t)i * stride,
                   (size_t)w * b);
        }
    }
}

static void r_download(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    (void)im;
    (void)x;
    (void)y;
    memset(rgba, 0, (size_t)w * h * 4);
}

static void r_palettes(const uint32_t (*p)[256], int n)
{
    npalettes = n > 256 ? 256 : n;
    memcpy(palettes, p, sizeof palettes[0] * (size_t)npalettes);
}

/* the texels n vertices of draw d from first sample (their box inside the image: the texels its pixel centres
   cover when the draw takes the nearest, a texel more each way when it filters) and, for indices, the palette
   colours they reach */
static uint64_t prim_hash(uint64_t h, const GpuDraw *d, const GpuVertex *v, int first, int n)
{
    const GpuImage *im = d->texture;
    float u0 = 1e30f, v0 = 1e30f, u1 = -1e30f, v1 = -1e30f;
    int x0, y0, x1, y1, x, y, i, colours = 0, b = bpp(im->kind);

    for (i = 0; i < n; i++) {
        const GpuVertex *o = v + first + i;
        float u = o->s, t = o->t;

        if (!(d->c.tex[0] & GPU_FST)) {
            u = u / o->q * (float)(1 << d->c.tex[1]);
            t = t / o->q * (float)(1 << d->c.tex[2]);
        }
        u0 = u < u0 ? u : u0;
        u1 = u > u1 ? u : u1;
        v0 = t < v0 ? t : v0;
        v1 = t > v1 ? t : v1;
    }
    if (d->c.fog[3] & 3) { /* (linear either way) */
        x0 = u0 < 1.0f ? 0 : (int)u0 - 1;
        y0 = v0 < 1.0f ? 0 : (int)v0 - 1;
        x1 = u1 + 2.0f > (float)im->w ? im->w : (int)u1 + 2;
        y1 = v1 + 2.0f > (float)im->h ? im->h : (int)v1 + 2;
    } else {
        /* (a quarter texel in: pixel centres sample inside the box, and the vertices carry the GPU's nudge) */
        x0 = u0 + 0.25f < 0.0f ? 0 : (int)floorf(u0 + 0.25f);
        y0 = v0 + 0.25f < 0.0f ? 0 : (int)floorf(v0 + 0.25f);
        x1 = ceilf(u1 - 0.25f) > (float)im->w ? im->w : (int)ceilf(u1 - 0.25f);
        y1 = ceilf(v1 - 0.25f) > (float)im->h ? im->h : (int)ceilf(v1 - 0.25f);
        x1 = x1 > x0 ? x1 : x0 + 1 < im->w ? x0 + 1 : im->w;
        y1 = y1 > y0 ? y1 : y0 + 1 < im->h ? y0 + 1 : im->h;
    }
    h = fnv(h, &b, sizeof b);
    for (y = y0; y < y1; y++) {
        const uint8_t *row = im->texels + ((size_t)y * im->w + x0) * b;

        if (x0 >= x1) {
            break;
        }
        h = fnv(h, row, (size_t)(x1 - x0) * b);
        if (im->kind == GPU_R8) {
            for (x = 0; x < x1 - x0; x++) {
                colours = row[x] >= colours ? row[x] + 1 : colours;
            }
        }
    }
    if (d->c.tex[0] & GPU_INDEXED) { /* (a 4-bit CLUT's 16, say, not the row's 256) */
        int r = d->c.test[3] < npalettes ? d->c.test[3] : 0;

        h = fnv(h, palettes[r], sizeof palettes[0][0] * (size_t)colours);
    }
    return h;
}

/* draw d's vertices and the texels it samples, primitive by primitive (a sprite's six vertices, a triangle's
   three): what each samples is what it was drawn with, though a merged draw's box spans texels written between its
   primitives. Each primitive's vertices then its texels, so a run hashes the same however it was cut in draws */
static uint64_t draw_hash(uint64_t h, const GpuDraw *d, const GpuVertex *v)
{
    int n = d->flags & GPU_DRAW_RECT ? 6 : 3, i;

    if (d->texture == NULL || d->texture->texels == NULL) {
        return fnv(h, v + d->first, sizeof *v * (size_t)d->count);
    }
    for (i = 0; i + n <= d->count; i += n) {
        h = fnv(h, v + d->first + i, sizeof *v * (size_t)n);
        h = prim_hash(h, d, v, d->first + i, n);
    }
    return fnv(h, v + d->first + i, sizeof *v * (size_t)(d->count - i));
}

static int target_id(GpuImage *im)
{
    if (im == NULL) {
        return -1;
    }
    if (im->id < 0) {
        im->id = targets_n++;
    }
    return im->id;
}

static void run_out(void)
{
    if (run.on) {
        fprintf(out, "D %d %d %08X %d %d %d %d %016llX %d %d %016llX\n", run.target, run.depth, run.key, run.sx0,
                run.sy0, run.sx1, run.sy1, (unsigned long long)run.state, run.texture, run.n,
                (unsigned long long)run.verts);
        run.on = 0;
    }
}

static void r_pass(const GpuPass *p)
{
    int target = target_id(p->colour), depth, i, z_dropped = 0;

    if (out == NULL) {
        return;
    }
    if (host_vsyncs != frame) { /* (a draw run on: its frame the one it started in) */
        frame = host_vsyncs;
        fprintf(out, "F %u\n", frame);
    }
    for (i = 0; i < p->nd; i++) {
        GpuDraw asked = p->d[i];
        const GpuDraw *d = &asked;
        GpuConsts c = d->c;
        uint64_t state;
        int texture = d->texture != NULL;

        if (asked.z_dropped) { /* (as the game asked for it: the drop is the back ends', counted apart) */
            asked.clear |= GPU_CLEAR_Z;
            asked.key |= GPU_KEY_ZWRITE;
            asked.count = asked.z_dropped - 1;
            z_dropped++;
        }
        if (asked.z_unwritten) {
            asked.key |= GPU_KEY_ZWRITE;
        }
        if (asked.unlit) {
            asked.kind = GPU_DRAW_TRIANGLES;
            asked.count = asked.unlit - 1;
        }

        depth = GPU_KEY_ZTST(d->key) >= 2 || (d->key & GPU_KEY_ZWRITE) ? target_id(p->depth) : -1;

        state = fnv(FNV0, &d->blend_const, sizeof d->blend_const);
        if (d->kind == GPU_DRAW_CLEAR) { /* (a clear's what and values) */
            state = fnv(state, &d->clear, sizeof d->clear);
            state = fnv(state, &d->clear_rgba, sizeof d->clear_rgba);
            state = fnv(state, &d->clear_z, sizeof d->clear_z);
        }
        c.test[3] = 0; /* (the palette's row: its colours are hashed with the texels) */
        state = fnv(state, &c, sizeof c);
        if (!(run.on && run.target == target && run.depth == depth && run.key == d->key && run.sx0 == d->sx0 &&
              run.sy0 == d->sy0 && run.sx1 == d->sx1 && run.sy1 == d->sy1 && run.state == state &&
              run.texture == texture)) {
            run_out();
            run.on = 1;
            run.target = target;
            run.depth = depth;
            run.key = d->key;
            run.sx0 = d->sx0;
            run.sy0 = d->sy0;
            run.sx1 = d->sx1;
            run.sy1 = d->sy1;
            run.state = state;
            run.texture = texture;
            run.verts = FNV0;
            run.n = 0;
        }
        run.verts = draw_hash(run.verts, d, p->v);
        run.n += d->count;
    }
    if (z_dropped > 0) { /* (the pass's Z clears the back ends drop: a line of its own, which the compare skips) */
        fprintf(out, "Z %d\n", z_dropped);
    }
}

static void r_flush(void)
{
}

static const GpuApi rec_api = { r_new, r_free, r_upload, r_download, r_palettes, r_pass, r_flush };

const GpuApi *gpu_rec_start(const char *path)
{
    out = fopen(path, "w");
    if (out == NULL) {
        host_fatal("gpu: can't write %s", path);
    }
    return &rec_api;
}

void gpu_rec_end(void)
{
    if (out != NULL) {
        run_out();
        fclose(out);
        out = NULL;
    }
}
