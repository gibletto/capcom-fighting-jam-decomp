/* The software reference renderer: the GS's primitives drawn pixel by pixel into its local memory, through its
   texture, fog, test and blend stages. Plain (gs_plain), it is the oracle the platforms' renderers are checked by;
   its fast paths give the same pixels for less work, on several threads. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "gs.h"
#include "gs_gpu.h"
#include "gs_pipe.h"
#include "host.h"
#include "work_pool.h"

int gs_plain;
int gs_threads;
const GSRenderer *gs_renderer;

typedef GSSetup Setup;

/* a thread's part of the drawing: rows y0 to y1 - 1; the counts of what it drew; its scratch */
typedef struct {
    int y0, y1;
    uint32_t pixels, texels, blends;
    float col_s[2048];
    /* a textured sprite's columns: the texels' u (wrapped), and the right one's weight */
    int col_u0[2048], col_u1[2048];
    uint8_t col_au[2048];
} Worker;

#define MINE(w, y) ((y) >= (w)->y0 && (y) < (w)->y1)

static int clamp255(int x)
{
    return x < 0 ? 0 : x > 255 ? 255 : x;
}

static void setup(Setup *s, const GSDrawState *st)
{
    const GSContext *c = st->ctx;
    uint64_t t;
    int i;

    memset(s, 0, sizeof *s);
    s->prim = st->prim;
    s->iip = (st->prim >> 3) & 1;
    s->tme = (st->prim >> 4) & 1;
    s->fge = (st->prim >> 5) & 1;
    s->abe = (st->prim >> 6) & 1;
    s->fst = (st->prim >> 8) & 1;
    s->fbp = GS_BITS(c->frame, 0, 9) * 32;
    s->fbw = GS_BITS(c->frame, 16, 6);
    s->fpsm = GS_BITS(c->frame, 24, 6);
    s->fbmsk = (uint32_t)(c->frame >> 32);
    s->zbp = GS_BITS(c->zbuf, 0, 9) * 32;
    s->zpsm = GS_BITS(c->zbuf, 24, 4) | 0x30;
    s->zmsk = GS_BITS(c->zbuf, 32, 1);
    s->zmax = s->zpsm == GS_PSMZ32 ? 0xFFFFFFFF : s->zpsm == GS_PSMZ24 ? 0xFFFFFF : 0xFFFF;
    s->scax0 = (int)GS_BITS(c->scissor, 0, 11);
    s->scax1 = (int)GS_BITS(c->scissor, 16, 11);
    s->scay0 = (int)GS_BITS(c->scissor, 32, 11);
    s->scay1 = (int)GS_BITS(c->scissor, 48, 11);
    s->ofx = (int)GS_BITS(c->xyoffset, 0, 16);
    s->ofy = (int)GS_BITS(c->xyoffset, 32, 16);
    t = c->test;
    s->ate = (int)GS_BITS(t, 0, 1);
    s->atst = (int)GS_BITS(t, 1, 3);
    s->aref = (int)GS_BITS(t, 4, 8);
    s->afail = (int)GS_BITS(t, 12, 2);
    s->date = (int)GS_BITS(t, 14, 1);
    s->datm = (int)GS_BITS(t, 15, 1);
    s->zte = (int)GS_BITS(t, 16, 1);
    s->ztst = (int)GS_BITS(t, 17, 2);
    s->ba = (int)GS_BITS(c->alpha, 0, 2);
    s->bb = (int)GS_BITS(c->alpha, 2, 2);
    s->bc = (int)GS_BITS(c->alpha, 4, 2);
    s->bd = (int)GS_BITS(c->alpha, 6, 2);
    s->bfix = (int)GS_BITS(c->alpha, 32, 8);
    s->pabe = (int)GS_BITS(st->pabe, 0, 1);
    s->colclamp = (int)GS_BITS(st->colclamp, 0, 1);
    s->fba = (int)GS_BITS(c->fba, 0, 1);
    s->dthe = (int)GS_BITS(st->dthe, 0, 1);
    for (i = 0; i < 16; i++) {
        int d = (int)GS_BITS(st->dimx, i * 4, 3);

        s->dimx[i >> 2][i & 3] = d >= 4 ? d - 8 : d;
    }
    s->fog_r = (uint8_t)st->fogcol;
    s->fog_g = (uint8_t)(st->fogcol >> 8);
    s->fog_b = (uint8_t)(st->fogcol >> 16);
    t = c->tex0;
    s->tbp = GS_BITS(t, 0, 14);
    s->tbw = GS_BITS(t, 14, 6);
    s->tpsm = GS_BITS(t, 20, 6);
    s->tw = GS_BITS(t, 26, 4);
    s->th = GS_BITS(t, 30, 4);
    if (s->tw > 10) {
        s->tw = 10;
    }
    if (s->th > 10) {
        s->th = 10;
    }
    s->tcc = GS_BITS(t, 34, 1);
    s->tfx = GS_BITS(t, 35, 2);
    s->cpsm = GS_BITS(t, 51, 4);
    s->csa = GS_BITS(t, 56, 5);
    s->wms = (int)GS_BITS(c->clamp, 0, 2);
    s->wmt = (int)GS_BITS(c->clamp, 2, 2);
    s->minu = (int)GS_BITS(c->clamp, 4, 10);
    s->maxu = (int)GS_BITS(c->clamp, 14, 10);
    s->minv = (int)GS_BITS(c->clamp, 24, 10);
    s->maxv = (int)GS_BITS(c->clamp, 34, 10);
    s->lcm = (int)GS_BITS(c->tex1, 0, 1);
    s->mmag = (int)GS_BITS(c->tex1, 5, 1);
    s->mmin = (int)GS_BITS(c->tex1, 6, 3);
    s->l = (int)GS_BITS(c->tex1, 19, 2);
    s->k = (int)GS_BITS(c->tex1, 32, 12);
    if (s->k & 0x800) {
        s->k -= 0x1000;
    }
    if (s->lcm) {
        s->lin_fixed = (float)s->k / 16.0f <= 0.0f ? s->mmag : s->mmin == 1 || s->mmin == 4 || s->mmin == 5;
    } else if (s->mmag == (s->mmin == 1 || s->mmin == 4 || s->mmin == 5)) {
        s->lin_fixed = s->mmag;
    } else {
        s->lin_fixed = -1;
    }
    s->ta0 = (int)GS_BITS(st->texa, 0, 8);
    s->aem = (int)GS_BITS(st->texa, 15, 1);
    s->ta1 = (int)GS_BITS(st->texa, 32, 8);
}

void gs_draw_setup(GSSetup *s, const GSDrawState *st)
{
    setup(s, st);
}

/* ---- texels ---- */

/* a 16-bit colour (texel or CLUT entry) as RGBA, its alpha from TEXA */
static uint32_t expand16(const Setup *s, uint32_t c)
{
    uint32_t r = (c & 0x1F) << 3, g = ((c >> 5) & 0x1F) << 3, b = ((c >> 10) & 0x1F) << 3;
    uint32_t a;

    if (c & 0x8000) {
        a = (uint32_t)s->ta1;
    } else {
        a = (s->aem && (c & 0x7FFF) == 0) ? 0 : (uint32_t)s->ta0;
    }
    return r | (g << 8) | (b << 16) | (a << 24);
}

static uint32_t clut_colour(const Setup *s, uint32_t index)
{
    if (s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24) {
        uint32_t i = index & 255;

        return s->clut[i] | ((uint32_t)s->clut[i + 256] << 16);
    }
    return expand16(s, s->clut[index & 511]);
}

static int wrap(int c, int size, int mode, int lo, int hi)
{
    switch (mode) {
    case 0:
        return c & (size - 1);
    case 1:
        return c < 0 ? 0 : c >= size ? size - 1 : c;
    case 2:
        return c < lo ? lo : c > hi ? hi : c;
    default:
        return (c & lo) | hi;
    }
}

/* the texel at (u, v), wrapped already, from the memory */
static uint32_t fetch_mem(const Setup *s, int u, int v)
{
    uint32_t c;

    switch (s->tpsm) {
    case GS_PSMCT32:
        return gs_read_pixel(s->tbp, s->tbw, GS_PSMCT32, u, v);
    case GS_PSMCT24:
        c = gs_read_pixel(s->tbp, s->tbw, GS_PSMCT24, u, v);
        return c | ((s->aem && c == 0) ? 0 : (uint32_t)s->ta0 << 24);
    case GS_PSMCT16:
    case GS_PSMCT16S:
        return expand16(s, gs_read_pixel(s->tbp, s->tbw, s->tpsm, u, v));
    case GS_PSMT8:
    case GS_PSMT8H:
        return clut_colour(s, gs_read_pixel(s->tbp, s->tbw, s->tpsm, u, v));
    case GS_PSMT4:
    case GS_PSMT4HL:
    case GS_PSMT4HH: {
        uint32_t off = (s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24) ? (s->csa & 15) * 16 : s->csa * 16;

        return clut_colour(s, off + gs_read_pixel(s->tbp, s->tbw, s->tpsm, u, v));
    }
    default: /* a Z buffer read as a texture */
        return gs_read_pixel(s->tbp, s->tbw, s->tpsm, u, v);
    }
}

/* the texel at (u, v), wrapped already */
static inline uint32_t fetch(const Setup *s, int u, int v)
{
    if (s->tex8 != NULL) {
        return s->pal[s->tex8[v * s->tex_w + u]];
    }
    if (s->tex32 != NULL) {
        return s->tex32[v * s->tex_w + u];
    }
    return fetch_mem(s, u, v);
}

static int wrap_u(const Setup *s, int u)
{
    return wrap(u, 1 << s->tw, s->wms, s->minu, s->maxu);
}

static int wrap_v(const Setup *s, int v)
{
    return wrap(v, 1 << s->th, s->wmt, s->minv, s->maxv);
}

static uint32_t texel(const Setup *s, int u, int v)
{
    return fetch(s, wrap_u(s, u), wrap_v(s, v));
}

/* four texels' mix, weighted in sixteenths (au, av: the right and lower ones') */
static uint32_t mix4(uint32_t c00, uint32_t c10, uint32_t c01, uint32_t c11, int au, int av)
{
    uint32_t out = 0;
    int sh;

    for (sh = 0; sh < 32; sh += 8) {
        int a = (int)((c00 >> sh) & 255) * (16 - au) + (int)((c10 >> sh) & 255) * au;
        int b = (int)((c01 >> sh) & 255) * (16 - au) + (int)((c11 >> sh) & 255) * au;

        out |= (uint32_t)((a * (16 - av) + b * av) >> 8) << sh;
    }
    return out;
}

/* the texture's colour at (u, v), in texels, with q for the level of detail */
/* bilinear (1) or not at q, by the level of detail */
static int linear_at(const Setup *s, float q)
{
    float lod;

    if (s->lin_fixed >= 0 && !gs_plain) {
        return s->lin_fixed;
    }
    if (s->lcm) {
        lod = (float)s->k / 16.0f;
    } else {
        lod = (q > 0.0f ? -log2f(q) : 0.0f) * (float)(1 << s->l) + (float)s->k / 16.0f;
    }
    if (lod <= 0.0f) {
        return s->mmag;
    }
    return s->mmin == 1 || s->mmin == 4 || s->mmin == 5;
}

/* the texel at (u, v), bilinear or not */
static inline uint32_t sample_as(const Setup *s, float u, float v, int linear)
{
    if (!linear) {
        return texel(s, (int)floorf(u), (int)floorf(v));
    }
    {
        /* the GS's bilinear: four texels round the point half a texel back, weighted in sixteenths */
        int fu = (int)floorf((u - 0.5f) * 16.0f), fv = (int)floorf((v - 0.5f) * 16.0f);
        int u0 = fu >> 4, v0 = fv >> 4;

        return mix4(texel(s, u0, v0), texel(s, u0 + 1, v0), texel(s, u0, v0 + 1), texel(s, u0 + 1, v0 + 1), fu & 15,
                    fv & 15);
    }
}

static uint32_t sample(const Setup *s, float u, float v, float q)
{
    return sample_as(s, u, v, linear_at(s, q));
}

/* ---- the pixel ---- */

typedef struct {
    int r, g, b, a, f;
    double z;
    float s, t, q; /* or u, v in texels with FST */
} Frag;

/* the frame's pixel as RGB and its alpha; *raw, its word as a 32-bit format reads it (CT32 and CT24's) */
static uint32_t frame_read(const Setup *s, int x, int y, int *a, uint32_t *raw)
{
    uint32_t c;

    if (s->fpsm == GS_PSMCT32 || s->fpsm == GS_PSMCT24) {
        *raw = gs_read_pixel(s->fbp, s->fbw, GS_PSMCT32, x, y);
        c = s->fpsm == GS_PSMCT24 ? *raw & 0xFFFFFF : *raw;
    } else {
        c = gs_read_pixel(s->fbp, s->fbw, s->fpsm, x, y);
    }
    switch (s->fpsm) {
    case GS_PSMCT16:
    case GS_PSMCT16S:
        *a = (c & 0x8000) ? 0x80 : 0;
        return ((c & 0x1F) << 3) | (((c >> 5) & 0x1F) << 11) | (((c >> 10) & 0x1F) << 19);
    case GS_PSMCT24:
        *a = 0x80;
        return c & 0xFFFFFF;
    default:
        *a = (int)(c >> 24);
        return c & 0xFFFFFF;
    }
}

/* the texture's colour for a fragment, as the GS samples it */
static uint32_t frag_texel(const Setup *s, const Frag *fr)
{
    float u, v, q = fr->q;

    if (s->fst) {
        u = fr->s;
        v = fr->t;
        q = 1.0f;
    } else {
        float iq = q != 0.0f ? 1.0f / q : 0.0f;

        u = fr->s * iq * (float)(1 << s->tw);
        v = fr->t * iq * (float)(1 << s->th);
    }
    return sample(s, u, v, q);
}

/* a fragment's pixel, its texel t (when the texture's on) sampled already */
static inline __attribute__((always_inline)) void shade(const Setup *s, Worker *w, int x, int y, const Frag *fr,
                                                        uint32_t t)
{
    int r = fr->r, g = fr->g, b = fr->b, a = fr->a;
    int write_fb = 1, write_z = !s->zmsk, write_a = 1;
    uint32_t z;

    if (x < s->scax0 || x > s->scax1 || y < s->scay0 || y > s->scay1) {
        return;
    }
    w->pixels++;
    w->texels += s->tme;
    w->blends += s->abe;
    if (fr->z <= 0.0) {
        z = 0;
    } else if (fr->z >= (double)s->zmax) {
        z = s->zmax;
    } else {
        z = (uint32_t)fr->z;
    }
    /* the texture */
    if (s->tme) {
        int tr, tg, tb, ta;

        tr = (int)(t & 255);
        tg = (int)((t >> 8) & 255);
        tb = (int)((t >> 16) & 255);
        ta = (int)(t >> 24);
        switch (s->tfx) {
        case 0: /* MODULATE */
            r = clamp255((r * tr) >> 7);
            g = clamp255((g * tg) >> 7);
            b = clamp255((b * tb) >> 7);
            if (s->tcc) {
                a = clamp255((a * ta) >> 7);
            }
            break;
        case 1: /* DECAL */
            r = tr;
            g = tg;
            b = tb;
            if (s->tcc) {
                a = ta;
            }
            break;
        case 2: /* HIGHLIGHT */
            r = clamp255(((r * tr) >> 7) + a);
            g = clamp255(((g * tg) >> 7) + a);
            b = clamp255(((b * tb) >> 7) + a);
            if (s->tcc) {
                a = clamp255(ta + a);
            }
            break;
        default: /* HIGHLIGHT2 */
            r = clamp255(((r * tr) >> 7) + a);
            g = clamp255(((g * tg) >> 7) + a);
            b = clamp255(((b * tb) >> 7) + a);
            if (s->tcc) {
                a = ta;
            }
            break;
        }
    }
    /* fog */
    if (s->fge) {
        int f = fr->f;

        r = (f * r + (255 - f) * s->fog_r) >> 8;
        g = (f * g + (255 - f) * s->fog_g) >> 8;
        b = (f * b + (255 - f) * s->fog_b) >> 8;
    }
    /* the alpha test */
    if (s->ate) {
        int pass;

        switch (s->atst) {
        case 0:
            pass = 0;
            break;
        case 1:
            pass = 1;
            break;
        case 2:
            pass = a < s->aref;
            break;
        case 3:
            pass = a <= s->aref;
            break;
        case 4:
            pass = a == s->aref;
            break;
        case 5:
            pass = a >= s->aref;
            break;
        case 6:
            pass = a > s->aref;
            break;
        default:
            pass = a != s->aref;
            break;
        }
        if (!pass) {
            switch (s->afail) {
            case 0: /* KEEP */
                return;
            case 1: /* FB_ONLY */
                write_z = 0;
                break;
            case 2: /* ZB_ONLY */
                write_fb = 0;
                break;
            default: /* RGB_ONLY */
                write_z = 0;
                write_a = 0;
                break;
            }
        }
    }
    /* the Z test: NEVER and ALWAYS don't look at the Z buffer */
    if (s->zte && s->ztst == 0 && !gs_plain) {
        return;
    }
    if (s->zte && (s->ztst >= 2 || gs_plain)) {
        uint32_t zd = gs_read_pixel(s->zbp, s->fbw, s->zpsm, x, y);

        switch (s->ztst) {
        case 0:
            return;
        case 1:
            break;
        case 2:
            if (z < zd) {
                return;
            }
            break;
        default:
            if (z <= zd) {
                return;
            }
            break;
        }
    }
    if (write_fb) {
        int ad;
        uint32_t raw = 0;
        uint32_t cd = frame_read(s, x, y, &ad, &raw);
        uint32_t out, old;

        /* the destination alpha test */
        if (s->date && ((ad >> 7) & 1) != s->datm) {
            return;
        }
        /* the blend */
        if (s->abe && !(s->pabe && a < 0x80)) {
            int cs[3] = { r, g, b }, cdd[3] = { (int)(cd & 255), (int)((cd >> 8) & 255), (int)((cd >> 16) & 255) };
            int i, res[3];
            int cc = s->bc == 0 ? a : s->bc == 1 ? ad : s->bfix;

            for (i = 0; i < 3; i++) {
                int va = s->ba == 0 ? cs[i] : s->ba == 1 ? cdd[i] : 0;
                int vb = s->bb == 0 ? cs[i] : s->bb == 1 ? cdd[i] : 0;
                int vd = s->bd == 0 ? cs[i] : s->bd == 1 ? cdd[i] : 0;

                res[i] = (((va - vb) * cc) >> 7) + vd;
            }
            r = res[0];
            g = res[1];
            b = res[2];
        }
        if (s->dthe && (s->fpsm == GS_PSMCT16 || s->fpsm == GS_PSMCT16S)) {
            int d = s->dimx[y & 3][x & 3];

            r += d;
            g += d;
            b += d;
        }
        if (s->colclamp) {
            r = clamp255(r);
            g = clamp255(g);
            b = clamp255(b);
        } else {
            r &= 255;
            g &= 255;
            b &= 255;
        }
        if (s->fba) {
            a |= 0x80;
        }
        out = (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)(a & 255) << 24);
        switch (s->fpsm) {
        case GS_PSMCT16:
        case GS_PSMCT16S: {
            uint32_t c16 = (out >> 3 & 0x1F) | ((out >> 11 & 0x1F) << 5) | ((out >> 19 & 0x1F) << 10) |
                           ((out >> 31) << 15);
            uint32_t m16 = (s->fbmsk >> 3 & 0x1F) | ((s->fbmsk >> 11 & 0x1F) << 5) | ((s->fbmsk >> 19 & 0x1F) << 10) |
                           ((s->fbmsk >> 31) << 15);

            if (!write_a) {
                m16 |= 0x8000;
            }
            old = gs_read_pixel(s->fbp, s->fbw, s->fpsm, x, y);
            gs_write_pixel(s->fbp, s->fbw, s->fpsm, x, y, (c16 & ~m16) | (old & m16));
            break;
        }
        default: {
            uint32_t m = s->fbmsk | (write_a ? 0 : 0xFF000000);

            old = raw; /* nothing's written it since */
            if (s->fpsm == GS_PSMCT24) {
                m |= 0xFF000000;
            }
            gs_write_pixel(s->fbp, s->fbw, GS_PSMCT32, x, y, (out & ~m) | (old & m));
            break;
        }
        }
    }
    if (write_z) {
        gs_write_pixel(s->zbp, s->fbw, s->zpsm, x, y, z);
    }
}

static void pixel(const Setup *s, Worker *w, int x, int y, Frag *fr)
{
    if (x < s->scax0 || x > s->scax1 || y < s->scay0 || y > s->scay1) {
        return;
    }
    shade(s, w, x, y, fr, s->tme ? frag_texel(s, fr) : 0);
}

/* ---- the primitives ---- */

static void vertex_frag(const Setup *s, const GSVertex *v, Frag *f)
{
    f->r = v->r;
    f->g = v->g;
    f->b = v->b;
    f->a = v->a;
    f->f = v->f;
    f->z = (double)v->z;
    if (s->fst) {
        f->s = (float)v->u / 16.0f;
        f->t = (float)v->v / 16.0f;
        f->q = v->q;
    } else {
        f->s = v->s;
        f->t = v->t;
        f->q = v->q;
    }
}

static void lerp_frag(const Frag *a, const Frag *b, double t, Frag *o, int colours)
{
    if (colours) {
        o->r = (int)(a->r + (b->r - a->r) * t);
        o->g = (int)(a->g + (b->g - a->g) * t);
        o->b = (int)(a->b + (b->b - a->b) * t);
        o->a = (int)(a->a + (b->a - a->a) * t);
    }
    o->f = (int)(a->f + (b->f - a->f) * t);
    o->z = a->z + (b->z - a->z) * t;
    o->s = (float)(a->s + (b->s - a->s) * t);
    o->t = (float)(a->t + (b->t - a->t) * t);
    o->q = (float)(a->q + (b->q - a->q) * t);
}

static int ceil16(int v)
{
    return (v + 15) >> 4; /* v >= 0 after the offset's taken off, or near it */
}

/* a sprite whose pixels all come out the same whatever is under them (a clear): no texture, fog, blend,
   destination alpha test or masked bits, a 32- or 24-bit frame, and a Z test that always passes or none. Its colour
   and Z are worked out once as pixel() would and written straight; 0 when the sprite isn't one of these */
static int fill_sprite(const Setup *s, Worker *w, const Frag *f, int px0, int px1, int py0, int py1)
{
    int r = f->r, g = f->g, b = f->b, a = f->a;
    int write_fb = 1, write_z = !s->zmsk, write_a = 1;
    uint32_t z, out = 0, m;
    int y;

    if (s->tme || s->fge || s->date || (s->abe && !(s->pabe && a < 0x80)) ||
        (s->fpsm != GS_PSMCT32 && s->fpsm != GS_PSMCT24) || (s->zte && s->ztst >= 2)) {
        return 0;
    }
    if (px0 >= px1 || py0 >= py1) {
        return 1;
    }
    if (s->zte && s->ztst == 0) {
        return 1;
    }
    if (f->z <= 0.0) {
        z = 0;
    } else if (f->z >= (double)s->zmax) {
        z = s->zmax;
    } else {
        z = (uint32_t)f->z;
    }
    if (s->ate) {
        int pass;

        switch (s->atst) {
        case 0:
            pass = 0;
            break;
        case 1:
            pass = 1;
            break;
        case 2:
            pass = a < s->aref;
            break;
        case 3:
            pass = a <= s->aref;
            break;
        case 4:
            pass = a == s->aref;
            break;
        case 5:
            pass = a >= s->aref;
            break;
        case 6:
            pass = a > s->aref;
            break;
        default:
            pass = a != s->aref;
            break;
        }
        if (!pass) {
            switch (s->afail) {
            case 0:
                return 1;
            case 1:
                write_z = 0;
                break;
            case 2:
                write_fb = 0;
                break;
            default:
                write_z = 0;
                write_a = 0;
                break;
            }
        }
    }
    m = s->fbmsk | (write_a ? 0 : 0xFF000000) | (s->fpsm == GS_PSMCT24 ? 0xFF000000 : 0);
    if (write_fb && m != 0) {
        return 0;
    }
    if (write_fb) {
        if (s->colclamp) {
            r = clamp255(r);
            g = clamp255(g);
            b = clamp255(b);
        } else {
            r &= 255;
            g &= 255;
            b &= 255;
        }
        if (s->fba) {
            a |= 0x80;
        }
        out = (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)(a & 255) << 24);
    }
    for (y = py0; y < py1; y++) {
        if (!MINE(w, y)) {
            continue;
        }
        w->pixels += (uint32_t)(px1 - px0);
        w->blends += s->abe ? (uint32_t)(px1 - px0) : 0;
        if (write_fb) {
            gs_fill_row(s->fbp, s->fbw, GS_PSMCT32, px0, y, px1 - px0, out);
        }
        if (write_z) {
            gs_fill_row(s->zbp, s->fbw, s->zpsm, px0, y, px1 - px0, z);
        }
    }
    return 1;
}

/* a textured sprite: its q (the last vertex's) is the same all over, so is its filter; each column's u and each
   row's v (wrapped), and their weights, are worked out once, as frag_texel and sample work them out for each
   pixel */
static void tex_sprite(const Setup *s, Worker *w, Frag *f, const Frag *f0, const Frag *f1, int y0, int y1, int px0,
                       int px1, int py0, int py1)
{
    float q = s->fst ? 1.0f : f1->q, iq = q != 0.0f ? 1.0f / q : 0.0f;
    int linear = linear_at(s, q), px, py, i;

    for (px = px0; px < px1; px++) {
        float u = s->fst ? w->col_s[px - px0] : w->col_s[px - px0] * iq * (float)(1 << s->tw);

        i = px - px0;
        if (linear) {
            int fu = (int)floorf((u - 0.5f) * 16.0f);

            w->col_u0[i] = wrap_u(s, fu >> 4);
            w->col_u1[i] = wrap_u(s, (fu >> 4) + 1);
            w->col_au[i] = (uint8_t)(fu & 15);
        } else {
            w->col_u0[i] = wrap_u(s, (int)floorf(u));
        }
    }
    for (py = py0; py < py1; py++) {
        double ty = y1 != y0 ? (double)(py * 16 - y0) / (double)(y1 - y0) : 0.0;
        float v;

        if (!MINE(w, py)) {
            continue;
        }
        f->t = (float)(f0->t + (f1->t - f0->t) * ty);
        v = s->fst ? f->t : f->t * iq * (float)(1 << s->th);
        if (linear) {
            int fv = (int)floorf((v - 0.5f) * 16.0f), v0 = wrap_v(s, fv >> 4), v1 = wrap_v(s, (fv >> 4) + 1);

            for (px = px0; px < px1; px++) {
                i = px - px0;
                shade(s, w, px, py, f,
                      mix4(fetch(s, w->col_u0[i], v0), fetch(s, w->col_u1[i], v0), fetch(s, w->col_u0[i], v1),
                           fetch(s, w->col_u1[i], v1), w->col_au[i], fv & 15));
            }
        } else {
            int v0 = wrap_v(s, (int)floorf(v));

            for (px = px0; px < px1; px++) {
                shade(s, w, px, py, f, fetch(s, w->col_u0[px - px0], v0));
            }
        }
    }
}

static void draw_sprite(const Setup *s, Worker *w, const GSVertex *v)
{
    float *col_s = w->col_s;
    Frag f0, f1, f;
    int x0 = (int)v[0].x - s->ofx, y0 = (int)v[0].y - s->ofy;
    int x1 = (int)v[1].x - s->ofx, y1 = (int)v[1].y - s->ofy;
    int px0, px1, py0, py1, px, py;

    vertex_frag(s, &v[0], &f0);
    vertex_frag(s, &v[1], &f1);
    if (x1 < x0) {
        int t = x0;
        float ts = f0.s;

        x0 = x1;
        x1 = t;
        f0.s = f1.s;
        f1.s = ts;
    }
    if (y1 < y0) {
        int t = y0;
        float tt = f0.t;

        y0 = y1;
        y1 = t;
        f0.t = f1.t;
        f1.t = tt;
    }
    px0 = ceil16(x0);
    px1 = ceil16(x1);
    py0 = ceil16(y0);
    py1 = ceil16(y1);
    if (px0 < s->scax0) {
        px0 = s->scax0;
    }
    if (py0 < s->scay0) {
        py0 = s->scay0;
    }
    if (px1 > s->scax1 + 1) {
        px1 = s->scax1 + 1;
    }
    if (py1 > s->scay1 + 1) {
        py1 = s->scay1 + 1;
    }
    /* flat: the colour, Z and fog of the last vertex */
    f = f1;
    if (!gs_plain && fill_sprite(s, w, &f, px0, px1, py0, py1)) {
        return;
    }
    /* each column's s, worked out once */
    for (px = px0; px < px1; px++) {
        double tx = x1 != x0 ? (double)(px * 16 - x0) / (double)(x1 - x0) : 0.0;

        col_s[px - px0] = (float)(f0.s + (f1.s - f0.s) * tx);
    }
    if (s->tme && !gs_plain) {
        tex_sprite(s, w, &f, &f0, &f1, y0, y1, px0, px1, py0, py1);
        return;
    }
    for (py = py0; py < py1; py++) {
        double ty = y1 != y0 ? (double)(py * 16 - y0) / (double)(y1 - y0) : 0.0;

        if (!MINE(w, py)) {
            continue;
        }
        for (px = px0; px < px1; px++) {
            if (gs_plain) {
                double tx = x1 != x0 ? (double)(px * 16 - x0) / (double)(x1 - x0) : 0.0;

                f.s = (float)(f0.s + (f1.s - f0.s) * tx);
            } else {
                f.s = col_s[px - px0];
            }
            f.t = (float)(f0.t + (f1.t - f0.t) * ty);
            if (!s->fst) {
                f.q = f1.q;
            }
            pixel(s, w, px, py, &f);
        }
    }
}

/* floor(a / b), b > 0 */
static int64_t floor_div(int64_t a, int64_t b)
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

/* draw_triangle's pixels, the same, for less: each row from where its edges say it starts to where they say it
   ends, only the values the primitive uses worked out, and the filter and 1 / q once when q is the same all over */
static void fast_triangle(const Setup *s, Worker *wk, const GSVertex *v, const int64_t *x, const int64_t *y,
                          const Frag *fv, int64_t area, const int *bias, int minx, int maxx, int miny, int maxy)
{
    int need_z = (s->zte && s->ztst >= 2) || !s->zmsk, i, px, py;
    int same_q = s->fst || (fv[0].q == fv[1].q && fv[1].q == fv[2].q);
    float q = s->fst ? 1.0f : fv[0].q, iq = q != 0.0f ? 1.0f / q : 0.0f;
    int linear = s->tme && same_q ? linear_at(s, q) : 0;
    float su = (float)(1 << s->tw), sv = (float)(1 << s->th);
    Frag f;

    memset(&f, 0, sizeof f);
    if (!s->iip) {
        /* flat: the colour of the vertex that drew it, the last */
        f.r = v[2].r;
        f.g = v[2].g;
        f.b = v[2].b;
        f.a = v[2].a;
    }
    for (py = miny; py <= maxy; py++) {
        int64_t Y = (int64_t)py * 16;
        int64_t lo = minx, hi = maxx;

        if (!MINE(wk, py)) {
            continue;
        }
        /* edge i takes the pixels where (x[j] - x[i]) (Y - y[i]) - (y[j] - y[i]) (X - x[i]) + bias[i] >= 0 */
        for (i = 0; i < 3; i++) {
            int j = (i + 1) % 3;
            int64_t dy = y[j] - y[i], c = (x[j] - x[i]) * (Y - y[i]) + dy * x[i] + bias[i];

            if (dy == 0) {
                if (c < 0) {
                    break;
                }
            } else if (dy > 0) { /* c - dy 16 px >= 0 */
                int64_t m = floor_div(c, dy * 16);

                hi = m < hi ? m : hi;
            } else { /* c + (-dy) 16 px >= 0 */
                int64_t m = -floor_div(c, -dy * 16);

                lo = m > lo ? m : lo;
            }
        }
        if (i < 3) {
            continue;
        }
        for (px = (int)lo; px <= (int)hi; px++) {
            int64_t X = (int64_t)px * 16;
            int64_t w[3];
            double l1, l2;

            for (i = 0; i < 3; i++) {
                int j = (i + 1) % 3;

                w[i] = (x[j] - x[i]) * (Y - y[i]) - (y[j] - y[i]) * (X - x[i]);
                if (w[i] + bias[i] < 0) {
                    break;
                }
            }
            if (i < 3) {
                continue;
            }
            l2 = (double)w[0] / (double)area;
            l1 = (double)w[2] / (double)area;
#define LERP3(m) (fv[0].m + (fv[1].m - fv[0].m) * l1 + (fv[2].m - fv[0].m) * l2)
            if (s->iip) {
                f.r = (int)LERP3(r);
                f.g = (int)LERP3(g);
                f.b = (int)LERP3(b);
                f.a = (int)LERP3(a);
            }
            if (s->fge) {
                f.f = (int)LERP3(f);
            }
            if (need_z) {
                f.z = LERP3(z);
            }
            if (s->tme) {
                f.s = (float)LERP3(s);
                f.t = (float)LERP3(t);
                if (same_q) {
                    float u = s->fst ? f.s : f.s * iq * su, t = s->fst ? f.t : f.t * iq * sv;

                    shade(s, wk, px, py, &f, sample_as(s, u, t, linear));
                } else {
                    f.q = (float)LERP3(q);
                    shade(s, wk, px, py, &f, frag_texel(s, &f));
                }
            } else {
                shade(s, wk, px, py, &f, 0);
            }
#undef LERP3
        }
    }
}

static void draw_triangle(const Setup *s, Worker *wk, const GSVertex *v)
{
    int64_t x[3], y[3];
    Frag fv[3];
    int64_t area;
    int i, minx, maxx, miny, maxy, px, py;
    int bias[3];

    for (i = 0; i < 3; i++) {
        x[i] = (int64_t)v[i].x - s->ofx;
        y[i] = (int64_t)v[i].y - s->ofy;
        vertex_frag(s, &v[i], &fv[i]);
    }
    area = (x[1] - x[0]) * (y[2] - y[0]) - (y[1] - y[0]) * (x[2] - x[0]);
    if (area == 0) {
        return;
    }
    if (area < 0) { /* to one winding */
        int64_t t;
        Frag tf;

        t = x[1]; x[1] = x[2]; x[2] = t;
        t = y[1]; y[1] = y[2]; y[2] = t;
        tf = fv[1]; fv[1] = fv[2]; fv[2] = tf;
        area = -area;
    }
    /* the top-left rule: the pixels on a right or bottom edge aren't drawn */
    for (i = 0; i < 3; i++) {
        int j = (i + 1) % 3;
        int64_t dy = y[j] - y[i], dx = x[j] - x[i];

        bias[i] = (dy < 0 || (dy == 0 && dx > 0)) ? 0 : -1;
    }
    minx = (int)((x[0] < x[1] ? (x[0] < x[2] ? x[0] : x[2]) : (x[1] < x[2] ? x[1] : x[2])) + 15) >> 4;
    maxx = (int)(x[0] > x[1] ? (x[0] > x[2] ? x[0] : x[2]) : (x[1] > x[2] ? x[1] : x[2])) >> 4;
    miny = (int)((y[0] < y[1] ? (y[0] < y[2] ? y[0] : y[2]) : (y[1] < y[2] ? y[1] : y[2])) + 15) >> 4;
    maxy = (int)(y[0] > y[1] ? (y[0] > y[2] ? y[0] : y[2]) : (y[1] > y[2] ? y[1] : y[2])) >> 4;
    if (minx < s->scax0) {
        minx = s->scax0;
    }
    if (miny < s->scay0) {
        miny = s->scay0;
    }
    if (maxx > s->scax1) {
        maxx = s->scax1;
    }
    if (maxy > s->scay1) {
        maxy = s->scay1;
    }
    if (!gs_plain) {
        fast_triangle(s, wk, v, x, y, fv, area, bias, minx, maxx, miny, maxy);
        return;
    }
    for (py = miny; py <= maxy; py++) {
        if (!MINE(wk, py)) {
            continue;
        }
        for (px = minx; px <= maxx; px++) {
            int64_t X = (int64_t)px * 16, Y = (int64_t)py * 16;
            int64_t w[3];
            Frag f;
            double l1, l2;

            /* w[i]: the edge from vertex i to the next, as twice the area of the triangle it makes with the pixel */
            for (i = 0; i < 3; i++) {
                int j = (i + 1) % 3;

                w[i] = (x[j] - x[i]) * (Y - y[i]) - (y[j] - y[i]) * (X - x[i]);
                if (w[i] + bias[i] < 0) {
                    break;
                }
            }
            if (i < 3) {
                continue;
            }
            /* vertex 2's weight is the edge 0-1's, and so round. Each value goes from vertex 0's by the other two's
               weights, so one the three share comes out exact: a Z test against a plane of one Z passes. */
            l2 = (double)w[0] / (double)area;
            l1 = (double)w[2] / (double)area;
#define LERP3(m) (fv[0].m + (fv[1].m - fv[0].m) * l1 + (fv[2].m - fv[0].m) * l2)
            if (s->iip) {
                f.r = (int)LERP3(r);
                f.g = (int)LERP3(g);
                f.b = (int)LERP3(b);
                f.a = (int)LERP3(a);
            } else {
                /* flat: the colour of the vertex that drew it, the last */
                const GSVertex *last = &v[2];

                f.r = last->r;
                f.g = last->g;
                f.b = last->b;
                f.a = last->a;
            }
            f.f = (int)LERP3(f);
            f.z = LERP3(z);
            f.s = (float)LERP3(s);
            f.t = (float)LERP3(t);
            f.q = (float)LERP3(q);
#undef LERP3
            pixel(s, wk, px, py, &f);
        }
    }
}

static void draw_line(const Setup *s, Worker *w, const GSVertex *v)
{
    Frag f0, f1, f;
    int x0 = (int)v[0].x - s->ofx, y0 = (int)v[0].y - s->ofy;
    int x1 = (int)v[1].x - s->ofx, y1 = (int)v[1].y - s->ofy;
    int dx = x1 - x0, dy = y1 - y0;
    int steps, i;

    vertex_frag(s, &v[0], &f0);
    vertex_frag(s, &v[1], &f1);
    steps = (abs(dx) > abs(dy) ? abs(dx) : abs(dy)) >> 4;
    if (!s->iip) {
        f0.r = f1.r;
        f0.g = f1.g;
        f0.b = f1.b;
        f0.a = f1.a;
    }
    /* the last pixel isn't drawn */
    for (i = 0; i < steps; i++) {
        double t = (double)i / (double)steps;
        int px = (x0 + (int)(dx * t) + 8) >> 4, py = (y0 + (int)(dy * t) + 8) >> 4;

        if (!MINE(w, py)) {
            continue;
        }
        lerp_frag(&f0, &f1, t, &f, 1);
        pixel(s, w, px, py, &f);
    }
}

static void draw_prim(int type, const Setup *s, Worker *w, const GSVertex *v)
{
    switch (type) {
    case GS_POINT: {
        Frag f;
        int py = ((int)v[0].y - s->ofy + 8) >> 4;

        if (MINE(w, py)) {
            vertex_frag(s, &v[0], &f);
            pixel(s, w, ((int)v[0].x - s->ofx + 8) >> 4, py, &f);
        }
        break;
    }
    case GS_LINE:
    case GS_LINESTRIP:
        draw_line(s, w, v);
        break;
    case GS_TRI:
    case GS_TRISTRIP:
    case GS_TRIFAN:
        draw_triangle(s, w, v);
        break;
    case GS_SPRITE:
        draw_sprite(s, w, v);
        break;
    }
}

static void counts(const Worker *w)
{
    gs_prof.pixels += w->pixels;
    gs_prof.texels += w->texels;
    gs_prof.blends += w->blends;
}

/* ---- the batch: primitives kept and drawn on several threads at once ----

   Each thread draws every primitive of the batch that reaches its rows, in order, in those rows alone (MINE; a
   run of whole bands, deal_rows), so a pixel goes through the same primitives in the same order as when they're
   drawn one by one. That holds while no two threads touch the
   same memory in an order that matters, which the batch keeps by the GS's 8 KB pages: a primitive that reads a
   page the batch writes (its texture), writes one the batch reads, or writes one the batch writes through another
   buffer (another base, width or format, so another thread may own a word), has the batch drawn first. So does
   anything else that reads or writes the GS's memory (gs_draw_touch). */

#define PAGES 512 /* the GS's 4 MB in 8 KB pages */
#define BATCH_MAX 8192
#define CLUTS_MAX 256

typedef GSPages PageSet;

/* A primitive's page sets have a few pages, in one or two of the set's eight words: so each set goes with a mask of
   its words that have pages (bit i, bits[i]), and the work on it looks at those words alone. */

/* the lowest page of word b (b != 0) */
static inline int low_page(uint64_t b)
{
#if UINTPTR_MAX > 0xFFFFFFFFu
    return __builtin_ctzll(b);
#else
    uint32_t lo = (uint32_t)b;

    return lo != 0 ? __builtin_ctz(lo) : 32 + __builtin_ctz((uint32_t)(b >> 32));
#endif
}

/* the mask of p's words that have pages */
static unsigned words_of(const PageSet *p)
{
    unsigned m = 0;
    int i;

    for (i = 0; i < PAGES / 64; i++) {
        m |= (p->bits[i] != 0) << i;
    }
    return m;
}

typedef GSPrim Entry;

/* the batch's rows dealt out in bands of 8, so many to a thread that each has as much work, as the primitives'
   boxes guess it: cut[k] to cut[k + 1] - 1 are thread k's */
#define BAND 8
static uint64_t band_cost[2048 / BAND + 2];
static int cut[WORK_MAX + 1];

static Entry *batch;
static int batch_n;
static PageSet batch_read, batch_write;
static unsigned batch_read_w, batch_write_w; /* their words */
static uint32_t page_key[PAGES]; /* the buffer (base, width, format) that writes each page the batch writes */
static uint16_t (*cluts)[512];
static int cluts_n;
static uint32_t clut_gen_kept;
static Worker workers[WORK_MAX];

/* ---- the textures decoded ----

   A texture is kept decoded, its texels in rows: a CLUT format's as their indices (each primitive's palette, made
   from its CLUT, gives their colours), another's as colours. It's decoded in tiles of 32 by 32 as primitives want
   them, and a tile again once a page it lies in has been written since (page_stamp). A primitive that reads what
   it writes reads the memory itself, as do all with gs_plain. */

#define TILE GS_TILE
#define TEXTURES_MAX 128
static size_t textures_room = 64 << 20; /* the decoded textures' room (gs_draw_room) */
#define PALETTES_MAX 256

typedef GSTexture Texture;

static Texture textures[TEXTURES_MAX];
static int textures_n;
static size_t texture_bytes;
static uint32_t page_stamp[PAGES], stamp_now = 1, used_now, batch_serial;

/* the palettes the batch's primitives take, the last one's key */
static uint32_t (*palettes)[256];
static int palettes_n;
static uint32_t palette_key[5];

/* the transfers from the host whose rectangle starts at a buffer's corner, by their data's id, while nothing else
   has written their pages: a texture that is one of them is known by its texels, and kept as long as it can be
   (the game streams a few textures through the same memory each frame) */
#define TRANSFERS_MAX 16
typedef struct {
    uint32_t bp, bw, psm;
    int w, h;
    uint64_t id;
    PageSet pages;
} Transfer;
static Transfer transfers[TRANSFERS_MAX];
static int transfers_n;

/* the transfers' pages together, and their words; transfers_kept 0 when the transfers have changed since */
static PageSet transfers_pages;
static unsigned transfers_w;
static int transfers_kept;

/* pages p written (its words m) */
static void written(const PageSet *p, unsigned m)
{
    unsigned w;
    int i, k;

    if (transfers_n > 0) {
        if (!transfers_kept) {
            memset(&transfers_pages, 0, sizeof transfers_pages);
            for (k = 0; k < transfers_n; k++) {
                for (i = 0; i < PAGES / 64; i++) {
                    transfers_pages.bits[i] |= transfers[k].pages.bits[i];
                }
            }
            transfers_w = words_of(&transfers_pages);
            transfers_kept = 1;
        }
        for (w = m & transfers_w; w != 0; w &= w - 1) {
            i = __builtin_ctz(w);
            if (p->bits[i] & transfers_pages.bits[i]) {
                break;
            }
        }
        if (w != 0) { /* (p meets one of them) */
            for (k = 0; k < transfers_n; k++) {
                for (i = 0; i < PAGES / 64; i++) {
                    if (p->bits[i] & transfers[k].pages.bits[i]) {
                        transfers[k--] = transfers[--transfers_n];
                        break;
                    }
                }
            }
            transfers_kept = 0;
        }
    }
    stamp_now++;
    for (; m != 0; m &= m - 1) {
        uint64_t bits;

        i = __builtin_ctz(m);
        for (bits = p->bits[i]; bits; bits &= bits - 1) {
            page_stamp[i * 64 + low_page(bits)] = stamp_now;
        }
    }
}

/* with a GPU renderer: the pages it has drawn in since gs_mem last had them; those gs_mem has newer than it */
static PageSet gpu_pages, cpu_pages;

/* pages p of gs_mem made current: the batch drawn, and what the renderer drew there read back */
static void from_gpu(const PageSet *p)
{
    PageSet both;
    int i, any = 0, prev;

    for (i = 0; i < PAGES / 64; i++) {
        both.bits[i] = p->bits[i] & gpu_pages.bits[i];
        any |= both.bits[i] != 0;
    }
    if (!any) {
        return;
    }
    gs_draw_flush();
    prev = gs_prof_enter(GS_PROF_GPU);
    gs_renderer->read_back(&both);
    gs_prof_leave(prev);
    for (i = 0; i < PAGES / 64; i++) {
        gpu_pages.bits[i] &= ~both.bits[i];
    }
}

static int clut_format(uint32_t psm)
{
    return psm == GS_PSMT8 || psm == GS_PSMT8H || psm == GS_PSMT4 || psm == GS_PSMT4HL || psm == GS_PSMT4HH;
}

/* the texels from lo to hi along an axis of size n that wrapping (mode, its region rlo, rhi) gives, into *a and
   *b, the kept size w; for all of them, 0 and w - 1 */
static void wrap_range(double lo, double hi, int n, int mode, int rlo, int rhi, int w, int *a, int *b)
{
    int i0, i1;

    *a = 0;
    *b = w - 1;
    if (!(lo >= -65536.0 && hi <= 65536.0)) {
        return;
    }
    i0 = (int)floor(lo) - 2;
    i1 = (int)floor(hi) + 2;
    switch (mode) {
    case 0:
        if (i0 >= 0 && i1 < n) {
            *a = i0;
            *b = i1;
        }
        break;
    case 1:
        *a = i0 < 0 ? 0 : i0 >= n ? n - 1 : i0;
        *b = i1 < 0 ? 0 : i1 >= n ? n - 1 : i1;
        break;
    case 2:
        *a = i0 < rlo ? rlo : i0 > rhi ? rhi : i0;
        *b = i1 < rlo ? rlo : i1 > rhi ? rhi : i1;
        if (*a > *b) {
            int t = *a;

            *a = *b;
            *b = t;
        }
        break;
    }
}

/* the texels a primitive may read, before wrapping, as s and t (in texels) at its vertices: 0 when it can't say */
static int read_box(const Setup *s, int type, const GSVertex *v, double *u0, double *v0, double *u1, double *v1)
{
    int n = type == GS_SPRITE ? 2 : type >= GS_TRI && type <= GS_TRIFAN ? 3 : 0, i;
    float q = 1.0f;

    if (n == 0) {
        return 0;
    }
    *u0 = *v0 = 1e30;
    *u1 = *v1 = -1e30;
    for (i = 0; i < n; i++) {
        double u, t;

        if (s->fst) {
            u = (float)v[i].u / 16.0f;
            t = (float)v[i].v / 16.0f;
        } else {
            /* a sprite's q is its last vertex's; a triangle's in the hull of s / q */
            q = type == GS_SPRITE ? v[1].q : v[i].q;
            if (!(q > 0.0f)) {
                return 0;
            }
            u = (double)v[i].s / q * (double)(1 << s->tw);
            t = (double)v[i].t / q * (double)(1 << s->th);
        }
        *u0 = u < *u0 ? u : *u0;
        *u1 = u > *u1 ? u : *u1;
        *v0 = t < *v0 ? t : *v0;
        *v1 = t > *v1 ? t : *v1;
    }
    /* the rounding of each pixel's sums */
    *u0 -= 1.0 + fabs(*u0) * 1e-4;
    *v0 -= 1.0 + fabs(*v0) * 1e-4;
    *u1 += 1.0 + fabs(*u1) * 1e-4;
    *v1 += 1.0 + fabs(*v1) * 1e-4;
    return 1;
}

/* the textures stay where they are (a batch's primitives point at them); a free one has no texels */
static void texture_drop(Texture *t)
{
    free(t->texels);
    free(t->stamp);
    free(t->pages);
    free(t->fresh);
    memset(t, 0, sizeof *t);
}

static void texture_free(Texture *t)
{
    if (t->gpu != NULL && gs_renderer != NULL) {
        gs_renderer->texture_gone(t);
    }
    texture_bytes -= (size_t)t->w * (size_t)t->h * (t->indices ? 1 : 4);
    texture_drop(t);
    textures_n--;
}

/* a new texture's room: the one least lately wanted given up (the batch drawn first if it reads it) */
static int texture_room(size_t bytes)
{
    while (textures_n > 0 && (textures_n == TEXTURES_MAX || texture_bytes + bytes > textures_room)) {
        Texture *old = NULL;
        int i;

        for (i = 0; i < TEXTURES_MAX; i++) {
            if (textures[i].texels != NULL && (old == NULL || textures[i].used < old->used)) {
                old = &textures[i];
            }
        }
        if (old->serial == batch_serial && batch_n > 0) {
            gs_draw_flush();
        }
        texture_free(old);
    }
    return bytes <= textures_room;
}

static Texture *texture_new(const Setup *s, uint32_t texa, int w, int h)
{
    int indices = clut_format(s->tpsm), tiles = (w / TILE) * (h / TILE), i;
    size_t bytes = (size_t)w * (size_t)h * (indices ? 1 : 4);
    Texture *t;

    if (!texture_room(bytes)) {
        return NULL;
    }
    for (t = textures; t->texels != NULL; t++) {
    }
    t->tbp = s->tbp;
    t->tbw = s->tbw;
    t->tpsm = s->tpsm;
    t->texa = texa;
    t->w = w;
    t->h = h;
    t->indices = indices;
    t->texels = malloc(bytes);
    t->stamp = calloc((size_t)tiles, sizeof *t->stamp);
    t->pages = malloc((size_t)tiles * 2 * sizeof *t->pages);
    t->fresh = calloc((size_t)tiles, 1);
    if (t->texels == NULL || t->stamp == NULL || t->pages == NULL || t->fresh == NULL) {
        texture_drop(t);
        return NULL;
    }
    for (i = 0; i < tiles; i++) {
        int x = (i % (w / TILE)) * TILE, y = (i / (w / TILE)) * TILE, k, found = 0;
        PageSet ps;

        memset(&ps, 0, sizeof ps);
        gs_pages(&ps, s->tbp, s->tbw, s->tpsm, x, y, x + TILE - 1, y + TILE - 1);
        for (k = 0; k < PAGES / 64; k++) {
            uint64_t bits = ps.bits[k];

            while (bits) {
                if (found == 2) { /* more than two: it can't be kept */
                    texture_drop(t);
                    return NULL;
                }
                t->pages[i * 2 + found++] = (uint16_t)(k * 64 + low_page(bits));
                bits &= bits - 1;
            }
        }
        if (found == 1) {
            t->pages[i * 2 + 1] = t->pages[i * 2];
        }
    }
    texture_bytes += bytes;
    textures_n++;
    return t;
}

static void decode_tile(Texture *t, const Setup *s, int tile)
{
    int x0 = (tile % (t->w / TILE)) * TILE, y0 = (tile / (t->w / TILE)) * TILE, x, y;

    if (gs_renderer != NULL) {
        PageSet ps;

        memset(&ps, 0, sizeof ps);
        ps.bits[t->pages[tile * 2] >> 6] |= 1ull << (t->pages[tile * 2] & 63);
        ps.bits[t->pages[tile * 2 + 1] >> 6] |= 1ull << (t->pages[tile * 2 + 1] & 63);
        from_gpu(&ps);
        t->fresh_n += !t->fresh[tile];
        t->fresh[tile] = 1;
    }

    if (t->indices) {
        gs_read_tile(t->tbp, t->tbw, t->tpsm, x0, y0, TILE, (uint8_t *)t->texels + y0 * t->w + x0, t->w);
    } else {
        uint32_t *at = (uint32_t *)t->texels + y0 * t->w + x0;

        gs_read_tile(t->tbp, t->tbw, t->tpsm, x0, y0, TILE, at, t->w);
        /* the colours as fetch_mem makes them */
        for (y = 0; y < TILE; y++) {
            uint32_t *row = at + y * t->w;

            switch (t->tpsm) {
            case GS_PSMCT24:
                for (x = 0; x < TILE; x++) {
                    row[x] |= (s->aem && row[x] == 0) ? 0 : (uint32_t)s->ta0 << 24;
                }
                break;
            case GS_PSMCT16:
            case GS_PSMCT16S:
                for (x = 0; x < TILE; x++) {
                    row[x] = expand16(s, row[x]);
                }
                break;
            }
        }
    }
    t->stamp[tile] = stamp_now;
}

/* the primitive's palette: its CLUT's colours for each index */
static const uint32_t *palette(const Setup *s)
{
    int t4 = s->tpsm == GS_PSMT4 || s->tpsm == GS_PSMT4HL || s->tpsm == GS_PSMT4HH, n = t4 ? 16 : 256, i;
    uint32_t off = !t4 ? 0 : (s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24) ? (s->csa & 15) * 16 : s->csa * 16;
    uint32_t key[5];
    uint32_t *pal;

    key[0] = gs.clut_gen;
    key[1] = s->cpsm;
    key[2] = off;
    key[3] = (uint32_t)n;
    key[4] = s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24 ? 0 : (uint32_t)(s->ta0 | s->ta1 << 8 | s->aem << 16);
    if (palettes_n > 0 && memcmp(key, palette_key, sizeof key) == 0) {
        return palettes[palettes_n - 1];
    }
    pal = palettes[palettes_n++];
    for (i = 0; i < n; i++) {
        pal[i] = clut_colour(s, off + (uint32_t)i);
    }
    memcpy(palette_key, key, sizeof key);
    return pal;
}

void gs_draw_transferred(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int w, int h, uint64_t id)
{
    Transfer *r;

    if (x != 0 || y != 0 || gs_plain) {
        return;
    }
    if (transfers_n == TRANSFERS_MAX) {
        memmove(transfers, transfers + 1, sizeof transfers - sizeof transfers[0]);
        transfers_n--;
    }
    r = &transfers[transfers_n++];
    transfers_kept = 0;
    r->bp = bp;
    r->bw = bw;
    r->psm = psm;
    r->w = w;
    r->h = h;
    r->id = id;
    memset(&r->pages, 0, sizeof r->pages);
    gs_pages(&r->pages, bp, bw, psm, 0, 0, w - 1, h - 1);
}

/* the id of the transfer texture s (w by h kept) is, or 0 */
static uint64_t transferred(const Setup *s, int w, int h)
{
    int k;

    for (k = transfers_n - 1; k >= 0; k--) {
        const Transfer *r = &transfers[k];

        if (r->bp == s->tbp && r->bw == s->tbw && r->psm == s->tpsm && r->w == w && r->h == h) {
            return r->id;
        }
    }
    return 0;
}

/* s's texture, decoded as far as the primitive reads it, into s; or nothing, s reading the memory */
static void tex_find(Setup *s, int type, const GSVertex *v)
{
    int n = 1 << s->tw, m = 1 << s->th, w, h, a, b, c, d, tx, ty;
    uint32_t texa = 0;
    double u0, v0, u1, v1;
    Texture *t = NULL;
    uint64_t content;
    int i;

    /* the texels wrapping reaches, in whole tiles */
    w = s->wms == 3 ? (s->minu | s->maxu) + 1 : s->wms == 2 ? (s->minu > s->maxu ? s->minu : s->maxu) + 1 : 0;
    h = s->wmt == 3 ? (s->minv | s->maxv) + 1 : s->wmt == 2 ? (s->minv > s->maxv ? s->minv : s->maxv) + 1 : 0;
    w = (w > n ? w : n) + TILE - 1;
    h = (h > m ? h : m) + TILE - 1;
    w -= w % TILE;
    h -= h % TILE;
    if (s->tpsm == GS_PSMCT24 || s->tpsm == GS_PSMCT16 || s->tpsm == GS_PSMCT16S) {
        texa = (uint32_t)(s->ta0 | s->ta1 << 8 | s->aem << 16 | 1 << 24);
    }
    content = transferred(s, w, h);
    for (i = 0; i < TEXTURES_MAX; i++) {
        Texture *k = &textures[i];

        if (k->texels != NULL && k->content == content && (content != 0 || (k->tbp == s->tbp && k->tbw == s->tbw)) &&
            k->tpsm == s->tpsm && k->texa == texa && k->w == w && k->h == h) {
            t = k;
            break;
        }
    }
    if (t == NULL) {
        if ((t = texture_new(s, texa, w, h)) == NULL) {
            return;
        }
        if (content != 0) { /* decoded whole, once */
            t->content = content;
            for (i = 0; i < (w / TILE) * (h / TILE); i++) {
                decode_tile(t, s, i);
            }
        }
    }
    if (content != 0) {
        a = c = TILE;
        b = d = 0; /* (no tile decoded again) */
    } else if (read_box(s, type, v, &u0, &v0, &u1, &v1)) {
        wrap_range(u0, u1, n, s->wms, s->minu, s->maxu, w, &a, &b);
        wrap_range(v0, v1, m, s->wmt, s->minv, s->maxv, h, &c, &d);
    } else {
        a = c = 0;
        b = w - 1;
        d = h - 1;
    }
    for (ty = c / TILE; ty <= d / TILE; ty++) {
        for (tx = a / TILE; tx <= b / TILE; tx++) {
            int tile = ty * (w / TILE) + tx;
            uint32_t st = t->stamp[tile];

            if (st == 0 || page_stamp[t->pages[tile * 2]] > st || page_stamp[t->pages[tile * 2 + 1]] > st) {
                decode_tile(t, s, tile);
            }
        }
    }
    t->used = ++used_now;
    t->serial = batch_serial;
    s->tex_w = w;
    s->texture = t;
    if (t->indices) {
        s->tex8 = t->texels;
        s->pal = palette(s);
    } else {
        s->tex32 = t->texels;
    }
}

static int vertices(int type)
{
    switch (type) {
    case GS_POINT:
        return 1;
    case GS_LINE:
    case GS_LINESTRIP:
    case GS_SPRITE:
        return 2;
    default:
        return 3;
    }
}

/* gs_pages, returning the mask of the words it added pages to */
static inline unsigned box_pages(GSPages *p, uint32_t bp, uint32_t bw, uint32_t psm, int x0, int y0, int x1, int y1)
{
    int pw, ph, per_row, base = (int)(bp >> 5), extra = (bp & 31) != 0, px, py;
    unsigned m = 0;

    /* the page's size as shifts: a division is a call on the MiSTer's and the 3DS's ARMs */
    switch (psm) {
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        pw = 6; /* 64 by 64 */
        ph = 6;
        break;
    case GS_PSMT8:
        pw = 7; /* 128 by 64 */
        ph = 6;
        break;
    case GS_PSMT4:
        pw = 7; /* 128 by 128 */
        ph = 7;
        break;
    default: /* the 32-bit formats and the ones kept in their words (T8H, T4HL, T4HH): 64 by 32 */
        pw = 6;
        ph = 5;
        break;
    }
    per_row = (int)(bw * 64 >> pw);
    if (per_row < 1) {
        per_row = 1;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > 2047 || y1 > 2047 || x1 < x0 || y1 < y0) {
        /* the transfer wraps (or the rectangle's odd): all of it */
        memset(p, 0xFF, sizeof *p);
        return (1u << (PAGES / 64)) - 1;
    }
    for (py = y0 >> ph; py <= y1 >> ph; py++) {
        for (px = x0 >> pw; px <= (x1 >> pw) + extra; px++) {
            int page = (base + py * per_row + px) & (PAGES - 1);

            p->bits[page >> 6] |= 1ull << (page & 63);
            m |= 1u << (page >> 6);
        }
    }
    return m;
}

void gs_pages(GSPages *p, uint32_t bp, uint32_t bw, uint32_t psm, int x0, int y0, int x1, int y1)
{
    box_pages(p, bp, bw, psm, x0, y0, x1, y1);
}

/* whether a and b share a page, in words m (those of a, or of b, or of both) */
static int meets(const PageSet *a, const PageSet *b, unsigned m)
{
    for (; m != 0; m &= m - 1) {
        int i = __builtin_ctz(m);

        if (a->bits[i] & b->bits[i]) {
            return 1;
        }
    }
    return 0;
}

/* b's pages, in its words m, added to a */
static void merge(PageSet *a, const PageSet *b, unsigned m)
{
    for (; m != 0; m &= m - 1) {
        int i = __builtin_ctz(m);

        a->bits[i] |= b->bits[i];
    }
}

/* the pages of a (its words m) that the batch writes through another buffer than key */
static int other_writer(const PageSet *a, unsigned m, uint32_t key)
{
    for (m &= batch_write_w; m != 0; m &= m - 1) {
        int i = __builtin_ctz(m);
        uint64_t both;

        for (both = a->bits[i] & batch_write.bits[i]; both; both &= both - 1) {
            if (page_key[i * 64 + low_page(both)] != key) {
                return 1;
            }
        }
    }
    return 0;
}

static void set_keys(const PageSet *a, unsigned m, uint32_t key)
{
    for (; m != 0; m &= m - 1) {
        int i = __builtin_ctz(m);
        uint64_t bits;

        for (bits = a->bits[i]; bits; bits &= bits - 1) {
            page_key[i * 64 + low_page(bits)] = key;
        }
    }
}

static void batch_job(void *arg, int id, int n)
{
    Worker *w = &workers[id];
    int i;

    (void)arg;
    (void)n;
    w->y0 = cut[id];
    w->y1 = cut[id + 1];
    w->pixels = 0;
    w->texels = 0;
    w->blends = 0;
    for (i = 0; i < batch_n; i++) {
        if (batch[i].y1 > w->y0 && batch[i].y0 < w->y1) {
            draw_prim(batch[i].type, &batch[i].s, w, batch[i].v);
        }
    }
}

static void deal_rows(int n)
{
    int lo = 1 << 30, hi = 0, i, b, k;
    uint64_t total = 0, acc = 0;

    for (i = 0; i < batch_n; i++) {
        lo = batch[i].y0 < lo ? batch[i].y0 : lo;
        hi = batch[i].y1 > hi ? batch[i].y1 : hi;
    }
    if (lo > hi) { /* (no primitives) */
        lo = hi;
    }
    lo /= BAND;
    hi = (hi + BAND - 1) / BAND;
    memset(band_cost + lo, 0, sizeof *band_cost * (size_t)(hi - lo));
    for (i = 0; i < batch_n; i++) {
        const Entry *e = &batch[i];

        for (b = e->y0 / BAND; b * BAND < e->y1; b++) {
            int r0 = b * BAND > e->y0 ? b * BAND : e->y0, r1 = (b + 1) * BAND < e->y1 ? (b + 1) * BAND : e->y1;

            band_cost[b] += (uint64_t)(r1 - r0) * (uint64_t)e->cost;
        }
    }
    for (b = lo; b < hi; b++) {
        total += band_cost[b];
    }
    cut[0] = -(1 << 30);
    for (k = 1, b = lo; k < n; k++) {
        while (b < hi && acc * (uint64_t)n < total * (uint64_t)k) {
            acc += band_cost[b++];
        }
        cut[k] = b * BAND;
    }
    cut[n] = 1 << 30;
}

static void flush_job(void *data, size_t n)
{
    (void)data;
    (void)n;
    gs_draw_flush();
}

void gs_draw_flush(void)
{
    int prev, i;

    if (gs_pipe_away()) {
        gs_pipe_post(flush_job, NULL, 0);
        return;
    }
    if (gs_native != NULL) {
        gs_native->flush();
        return;
    }
    if (batch_n == 0) {
        return;
    }
    prev = gs_prof_enter(GS_PROF_DRAW);
    gs_prof.batches++;
    if (gs_renderer != NULL) {
        gs_prof_enter(GS_PROF_GPU);
        if (words_of(&cpu_pages) != 0) {
            gs_renderer->written(&cpu_pages);
            memset(&cpu_pages, 0, sizeof cpu_pages);
        }
        gs_renderer->draw(batch, batch_n, (const uint32_t (*)[256])palettes, palettes_n);
    } else {
        deal_rows(work_threads());
        work_run(batch_job, NULL);
        for (i = 0; i < work_threads(); i++) {
            counts(&workers[i]);
        }
    }
    batch_n = 0;
    cluts_n = 0;
    palettes_n = 0;
    batch_serial++;
    memset(&batch_read, 0, sizeof batch_read);
    memset(&batch_write, 0, sizeof batch_write);
    batch_read_w = batch_write_w = 0;
    gs_prof_leave(prev);
}

static void sync_job(void *arg)
{
    (void)arg;
    gs_draw_sync();
}

void gs_draw_sync(void)
{
    if (gs_pipe_away()) {
        gs_pipe_call(sync_job, NULL);
        return;
    }
    gs_draw_flush();
    if (gs_native != NULL && gs_native->settle != NULL) {
        gs_native->settle();
    }
    if (gs_renderer != NULL) {
        from_gpu(&gpu_pages);
    }
}

/* the primitive drawn now, on this thread alone */
static void draw_now(int type, Setup *s, const GSVertex *v)
{
    Worker w;

    w.y0 = -(1 << 30);
    w.y1 = 1 << 30;
    w.pixels = 0;
    w.texels = 0;
    w.blends = 0;
    draw_prim(type, s, &w, v);
    counts(&w);
}

/* the shadow renderer (gs_draw_shadow) */
static uint8_t *shadow_mem;     /* its memory */
static PageSet shadow_newer;    /* the pages it has newer than gs_mem */
static unsigned shadow_untextured, shadow_tiles;

static void shadow_pages(uint8_t *to, const uint8_t *from, const PageSet *ps)
{
    int i;

    for (i = 0; i < PAGES; i++) {
        if (ps->bits[i >> 6] >> (i & 63) & 1) {
            memcpy(to + i * 8192, from + i * 8192, 8192);
        }
    }
}

static void shadow_draw(const GSPrim *p, int n, const uint32_t (*pals)[256], int npal)
{
    static uint8_t *saved;
    int i;

    (void)npal;
    if (saved == NULL) {
        saved = malloc(GS_MEM_SIZE);
        if (saved == NULL) {
            host_fatal("gs: no memory for the shadow renderer");
        }
    }
    /* the textures' copies brought up to date from their fresh tiles */
    for (i = 0; i < n; i++) {
        GSTexture *t = p[i].s.texture;
        int tiles, k, row, bpp;

        if (t == NULL) {
            shadow_untextured += p[i].s.tme;
            continue;
        }
        bpp = t->indices ? 1 : 4;
        if (t->gpu == NULL) {
            t->gpu = calloc((size_t)t->w * (size_t)t->h, bpp);
            if (t->gpu == NULL) {
                host_fatal("gs: no memory for the shadow renderer");
            }
        }
        tiles = (t->w / TILE) * (t->h / TILE);
        for (k = 0; k < tiles; k++) {
            int x0 = (k % (t->w / TILE)) * TILE, y0 = (k / (t->w / TILE)) * TILE;

            if (!t->fresh[k]) {
                continue;
            }
            t->fresh[k] = 0;
            shadow_tiles++;
            for (row = y0; row < y0 + TILE; row++) {
                size_t at = ((size_t)row * t->w + x0) * bpp;

                memcpy((uint8_t *)t->gpu + at, (const uint8_t *)t->texels + at, TILE * bpp);
            }
        }
        t->fresh_n = 0;
    }
    /* drawn into its memory with the software renderer, gs_mem kept aside */
    memcpy(saved, gs_mem, GS_MEM_SIZE);
    memcpy(gs_mem, shadow_mem, GS_MEM_SIZE);
    for (i = 0; i < n; i++) {
        Setup s = p[i].s;

        if (s.texture != NULL) {
            s.tex8 = s.texture->indices ? s.texture->gpu : NULL;
            s.tex32 = s.texture->indices ? NULL : s.texture->gpu;
            s.pal = s.palette >= 0 ? pals[s.palette] : NULL;
        }
        draw_now(p[i].type, &s, p[i].v);
    }
    memcpy(shadow_mem, gs_mem, GS_MEM_SIZE);
    memcpy(gs_mem, saved, GS_MEM_SIZE);
    /* what it drew is stale in gs_mem until it's read back: spoilt there, to show a read that missed it */
    merge(&shadow_newer, &batch_write, batch_write_w);
    for (i = 0; i < PAGES; i++) {
        if (shadow_newer.bits[i >> 6] >> (i & 63) & 1) {
            memset(gs_mem + i * 8192, 0xA5, 8192);
        }
    }
}

static void shadow_read_back(const GSPages *ps)
{
    int i;

    shadow_pages(gs_mem, shadow_mem, ps);
    for (i = 0; i < PAGES / 64; i++) {
        shadow_newer.bits[i] &= ~ps->bits[i];
    }
}

static void shadow_written(const GSPages *ps)
{
    shadow_pages(shadow_mem, gs_mem, ps);
}

static void shadow_texture_gone(GSTexture *t)
{
    free(t->gpu);
    t->gpu = NULL;
}

static const GSRenderer shadow = { shadow_draw, shadow_read_back, shadow_written, shadow_texture_gone };

static void shadow_report(void)
{
    host_log("gs: the shadow renderer took %u tiles; %u textured primitives had no texture kept", shadow_tiles,
             shadow_untextured);
}

void gs_draw_shadow(void)
{
    shadow_mem = calloc(1, GS_MEM_SIZE);
    if (shadow_mem == NULL) {
        host_fatal("gs: no memory for the shadow renderer");
    }
    memcpy(shadow_mem, gs_mem, GS_MEM_SIZE);
    gs_renderer = &shadow;
    atexit(shadow_report);
}

void gs_draw_room(size_t bytes)
{
    textures_room = bytes;
}

uint32_t gs_draw_stamp(const GSPages *p)
{
    uint32_t newest = 0;
    int i;

    for (i = 0; i < PAGES / 64; i++) {
        uint64_t bits = p->bits[i];

        while (bits) {
            uint32_t st = page_stamp[i * 64 + low_page(bits)];

            newest = st > newest ? st : newest;
            bits &= bits - 1;
        }
    }
    return newest;
}

void gs_draw_touch(const GSPages *p, int write)
{
    unsigned m = words_of(p);

    if (batch_n > 0 && (meets(p, &batch_write, m & batch_write_w) || (write && meets(p, &batch_read, m & batch_read_w)))) {
        gs_draw_flush();
    }
    if (gs_renderer != NULL) {
        from_gpu(p);
        if (write) {
            merge(&cpu_pages, p, m);
        }
    }
    if (write) {
        written(p, m);
    }
}

/* the last primitive's state, its Setup and its texture's pages (rd_ok once worked out): the next ones mostly draw
   with the same */
static struct {
    int ok, rd_ok;
    uint32_t prim;
    GSContext ctx;
    uint64_t texa, fogcol, dthe, dimx, colclamp, pabe;
    Setup s;
    PageSet rd;
    unsigned rd_w;
} last;

void gs_draw(int type, const GSVertex *v, const GSDrawState *st)
{
    Setup plain, *s;
    PageSet rd, fb, zb, all;
    unsigned rd_w, fb_w, zb_w = 0, all_w;
    uint32_t fkey, zkey;
    int i, n = vertices(type), x0, y0, x1, y1, alone, same, slot;

    if (batch == NULL && !gs_plain) {
        gs_mem_tables();
        batch = malloc(sizeof *batch * BATCH_MAX);
        cluts = malloc(sizeof *cluts * CLUTS_MAX);
        palettes = malloc(sizeof *palettes * PALETTES_MAX);
        if (batch == NULL || cluts == NULL || palettes == NULL) {
            gs_plain = 1;
            gs_renderer = NULL;
        } else if (gs_renderer == NULL && gs_threads != 1 && work_start(gs_threads) <= 1) {
            gs_threads = 1;
        }
    }
    /* its Setup made where the batch keeps it, a copy of the last one's mostly */
    slot = batch_n;
    s = gs_plain ? &plain : &batch[slot].s;
    same = last.ok && st->prim == last.prim && st->texa == last.texa && st->fogcol == last.fogcol &&
           st->dthe == last.dthe && st->dimx == last.dimx && st->colclamp == last.colclamp && st->pabe == last.pabe &&
           memcmp(st->ctx, &last.ctx, sizeof last.ctx) == 0;
    if (same) {
        *s = last.s;
    } else {
        setup(s, st);
        last.ok = 1;
        last.rd_ok = 0;
        last.prim = st->prim;
        last.ctx = *st->ctx;
        last.texa = st->texa;
        last.fogcol = st->fogcol;
        last.dthe = st->dthe;
        last.dimx = st->dimx;
        last.colclamp = st->colclamp;
        last.pabe = st->pabe;
        last.s = *s;
    }
    s->clut = gs.clut;
    if (gs_plain) {
        draw_now(type, s, v);
        return;
    }
    /* the pixels it may touch: its vertices' box, a pixel wider, in the scissor */
    x0 = y0 = 1 << 30;
    x1 = y1 = -(1 << 30);
    for (i = 0; i < n; i++) {
        int x = ((int)v[i].x - s->ofx) >> 4, y = ((int)v[i].y - s->ofy) >> 4;

        x0 = x < x0 ? x : x0;
        y0 = y < y0 ? y : y0;
        x1 = x > x1 ? x : x1;
        y1 = y > y1 ? y : y1;
    }
    x1++;
    y1++;
    x0 = x0 < s->scax0 ? s->scax0 : x0;
    y0 = y0 < s->scay0 ? s->scay0 : y0;
    x1 = x1 > s->scax1 ? s->scax1 : x1;
    y1 = y1 > s->scay1 ? s->scay1 : y1;
    if (x0 > x1 || y0 > y1) {
        return; /* nothing of it in the scissor */
    }
    memset(&fb, 0, sizeof fb);
    memset(&zb, 0, sizeof zb);
    fb_w = box_pages(&fb, s->fbp, s->fbw, s->fpsm, x0, y0, x1, y1);
    if (s->zte || !s->zmsk) {
        zb_w = box_pages(&zb, s->zbp, s->fbw, s->zpsm, x0, y0, x1, y1);
    }
    if (last.rd_ok) {
        rd = last.rd;
        rd_w = last.rd_w;
    } else {
        memset(&rd, 0, sizeof rd);
        rd_w = 0;
        if (s->tme) {
            int w = 1 << s->tw, h = 1 << s->th;
            int u1 = s->wms == 3 ? 1023 : s->wms == 2 && s->maxu >= w ? s->maxu : w - 1;
            int v1 = s->wmt == 3 ? 1023 : s->wmt == 2 && s->maxv >= h ? s->maxv : h - 1;

            rd_w = box_pages(&rd, s->tbp, s->tbw, s->tpsm, 0, 0, u1, v1);
        }
        last.rd_ok = 1;
        last.rd = rd;
        last.rd_w = rd_w;
    }
    fkey = s->fbp | s->fbw << 14 | s->fpsm << 20;
    zkey = s->zbp | s->fbw << 14 | s->zpsm << 20;
    all = fb;
    merge(&all, &zb, zb_w);
    all_w = fb_w | zb_w;
    /* it reads what it writes (its texture from memory), or writes one word as two buffers: drawn alone, in order */
    alone = gs_threads == 1 || meets(&rd, &all, rd_w & all_w) || (fkey != zkey && meets(&fb, &zb, fb_w & zb_w));
    if (gs_renderer != NULL) {
        alone = meets(&rd, &all, rd_w & all_w); /* (a GPU takes its texture from a copy made first) */
    }
    if (batch_n > 0 &&
        (alone || meets(&rd, &batch_write, rd_w & batch_write_w) || meets(&all, &batch_read, all_w & batch_read_w) ||
         other_writer(&fb, fb_w, fkey) || other_writer(&zb, zb_w, zkey) || cluts_n == CLUTS_MAX ||
         palettes_n == PALETTES_MAX)) {
        gs_draw_flush();
    }
    if (s->tme && (!meets(&rd, &all, rd_w & all_w) || gs_renderer != NULL)) {
        tex_find(s, type, v); /* (which may draw the batch, to make room) */
    }
    if (s->tme && !alone && clut_format(s->tpsm)) {
        /* its CLUT, kept as it is now */
        if (cluts_n == 0 || gs.clut_gen != clut_gen_kept) {
            memcpy(cluts[cluts_n++], gs.clut, sizeof gs.clut);
            clut_gen_kept = gs.clut_gen;
        }
        s->clut = cluts[cluts_n - 1];
    }
    written(&all, all_w);
    if (gs_renderer != NULL) {
        merge(&gpu_pages, &all, all_w);
        s->palette = s->pal != NULL ? (int)(s->pal - palettes[0]) / 256 : -1;
    } else if (alone) {
        draw_now(type, s, v);
        palettes_n = 0;
        return;
    }
    merge(&batch_read, &rd, rd_w);
    merge(&batch_write, &all, all_w);
    batch_read_w |= rd_w;
    batch_write_w |= all_w;
    set_keys(&fb, fb_w, fkey);
    set_keys(&zb, zb_w, zkey);
    batch[batch_n].type = type;
    if (batch_n != slot) {
        batch[batch_n].s = *s; /* (the batch drawn since) */
    }
    batch[batch_n].y0 = y0;
    batch[batch_n].y1 = y1 + 1;
    batch[batch_n].cost = (x1 - x0 + 1) * (2 + s->tme * 3 + s->abe + (s->zte && s->ztst >= 2));
    memcpy(batch[batch_n].v, v, sizeof(GSVertex) * (size_t)n);
    if (++batch_n == BATCH_MAX || alone) {
        gs_draw_flush();
    }
}

/* ---- the display ---- */

int gs_crtc_merge;

/* a circuit's pixel at (x, y) of its buffer, as the GS keeps it: R in the low byte */
static uint32_t crtc_pixel(uint64_t dispfb, int x, int y)
{
    uint32_t fbp = GS_BITS(dispfb, 0, 9) * 32, fbw = GS_BITS(dispfb, 9, 6), psm = GS_BITS(dispfb, 15, 5);
    uint32_t c = gs_read_pixel(fbp, fbw, psm, (int)GS_BITS(dispfb, 32, 11) + x, (int)GS_BITS(dispfb, 43, 11) + y);

    if (psm == GS_PSMCT16 || psm == GS_PSMCT16S) {
        c = ((c & 0x1F) << 3) | (((c >> 5) & 0x1F) << 11) | (((c >> 10) & 0x1F) << 19) | (c & 0x8000 ? 0x80000000u : 0);
    }
    return c;
}

/* crtc_pixel's for n pixels of row y */
static void crtc_row(uint64_t dispfb, int y, int n, uint32_t *row)
{
    uint32_t fbp = GS_BITS(dispfb, 0, 9) * 32, fbw = GS_BITS(dispfb, 9, 6), psm = GS_BITS(dispfb, 15, 5);
    int x;

    gs_read_row(fbp, fbw, psm, (int)GS_BITS(dispfb, 32, 11), (int)GS_BITS(dispfb, 43, 11) + y, n, row);
    if (psm == GS_PSMCT16 || psm == GS_PSMCT16S) {
        for (x = 0; x < n; x++) {
            uint32_t c = row[x];

            row[x] = ((c & 0x1F) << 3) | (((c >> 5) & 0x1F) << 11) | (((c >> 10) & 0x1F) << 19) |
                     (c & 0x8000 ? 0x80000000u : 0);
        }
    }
}

typedef struct {
    const GSCrtc *crtc;
    GSArea *a;
    uint32_t *out;
    int max_w, max_h, *w, *h;
    int ok;
} Display;

static void area_job(void *arg)
{
    Display *d = arg;

    d->ok = gs_display_area(d->crtc, d->a);
}

static void display_job(void *arg)
{
    Display *d = arg;

    d->ok = gs_display(d->out, d->max_w, d->max_h, d->w, d->h, d->crtc);
}

int gs_display_area(const GSCrtc *crtc, GSArea *a)
{
    int en1 = (int)GS_BITS(crtc->pmode, 0, 1), en2 = (int)GS_BITS(crtc->pmode, 1, 1);
    int one = en1 && !en2;
    uint64_t dispfb = one ? crtc->dispfb1 : crtc->dispfb2, display = one ? crtc->display1 : crtc->display2;
    int magh = (int)GS_BITS(display, 23, 4);

    if (gs_pipe_away()) {
        Display d;

        d.crtc = crtc;
        d.a = a;
        gs_pipe_call(area_job, &d);
        return d.ok;
    }
    gs_draw_flush();
    if (gs_renderer != NULL && words_of(&cpu_pages) != 0) {
        gs_renderer->written(&cpu_pages);
        memset(&cpu_pages, 0, sizeof cpu_pages);
    }
    a->bp = GS_BITS(dispfb, 0, 9) * 32;
    a->bw = GS_BITS(dispfb, 9, 6);
    a->psm = GS_BITS(dispfb, 15, 5);
    a->x = (int)GS_BITS(dispfb, 32, 11);
    a->y = (int)GS_BITS(dispfb, 43, 11);
    a->w = ((int)GS_BITS(display, 32, 12) + 1) / (magh + 1);
    a->h = (int)GS_BITS(display, 44, 11) + 1;
    return a->bw != 0;
}

int gs_display(uint32_t *out, int max_w, int max_h, int *w, int *h, const GSCrtc *crtc)
{
    int en1 = (int)GS_BITS(crtc->pmode, 0, 1), en2 = (int)GS_BITS(crtc->pmode, 1, 1);
    int mmod = (int)GS_BITS(crtc->pmode, 5, 1), slbg = (int)GS_BITS(crtc->pmode, 7, 1);
    int alp = (int)GS_BITS(crtc->pmode, 8, 8);
    /* the main circuit: 2, unless only 1 is on */
    int one = en1 && !en2;
    uint64_t dispfb = one ? crtc->dispfb1 : crtc->dispfb2, display = one ? crtc->display1 : crtc->display2;
    int magh = (int)GS_BITS(display, 23, 4), magh1 = (int)GS_BITS(crtc->display1, 23, 4);
    int merge = gs_crtc_merge && en1 && en2;
    /* where circuit 1's pixels sit against the main one's: DX in the video clock's steps, DY in lines */
    int dx = (int)GS_BITS(display, 0, 12), dy = (int)GS_BITS(display, 12, 11);
    int dx1 = (int)GS_BITS(crtc->display1, 0, 12), dy1 = (int)GS_BITS(crtc->display1, 12, 11);
    int w1 = ((int)GS_BITS(crtc->display1, 32, 12) + 1) / (magh1 + 1), h1 = (int)GS_BITS(crtc->display1, 44, 11) + 1;
    int x, y;

    if (gs_pipe_away()) {
        Display d;

        d.crtc = crtc;
        d.out = out;
        d.max_w = max_w;
        d.max_h = max_h;
        d.w = w;
        d.h = h;
        gs_pipe_call(display_job, &d);
        return d.ok;
    }
    gs_draw_flush();
    if (gs_renderer != NULL) {
        from_gpu(&gpu_pages);
    }
    *w = ((int)GS_BITS(display, 32, 12) + 1) / (magh + 1);
    *h = (int)GS_BITS(display, 44, 11) + 1;
    if (*w > max_w) {
        *w = max_w;
    }
    if (*h > max_h) {
        *h = max_h;
    }
    if (GS_BITS(dispfb, 9, 6) == 0) {
        return 0;
    }
    for (y = 0; y < *h; y++) {
        uint32_t row[2048];
        int rows = !gs_plain && *w <= 2048;

        if (rows) {
            crtc_row(dispfb, y, *w, row);
        }
        for (x = 0; x < *w; x++) {
            uint32_t c = rows ? row[x] : crtc_pixel(dispfb, x, y);

            if (merge) {
                int x1 = (dx + x * (magh + 1) - dx1) / (magh1 + 1), y1 = y + dy - dy1;

                if (slbg) { /* circuit 1 over the background colour */
                    c = (uint32_t)crtc->bgcolor & 0xFFFFFF;
                }
                if (x1 >= 0 && x1 < w1 && y1 >= 0 && y1 < h1) {
                    uint32_t c1 = crtc_pixel(crtc->dispfb1, x1, y1);
                    /* PMODE's ALP, or circuit 1's own alpha, 0x80 for all of it */
                    int a = mmod ? alp : (int)(c1 >> 24) * 2 > 255 ? 255 : (int)(c1 >> 24) * 2;
                    uint32_t m = 0;
                    int k;

                    for (k = 0; k < 24; k += 8) {
                        int v1 = (int)(c1 >> k) & 0xFF, v2 = (int)(c >> k) & 0xFF;

                        m |= (uint32_t)((v1 * a + v2 * (255 - a)) / 255) << k;
                    }
                    c = m;
                }
            }
            /* the GS's R is the low byte */
            out[y * *w + x] = ((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF);
        }
    }
    return 1;
}

/* after a state load: gs_mem is the state's, and every cache of it (the textures, a GPU renderer's targets) out of
   date. Nothing is drawn then (the frame's drawing ends before a save or load) */
void gs_draw_loaded(void)
{
    PageSet all;

    memset(&all, 0xFF, sizeof all);
    written(&all, words_of(&all));
    if (gs_renderer != NULL) {
        merge(&cpu_pages, &all, words_of(&all));
    }
}
