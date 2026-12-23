/* gpu_draw.c  The frame list (gpu_draw.h): primitives with the GS's meaning made into a back end's draws.

   A primitive becomes triangles in the target's pixels, half a pixel on, so that the GPU's pixel centres fall where
   the GS samples (at the pixels' corners); its state becomes a pipeline's key (the blend, the Z test, the channels
   written) and the shader's constants (the texture, its wrapping and filter, the alpha test, fog). Consecutive
   primitives that share it all are one draw. */
#include <stdlib.h>
#include <string.h>

#include "gpu_draw.h"
#include "host.h"
#include "../sys/prof.h"

const GpuApi *gpu_api;
int gpu_scale = 1;

/* ---- a back end that draws nothing ---- */

static GpuImage *null_new(int w, int h, int kind)
{
    static char none;

    (void)w;
    (void)h;
    (void)kind;
    return (GpuImage *)&none;
}

static void null_free(GpuImage *im)
{
    (void)im;
}

static void null_upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    (void)im;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)pixels;
    (void)stride;
}

static void null_download(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    (void)im;
    (void)x;
    (void)y;
    memset(rgba, 0, (size_t)w * h * 4);
}

static void null_palettes(const uint32_t (*p)[256], int n)
{
    (void)p;
    (void)n;
}

static void null_pass(const GpuPass *p)
{
    (void)p;
}

static void null_flush(void)
{
}

const GpuApi gpu_null_api = { null_new, null_free, null_upload, null_download, null_palettes, null_pass,
                               null_flush };
unsigned gpu_odd[GPU_ODD_N];
unsigned gpu_stat_prims, gpu_stat_draws, gpu_stat_passes;

static const char *const odd_names[GPU_ODD_N] = {
    "blend forms drawn nearly", "FIX over 128", "COLCLAMP 0", "PABE", "DATE", "dithering",
    "partial FBMSK bytes that change between draws",
    "lines and points", "frames in formats with no target", "rows past the targets", "Z pages from memory",
    "Z pages to memory", "textured primitives with no texture kept", "targets given up",
};

static GpuVertex *verts;
static int nverts, verts_max;
/* the corners of the pass's triangles that aren't sprites', each a vertex: 16 bits, so a draw begun past
   VERTS_SHARED vertices (a strip's room below 65536) is a list, without */
#define VERTS_SHARED 32768
static uint16_t *corners;
static int ncorners, corners_max;
static GpuDraw *draws;
static int ndraws, draws_max;
/* draws begun, and passes ended: while it's unchanged, the last draw is the one it was */
static uint32_t draws_begun;
static int z_clear_at = -1; /* the pass's last Z clear, while nothing has tested Z since */
/* the pass's draws that wrote Z since anything tested it or sampled the Z buffer (z_writes_n past Z_WRITES_MAX: too
   many to follow, none given up) */
#define Z_WRITES_MAX 64
#define STRIP_MAX 1024 /* a strip's vertices, its triangles' boxes and vertices each made once (more: as ever) */
static int z_writes[Z_WRITES_MAX], z_writes_n;
static unsigned stat_clears, stat_z_dead, stat_z_unwritten, stat_unlit, stat_strip_joined, stat_strip_each, stat_meshes;
static GpuTarget *pass_colour, *pass_depth;

/* images given up while the pass being made may still use them (after a state's load, many at once): freed once
   it's drawn */
#define GONE_MAX 256
static GpuImage *gone[GONE_MAX];
static int ngone;

void gpu_draw_image_gone(GpuImage *im)
{
    if (im == NULL) {
        return;
    }
    if (ndraws == 0) {
        prof_in(PROF_IMAGES);
        gpu_api->image_free(im);
        prof_out(PROF_IMAGES);
        return;
    }
    if (ngone == GONE_MAX) {
        gpu_draw_end_pass();
        prof_in(PROF_IMAGES);
        gpu_api->image_free(im);
        prof_out(PROF_IMAGES);
        return;
    }
    gone[ngone++] = im;
}

/* pass p's draws with corners made triangle lists, for a back end that takes no others (a draw given up keeps what
   it was, for the record) */
static void expand(GpuPass *p)
{
    static GpuVertex *v;
    static GpuDraw *d;
    static int v_max, d_max;
    int i, k, n = 0;

    for (k = 0; k < p->nd; k++) {
        n += p->d[k].nx + p->d[k].count + p->d[k].z_dropped + p->d[k].unlit;
    }
    if (n > v_max || p->nd > d_max) {
        v_max = n * 2;
        d_max = p->nd * 2;
        v = realloc(v, sizeof *v * (size_t)v_max);
        d = realloc(d, sizeof *d * (size_t)d_max);
        if (v == NULL || d == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    for (k = n = 0; k < p->nd; k++) {
        const GpuDraw *o = &p->d[k];
        int kept = o->z_dropped ? o->z_dropped - 1 : o->unlit ? o->unlit - 1 : o->count;

        d[k] = *o;
        d[k].first = n;
        d[k].nx = d[k].x0 = 0;
        if (o->nx == 0) {
            memcpy(&v[n], &p->v[o->first], sizeof *v * (size_t)kept);
            n += kept;
            continue;
        }
        for (i = 0; i < o->nx; i++) {
            v[n + i] = p->v[p->x[o->x0 + i]];
        }
        n += o->nx;
        d[k].count = o->unlit ? 0 : o->nx;
        d[k].unlit = o->unlit ? o->nx + 1 : 0;
    }
    p->v = v;
    p->nv = n;
    p->d = d;
    p->x = NULL;
    p->nx = 0;
}

void gpu_draw_end_pass(void)
{
    GpuPass p;
    int i;

    if (ndraws > 0) {
        p.colour = pass_colour->im;
        p.depth = pass_depth != NULL ? pass_depth->im : NULL;
        p.w = pass_colour->w * gpu_scale;
        p.h = GPU_TARGET_H * gpu_scale;
        p.v = verts;
        p.nv = nverts;
        p.x = corners;
        p.nx = ncorners;
        p.d = draws;
        p.nd = ndraws;
        if (ncorners > 0 && !gpu_api->corners) {
            expand(&p);
        }
        prof_in(PROF_PASS);
        gpu_api->pass(&p);
        prof_out(PROF_PASS);
        gpu_stat_passes++;
        gpu_stat_draws += (unsigned)ndraws;
    }
    nverts = 0;
    ncorners = 0;
    ndraws = 0;
    draws_begun++;
    z_clear_at = -1;
    z_writes_n = 0;
    pass_colour = NULL;
    pass_depth = NULL;
    prof_in(PROF_IMAGES);
    for (i = 0; i < ngone; i++) {
        gpu_api->image_free(gone[i]);
    }
    prof_out(PROF_IMAGES);
    ngone = 0;
}

void gpu_draw_pass(GpuTarget *colour, GpuTarget *depth)
{
    if (pass_colour != NULL && (colour != pass_colour || (depth != NULL && depth != pass_depth))) {
        gpu_draw_end_pass();
    }
    pass_colour = colour;
    if (depth != NULL) {
        pass_depth = depth;
    }
}

int gpu_draw_in_pass(const GpuTarget *t)
{
    return t == pass_colour || t == pass_depth;
}

/* the cells (16 by 16 texels) of the image last asked about that the pass's draws sample, as far as they've been
   looked at: draws before draw, and that draw's first done corners (or vertices, without) */
#define CELLS 16
static struct {
    const GpuImage *im;
    uint32_t pass;             /* gpu_stat_passes then */
    int draw, done;
    int all;                   /* one that wraps, or reaches past the cells: any of them */
    uint32_t rows[CELLS];      /* a bit a cell */
} sampled;

static void sampled_look(const GpuDraw *d, int from, int to)
{
    int fst = (d->c.tex[0] & GPU_FST) != 0, i, k, y;
    float ss = fst ? 1.0f : (float)(1 << d->c.tex[1]), st = fst ? 1.0f : (float)(1 << d->c.tex[2]);

    for (i = from; i + 3 <= to && !sampled.all; i += 3) {
        float s0 = 1e30f, s1 = -1e30f, t0 = 1e30f, t1 = -1e30f;
        int x0, x1, y0, y1;

        for (k = 0; k < 3; k++) {
            const GpuVertex *u = &verts[d->nx > 0 ? corners[d->x0 + i + k] : d->first + i + k];
            float q = fst || u->q == 1.0f ? 1.0f : u->q > 1e-20f ? 1.0f / u->q : 1e20f;
            float s = u->s * q * ss, t = u->t * q * st;

            s0 = s < s0 ? s : s0;
            s1 = s > s1 ? s : s1;
            t0 = t < t0 ? t : t0;
            t1 = t > t1 ? t : t1;
        }
        /* (half a texel in from each side: what a filter or a nudged corner takes from the cell beside is no part of
           the picture drawn) */
        if (!(s0 >= -1.0f && t0 >= -1.0f && s1 <= CELLS * 16 + 1.0f && t1 <= CELLS * 16 + 1.0f)) {
            sampled.all = 1;
            return;
        }
        x0 = (int)(s0 + 0.5f) >> 4;
        y0 = (int)(t0 + 0.5f) >> 4;
        x1 = (int)(s1 - 0.5f) >> 4;
        y1 = (int)(t1 - 0.5f) >> 4;
        x1 = x1 < x0 ? x0 : x1 > CELLS - 1 ? CELLS - 1 : x1;
        y1 = y1 < y0 ? y0 : y1 > CELLS - 1 ? CELLS - 1 : y1;
        for (y = y0; y <= y1; y++) {
            sampled.rows[y] |= (2u << x1) - (1u << x0);
        }
    }
}

int gpu_draw_samples(const GpuImage *im, int x0, int y0, int x1, int y1)
{
    int y;

    if (sampled.im != im || sampled.pass != gpu_stat_passes) {
        memset(&sampled, 0, sizeof sampled);
        sampled.im = im;
        sampled.pass = gpu_stat_passes;
    }
    for (; sampled.draw < ndraws; sampled.draw++, sampled.done = 0) {
        const GpuDraw *d = &draws[sampled.draw];
        int n = d->nx > 0 ? d->nx : d->count;

        if (d->texture == im) {
            sampled_look(d, sampled.done, n);
        }
        if (sampled.draw == ndraws - 1) { /* (it may grow) */
            sampled.done = n;
            break;
        }
    }
    if (sampled.all || x1 > CELLS * 16 || y1 > CELLS * 16) {
        return 1;
    }
    for (y = y0 >> 4; y <= (y1 - 1) >> 4; y++) {
        if (sampled.rows[y] & ((2u << ((x1 - 1) >> 4)) - (1u << (x0 >> 4)))) {
            return 1;
        }
    }
    return 0;
}

uint32_t gpu_draw_partial(uint32_t m)
{
    uint32_t out = 0;
    int i;

    for (i = 0; i < 32; i += 8) {
        if (((m >> i) & 255) != 255) {
            out |= m & (255u << i);
        }
    }
    return out;
}

static int is32(uint32_t psm)
{
    return psm == GS_PSMCT32 || psm == GS_PSMCT24 || psm == GS_PSMZ32 || psm == GS_PSMZ24;
}

static GpuVertex *more_verts(int n)
{
    if (nverts + n > verts_max) {
        verts_max = (nverts + n) * 2;
        verts = realloc(verts, sizeof *verts * (size_t)verts_max);
        if (verts == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    nverts += n;
    return verts + nverts - n;
}

static uint16_t *more_corners(int n)
{
    if (ncorners + n > corners_max) {
        corners_max = (ncorners + n) * 2;
        corners = realloc(corners, sizeof *corners * (size_t)corners_max);
        if (corners == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    ncorners += n;
    return corners + ncorners - n;
}

/* room for a triangle's three vertices, and its corners, those, for a draw with corners */
static GpuVertex *more_triangle(int shared)
{
    if (shared) {
        uint16_t *x = more_corners(3);

        x[0] = (uint16_t)nverts;
        x[1] = (uint16_t)(nverts + 1);
        x[2] = (uint16_t)(nverts + 2);
    }
    return more_verts(3);
}

/* the last draw's vertices and corners up to the lists' ends */
static void draw_grown(void)
{
    GpuDraw *d = &draws[ndraws - 1];

    d->count = nverts - d->first;
    if (d->nx > 0) {
        d->nx = ncorners - d->x0;
    }
}

/* a mesh's vertices and corners written past the lists' ends, being drawn (0: none) */
static int mesh_nv, mesh_nx;

/* the last primitive's draw, kept for the next while nothing it's made from changes: its setup (as its caller says,
   gpu_draw_setup_changed), texture, pass and target's kept bits. A primitive after it with the same then only adds
   its vertices to that draw, and its odd cases as the first's (FBMSK's as the second's, with the kept bits it left) */
static struct {
    int on;   /* the caller says when its setup changes */
    int valid;
    const GSSetup *s;
    GpuImage *texture;
    const GpuTarget *colour;
    int sprite, mesh;
    uint32_t begun;
    uint32_t kept;
    float zscale;
    unsigned odd[GPU_ODD_N];
} same;

/* whether primitive (type, s, texture) joins the last's draw, as it is */
static int same_joins(int type, const GSSetup *s, const GpuImage *texture)
{
    return same.valid && s == same.s && texture == same.texture && pass_colour == same.colour &&
           (type == GS_SPRITE) == same.sprite && (mesh_nv > 0) == same.mesh && draws_begun == same.begun && pass_colour->kept == same.kept &&
           draws[ndraws - 1].first + draws[ndraws - 1].count == nverts &&
           (type == GS_SPRITE || (draws[ndraws - 1].nx > 0) == (nverts < VERTS_SHARED));
}

void gpu_draw_setup_changed(void)
{
    same.on = 1;
    same.valid = 0;
}

static void add_draw(const GpuDraw *d)
{
    GpuDraw *last = ndraws > 0 ? &draws[ndraws - 1] : NULL;

    if (last != NULL && d->kind == GPU_DRAW_TRIANGLES && last->first + last->count == d->first &&
        (last->nx > 0) == (d->nx > 0) && (d->nx == 0 || last->x0 + last->nx == d->x0) &&
        last->kind == d->kind && last->flags == d->flags &&
        last->key == d->key &&
        last->blend_const == d->blend_const && last->sx0 == d->sx0 && last->sy0 == d->sy0 && last->sx1 == d->sx1 &&
        last->sy1 == d->sy1 && last->texture == d->texture && memcmp(&last->c, &d->c, sizeof d->c) == 0) {
        last->count += d->count;
        last->nx += d->nx;
        return;
    }
    if (ndraws == draws_max) {
        draws_max = draws_max ? draws_max * 2 : 256;
        draws = realloc(draws, sizeof *draws * (size_t)draws_max);
        if (draws == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    draws[ndraws++] = *d;
    draws_begun++;
}

/* the blend (A - B) * C + D as the GPU's factors */
static uint32_t blend_key(const GSSetup *s)
{
    int a = s->ba, b = s->bb, c = s->bc, d = s->bd;
    int fc = c == 0 ? GPU_F_SRC_A : c == 1 ? GPU_F_DST_A : GPU_F_CONST;
    int ic = fc + 1;
    enum { CS, CD, ZERO };

    if (a == 3 || b == 3 || c == 3 || d == 3) { /* reserved */
        gpu_odd[GPU_ODD_BLEND]++;
        return GPU_KEY(GPU_F_ONE, GPU_F_ZERO, GPU_OP_ADD);
    }
    if (a == b) {
        return GPU_KEY(d == CS ? GPU_F_ONE : GPU_F_ZERO, d == CD ? GPU_F_ONE : GPU_F_ZERO, GPU_OP_ADD);
    }
    if (a == CS && b == CD) {
        if (d == CD) {
            return GPU_KEY(fc, ic, GPU_OP_ADD);
        }
        if (d == ZERO) {
            return GPU_KEY(fc, fc, GPU_OP_SUB);
        }
        gpu_odd[GPU_ODD_BLEND]++;
        return GPU_KEY(GPU_F_ONE, fc, GPU_OP_SUB);
    }
    if (a == CD && b == CS) {
        if (d == CS) {
            return GPU_KEY(ic, fc, GPU_OP_ADD);
        }
        if (d == ZERO) {
            return GPU_KEY(fc, fc, GPU_OP_REV_SUB);
        }
        gpu_odd[GPU_ODD_BLEND]++;
        return GPU_KEY(fc, GPU_F_ONE, GPU_OP_REV_SUB);
    }
    if (a == CS) { /* B = 0 */
        if (d == CS) {
            gpu_odd[GPU_ODD_BLEND]++;
        }
        return GPU_KEY(d == CS ? GPU_F_ONE : fc, d == CD ? GPU_F_ONE : GPU_F_ZERO, GPU_OP_ADD);
    }
    if (a == CD) { /* B = 0 */
        if (d == CD) {
            gpu_odd[GPU_ODD_BLEND]++;
        }
        return GPU_KEY(d == CS ? GPU_F_ONE : GPU_F_ZERO, d == CD ? GPU_F_ONE : fc, GPU_OP_ADD);
    }
    if (b == CS) { /* A = 0 */
        if (d == CD) {
            return GPU_KEY(fc, GPU_F_ONE, GPU_OP_REV_SUB);
        }
        return GPU_KEY(d == CS ? ic : GPU_F_ZERO, GPU_F_ZERO, GPU_OP_ADD);
    }
    /* A = 0, B = Cd */
    if (d == CS) {
        return GPU_KEY(GPU_F_ONE, fc, GPU_OP_SUB);
    }
    return GPU_KEY(GPU_F_ZERO, d == CD ? ic : GPU_F_ZERO, GPU_OP_ADD);
}

/* the shader's constants for primitive s, textured (or not) */
static void consts(const GSSetup *s, int textured, GpuConsts *c)
{
    memset(c, 0, sizeof *c);
    if (s->tme && textured) {
        c->tex[0] = GPU_TME | (s->fst ? GPU_FST : 0) | (s->tex8 != NULL ? GPU_INDEXED : 0) | (s->tcc ? GPU_TCC : 0) |
                    s->tfx * GPU_TFX | (s->lin_fixed < 0 ? 2 : s->lin_fixed) * GPU_FILTER;
        c->tex[1] = (int32_t)s->tw;
        c->tex[2] = (int32_t)s->th;
        c->tex[3] = s->tex_w;
        c->wrap[0] = s->wms;
        c->wrap[1] = s->wmt;
        c->wrap[2] = s->minu | s->maxu << 16;
        c->wrap[3] = s->minv | s->maxv << 16;
        c->test[3] = s->palette < 0 ? 0 : s->palette;
        c->fog[3] = s->mmag | (s->mmin == 1 || s->mmin == 4 || s->mmin == 5) << 1 | s->lcm << 2;
        c->lod[0] = (float)(1 << s->l);
        c->lod[1] = (float)s->k / 16.0f;
    }
    c->tex[0] |= (s->fge ? GPU_FGE : 0) | (s->fba ? GPU_FBA : 0) | (s->ate ? GPU_ATE : 0);
    c->test[0] = s->atst;
    c->test[1] = s->aref;
    c->fog[0] = s->fog_r;
    c->fog[1] = s->fog_g;
    c->fog[2] = s->fog_b;
}

/* n vertices v as the GPU's, each with its own colour; an untextured primitive's S, T and Q 0, 0 and 1, not what
   the GS's registers had left (the strips' kernels make no others) */
static void vertices(const GSSetup *s, const GSVertex *v, int n, float zscale, GpuVertex *o)
{
    int ofx = s->ofx, ofy = s->ofy, scale = gpu_scale, fst = s->fst, tme = s->tme, i;
    uint32_t zmax = s->zmax;

    for (i = 0; i < n; i++, v++, o++) {
        uint32_t z = v->z > zmax ? zmax : v->z;

        o->x = (float)(((int)v->x - ofx) * scale) / 16.0f + 0.5f;
        o->y = (float)(((int)v->y - ofy) * scale) / 16.0f + 0.5f;
        o->z = (float)z * zscale; /* (zscale a power of two: rounded once, as in double) */
        if (!tme) {
            o->s = 0.0f;
            o->t = 0.0f;
            o->q = 1.0f;
        } else if (fst) {
            o->s = (float)v->u / 16.0f;
            o->t = (float)v->v / 16.0f;
            o->q = 1.0f;
        } else {
            o->s = v->s;
            o->t = v->t;
            o->q = v->q;
        }
        o->rgba = (uint32_t)v->r | (uint32_t)v->g << 8 | (uint32_t)v->b << 16 | (uint32_t)v->a << 24;
        o->fog = v->f;
    }
}

/* the rectangle n vertices v may draw: their box inside the scissor, the frame and the target's rows, as
   gpu_draw_box gives it (a sprite's is the pixels it covers, as the GS's top-left rule has them). Returns the rows
   it reached before the target's cut them */
static int rect(const GSSetup *s, const GSVertex *v, int n, int box[4])
{
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = -(1 << 30), i, rows;

    for (i = 0; i < n; i++) {
        int x = (int)v[i].x - s->ofx, y = (int)v[i].y - s->ofy;

        x0 = x < x0 ? x : x0;
        y0 = y < y0 ? y : y0;
        x1 = x > x1 ? x : x1;
        y1 = y > y1 ? y : y1;
    }
    x0 = (x0 + 15) >> 4;
    y0 = (y0 + 15) >> 4;
    x1 = (x1 + 15) >> 4; /* (exclusive) */
    y1 = (y1 + 15) >> 4;
    x0 = x0 < s->scax0 ? s->scax0 : x0;
    y0 = y0 < s->scay0 ? s->scay0 : y0;
    x1 = x1 > s->scax1 + 1 ? s->scax1 + 1 : x1;
    y1 = y1 > s->scay1 + 1 ? s->scay1 + 1 : y1;
    x1 = x1 > (int)s->fbw * 64 ? (int)s->fbw * 64 : x1;
    rows = y1;
    y1 = y1 > GPU_TARGET_H ? GPU_TARGET_H : y1;
    box[0] = x0;
    box[1] = y0;
    box[2] = x1;
    box[3] = y1;
    return rows;
}

int gpu_draw_box(int type, const GSSetup *s, const GSVertex *v, int no_texture, int box[4])
{
    int n = type == GS_SPRITE ? 2 : 3;

    gpu_stat_prims++;
    if (type != GS_SPRITE && type != GS_TRI && type != GS_TRISTRIP && type != GS_TRIFAN) {
        gpu_odd[GPU_ODD_PRIM]++;
        return 0;
    }
    if (s->zte && s->ztst == 0) {
        return 0; /* NEVER */
    }
    if (s->fpsm != GS_PSMCT32 && s->fpsm != GS_PSMCT24 && s->fpsm != GS_PSMCT16 && s->fpsm != GS_PSMCT16S) {
        gpu_odd[GPU_ODD_FORMAT]++;
        return 0;
    }
    if (no_texture) {
        gpu_odd[GPU_ODD_TEXTURE]++;
        return 0;
    }
    gpu_odd[GPU_ODD_COLCLAMP] += s->abe && !s->colclamp;
    gpu_odd[GPU_ODD_PABE] += s->abe && s->pabe;
    gpu_odd[GPU_ODD_DATE] += s->date;
    gpu_odd[GPU_ODD_DITHER] += s->dthe;
    if (rect(s, v, n, box) > GPU_TARGET_H) {
        gpu_odd[GPU_ODD_ROWS]++;
    }
    return box[0] < box[2] && box[1] < box[3];
}

int gpu_draw_strip_boxes(const GSSetup *s, const GSVertex *v, int n, const unsigned char *kick, int no_texture,
                         unsigned char *drawn)
{
    static int px[STRIP_MAX], py[STRIP_MAX];
    int box[4], i, k = 0, any = 0, sx1, sy1;

    for (i = 2; i < n; i++) {
        k += kick[i] != 0;
        drawn[i] = 0;
    }
    gpu_stat_prims += (unsigned)k;
    if (k == 0 || (s->zte && s->ztst == 0)) {
        return 0;
    }
    if (s->fpsm != GS_PSMCT32 && s->fpsm != GS_PSMCT24 && s->fpsm != GS_PSMCT16 && s->fpsm != GS_PSMCT16S) {
        gpu_odd[GPU_ODD_FORMAT] += (unsigned)k;
        return 0;
    }
    if (no_texture) {
        gpu_odd[GPU_ODD_TEXTURE] += (unsigned)k;
        return 0;
    }
    gpu_odd[GPU_ODD_COLCLAMP] += (unsigned)k * (s->abe && !s->colclamp);
    gpu_odd[GPU_ODD_PABE] += (unsigned)k * (s->abe && s->pabe);
    gpu_odd[GPU_ODD_DATE] += (unsigned)k * (s->date != 0);
    gpu_odd[GPU_ODD_DITHER] += (unsigned)k * (s->dthe != 0);
    if (n > STRIP_MAX) {
        for (i = 2; i < n; i++) {
            if (kick[i]) {
                gpu_odd[GPU_ODD_ROWS] += rect(s, &v[i - 2], 3, box) > GPU_TARGET_H;
                drawn[i] = (unsigned char)(box[0] < box[2] && box[1] < box[3]);
                any |= drawn[i];
            }
        }
        return any;
    }
    /* (rect()'s for each triangle: a box's edges are its vertices' pixels' least and most, each vertex's made
       once) */
    for (i = 0; i < n; i++) {
        px[i] = ((int)v[i].x - s->ofx + 15) >> 4;
        py[i] = ((int)v[i].y - s->ofy + 15) >> 4;
    }
    sx1 = s->scax1 + 1 < (int)s->fbw * 64 ? s->scax1 + 1 : (int)s->fbw * 64;
    sy1 = s->scay1 + 1;
    for (i = 2; i < n; i++) {
        if (kick[i]) {
            int x0 = px[i - 2], x1 = px[i - 2], y0 = py[i - 2], y1 = py[i - 2], j;

            for (j = i - 1; j <= i; j++) {
                x0 = px[j] < x0 ? px[j] : x0;
                x1 = px[j] > x1 ? px[j] : x1;
                y0 = py[j] < y0 ? py[j] : y0;
                y1 = py[j] > y1 ? py[j] : y1;
            }
            x0 = x0 < s->scax0 ? s->scax0 : x0;
            y0 = y0 < s->scay0 ? s->scay0 : y0;
            x1 = x1 > sx1 ? sx1 : x1;
            y1 = y1 > sy1 ? sy1 : y1;
            gpu_odd[GPU_ODD_ROWS] += y1 > GPU_TARGET_H;
            y1 = y1 > GPU_TARGET_H ? GPU_TARGET_H : y1;
            drawn[i] = (unsigned char)(x0 < x1 && y0 < y1);
            any |= drawn[i];
        }
    }
    return any;
}

/* whether alpha a passes the alpha test atst against ref */
static int alpha_passes(int atst, int a, int ref)
{
    switch (atst) {
    case 0:
        return 0;
    case 2:
        return a < ref;
    case 3:
        return a <= ref;
    case 4:
        return a == ref;
    case 5:
        return a >= ref;
    case 6:
        return a > ref;
    case 7:
        return a != ref;
    default:
        return 1;
    }
}

/* draw d of sprite (s, v), untextured and so of one colour, made a clear op of the pixels it covers when it is
   one: each written with its colour (all four channels) or its Z or both, with nothing tested, blended or fogged
   (its alpha against the alpha test is the same for all its pixels: the draw of those passing, or failing, is all
   or none of them), and it covers its scissor (the game's all do), the clear's box. Its triangles stay, for a back
   end that draws them. (FBMSK's part-bytes, the red LSB the game masks, aren't the GPU's: the triangles write them
   too) */
static void clear_op(GpuDraw *d, const GSSetup *s, const GSVertex *v, const GpuVertex *o)
{
    int m = (int)GPU_KEY_MASK(d->key), box[4], pass = alpha_passes(s->atst, (int)(o->rgba >> 24), s->aref);

    if ((d->key & GPU_KEY_BLEND) || GPU_KEY_ZTST(d->key) != 1 || s->fge || s->date || s->fba ||
        (s->dthe && s->fpsm != GS_PSMCT32 && s->fpsm != GS_PSMCT24) || (m != 0 && m != 15) ||
        !(d->c.test[2] == GPU_PASS_ALL || (d->c.test[2] == GPU_PASS_PASSING && pass) ||
          (d->c.test[2] == GPU_PASS_FAILING && !pass))) {
        return;
    }
    d->clear = (m == 15 ? GPU_CLEAR_COLOUR : 0) | (d->key & GPU_KEY_ZWRITE ? GPU_CLEAR_Z : 0);
    if (d->clear == 0) {
        return;
    }
    rect(s, v, 2, box);
    if (box[0] * gpu_scale != d->sx0 || box[1] * gpu_scale != d->sy0 || box[2] * gpu_scale != d->sx1 ||
        box[3] * gpu_scale != d->sy1) {
        d->clear = 0;
        return;
    }
    d->kind = GPU_DRAW_CLEAR;
    d->clear_rgba = o->rgba;
    d->clear_z = o->z;
}

/* whether draw d (vertices o) is of an alpha test's passing pixels, or its failing ones, and has none: untextured,
   one alpha for all its vertices, which passes (or fails) for all (the game's Z clear: a sprite of alpha 0, passing
   when not 0, its failing pixels writing Z) */
static int unlit(const GpuDraw *d, const GSSetup *s, const GpuVertex *o)
{
    uint32_t a = o->rgba >> 24;
    int i;

    if ((d->c.tex[0] & GPU_TME) || d->c.test[2] == GPU_PASS_ALL || d->count == 0) {
        return 0;
    }
    for (i = 1; i < d->count; i++) {
        if (o[i].rgba >> 24 != a) {
            return 0;
        }
    }
    return alpha_passes(s->atst, (int)a, s->aref) != (d->c.test[2] == GPU_PASS_PASSING);
}

/* draw d added, by way of clear_op for a sprite's; a Z clear that one covering it follows before anything tests Z
   loses its Z (the game clears Z twice, with only Z writes between; a clear on the MiSTer's core is a fill), and so
   do the draws that wrote Z in between (the fight's stage, about a million pixels a frame of Z nothing reads) */
static void add_prim_draw(const GpuDraw *prim, int sprite, const GSSetup *s, const GSVertex *v,
                          const GpuVertex *o)
{
    GpuDraw draw = *prim, *d = &draw;

    if (sprite && d->texture == NULL) {
        clear_op(d, s, v, o);
        stat_clears += d->kind == GPU_DRAW_CLEAR;
    }
    if (d->kind == GPU_DRAW_TRIANGLES && unlit(d, s, o)) {
        d->unlit = d->count + 1;
        d->kind = GPU_DRAW_CLEAR;
        d->clear = 0;
        d->count = 0;
        stat_unlit++;
    }
    if (d->kind == GPU_DRAW_CLEAR && (d->clear & GPU_CLEAR_Z) && z_clear_at >= 0) {
        GpuDraw *z = &draws[z_clear_at];

        if (d->sx0 <= z->sx0 && d->sy0 <= z->sy0 && d->sx1 >= z->sx1 && d->sy1 >= z->sy1) {
            z->z_dropped = z->count + 1;
            z->clear &= ~GPU_CLEAR_Z;
            z->key &= ~GPU_KEY_ZWRITE;
            if (z->clear == 0) {
                z->count = 0;
            }
            stat_z_dead++;
        }
    }
    if (d->kind == GPU_DRAW_CLEAR && (d->clear & GPU_CLEAR_Z) && z_writes_n <= Z_WRITES_MAX) {
        int i;

        for (i = 0; i < z_writes_n; i++) {
            GpuDraw *z = &draws[z_writes[i]];

            if (d->sx0 <= z->sx0 && d->sy0 <= z->sy0 && d->sx1 >= z->sx1 && d->sy1 >= z->sy1 &&
                (z->key & GPU_KEY_ZWRITE)) {
                z->key &= ~GPU_KEY_ZWRITE;
                z->z_unwritten = 1;
                stat_z_unwritten++;
            }
        }
        z_writes_n = 0;
    }
    if (GPU_KEY_ZTST(d->key) >= 2 || (d->texture != NULL && pass_depth != NULL && d->texture == pass_depth->im)) {
        z_clear_at = -1;
        z_writes_n = 0;
    }
    add_draw(d);
    if (d->kind == GPU_DRAW_CLEAR && (d->clear & GPU_CLEAR_Z)) {
        z_clear_at = ndraws - 1;
    } else if (d->kind != GPU_DRAW_CLEAR && (d->key & GPU_KEY_ZWRITE) &&
               (z_writes_n == 0 || z_writes_n > Z_WRITES_MAX || z_writes[z_writes_n - 1] != ndraws - 1)) {
        if (z_writes_n < Z_WRITES_MAX) {
            z_writes[z_writes_n] = ndraws - 1;
        }
        z_writes_n += z_writes_n <= Z_WRITES_MAX;
    }
}

/* given vertices o of an untextured primitive's: their S, T and Q as vertices() makes them */
static void untextured(const GSSetup *s, GpuVertex *o, int n)
{
    int i;

    for (i = 0; i < n && !s->tme; i++) {
        o[i].s = 0.0f;
        o[i].t = 0.0f;
        o[i].q = 1.0f;
    }
}

/* a primitive's vertices added to the list (a sprite's two corners as two triangles, flat from its last vertex; a
   triangle's given as the GPU's, if they are): where they start, and their count */
static GpuVertex *prim_verts(int type, const GSSetup *s, const GSVertex *v, const GpuVertex *given, float zscale,
                             int *count)
{
    GpuVertex *o;

    if (mesh_nv > 0) { /* (gpu_draw_mesh's, in their places already) */
        more_corners(mesh_nx);
        *count = mesh_nv;
        return more_verts(mesh_nv);
    }
    if (type == GS_SPRITE) {
        /* (vertices()'s values for its corners: each coordinate made once, the rest from the last vertex) */
        const GSVertex *f = &v[1];
        uint32_t z = f->z > s->zmax ? s->zmax : f->z;
        float x0 = (float)(((int)v[0].x - s->ofx) * gpu_scale) / 16.0f + 0.5f;
        float x1 = (float)(((int)v[1].x - s->ofx) * gpu_scale) / 16.0f + 0.5f;
        float y0 = (float)(((int)v[0].y - s->ofy) * gpu_scale) / 16.0f + 0.5f;
        float y1 = (float)(((int)v[1].y - s->ofy) * gpu_scale) / 16.0f + 0.5f;
        float s0, s1, t0, t1, q;

        if (!s->tme) {
            s0 = s1 = t0 = t1 = 0.0f;
            q = 1.0f;
        } else if (s->fst) {
            s0 = (float)v[0].u / 16.0f;
            s1 = (float)v[1].u / 16.0f;
            t0 = (float)v[0].v / 16.0f;
            t1 = (float)v[1].v / 16.0f;
            q = 1.0f;
        } else {
            s0 = v[0].s;
            s1 = v[1].s;
            t0 = v[0].t;
            t1 = v[1].t;
            q = f->q;
        }
        o = more_verts(6);
        o[0].z = (float)z * zscale;
        o[0].q = q;
        o[0].rgba = (uint32_t)f->r | (uint32_t)f->g << 8 | (uint32_t)f->b << 16 | (uint32_t)f->a << 24;
        o[0].fog = f->f;
        o[1] = o[0];
        o[2] = o[0];
        o[5] = o[0];
        o[0].x = x0;
        o[0].y = y0;
        o[0].s = s0;
        o[0].t = t0;
        o[1].x = x1;
        o[1].y = y0;
        o[1].s = s1;
        o[1].t = t0;
        o[2].x = x0;
        o[2].y = y1;
        o[2].s = s0;
        o[2].t = t1;
        o[3] = o[1];
        o[4] = o[2];
        o[5].x = x1;
        o[5].y = y1;
        o[5].s = s1;
        o[5].t = t1;
        *count = 6;
    } else {
        o = more_triangle(nverts < VERTS_SHARED);
        if (given != NULL) {
            memcpy(o, given, sizeof *o * 3);
            untextured(s, o, 3);
        } else {
            vertices(s, v, 3, zscale, o);
        }
        if (!s->iip) {
            o[0].rgba = o[1].rgba = o[2].rgba;
        }
        *count = 3;
    }
    return o;
}

/* gpu_draw_prim's primitive, or a triangle's vertices given as the GPU's (v NULL) */
static void draw_prim(int type, const GSSetup *s, const GSVertex *v, const GpuVertex *given, GpuImage *texture)
{
    GpuTarget *colour = pass_colour;
    GpuDraw d;
    GpuVertex *o;
    float zscale;
    int i, write_rgb, mask, n, added = 0;
    uint32_t key;
    unsigned odd[GPU_ODD_N];

    if (same_joins(type, s, texture)) {
        prim_verts(type, s, v, given, same.zscale, &n);
        draw_grown();
        for (i = 0; i < GPU_ODD_N; i++) {
            gpu_odd[i] += same.odd[i];
        }
        return;
    }
    same.valid = 0;
    if (same.on) {
        memcpy(odd, gpu_odd, sizeof odd);
    }
    /* the draw's state: the scissor's the GS's (the same for most primitives, so they share draws) */
    d.kind = GPU_DRAW_TRIANGLES;
    d.flags = type == GS_SPRITE ? GPU_DRAW_RECT : mesh_nv > 0 ? GPU_DRAW_MESH : 0;
    d.clear = 0;
    d.clear_rgba = 0;
    d.clear_z = 0.0f;
    d.z_dropped = 0;
    d.z_unwritten = 0;
    d.unlit = 0;
    d.texture = texture; /* (its other fields all set below: consts clears d.c) */
    d.blend_const = 0.0f;
    d.sx0 = s->scax0 * gpu_scale;
    d.sy0 = s->scay0 * gpu_scale;
    d.sx1 = (s->scax1 + 1 < colour->w ? s->scax1 + 1 : colour->w) * gpu_scale;
    d.sy1 = (s->scay1 + 1 < GPU_TARGET_H ? s->scay1 + 1 : GPU_TARGET_H) * gpu_scale;
    consts(s, texture != NULL, &d.c);
    key = 0;
    if (s->abe) {
        key = blend_key(s);
        if (s->bc == 2) {
            gpu_odd[GPU_ODD_FIX] += s->bfix > 128;
            d.blend_const = (float)(s->bfix > 128 ? 128 : s->bfix) / 128.0f;
        }
    }
    if ((s->zte && s->ztst >= 2) || !s->zmsk) {
        key |= (uint32_t)(s->zte ? s->ztst : 1) << 9 | (s->zmsk ? 0 : GPU_KEY_ZWRITE);
    } else {
        key |= 1u << 9;
    }
    mask = 15;
    for (i = 0; i < 4; i++) {
        uint32_t m = (s->fbmsk >> (i * 8)) & 255;

        if (m == 255) {
            mask &= ~(1 << i);
        }
    }
    if (colour->kept != 0xFFFFFFFFu && gpu_draw_partial(s->fbmsk) != gpu_draw_partial(colour->kept)) {
        gpu_odd[GPU_ODD_FBMSK]++;
    }
    colour->kept &= s->fbmsk;
    if (s->fpsm == GS_PSMCT24) {
        mask &= 7;
    }
    write_rgb = mask;
    /* the vertices: a sprite's two corners as two triangles, flat from its last vertex */
    zscale = is32(s->zpsm) ? (s->zpsm == GS_PSMZ24 ? 1.0f / 16777216.0f : (float)(1.0 / 4294967296.0))
                           : 1.0f / 65536.0f;
    d.first = nverts;
    d.x0 = ncorners;
    o = prim_verts(type, s, v, given, zscale, &d.count);
    d.nx = ncorners - d.x0;
    /* the alpha test: the passing pixels, then what the failing ones write */
    if (s->ate && s->atst != 1) {
        int zw = (key & GPU_KEY_ZWRITE) != 0;
        uint32_t fail = key;

        if (s->atst != 0) {
            d.key = key | (uint32_t)mask << 12;
            d.c.test[2] = GPU_PASS_PASSING;
            add_prim_draw(&d, type == GS_SPRITE, s, v, o);
            added++;
        }
        switch (s->afail) {
        case 0: /* KEEP */
            fail = 0;
            break;
        case 1: /* FB_ONLY */
            fail = (key & ~GPU_KEY_ZWRITE) | (uint32_t)mask << 12;
            break;
        case 2: /* ZB_ONLY */
            fail = zw ? key : 0;
            break;
        default: /* RGB_ONLY */
            fail = (key & ~GPU_KEY_ZWRITE) | (uint32_t)(mask & 7) << 12;
            break;
        }
        if (fail != 0 && (GPU_KEY_MASK(fail) != 0 || (fail & GPU_KEY_ZWRITE))) {
            d.key = fail;
            d.c.test[2] = GPU_PASS_FAILING;
            add_prim_draw(&d, type == GS_SPRITE, s, v, o);
            added++;
        }
    } else {
        d.key = key | (uint32_t)write_rgb << 12;
        d.c.test[2] = GPU_PASS_ALL;
        d.c.tex[0] &= ~GPU_ATE;
        add_prim_draw(&d, type == GS_SPRITE, s, v, o);
        added++;
    }
    /* (one draw only: a failing pixels' draw after the passing one keeps each from joining the last; an untextured
       sprite may be a clear, by its corners: each looked at) */
    if (same.on && added == 1 && !(type == GS_SPRITE && texture == NULL) &&
        draws[ndraws - 1].kind == GPU_DRAW_TRIANGLES) {
        same.valid = 1;
        same.s = s;
        same.texture = texture;
        same.colour = colour;
        same.sprite = type == GS_SPRITE;
        same.mesh = mesh_nv > 0;
        same.begun = draws_begun;
        same.kept = colour->kept;
        same.zscale = zscale;
        for (i = 0; i < GPU_ODD_N; i++) {
            same.odd[i] = gpu_odd[i] - odd[i];
        }
        same.odd[GPU_ODD_FBMSK] =
            colour->kept != 0xFFFFFFFFu && gpu_draw_partial(s->fbmsk) != gpu_draw_partial(colour->kept);
    }
}

void gpu_draw_prim(int type, const GSSetup *s, const GSVertex *v, GpuImage *texture)
{
    draw_prim(type, s, v, NULL, texture);
}

/* a strip's joined triangles, their odd cases each the same as odd's */
static void add_odd(const unsigned *odd, unsigned n)
{
    int k;

    for (k = 0; k < GPU_ODD_N; k++) {
        gpu_odd[k] += odd[k] * n;
    }
}

/* a GPU vertex's X (or Y) as the pixel gpu_draw_box rounds it to: its fixed-point coordinate less the offset made
   again (exactly: the vertex's is that times gpu_scale over 16, half a pixel on) */
static int pixel_of(float x)
{
    int fixed = (int)((x - 0.5f) * 16.0f);

    return ((gpu_scale == 1 ? fixed : fixed / gpu_scale) + 15) >> 4; /* (no divide the MiSTer's CPU makes by hand) */
}

/* whether n triangles of setup s draw anything, the cases drawn otherwise than the GS counted */
static int triangles_take(const GSSetup *s, int n, int no_texture)
{
    gpu_stat_prims += (unsigned)n;
    if (n == 0 || (s->zte && s->ztst == 0)) {
        return 0;
    }
    if (s->fpsm != GS_PSMCT32 && s->fpsm != GS_PSMCT24 && s->fpsm != GS_PSMCT16 && s->fpsm != GS_PSMCT16S) {
        gpu_odd[GPU_ODD_FORMAT] += (unsigned)n;
        return 0;
    }
    if (no_texture) {
        gpu_odd[GPU_ODD_TEXTURE] += (unsigned)n;
        return 0;
    }
    gpu_odd[GPU_ODD_COLCLAMP] += (unsigned)n * (s->abe && !s->colclamp);
    gpu_odd[GPU_ODD_PABE] += (unsigned)n * (s->abe && s->pabe);
    gpu_odd[GPU_ODD_DATE] += (unsigned)n * (s->date != 0);
    gpu_odd[GPU_ODD_DITHER] += (unsigned)n * (s->dthe != 0);
    return 1;
}

int gpu_draw_mesh_takes(const GSSetup *s, int n)
{
    return triangles_take(s, n, 0);
}

int gpu_draw_mesh_room(int nv, int nx, GpuVertex **v, uint16_t **x, int *base)
{
    if (nverts + nv > 65536) {
        return 0;
    }
    *base = nverts;
    *v = more_verts(nv);
    *x = more_corners(nx);
    nverts -= nv;
    ncorners -= nx;
    return 1;
}

void gpu_draw_mesh(const GSSetup *s, int nv, int nx, GpuImage *texture)
{
    mesh_nv = nv;
    mesh_nx = nx;
    draw_prim(GS_TRISTRIP, s, NULL, NULL, texture);
    mesh_nv = mesh_nx = 0;
    stat_meshes++;
}

int gpu_draw_triangle_boxes(const GSSetup *s, const GpuVertex *v, int nv, const uint16_t *x, int n, int no_texture,
                            unsigned char *drawn)
{
    static int (*at)[2];
    static int at_max;
    int i, j, any = 0, sx1, sy1;

    memset(drawn, 0, (size_t)n);
    if (!triangles_take(s, n, no_texture)) {
        return 0;
    }
    sx1 = s->scax1 + 1 < (int)s->fbw * 64 ? s->scax1 + 1 : (int)s->fbw * 64;
    sy1 = s->scay1 + 1;
    if (nv > at_max) {
        at_max = nv * 2;
        at = realloc(at, sizeof *at * (size_t)at_max);
        if (at == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    for (i = 0; i < nv; i++) {
        at[i][0] = pixel_of(v[i].x);
        at[i][1] = pixel_of(v[i].y);
    }
    for (i = 0; i < n; i++, x += 3) {
        int x0 = at[x[0]][0], x1 = x0, y0 = at[x[0]][1], y1 = y0;

        for (j = 1; j < 3; j++) {
            int px = at[x[j]][0], py = at[x[j]][1];

            x0 = px < x0 ? px : x0;
            x1 = px > x1 ? px : x1;
            y0 = py < y0 ? py : y0;
            y1 = py > y1 ? py : y1;
        }
        x0 = x0 < s->scax0 ? s->scax0 : x0;
        y0 = y0 < s->scay0 ? s->scay0 : y0;
        x1 = x1 > sx1 ? sx1 : x1;
        y1 = y1 > sy1 ? sy1 : y1;
        gpu_odd[GPU_ODD_ROWS] += y1 > GPU_TARGET_H;
        y1 = y1 > GPU_TARGET_H ? GPU_TARGET_H : y1;
        drawn[i] = (unsigned char)(x0 < x1 && y0 < y1);
        any |= drawn[i];
    }
    return any;
}

/* whether n GPU vertices' colours differ */
static int rgba_differ(const GpuVertex *v, int n)
{
    int i;

    for (i = 1; i < n; i++) {
        if (v[i].rgba != v[0].rgba) {
            return 1;
        }
    }
    return 0;
}

/* a triangle whose edges run along both axes, as a sprite's half does: a back end may move its corners alone, so it
   keeps them to itself */
static int square_corner(const GpuVertex *a, const GpuVertex *b, const GpuVertex *c)
{
    return (a->x == b->x || a->x == c->x || b->x == c->x) && (a->y == b->y || a->y == c->y || b->y == c->y);
}

void gpu_draw_triangles(const GSSetup *s, const GpuVertex *v, int nv, const uint16_t *x, int n,
                        const unsigned char *drawn, GpuImage *texture)
{
    static int *number; /* each vertex's in the pass (below the draw's first, or -1: not in the draw yet) */
    static int number_max;
    int i, k, first, flat = !s->iip && rgba_differ(v, nv), each = flat || (s->ate && s->atst != 1);
    unsigned odd[GPU_ODD_N], joined = 0;
    GpuVertex *o, t[3];

    for (first = 0; first < n && !drawn[first]; first++) {
    }
    if (first >= n) {
        return;
    }
    if (nv > number_max) {
        number_max = nv * 2;
        number = realloc(number, sizeof *number * (size_t)number_max);
        if (number == NULL) {
            host_fatal("gpu: out of memory");
        }
    }
    memset(number, -1, sizeof *number * (size_t)nv);
    memcpy(odd, gpu_odd, sizeof odd);
    for (i = first, x += 3 * first; i < n; i++, x += 3) {
        if (!drawn[i]) {
            continue;
        }
        /* the first as gpu_draw_prim takes it, the rest joining its draw; or, when flat colours differ or a triangle
           may be two draws, each as gpu_draw_prim takes it unless it joins the last's */
        if (i == first || (each && !same_joins(GS_TRISTRIP, s, texture))) {
            if (each) {
                add_odd(same.odd, joined);
                stat_strip_joined += joined;
                joined = 0;
            }
            for (k = 0; k < 3; k++) {
                t[k] = v[x[k]];
            }
            draw_prim(GS_TRISTRIP, s, NULL, t, texture);
            stat_strip_each++;
            if (!each) {
                for (k = 0; k < GPU_ODD_N; k++) {
                    odd[k] = gpu_odd[k] - odd[k];
                }
            }
            if (!flat && !square_corner(&t[0], &t[1], &t[2])) {
                for (k = 0; k < 3; k++) {
                    number[x[k]] = nverts - 3 + k;
                }
            }
            continue;
        }
        if (flat || draws[ndraws - 1].nx == 0 || square_corner(&v[x[0]], &v[x[1]], &v[x[2]])) {
            o = more_triangle(draws[ndraws - 1].nx > 0);
            for (k = 0; k < 3; k++) {
                o[k] = v[x[k]];
            }
            untextured(s, o, 3);
            if (!s->iip) {
                o[0].rgba = o[1].rgba = o[2].rgba;
            }
        } else {
            uint16_t *at = more_corners(3);

            for (k = 0; k < 3; k++) {
                if (number[x[k]] < draws[ndraws - 1].first) {
                    number[x[k]] = nverts;
                    o = more_verts(1);
                    *o = v[x[k]];
                    untextured(s, o, 1);
                }
                at[k] = (uint16_t)number[x[k]];
            }
        }
        draw_grown();
        joined++;
    }
    add_odd(each ? same.odd : odd, joined);
    stat_strip_joined += joined;
}

void gpu_draw_strip(const GSSetup *s, const GSVertex *v, int n, const unsigned char *drawn, GpuImage *texture)
{
    static GpuVertex made[STRIP_MAX];
    static uint16_t x[3 * STRIP_MAX];
    float zscale = is32(s->zpsm) ? (s->zpsm == GS_PSMZ24 ? 1.0f / 16777216.0f : (float)(1.0 / 4294967296.0))
                                 : 1.0f / 65536.0f;
    int i, k;

    if (n > STRIP_MAX) {
        for (i = 2; i < n; i++) {
            if (drawn[i]) {
                gpu_draw_prim(GS_TRISTRIP, s, &v[i - 2], texture);
            }
        }
        return;
    }
    for (i = 0; i + 2 < n; i++) {
        for (k = 0; k < 3; k++) {
            x[3 * i + k] = (uint16_t)(i + k);
        }
    }
    if (n > 2) {
        vertices(s, v, n, zscale, made);
        gpu_draw_triangles(s, made, n, x, n - 2, &drawn[2], texture);
    }
}

void gpu_draw_report(void)
{
    int i;

    for (i = 0; i < GPU_ODD_N; i++) {
        if (gpu_odd[i] != 0) {
            host_log("gpu: drawn otherwise than the GS: %s, %u", odd_names[i], gpu_odd[i]);
        }
    }
    host_log("gpu: %u sprites made clears; %u Z clears given up for another before any Z test", stat_clears,
             stat_z_dead);
    host_log("gpu: %u draws' Z writes given up for a Z clear before any Z test; %u alpha tests' draws with no pixel "
             "made empty clears", stat_z_unwritten, stat_unlit);
    host_log("gpu: strips' triangles: %u joined the last's draw with their vertices made once, %u drawn as any "
             "other; %u meshes", stat_strip_joined, stat_strip_each, stat_meshes);
}
