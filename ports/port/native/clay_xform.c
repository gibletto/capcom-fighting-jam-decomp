/*
 * clay_xform.c  A clay's transforms on the host (clay_xform.h): each shader's VU1 program as a strip kernel, straight
 * from the clay heap to the GPU's triangles. The arithmetic is the program's, as the VU's clamps leave it, in
 * the same order (gs/vu1_c.c's, which --vu1 check holds to the microcode); the four lanes go at once with NEON where
 * that gives the same bits: the clamps then change nothing (tame below) or come down to a min and a max.
 */
#include <math.h>
#include <stdint.h>
#include <string.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#include "clay_xform.h"

#define BIG 3.4028235e38f /* the VU's largest */

/* the VU's arithmetic as the interpreter does it: results past its range to its largest, denormals to zero */
static inline float clamp(float x)
{
    union {
        float f;
        uint32_t u;
    } b;

    b.f = x;
    if ((uint32_t)((b.u & 0x7F800000) - 0x00800000) < 0x7F000000) {
        return x;
    }
    if (b.u & 0x7F800000) {
        b.u = (b.u & 0x80000000) | 0x7F7FFFFF;
    } else {
        b.u &= 0x80000000;
    }
    return b.f;
}

/* MULAx, MADDAy, MADDAz, MADDw (vf0's w, 1): m's four columns by v's X, Y and Z, plus the fourth */
static void transform(ClayQ *d, const ClayQ *m, const ClayQ *v)
{
    int f;

    for (f = 0; f < 4; f++) {
        float acc = clamp(m[0].f[f] * v->f[0]);

        acc = clamp(acc + m[1].f[f] * v->f[1]);
        acc = clamp(acc + m[2].f[f] * v->f[2]);
        d->f[f] = clamp(acc + m[3].f[f] * 1.0f);
    }
}

/* a word the clamps can't touch in a transform: zero, or between 2^-40 and 2^20 in size (so every product and sum
   is 0 or between 2^-103 and 2^42: no denormal, no overflow) */
static int tame(uint32_t u)
{
    return (u << 1) == 0 || ((u >> 23 & 0xFF) - 87u) <= 146u - 87u;
}

static int tame_matrices(const ClayQ *m, int n)
{
    int k, f;

    for (k = 0; k < n; k++) {
        for (f = 0; f < 4; f++) {
            if (!tame(m[k].u[f])) {
                return 0;
            }
        }
    }
    return 1;
}

static int tame_xyz(const ClayQ *v)
{
    return tame(v->u[0]) && tame(v->u[1]) && tame(v->u[2]);
}

/* transform for tame words: the same products and sums in the same order, no clamps; NEON's VMLA rounds the product
   before it adds, and -0 plus the first product is that product */
static void transform_tame(ClayQ *d, const ClayQ *m, const ClayQ *v)
{
#ifdef __ARM_NEON
    float32x4_t acc = vmlaq_n_f32(vdupq_n_f32(-0.0f), vld1q_f32(m[0].f), v->f[0]);

    acc = vmlaq_n_f32(acc, vld1q_f32(m[1].f), v->f[1]);
    acc = vmlaq_n_f32(acc, vld1q_f32(m[2].f), v->f[2]);
    vst1q_f32(d->f, vaddq_f32(acc, vld1q_f32(m[3].f)));
#else
    float x = v->f[0], y = v->f[1], z = v->f[2];
    int f;

    for (f = 0; f < 4; f++) {
        d->f[f] = ((m[0].f[f] * x + m[1].f[f] * y) + m[2].f[f] * z) + m[3].f[f];
    }
#endif
}

/* DIV Q, vf0w, x */
static float reciprocal(float x)
{
    return clamp(x != 0.0f ? 1.0f / x : signbit(x) ? -BIG : BIG);
}

/* FTOI0 and FTOI4 (scale 1 or 16: the product exact or infinite) */
static int32_t ftoi(float x, float scale)
{
    float v = x * scale;

    return v >= 2147483648.0f ? 0x7FFFFFFF : v <= -2147483648.0f ? (int32_t)0x80000000 : (int32_t)v;
}

static void ftoi_all(ClayQ *v, float scale)
{
#ifdef __ARM_NEON
    /* VCVT is ftoi's conversion on ARM: toward zero, saturating, NaN to 0; #4 by 16 exactly first */
    float32x4_t f = vld1q_f32(v->f);

    vst1q_s32(v->i, scale == 16.0f ? vcvtq_n_s32_f32(f, 4) : vcvtq_s32_f32(f));
#else
    int f;

    for (f = 0; f < 4; f++) {
        v->i[f] = ftoi(v->f[f], scale);
    }
#endif
}

/* the first n words of v by q, clamped; v's and q's words neither denormal nor past the range, as a transform's
   and a reciprocal's results are (NEON then gives the same bits: its products flushed to zero are the clamp's
   zeros, and min and max take its infinities to the clamp's largest) */
static void scale_clean(ClayQ *v, float q, int n)
{
#ifdef __ARM_NEON
    float32x4_t p = vmulq_n_f32(vld1q_f32(v->f), q);

    p = vmaxq_f32(vminq_f32(p, vdupq_n_f32(BIG)), vdupq_n_f32(-BIG));
    if (n == 4) {
        vst1q_f32(v->f, p);
    } else {
        float w = v->f[3];

        vst1q_f32(v->f, p);
        v->f[3] = w;
    }
#else
    int f;

    for (f = 0; f < n; f++) {
        v->f[f] = clamp(v->f[f] * q);
    }
#endif
}

/* a word neither denormal nor past the range */
static int clean(uint32_t u)
{
    return (u << 1) == 0 || (uint32_t)((u & 0x7F800000) - 0x00800000) < 0x7F000000;
}

static void scale(ClayQ *v, float q, int n)
{
    int f;

    if (clean(v->u[0]) && clean(v->u[1]) && clean(v->u[2]) && (n == 3 || clean(v->u[3]))) {
        scale_clean(v, q, n);
        return;
    }
    for (f = 0; f < n; f++) {
        v->f[f] = clamp(v->f[f] * q);
    }
}

/* v by w lane by lane, clamped: NEON's product of clean words as scale_clean's */
static void mul_clamp(ClayQ *v, const ClayQ *w)
{
    int f;

#ifdef __ARM_NEON
    if (clean(v->u[0]) && clean(v->u[1]) && clean(v->u[2]) && clean(v->u[3]) && clean(w->u[0]) && clean(w->u[1]) &&
        clean(w->u[2]) && clean(w->u[3])) {
        float32x4_t p = vmulq_f32(vld1q_f32(v->f), vld1q_f32(w->f));

        vst1q_f32(v->f, vmaxq_f32(vminq_f32(p, vdupq_n_f32(BIG)), vdupq_n_f32(-BIG)));
        return;
    }
#endif
    for (f = 0; f < 4; f++) {
        v->f[f] = clamp(v->f[f] * w->f[f]);
    }
}

/* CLIP: v judged against its w, shifted into the flags; v a transform's result, no denormals (which NEON's
   compares take as zeros) */
static uint32_t clip(uint32_t flags, const ClayQ *v)
{
#ifdef __ARM_NEON
    static const uint32_t over[4] = { 1, 4, 16, 0 }, under[4] = { 2, 8, 32, 0 };
    float32x4_t x = vld1q_f32(v->f);
    float32x4_t w = vdupq_lane_f32(vget_high_f32(vabsq_f32(x)), 1);
    uint32x4_t j = vorrq_u32(vandq_u32(vcgtq_f32(x, w), vld1q_u32(over)),
                             vandq_u32(vcltq_f32(x, vnegq_f32(w)), vld1q_u32(under)));
    uint32x2_t h = vpadd_u32(vget_low_u32(j), vget_high_u32(j));

    h = vpadd_u32(h, h);
    return ((flags << 6) | vget_lane_u32(h, 0)) & 0xFFFFFF;
#else
    float w = fabsf(v->f[3]);
    uint32_t j = 0;

    j |= v->f[0] > w ? 1 : 0;
    j |= v->f[0] < -w ? 2 : 0;
    j |= v->f[1] > w ? 4 : 0;
    j |= v->f[1] < -w ? 8 : 0;
    j |= v->f[2] > w ? 16 : 0;
    j |= v->f[2] < -w ? 32 : 0;
    return ((flags << 6) | j) & 0xFFFFFF;
#endif
}

/* a vertex as the GS takes it (STQ, unless stq is NULL; RGBAQ; XYZF2, or XYZF3 with the ADC bit) made the GPU's as
   gpu_draw.c's vertices() does; 1 if it kicks */
static inline int gpu_vertex(GpuVertex *o, const ClayView *view, const ClayQ *stq, const ClayQ *colour,
                             const ClayQ *xyz)
{
    uint32_t z = xyz->u[2] >> 4 & 0xFFFFFF;

    o->x = (float)(((int)(xyz->u[0] & 0xFFFF) - view->ofx) * view->scale) / 16.0f + 0.5f;
    o->y = (float)(((int)(xyz->u[1] & 0xFFFF) - view->ofy) * view->scale) / 16.0f + 0.5f;
    o->z = (float)(z > view->zmax ? view->zmax : z) * view->zscale;
    if (stq != NULL) {
        o->s = stq->f[0];
        o->t = stq->f[1];
        o->q = stq->f[2];
    } else {
        o->s = 0.0f;
        o->t = 0.0f;
        o->q = 1.0f;
    }
    o->rgba = (colour->u[0] & 0xFF) | (colour->u[1] & 0xFF) << 8 | (colour->u[2] & 0xFF) << 16 |
              (colour->u[3] & 0xFF) << 24;
    o->fog = xyz->u[3] >> 4 & 0xFF;
    return !(xyz->u[3] & 0x8000);
}

/* the texture matrix (t, three quadwords) on ST's S and T: ACC = t[0] * s, ACC += t[1] * t, the result ACC + t[2] */
static void tex_transform(ClayQ *st, const ClayQ *t)
{
    float s0 = st->f[0], t0 = st->f[1];
    int f;

    for (f = 0; f < 2; f++) {
        float acc = clamp(t[0].f[f] * s0);

        acc = clamp(acc + t[1].f[f] * t0);
        st->f[f] = clamp(acc + t[2].f[f] * 1.0f);
    }
}

/* ---- the strips: vertices of position (w's low half: the ADC bit), then a colour unless the material's, then STQ
   (or ST through a texture matrix, its Q as it came) unless untextured ---- */

/* a strip of one of the programs: m its 8 matrices' quadwords; colour_mat the material's colour (NULL: each vertex's,
   its second quadword); fade what a vertex's colour is multiplied by (or NULL); textured, with STQ the vertex's last
   quadword; tex the texture matrix (or NULL); in_qw a vertex's quadwords */
static inline __attribute__((always_inline)) int strip(const ClayQ *m, const ClayQ *colour_mat, const ClayQ *fade,
                                                       int textured, const ClayQ *tex, int in_qw, ClayCarry *carry,
                                                       const ClayView *view, const ClayQ *in, int n, ClayTris *out)
{
    GpuVertex *v = out->v;
    uint16_t *x = out->x;
    uint32_t clipf = carry->clip;
    int tm = tame_matrices(m, 8), k, tris = 0;

    v[0] = carry->held[0];
    v[1] = carry->held[1];
    for (k = 0; k < n; k++, in += in_qw) {
        ClayQ screen, clipped, stq, colour;
        uint32_t adc = (uint16_t)in[0].u[3];
        float q;

        if (tm && tame_xyz(&in[0])) {
            transform_tame(&screen, m, &in[0]);
            transform_tame(&clipped, &m[4], &in[0]);
        } else {
            transform(&screen, m, &in[0]);
            transform(&clipped, &m[4], &in[0]);
        }
        q = reciprocal(screen.f[3]);
        clipf = clip(clipf, &clipped);
        if (colour_mat != NULL) {
            colour = *colour_mat;
        } else {
            colour = in[1];
            if (fade != NULL) {
                mul_clamp(&colour, fade);
            }
            ftoi_all(&colour, 1.0f);
        }
        scale_clean(&screen, q, 4);
        if (textured) {
            stq = in[in_qw - 1];
            if (tex != NULL) {
                tex_transform(&stq, tex);
            }
            scale(&stq, q, 3);
        }
        if ((clipf & 0x3FFFF) != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        screen.u[3] = adc;
        if (gpu_vertex(&v[k + 2], view, textured ? &stq : NULL, &colour, &screen)) {
            x[0] = (uint16_t)k;
            x[1] = (uint16_t)(k + 1);
            x[2] = (uint16_t)(k + 2);
            x += 3;
            tris++;
        }
    }
    carry->held[0] = v[n];
    carry->held[1] = v[n + 1];
    carry->clip = clipf;
    out->nv = n + 2;
    return tris;
}

/* 0010_0002: one colour a material, its RGB times 128 to 128, its alpha's word FTOI0's low half */
static void material_0010_0002(ClayQ *mat, const ClayQ *m, const ClayQ *data)
{
    ClayQ a = *data, c;
    int f;

    (void)m;
    ftoi_all(&a, 1.0f);
    for (f = 0; f < 4; f++) {
        float x = clamp(data->f[f] * 128.0f);

        c.f[f] = x < 128.0f ? x : 128.0f;
    }
    ftoi_all(&c, 1.0f);
    mat->u[0] = c.u[0];
    mat->u[1] = c.u[1];
    mat->u[2] = c.u[2];
    mat->u[3] = (uint16_t)a.u[3];
}

/* 0012_0002: the same faded (the matrix packet's first quadword, its matrices after): RGB times 128, all four to
   128 and times the fade */
static void material_0012_0002(ClayQ *mat, const ClayQ *m, const ClayQ *data)
{
    ClayQ c = *data;
    int f;

    for (f = 0; f < 3; f++) {
        c.f[f] = clamp(c.f[f] * 128.0f);
    }
    for (f = 0; f < 4; f++) {
        c.f[f] = c.f[f] < 128.0f ? c.f[f] : 128.0f;
        c.f[f] = clamp(c.f[f] * m[0].f[f]);
    }
    ftoi_all(&c, 1.0f);
    *mat = c;
}

/* 0022_0002: through a texture matrix (the matrix packet's quadwords 8 to 10), one colour a material: RGB times
   128 to 128 */
static void material_0022_0002(ClayQ *mat, const ClayQ *m, const ClayQ *data)
{
    ClayQ c = *data;
    int f;

    (void)m;
    for (f = 0; f < 3; f++) {
        c.f[f] = clamp(c.f[f] * 128.0f);
    }
    for (f = 0; f < 3; f++) {
        c.f[f] = c.f[f] < 128.0f ? c.f[f] : 128.0f;
    }
    ftoi_all(&c, 1.0f);
    *mat = c;
}

/* 0023_0002: 0022 faded (the first quadword, the rest after): RGB times 128, all four times the fade, RGB to 128 */
static void material_0023_0002(ClayQ *mat, const ClayQ *m, const ClayQ *data)
{
    ClayQ c = *data;
    int f;

    for (f = 0; f < 3; f++) {
        c.f[f] = clamp(c.f[f] * 128.0f);
    }
    for (f = 0; f < 4; f++) {
        c.f[f] = clamp(c.f[f] * m[0].f[f]);
    }
    for (f = 0; f < 3; f++) {
        c.f[f] = c.f[f] < 128.0f ? c.f[f] : 128.0f;
    }
    ftoi_all(&c, 1.0f);
    *mat = c;
}

/* 0010_0006: untextured, one colour a material: RGB times 255 to 255 */
static void material_0010_0006(ClayQ *mat, const ClayQ *m, const ClayQ *data)
{
    ClayQ c = *data;
    int f;

    (void)m;
    for (f = 0; f < 3; f++) {
        c.f[f] = clamp(c.f[f] * 255.0f);
        c.f[f] = c.f[f] < 255.0f ? c.f[f] : 255.0f;
    }
    ftoi_all(&c, 1.0f);
    *mat = c;
}

/* 0012_0006: 0010_0006 faded, all four times the fade after */
static void material_0012_0006(ClayQ *mat, const ClayQ *m, const ClayQ *data)
{
    ClayQ c = *data;
    int f;

    for (f = 0; f < 3; f++) {
        c.f[f] = clamp(c.f[f] * 255.0f);
        c.f[f] = c.f[f] < 255.0f ? c.f[f] : 255.0f;
    }
    for (f = 0; f < 4; f++) {
        c.f[f] = clamp(c.f[f] * m[0].f[f]);
    }
    ftoi_all(&c, 1.0f);
    *mat = c;
}

/* ---- the clippers: a triangle off the guard band cut against clip space's six planes, drawn as a fan ---- */

/* FCOR: 1 when the flags with mask's bits set are all set */
static int fcor(uint32_t flags, uint32_t mask)
{
    return ((flags | mask) & 0xFFFFFF) == 0xFFFFFF;
}

/* the whole transform, w too */
static void transform4(ClayQ *d, const ClayQ *m, const ClayQ *v)
{
    int f;

    for (f = 0; f < 4; f++) {
        float acc = clamp(m[0].f[f] * v->f[0]);

        acc = clamp(acc + m[1].f[f] * v->f[1]);
        acc = clamp(acc + m[2].f[f] * v->f[2]);
        d->f[f] = clamp(acc + m[3].f[f] * v->f[3]);
    }
}

/* where the edge from p to c (position, colour, ST) crosses the plane of component k against s times w: t =
   |dp / (dc - dp)| of their distances (a division by zero the VU's largest), each quadword p + (c - p) * t */
static void clip_cross(ClayQ *x, const ClayQ *p, const ClayQ *c, float s, int k)
{
    float pw = clamp(p[0].f[3] * s), cw = clamp(c[0].f[3] * s);
    float dp = clamp(p[0].f[k] - pw), dc = clamp(c[0].f[k] - cw), den = clamp(dc - dp), t;
    int j, f;

    t = clamp(den != 0.0f ? dp / den : signbit(dp) != signbit(den) ? -BIG : BIG);
    t = fabsf(clamp(0.0f + t));
    for (j = 0; j < 3; j++) {
        for (f = 0; f < 4; f++) {
            x[j].f[f] = clamp(clamp(clamp(c[j].f[f] - p[j].f[f]) * t) + p[j].f[f]);
        }
    }
}

/* one plane: the polygon of n vertices at in (three quadwords each, its first again at the end) into out, each
   edge's start kept when inside, its crossing added where it goes in or out, the first again at the end; the
   clip flags take each edge's two judgements. The vertices out */
static int clip_plane(uint32_t *clipf, const ClayQ *in, ClayQ *out, int n, float s, int k, uint32_t was_out,
                      uint32_t is_out)
{
    ClayQ c[3], pv[3];
    int count = 0, j, f;

    for (j = 0; j < 3; j++) {
        c[j] = *in++;
    }
    do {
        uint32_t vi1;

        for (j = 0; j < 3; j++) {
            for (f = 0; f < 4; f++) {
                pv[j].f[f] = clamp(c[j].f[f] * 1.0f);
            }
            c[j] = *in++;
        }
        *clipf = clip(*clipf, &pv[0]);
        *clipf = clip(*clipf, &c[0]);
        vi1 = *clipf & 0xFFF;
        if (vi1 & was_out) {
            if (!(vi1 & is_out)) {
                clip_cross(&out[3 * count], pv, c, s, k);
                count++;
            }
        } else if (vi1 & is_out) {
            out[3 * count] = pv[0];
            out[3 * count + 1] = pv[1];
            out[3 * count + 2] = pv[2];
            clip_cross(&out[3 * count + 3], pv, c, s, k);
            count += 2;
        } else {
            out[3 * count] = pv[0];
            out[3 * count + 1] = pv[1];
            out[3 * count + 2] = pv[2];
            count++;
        }
    } while (--n != 0);
    out[3 * count] = out[0];
    out[3 * count + 1] = out[1];
    out[3 * count + 2] = out[2];
    return count;
}

/* the triangle of the stage (clip-space position, colour and ST of each of the last three vertices, the oldest
   first) cut against z-, z+, x-, x+, y- and y+, and what's left drawn as a fan through the matrix fan: its
   vertices after out's, its triangles' corners to x; their count */
static int clip_triangle(uint32_t *clipf, const ClayQ *stage, const ClayQ *fan, const ClayView *view, ClayTris *out,
                         uint16_t *x)
{
    static const struct {
        float s;
        int k;
        uint32_t was_out, is_out;
    } planes[6] = {
        { -1.0f, 2, 0x800, 0x20 }, { 1.0f, 2, 0x400, 0x10 }, { -1.0f, 0, 0x80, 0x02 },
        { 1.0f, 0, 0x40, 0x01 },   { -1.0f, 1, 0x200, 0x08 }, { 1.0f, 1, 0x100, 0x04 },
    };
    ClayQ a[30], b[30], *in = a, *o = b, *t;
    int n = 3, k, f, tris = 0, first = out->nv;

    for (k = 0; k < 3; k++) {
        in[3 * k] = stage[8 - 3 * k];
        for (f = 0; f < 4; f++) {
            in[3 * k + 1].f[f] = (float)stage[7 - 3 * k].i[f];
        }
        in[3 * k + 2] = stage[6 - 3 * k];
    }
    in[9] = in[0];
    in[10] = in[1];
    in[11] = in[2];
    for (k = 0; k < 6; k++) {
        n = clip_plane(clipf, in, o, n, planes[k].s, planes[k].k, planes[k].was_out, planes[k].is_out);
        if (n == 0) {
            return 0;
        }
        t = in;
        in = o;
        o = t;
    }
    for (k = 0; k < n; k++, in += 3) {
        ClayQ screen, colour = in[1], st = in[2];
        float q;

        transform4(&screen, fan, &in[0]);
        for (f = 0; f < 3; f++) {
            colour.f[f] = clamp(colour.f[f] < 128.0f ? colour.f[f] : 128.0f);
        }
        q = reciprocal(screen.f[3]);
        ftoi_all(&colour, 1.0f);
        scale_clean(&screen, q, 4);
        scale(&st, q, 3);
        ftoi_all(&screen, 16.0f);
        if (gpu_vertex(&out->v[first + k], view, &st, &colour, &screen) && k >= 2) {
            x[0] = (uint16_t)first;
            x[1] = (uint16_t)(first + k - 1);
            x[2] = (uint16_t)(first + k);
            x += 3;
            tris++;
        }
    }
    out->nv = first + n;
    return tris;
}

/* a clipper's strip: m its 8 matrices' quadwords; light what a vertex's colour is multiplied by (or NULL); tex the
   texture matrix on ST (or NULL); fan the fan's matrix; fog the fog's far w and scale (or NULL: none, Q on all four
   of the screen position). A triangle off the guard band goes without a kick in the strip, cut and drawn as a fan
   unless it's off one plane whole. The fans go out first, as the GS has them, the strip's triangles after */
static inline __attribute__((always_inline)) int strip_clipper(const ClayQ *m, const ClayQ *light, const ClayQ *tex,
                                                               const ClayQ *fan, const ClayQ *fog, ClayCarry *carry,
                                                               const ClayView *view, const ClayQ *in, int n,
                                                               ClayTris *out)
{
    static const uint32_t planes_out[6] = { 0xFDF7DF, 0xFEFBEF, 0xFF7DF7, 0xFFBEFB, 0xFFDF7D, 0xFFEFBE };
    static uint16_t strip_x[3 * 1024];
    ClayQ *s = carry->clip_stage;
    GpuVertex *v = out->v;
    uint16_t *x = strip_x;
    uint32_t clipf = carry->clip;
    int tm = tame_matrices(m, 8), k, fans = 0, tris = 0;

    v[0] = carry->held[0];
    v[1] = carry->held[1];
    out->nv = n + 2; /* (the fans' vertices after the strip's) */
    for (k = 0; k < n; k++, in += 3) {
        ClayQ screen, clipped, colour = in[1], st = in[2], stq, old5 = s[5], old2 = s[2];
        uint32_t adc = (uint16_t)in[0].u[3];
        float q, w;

        if (tm && tame_xyz(&in[0])) {
            transform_tame(&screen, m, &in[0]);
            transform_tame(&clipped, &m[4], &in[0]);
        } else {
            transform(&screen, m, &in[0]);
            transform(&clipped, &m[4], &in[0]);
        }
        if (light != NULL) {
            mul_clamp(&colour, light);
        }
        if (tex != NULL) {
            tex_transform(&st, tex);
        }
        q = reciprocal(screen.f[3]);
        ftoi_all(&colour, 1.0f);
        s[8] = s[5];
        s[5] = s[2];
        s[7] = s[4];
        s[4] = s[1];
        s[6] = s[3];
        s[3] = s[0];
        s[1] = colour;
        s[2] = clipped;
        s[0] = st;
        clipf = clip(clipf, &old5);
        clipf = clip(clipf, &old2);
        clipf = clip(clipf, &clipped);
        w = screen.f[3];
        scale_clean(&screen, q, fog != NULL ? 3 : 4);
        stq = st;
        scale(&stq, q, 3);
        ftoi_all(&screen, 16.0f);
        if (adc == 0 && (clipf & 0x3FFFF) != 0) {
            int j, out_whole = 0;

            for (j = 0; j < 6; j++) {
                out_whole |= fcor(clipf, planes_out[j]);
            }
            if (!out_whole) {
                fans += clip_triangle(&clipf, s, fan, view, out, &out->x[3 * fans]);
            }
            adc = 0x8000;
        }
        if (fog != NULL) {
            /* (far - w) * scale * 255, kept to 0 to 255, in XYZF's F */
            float f = clamp(fog->f[0] - w);

            f = clamp(f * fog->f[1]);
            f = clamp(f * 255.0f);
            f = clamp(f < 255.0f ? f : 255.0f);
            f = clamp(f > 0.0f ? f : 0.0f);
            adc = (uint16_t)(adc + (uint16_t)ftoi(f, 16.0f));
        }
        screen.u[3] = adc;
        if (gpu_vertex(&v[k + 2], view, &stq, &colour, &screen)) {
            x[0] = (uint16_t)k;
            x[1] = (uint16_t)(k + 1);
            x[2] = (uint16_t)(k + 2);
            x += 3;
            tris++;
        }
    }
    memcpy(&out->x[3 * fans], strip_x, (size_t)tris * 3 * sizeof strip_x[0]);
    carry->held[0] = v[n];
    carry->held[1] = v[n + 1];
    carry->clip = clipf;
    return fans + tris;
}

/* ---- the programs ---- */

enum { UNLIT, MATERIAL, UNTEXTURED, UNTEXTURED_MATERIAL, CLIPPER };

static const struct {
    const char *name;
    int kind, in_qw, faded, tex, fan; /* faded: the fade (a clipper's light) the matrix packet's first quadword, its
                                         matrices after; tex: where the texture matrix starts in it (0: none); fan:
                                         a clipper's fan matrix */
    void (*material)(ClayQ *colour, const ClayQ *m, const ClayQ *data);
} programs[] = {
    { "0006_0002", CLIPPER, 3, 1, 0, 9, NULL },
    { "003e_0002", CLIPPER, 3, 0, 8, 11, NULL },
    { "0057_0002", CLIPPER, 3, 1, 9, 12, NULL },
    { "000f_0002", UNLIT, 3, 0, 0, 0, NULL },
    { "000f_0006", UNTEXTURED, 2, 0, 0, 0, NULL },
    { "0010_0002", MATERIAL, 2, 0, 0, 0, material_0010_0002 },
    { "0010_0006", UNTEXTURED_MATERIAL, 1, 0, 0, 0, material_0010_0006 },
    { "0011_0002", UNLIT, 3, 1, 0, 0, NULL },
    { "0011_0006", UNTEXTURED, 2, 1, 0, 0, NULL },
    { "0012_0002", MATERIAL, 2, 1, 0, 0, material_0012_0002 },
    { "0012_0006", UNTEXTURED_MATERIAL, 1, 1, 0, 0, material_0012_0006 },
    { "0022_0002", MATERIAL, 2, 0, 8, 0, material_0022_0002 },
    { "0023_0002", MATERIAL, 2, 1, 9, 0, material_0023_0002 },
    { "0024_0002", UNLIT, 3, 0, 8, 0, NULL },
    { "0025_0002", UNLIT, 3, 1, 9, 0, NULL },
};

int clay_xform_find(const char *name)
{
    int k;

    for (k = 0; k < (int)(sizeof programs / sizeof programs[0]); k++) {
        if (!strcmp(programs[k].name, name)) {
            return k;
        }
    }
    return -1;
}

int clay_xform_in_qw(int prog)
{
    return programs[prog].in_qw;
}

int clay_xform_room(int prog, int n)
{
    /* (a clipper's triangle cut by six planes is a fan of nine vertices at most) */
    return programs[prog].kind == CLIPPER ? 10 * n + 2 : n + 2;
}

int clay_xform_corners(int prog, int n)
{
    return programs[prog].kind == CLIPPER ? 3 * 8 * n : 3 * n;
}

/* the material's colour as it came: what each program makes of it waits for the strips, which have the matrix
   packet (0012's and 0023's fade) */
void clay_xform_header(int prog, ClayCarry *c, const ClayQ *in, const ClayQ *giftag)
{
    if (programs[prog].material != NULL) {
        c->material = in[giftag->u[0] & 0x7FFF];
    }
}

static int strip_run(int prog, ClayCarry *c, const ClayView *view, const ClayQ *m, const ClayQ *in, int n,
                     ClayTris *out)
{
    const ClayQ *mm = programs[prog].faded ? &m[1] : m, *fade = programs[prog].faded ? &m[0] : NULL;
    const ClayQ *tex = programs[prog].tex ? &m[programs[prog].tex] : NULL;
    ClayQ colour;

    switch (programs[prog].kind) {
    case MATERIAL:
        programs[prog].material(&colour, m, &c->material);
        return tex != NULL ? strip(mm, &colour, NULL, 1, tex, 2, c, view, in, n, out)
                           : strip(mm, &colour, NULL, 1, NULL, 2, c, view, in, n, out);
    case UNLIT:
        if (tex != NULL) {
            return fade != NULL ? strip(mm, NULL, fade, 1, tex, 3, c, view, in, n, out)
                                : strip(mm, NULL, NULL, 1, tex, 3, c, view, in, n, out);
        }
        return fade != NULL ? strip(mm, NULL, fade, 1, NULL, 3, c, view, in, n, out)
                            : strip(mm, NULL, NULL, 1, NULL, 3, c, view, in, n, out);
    case UNTEXTURED_MATERIAL:
        programs[prog].material(&colour, m, &c->material);
        return strip(mm, &colour, NULL, 0, NULL, 1, c, view, in, n, out);
    case CLIPPER:
        /* (0057's fog's far w and scale where its fan matrix starts) */
        if (programs[prog].fan == 12) {
            return strip_clipper(mm, fade, tex, &m[12], &m[12], c, view, in, n, out);
        }
        return strip_clipper(mm, fade, tex, &m[programs[prog].fan], NULL, c, view, in, n, out);
    default:
        return fade != NULL ? strip(mm, NULL, fade, 0, NULL, 2, c, view, in, n, out)
                            : strip(mm, NULL, NULL, 0, NULL, 2, c, view, in, n, out);
    }
}

void clay_xform_strip(int prog, ClayCarry *c, const ClayView *view, const ClayQ *m, const ClayQ *in, int n,
                      const ClayQ *giftag, ClayTris *out)
{
    (void)giftag;
    out->nt = strip_run(prog, c, view, m, in, n, out);
}
