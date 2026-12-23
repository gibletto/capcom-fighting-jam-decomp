/* gpu_gs.c  The GS's batches drawn by a GPU back end (gpu_gs.h): what they share.

   The targets. Each frame and Z buffer the game draws into is an image of the GPU's (a target), as wide as its
   buffer and GPU_TARGET_H rows. The GS's memory stays the host's: for each of its 8 KB pages, a target either holds it
   current or not, and at most one target (its owner) holds it newer than the memory. Drawing into a page a target
   doesn't hold current first brings it up to date (from the memory, after the owner's copy is read back into it);
   a read of the memory (gs_draw.c's from_gpu) reads back the pages' owners; the CPU's writes (gs_draw.c's
   written) leave every target's copy of the pages out of date. The frames and Z buffers start on page boundaries
   (FBP and ZBP count pages), so a page is a rectangle of a target's pixels.

   The internal resolution. A target is drawn scale times the GS's pixels each way (gpu_gs_set_scale). A GS pixel
   (x, y) is the target's (x scale, y scale), whose centre falls where the GS samples that pixel: the read-backs
   take those, so the memory gets what one GS pixel a pixel gives, and the pages brought up from the memory are
   each pixel repeated. What the game draws from its own frames (textures read from the memory) is the GS's
   resolution.

   The draws are gpu_draw.c's: a primitive's triangles, key and constants, and the passes. The textures are
   gs_draw.c's decoded ones, their tiles uploaded as they're decoded; a CLUT format's indices are read with each
   batch's palettes.

   What the GPU does differently (gpu_gs_report counts the cases it meets): the frame's alpha is kept as
   min(A, 128) / 128, which the blend's factors want, so a frame's alpha over 128 reads back as 128; a source alpha
   over 128 blends as 128; a few blend forms ((A - B) * C + D with D one of A and B but not B = 0) are drawn
   nearly; the blend rounds rather than truncating; COLCLAMP 0, PABE, DATE, dithering, lines and points aren't
   drawn as the GS does; a Z buffer the CPU wrote isn't uploaded, nor read back. A partial FBMSK byte (the game's:
   red's lowest bit) can't be a GPU's write mask: the bits every draw into a target kept are its memory's in a
   read-back and 0 in the picture (which they are in the memory the game starts from), but the GPU's blends see
   what it wrote there. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../native/clay_xform.h"
#include "gpu_draw.h"
#include "host.h"

#define PAGES 512
#define TARGETS_MAX 16
#define TARGET_H GPU_TARGET_H
#define SCALE_MAX GPU_SCALE_MAX

typedef struct {
    GpuTarget g;
    uint32_t bp, bw, psm;
    int depth; /* a Z buffer */
    GSPages cur; /* the pages it holds current */
    uint32_t used;
} Target;

static Target targets[TARGETS_MAX];
static int8_t owner[PAGES]; /* the target holding the page newer than the memory, or -1 */
static uint32_t pages_gen; /* counts the changes to the targets' current pages and to owner */

/* the last primitive's pages in a target, current there (and, drawn, its own) as long as pages_gen is gen: the
   next with the same has nothing to bring up or take, as most of a screen's run of small sprites */
typedef struct {
    Target *t;
    int box[4]; /* its pages' columns and rows, first and last */
    uint32_t gen;
    int drawn;
} PagesKept;
static PagesKept kept_colour, kept_depth;
static uint32_t used_now;

static unsigned stat_up_pages, stat_back_pages, stat_tiles;

/* (in two halves: a 64-bit one is a call on 32-bit machines) */
static int ctz64(uint64_t b)
{
    return (uint32_t)b != 0 ? __builtin_ctz((uint32_t)b) : 32 + __builtin_ctz((uint32_t)(b >> 32));
}

static int has(const GSPages *p, int page)
{
    return (int)(p->bits[page >> 6] >> (page & 63) & 1);
}

static int any(const GSPages *p)
{
    int i;

    for (i = 0; i < PAGES / 64; i++) {
        if (p->bits[i] != 0) {
            return 1;
        }
    }
    return 0;
}

static int is32(uint32_t psm)
{
    return psm == GS_PSMCT32 || psm == GS_PSMCT24 || psm == GS_PSMZ32 || psm == GS_PSMZ24;
}

/* page's rectangle in target t; 0 if t has none there */
static int page_rect(const Target *t, int page, int *x, int *y, int *w, int *h)
{
    int rel = page - (int)(t->bp / 32), ph = is32(t->psm) ? 32 : 64;

    if (rel < 0 || t->bw == 0) {
        return 0;
    }
    *x = (rel % (int)t->bw) * 64;
    *y = (rel / (int)t->bw) * ph;
    *w = 64;
    *h = ph;
    return *y + ph <= TARGET_H;
}

/* the memory's colour as the target keeps it (alpha min(A, 128) / 128), and back */
static uint32_t to_image(uint32_t psm, uint32_t c)
{
    uint32_t a;

    switch (psm) {
    case GS_PSMCT16:
    case GS_PSMCT16S:
        return ((c & 0x1F) << 3) | (((c >> 5) & 0x1F) << 11) | (((c >> 10) & 0x1F) << 19) |
               (c & 0x8000 ? 0xFF000000u : 0);
    case GS_PSMCT24:
        return c | 0xFF000000u;
    default:
        a = c >> 24;
        a = a > 128 ? 128 : a;
        return (c & 0xFFFFFF) | ((a * 255 + 64) / 128) << 24;
    }
}

static void from_image(uint32_t psm, const uint32_t *in, int n, uint8_t *out)
{
    int i;

    for (i = 0; i < n; i++) {
        uint32_t c = in[i], a = c >> 24;

        switch (psm) {
        case GS_PSMCT16:
        case GS_PSMCT16S: {
            uint32_t v = ((c & 0xFF) >> 3) | (((c >> 8) & 0xFF) >> 3) << 5 | (((c >> 16) & 0xFF) >> 3) << 10 |
                         (a >= 128 ? 0x8000 : 0);

            out[i * 2] = (uint8_t)v;
            out[i * 2 + 1] = (uint8_t)(v >> 8);
            break;
        }
        case GS_PSMCT24:
            out[i * 3] = (uint8_t)c;
            out[i * 3 + 1] = (uint8_t)(c >> 8);
            out[i * 3 + 2] = (uint8_t)(c >> 16);
            break;
        default:
            c = (c & 0xFFFFFF) | ((a * 128 + 127) / 255) << 24;
            memcpy(out + i * 4, &c, 4);
            break;
        }
    }
}


/* pages ps of target t read back into the memory */
static void read_back(Target *t, const GSPages *ps)
{
    static uint32_t rows[64 * 64 * SCALE_MAX * SCALE_MAX], line[64];
    static uint8_t packed[64 * 4];
    int page, y0 = TARGET_H, y1 = 0, x, y, w, h, i, k;

    for (page = 0; page < PAGES; page++) {
        if (has(ps, page) && page_rect(t, page, &x, &y, &w, &h)) {
            y0 = y < y0 ? y : y0;
            y1 = y + h > y1 ? y + h : y1;
        }
    }
    if (y0 >= y1) {
        return;
    }
    if (t->depth) {
        gpu_odd[GPU_ODD_ZBACK]++;
        return;
    }
    /* the rows they lie in, a page's width at a time */
    for (page = 0; page < PAGES; page++) {
        if (!has(ps, page) || !page_rect(t, page, &x, &y, &w, &h)) {
            continue;
        }
        gpu_api->image_download(t->g.im, x * gpu_scale, y * gpu_scale, w * gpu_scale, h * gpu_scale, rows);
        for (i = 0; i < h; i++) {
            for (k = 0; k < w; k++) { /* the pixel at each GS pixel's sample */
                line[k] = rows[(size_t)i * gpu_scale * w * gpu_scale + (size_t)k * gpu_scale];
            }
            from_image(t->psm, line, w, packed);
            if (t->psm == GS_PSMCT32 && gpu_draw_partial(t->g.kept) != 0) { /* the kept bits, the memory's */
                uint32_t old[64], m = gpu_draw_partial(t->g.kept);

                gs_read_row(t->bp, t->bw, t->psm, x, y + i, w, old);
                for (k = 0; k < w; k++) {
                    uint32_t c;

                    memcpy(&c, packed + k * 4, 4);
                    c = (c & ~m) | (old[k] & m);
                    memcpy(packed + k * 4, &c, 4);
                }
            }
            gs_write_row(t->bp, t->bw, t->psm, x, y + i, packed, w);
        }
        stat_back_pages++;
    }
}

/* the pages of ps owned by targets read back, and so current in the memory */
static void back_to_memory(const GSPages *ps)
{
    GSPages owned[TARGETS_MAX];
    uint32_t found = 0;
    int k, i;

    for (i = 0; i < PAGES / 64; i++) {
        uint64_t b = ps->bits[i];

        while (b) {
            int page = i * 64 + ctz64(b);

            if (owner[page] >= 0) {
                if (!(found & 1u << owner[page])) {
                    memset(&owned[owner[page]], 0, sizeof owned[0]);
                    found |= 1u << owner[page];
                }
                owned[owner[page]].bits[i] |= b & -b;
            }
            b &= b - 1;
        }
    }
    for (k = 0; k < TARGETS_MAX; k++) {
        const GSPages *mine = &owned[k];

        if (!(found & 1u << k)) {
            continue;
        }
        if (gpu_draw_in_pass(&targets[k].g)) {
            gpu_draw_end_pass(); /* (its draws so far done first) */
        }
        read_back(&targets[k], mine);
        pages_gen++;
        for (i = 0; i < PAGES / 64; i++) {
            uint64_t b = mine->bits[i];

            while (b) {
                owner[i * 64 + ctz64(b)] = -1;
                b &= b - 1;
            }
        }
    }
}

/* pages ps of target t brought up to date */
static void bring_up(Target *t, const GSPages *ps)
{
    static uint32_t rows[64 * 64 * SCALE_MAX * SCALE_MAX], line[64];
    GSPages need;
    int page, i, k, x, y, w, h, any_need = 0;

    for (i = 0; i < PAGES / 64; i++) {
        need.bits[i] = ps->bits[i] & ~t->cur.bits[i];
        any_need |= need.bits[i] != 0;
    }
    if (!any_need) {
        return;
    }
    pages_gen++;
    back_to_memory(&need);
    for (page = 0; page < PAGES; page++) {
        if (!has(&need, page) || !page_rect(t, page, &x, &y, &w, &h)) {
            continue;
        }
        if (t->depth) {
            gpu_odd[GPU_ODD_ZUP]++;
        } else {
            int sw = w * gpu_scale;

            for (i = 0; i < h; i++) { /* each pixel repeated scale by scale */
                uint32_t *r = rows + (size_t)i * gpu_scale * sw;
                int j;

                gs_read_row(t->bp, t->bw, t->psm, x, y + i, w, line);
                for (k = 0; k < sw; k++) {
                    r[k] = to_image(t->psm, line[k / gpu_scale]);
                }
                for (j = 1; j < gpu_scale; j++) {
                    memcpy(r + (size_t)j * sw, r, (size_t)sw * 4);
                }
            }
            gpu_api->image_upload(t->g.im, x * gpu_scale, y * gpu_scale, sw, h * gpu_scale, rows, sw * 4);
            stat_up_pages++;
        }
    }
    for (i = 0; i < PAGES / 64; i++) {
        t->cur.bits[i] |= need.bits[i];
    }
}

/* pages ps drawn in target t: its alone now */
static void drawn(Target *t, const GSPages *ps)
{
    int k, i, all_its = 1;

    /* (pages it holds newer than the memory already: no other target holds them current) */
    for (i = 0; i < PAGES / 64 && all_its; i++) {
        uint64_t b = ps->bits[i];

        for (; b != 0 && all_its; b &= b - 1) {
            all_its = owner[i * 64 + ctz64(b)] == t - targets;
        }
    }
    if (all_its) {
        return;
    }
    pages_gen++;
    for (k = 0; k < TARGETS_MAX; k++) {
        for (i = 0; i < PAGES / 64; i++) {
            targets[k].cur.bits[i] &= ~ps->bits[i];
        }
    }
    for (i = 0; i < PAGES / 64; i++) {
        t->cur.bits[i] |= ps->bits[i];
    }
    for (i = 0; i < PAGES / 64; i++) {
        uint64_t b = ps->bits[i];

        while (b) {
            owner[i * 64 + ctz64(b)] = (int8_t)(t - targets);
            b &= b - 1;
        }
    }
}

static void target_free(Target *t)
{
    GSPages all;
    int page;

    memset(&all, 0, sizeof all);
    for (page = 0; page < PAGES; page++) {
        if (owner[page] == t - targets) {
            all.bits[page >> 6] |= 1ull << (page & 63);
        }
    }
    back_to_memory(&all);
    if (gpu_draw_in_pass(&t->g)) {
        gpu_draw_end_pass();
    }
    gpu_draw_image_gone(t->g.im);
    memset(t, 0, sizeof *t);
}

/* the target for buffer bp (bw, psm), made if there's none */
static Target *target(uint32_t bp, uint32_t bw, uint32_t psm, int depth)
{
    static Target *found[2]; /* the last found of each kind (most primitives draw where the last did) */
    Target *t = found[depth != 0], *old = NULL;
    int k;

    if (t != NULL && t->g.im != NULL && t->bp == bp && t->bw == bw && t->psm == psm && t->depth == depth) {
        t->used = ++used_now;
        return t;
    }
    for (k = 0; k < TARGETS_MAX; k++) {
        t = &targets[k];
        if (t->g.im != NULL && t->bp == bp && t->bw == bw && t->psm == psm && t->depth == depth) {
            t->used = ++used_now;
            found[depth != 0] = t;
            return t;
        }
    }
    for (k = 0; k < TARGETS_MAX && targets[k].g.im != NULL; k++) {
        if (old == NULL || targets[k].used < old->used) {
            old = &targets[k];
        }
    }
    if (k == TARGETS_MAX) {
        gpu_odd[GPU_ODD_TARGETS]++;
        target_free(old);
        k = (int)(old - targets);
    }
    t = &targets[k];
    t->g.im = gpu_api->image_new((int)bw * 64 * gpu_scale, TARGET_H * gpu_scale, depth ? GPU_DEPTH : GPU_RGBA8);
    if (t->g.im == NULL) {
        host_fatal("gpu: no room for a %d by %d target", (int)bw * 64 * gpu_scale, TARGET_H * gpu_scale);
    }
    t->bp = bp;
    t->bw = bw;
    t->psm = psm;
    t->depth = depth;
    t->g.w = (int)bw * 64;
    t->g.kept = 0xFFFFFFFFu;
    memset(&t->cur, 0, sizeof t->cur);
    pages_gen++;
    t->used = ++used_now;
    return t;
}

/* the texture's tiles decoded since the GPU last took them (most primitives' textures have none) */
static GpuImage *texture_up(GSTexture *t)
{
    int k = 0, x, y, bpp = t->indices ? 1 : 4;

    if (t->gpu == NULL) {
        t->gpu = gpu_api->image_new(t->w, t->h, t->indices ? GPU_R8 : GPU_RGBA8);
        if (t->gpu == NULL) {
            host_fatal("gpu: no room for a %d by %d texture", t->w, t->h);
        }
    }
    if (t->fresh_n == 0) {
        return t->gpu;
    }
    for (y = 0; y < t->h; y += GS_TILE) {
        for (x = 0; x < t->w; x += GS_TILE, k++) {
            if (t->fresh[k]) {
                t->fresh[k] = 0;
                gpu_api->image_upload(t->gpu, x, y, GS_TILE, GS_TILE,
                                  (const uint8_t *)t->texels + ((size_t)y * t->w + x) * bpp, t->w * bpp);
                stat_tiles++;
            }
        }
    }
    t->fresh_n = 0;
    return t->gpu;
}

/* the columns and rows of the pages a frame or Z buffer's rectangle (x0, y0)-(x1, y1) lies in, as gs_pages has
   them; a format whose pages it doesn't know, none to compare */
static void page_box(uint32_t psm, int x0, int y0, int x1, int y1, int box[4])
{
    int ph;

    switch (psm) {
    case GS_PSMCT32:
    case GS_PSMCT24:
    case GS_PSMZ32:
    case GS_PSMZ24:
        ph = 5; /* 64 by 32 */
        break;
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        ph = 6; /* 64 by 64 */
        break;
    default:
        box[0] = -1;
        return;
    }
    box[0] = x0 >> 6;
    box[1] = y0 >> ph;
    box[2] = x1 >> 6;
    box[3] = y1 >> ph;
}

/* whether box's pages in t are among k's, and those still current there (a box inside another has some of its
   pages: the same base, width and format) */
static int kept_same(const PagesKept *k, const Target *t, const int box[4])
{
    return k->t == t && k->gen == pages_gen && box[0] >= 0 && box[0] >= k->box[0] && box[1] >= k->box[1] &&
           box[2] <= k->box[2] && box[3] <= k->box[3];
}

/* k now t's pages in box, or (kept: box among them) still its own */
static void kept_set(PagesKept *k, Target *t, const int box[4], int kept, int drawn)
{
    if (!kept) {
        k->t = t;
        memcpy(k->box, box, sizeof k->box);
    }
    k->gen = pages_gen;
    k->drawn = drawn;
}

static void prim(const GSPrim *p)
{
    const GSSetup *s = &p->s;
    GSPages fb, zb;
    Target *colour, *depth = NULL;
    int box[4], x0, y0, x1, y1;
    int fb_box[4], zb_box[4], fb_kept, zb_kept = 0, fb_made = 0, zb_made = 0;

    if (!gpu_draw_box(p->type, s, p->v, s->tme && s->texture == NULL, box)) {
        return;
    }
    x0 = box[0];
    y0 = box[1];
    x1 = box[2];
    y1 = box[3];
    /* its targets, the pages it draws in brought up to date (which may end the pass, to read one back), and the
       pass they're drawn in */
    colour = target(s->fbp, s->fbw, s->fpsm, 0);
    if ((s->zte && s->ztst >= 2) || !s->zmsk) {
        depth = target(s->zbp, s->fbw, s->zpsm, 1);
    }
    page_box(s->fpsm, x0, y0, x1 - 1, y1 - 1, fb_box);
    fb_kept = kept_same(&kept_colour, colour, fb_box);
    if (!fb_kept) {
        memset(&fb, 0, sizeof fb);
        gs_pages(&fb, s->fbp, s->fbw, s->fpsm, x0, y0, x1 - 1, y1 - 1);
        fb_made = 1;
        bring_up(colour, &fb);
    }
    if (depth != NULL) {
        page_box(s->zpsm, x0, y0, x1 - 1, y1 - 1, zb_box);
        zb_kept = kept_same(&kept_depth, depth, zb_box);
        if (!zb_kept) {
            memset(&zb, 0, sizeof zb);
            gs_pages(&zb, s->zbp, s->fbw, s->zpsm, x0, y0, x1 - 1, y1 - 1);
            zb_made = 1;
            bring_up(depth, &zb);
        }
        kept_set(&kept_depth, depth, zb_box, zb_kept, zb_kept && kept_depth.drawn && kept_depth.gen == pages_gen);
    }
    gpu_draw_pass(&colour->g, depth != NULL ? &depth->g : NULL);
    gpu_draw_prim(p->type, s, p->v, s->tme ? texture_up(s->texture) : NULL);
    /* (the last primitive's the same pages, drawn, and nothing changed since: its own already) */
    fb_kept = fb_kept && kept_colour.drawn && kept_colour.gen == pages_gen;
    if (!fb_kept) {
        if (!fb_made) {
            memset(&fb, 0, sizeof fb);
            gs_pages(&fb, s->fbp, s->fbw, s->fpsm, x0, y0, x1 - 1, y1 - 1);
        }
        drawn(colour, &fb);
    }
    kept_set(&kept_colour, colour, fb_box, fb_kept, 1);
    if (depth != NULL && !s->zmsk) {
        zb_kept = zb_kept && kept_depth.drawn && kept_depth.gen == pages_gen;
        if (!zb_kept) {
            if (!zb_made) {
                memset(&zb, 0, sizeof zb);
                gs_pages(&zb, s->zbp, s->fbw, s->zpsm, x0, y0, x1 - 1, y1 - 1);
            }
            drawn(depth, &zb);
        }
        kept_set(&kept_depth, depth, zb_box, zb_kept, 1);
    }
}

/* ---- gs_draw.c's renderer ---- */

static void gpu_draw(const GSPrim *p, int n, const uint32_t (*palettes)[256], int npal)
{
    int i;

    if (npal > 0) {
        gpu_api->palettes(palettes, npal);
    }
    for (i = 0; i < n; i++) {
        prim(&p[i]);
    }
    gpu_draw_end_pass();
}

static void gpu_read_back(const GSPages *ps)
{
    back_to_memory(ps);
}

static void gpu_written(const GSPages *ps)
{
    int k, i;

    pages_gen++;
    for (k = 0; k < TARGETS_MAX; k++) {
        for (i = 0; i < PAGES / 64; i++) {
            targets[k].cur.bits[i] &= ~ps->bits[i];
        }
    }
    for (i = 0; i < PAGES / 64; i++) {
        uint64_t b = ps->bits[i];

        while (b) {
            owner[i * 64 + ctz64(b)] = -1;
            b &= b - 1;
        }
    }
}

static void gpu_texture_gone(GSTexture *t)
{
    gpu_draw_image_gone(t->gpu);
    t->gpu = NULL;
}

static const GSRenderer gpu_renderer = { gpu_draw, gpu_read_back, gpu_written, gpu_texture_gone };

void gpu_gs_start(const GpuApi *a)
{
    gpu_api = a;
    memset(owner, -1, sizeof owner);
    pages_gen++;
    gs_renderer = &gpu_renderer;
}

/* (the exact path keeps nothing of its own in the state: its pages are the GS's memory) */
void gpu_gs_state(void)
{
}

void gpu_gs_set_scale(int n)
{
    int k;

    n = n < 1 ? 1 : n > SCALE_MAX ? SCALE_MAX : n;
    if (n == gpu_scale) {
        return;
    }
    gpu_draw_end_pass();
    for (k = 0; k < TARGETS_MAX; k++) { /* each read back at the old scale, and made again at the new */
        if (targets[k].g.im != NULL) {
            target_free(&targets[k]);
        }
    }
    gpu_scale = n;
}

int gpu_gs_scale(void)
{
    return gpu_scale;
}

int gpu_gs_shot(const char *path)
{
    GpuImage *im;
    uint32_t cleared, *pic;
    int x, y, w, h, i, ok;

    if (gpu_api == NULL || !gpu_gs_picture(&im, &x, &y, &w, &h, &cleared)) {
        return 0;
    }
    pic = malloc((size_t)w * h * 4);
    if (pic == NULL) {
        return 0;
    }
    gpu_api->image_download(im, x, y, w, h, pic);
    for (i = 0; i < w * h; i++) { /* (R in the low byte, as the BMP's 0xRRGGBB wants it high) */
        uint32_t c = pic[i] & ~cleared;

        pic[i] = (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
    }
    ok = host_write_bmp(path, pic, w, h);
    free(pic);
    return ok;
}

int gpu_gs_picture(GpuImage **im, int *x, int *y, int *w, int *h, uint32_t *cleared)
{
    GSCrtc crtc;
    GSArea a;
    GSPages ps;
    Target *t;

    gs_host_crtc(&crtc);
    if (!gs_display_area(&crtc, &a) || a.w <= 0 || a.h <= 0) {
        return 0;
    }
    if (a.psm != GS_PSMCT32 && a.psm != GS_PSMCT24 && a.psm != GS_PSMCT16 && a.psm != GS_PSMCT16S) {
        return 0;
    }
    if (a.y + a.h > TARGET_H) {
        a.h = TARGET_H - a.y;
    }
    if (a.x + a.w > (int)a.bw * 64) {
        a.w = (int)a.bw * 64 - a.x;
    }
    if (a.w <= 0 || a.h <= 0) {
        return 0;
    }
    t = target(a.bp, a.bw, a.psm, 0);
    memset(&ps, 0, sizeof ps);
    gs_pages(&ps, a.bp, a.bw, a.psm, a.x, a.y, a.x + a.w - 1, a.y + a.h - 1);
    bring_up(t, &ps);
    gpu_api->flush();
    *im = t->g.im;
    *x = a.x * gpu_scale;
    *y = a.y * gpu_scale;
    *w = a.w * gpu_scale;
    *h = a.h * gpu_scale;
    *cleared = gpu_draw_partial(t->g.kept);
    return 1;
}

void gpu_gs_report(void)
{
    host_log("gpu: %u primitives, %u draws in %u passes; %u texture tiles and %u pages up, %u pages back",
             gpu_stat_prims, gpu_stat_draws, gpu_stat_passes, stat_tiles, stat_up_pages, stat_back_pages);
    gpu_draw_report();
}

/* ---- the clays' kernels, which draw with the native renderer alone (native_gs.c) ---- */

const GSSetup *native_clay_setup(const GSDrawState *st, ClayView *view)
{
    (void)st;
    (void)view;
    host_fatal("the clays' kernels draw with the native renderer");
}

void native_clay_strip(const GSDrawState *st, const ClayView *view, const ClayTris *t)
{
    (void)st;
    (void)view;
    (void)t;
}

int native_mesh_pass(GpuImage **texture)
{
    (void)texture;
    return 0;
}
