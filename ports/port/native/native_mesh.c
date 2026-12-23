/* native_mesh.c  The clays as meshes (NATIVE.md 12): a material's strips, once read from the clay heap, kept as the
   host's own (each vertex once, the triangles by their corners) and drawn from there each frame: transformed four
   vertices at a time straight to the GPU's, a triangle not all inside the clip space's sides dropped, as the
   programs drop it (a clipper's mesh on a plane is left to its packets, which it cuts). None of it is in the rollback state: what's written to the heap says so
   (native_mesh_written, native_mesh_moved), and a state loaded soon after a write forgets the meshes.
   A mesh's places are not rounded to sixteenths of a pixel as the packets' are (its Zs are whole, as every Z the
   game draws at); CFJ_MESH_SNAP=1 rounds them, to hold
   the pictures against the packets' (CFJ_MESH=0). CFJ_MESH_CHECK=1 reads each mesh again as it's drawn and logs one
   that isn't what the heap has. */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#include "clay_xform.h"
#include "gpu_draw.h"
#include "gs.h"
#include "gs_pipe.h"
#include "host.h"
#include "../state/state.h"

#define BUCKETS 512
#define SMALL 2           /* triangles: a rectangle's two go as they came, for the edges a sprite's have */
#define LOAD_REACH 256    /* loads and frames after a write in which a load may undo it */
#define WRITES 64

#define PADDED(n) (((n) + 3) & ~3) /* vertices, to whole fours (those past the last are the last again) */

/* four lanes */
#ifdef __ARM_NEON
typedef float32x4_t V4;
static inline V4 v4(float f) { return vdupq_n_f32(f); }
static inline V4 v4_load(const float *p) { return vld1q_f32(p); }
static inline V4 v4_mul(V4 a, V4 b) { return vmulq_f32(a, b); }
static inline V4 v4_add(V4 a, V4 b) { return vaddq_f32(a, b); }
static inline V4 v4_mla(V4 a, V4 b, float c) { return vmlaq_n_f32(a, b, c); }
static inline V4 v4_min(V4 a, V4 b) { return vminq_f32(a, b); }
static inline V4 v4_whole(V4 a) { return vcvtq_f32_s32(vcvtq_s32_f32(a)); }
static inline V4 v4_recip(V4 a)
{
    /* (divided, not NEON's estimate: a Z a bit under its whole number would be the one before) */
    float f[4];

    vst1q_f32(f, a);
    f[0] = 1.0f / f[0];
    f[1] = 1.0f / f[1];
    f[2] = 1.0f / f[2];
    f[3] = 1.0f / f[3];
    return vld1q_f32(f);
}
/* the planes each lane of (x, y, z) is outside of, as the VU's CLIP judges against w: x above 1, below 2, y, z */
static inline uint32x4_t v4_codes(V4 x, V4 y, V4 z, V4 w)
{
    V4 a = vabsq_f32(w), b = vnegq_f32(a);
    uint32x4_t c = vandq_u32(vcgtq_f32(x, a), vdupq_n_u32(1));

    c = vorrq_u32(c, vandq_u32(vcltq_f32(x, b), vdupq_n_u32(2)));
    c = vorrq_u32(c, vandq_u32(vcgtq_f32(y, a), vdupq_n_u32(4)));
    c = vorrq_u32(c, vandq_u32(vcltq_f32(y, b), vdupq_n_u32(8)));
    c = vorrq_u32(c, vandq_u32(vcgtq_f32(z, a), vdupq_n_u32(16)));
    return vorrq_u32(c, vandq_u32(vcltq_f32(z, b), vdupq_n_u32(32)));
}
static inline void v4_codes_out(uint32_t *p, V4 x, V4 y, V4 z, V4 w) { vst1q_u32(p, v4_codes(x, y, z, w)); }
/* a, b, c and d's lanes i to vertex o[i]'s X, Y, Z and S; and to its T, Q, colour and fog */
static inline void v4_rows(float *p, V4 a, V4 b, V4 c, V4 d)
{
    float32x4x2_t ab = vzipq_f32(a, c), cd = vzipq_f32(b, d);
    float32x4x2_t lo = vzipq_f32(ab.val[0], cd.val[0]), hi = vzipq_f32(ab.val[1], cd.val[1]);

    vst1q_f32(p, lo.val[0]);
    vst1q_f32(p + 8, lo.val[1]);
    vst1q_f32(p + 16, hi.val[0]);
    vst1q_f32(p + 24, hi.val[1]);
}
static inline void v4_first(GpuVertex *o, V4 x, V4 y, V4 z, V4 s) { v4_rows(&o->x, x, y, z, s); }
static inline void v4_second(GpuVertex *o, V4 t, V4 q, const uint32_t *rgba)
{
    v4_rows(&o->t, t, q, vreinterpretq_f32_u32(vld1q_u32(rgba)), vdupq_n_f32(0.0f));
}
#else
typedef struct {
    float f[4];
} V4;
#define LANES(expr) \
    V4 r; \
    int i; \
    for (i = 0; i < 4; i++) { \
        r.f[i] = (expr); \
    } \
    return r
static inline V4 v4(float f) { LANES(f); }
static inline V4 v4_load(const float *p) { LANES(p[i]); }
static inline V4 v4_mul(V4 a, V4 b) { LANES(a.f[i] * b.f[i]); }
static inline V4 v4_add(V4 a, V4 b) { LANES(a.f[i] + b.f[i]); }
static inline V4 v4_mla(V4 a, V4 b, float c) { LANES(a.f[i] + b.f[i] * c); }
static inline V4 v4_min(V4 a, V4 b) { LANES(a.f[i] < b.f[i] ? a.f[i] : b.f[i]); }
static inline V4 v4_whole(V4 a) { LANES(a.f[i] > -2e9f && a.f[i] < 2e9f ? (float)(int32_t)a.f[i] : 0.0f); }
static inline V4 v4_recip(V4 a) { LANES(1.0f / a.f[i]); }
static inline void v4_codes_out(uint32_t *p, V4 x, V4 y, V4 z, V4 w)
{
    int i;

    for (i = 0; i < 4; i++) {
        float a = fabsf(w.f[i]);

        p[i] = (uint32_t)((x.f[i] > a) | (x.f[i] < -a) << 1 | (y.f[i] > a) << 2 | (y.f[i] < -a) << 3 |
                          (z.f[i] > a) << 4 | (z.f[i] < -a) << 5);
    }
}
static inline void v4_first(GpuVertex *o, V4 x, V4 y, V4 z, V4 s)
{
    int i;

    for (i = 0; i < 4; i++) {
        o[i].x = x.f[i];
        o[i].y = y.f[i];
        o[i].z = z.f[i];
        o[i].s = s.f[i];
    }
}
static inline void v4_second(GpuVertex *o, V4 t, V4 q, const uint32_t *rgba)
{
    int i;

    for (i = 0; i < 4; i++) {
        o[i].t = t.f[i];
        o[i].q = q.f[i];
        o[i].rgba = rgba[i];
        o[i].fog = 0;
    }
}
#endif

/* four vertices, a coordinate at a time */
typedef struct {
    float x[4], y[4], z[4], s[4], t[4];
} Four;

typedef struct Mesh {
    struct Mesh *next;
    const uint32_t *chain;
    int in_qw, kind;     /* the program's, which say how the packets are read */
    uint32_t head[16];   /* the chain's first quadwords, a cheap look that it's the one read */
    uintptr_t from, to;  /* where its packets lie */
    int nv, nx;          /* 0: not a mesh's (the packets are taken as they come) */
    uint32_t prim;
    int colours_same;
    Four *v;
    uint32_t *rgba, *shaded; /* the vertices' colours (NULL: the material's), and times fade */
    ClayQ fade;
    int shaded_ok;
    uint16_t *x;
} Mesh;

static Mesh *buckets[BUCKETS];
static int on = -1, snap, check;
static struct {
    uintptr_t from, to;
    uint32_t at;
} writes[WRITES]; /* the last, which a state loaded may undo */
static int nwrites;
static uint32_t clock;  /* loads and frames so far */
static uint32_t stat_made, stat_not, stat_draws, stat_verts, stat_tris, stat_cut, stat_some, stat_out, stat_stale, stat_forgot;

static void *grown(void *p, int *room, int want, size_t size)
{
    if (want > *room) {
        *room = want * 2;
        p = realloc(p, size * (size_t)*room);
        if (p == NULL) {
            host_fatal("native: no room for a mesh");
        }
    }
    return p;
}

static void mesh_free(Mesh *m)
{
    free(m->v);
    free(m->rgba);
    free(m->shaded);
    free(m->x);
    free(m);
}

/* the meshes read from from to to forgotten */
static void forget(uintptr_t from, uintptr_t to)
{
    int i;

    for (i = 0; i < BUCKETS; i++) {
        Mesh **at = &buckets[i], *m;

        while ((m = *at) != NULL) {
            if (m->from < to && m->to > from) {
                *at = m->next;
                mesh_free(m);
                stat_forgot++;
            } else {
                at = &m->next;
            }
        }
    }
}

static void written(uintptr_t from, uintptr_t to)
{
    int i, n = 0;

    for (i = 0; i < nwrites; i++) {
        if (clock - writes[i].at < LOAD_REACH && !(writes[i].from >= from && writes[i].to <= to)) {
            writes[n++] = writes[i];
        }
    }
    if (n == WRITES) { /* (more than are kept: as if all had been) */
        from = 0;
        to = UINTPTR_MAX;
        n = 0;
    }
    writes[n].from = from;
    writes[n].to = to;
    writes[n].at = clock;
    nwrites = n + 1;
    forget(from, to);
}

void native_mesh_written(const void *p, uint32_t size)
{
    written((uintptr_t)p, (uintptr_t)p + size);
}

void native_mesh_moved(void)
{
    written(0, UINTPTR_MAX);
}

void native_mesh_frame(void)
{
    clock++;
}

static void loaded(void)
{
    int i;

    clock++;
    for (i = 0; i < nwrites; i++) {
        if (clock - writes[i].at < LOAD_REACH) {
            forget(writes[i].from, writes[i].to);
        }
    }
}

void native_mesh_start(void)
{
    state_on_load(loaded);
}

/* a coordinate no product of a transform's overflows with */
static int plain(uint32_t u)
{
    return (u << 1) == 0 || ((u >> 23 & 0xFF) - 87u) <= 146u - 87u;
}

/* c's four whole numbers from 0 to 255 as a colour; 0 if they aren't */
static int whole_colour(const ClayQ *c, uint32_t *rgba)
{
    int f;

    *rgba = 0;
    for (f = 0; f < 4; f++) {
        if (!(c->f[f] >= 0.0f && c->f[f] <= 255.0f) || c->f[f] != (float)(int)c->f[f]) {
            return 0;
        }
        *rgba |= (uint32_t)(int)c->f[f] << (8 * f);
    }
    return 1;
}

/* a strip's vertex as the heap has it */
typedef struct {
    uint32_t w[6]; /* X, Y, Z, colour, S, T */
} Key;

/* the strips at chain read into m; 0 when they aren't a mesh's */
static int mesh_read(Mesh *m)
{
    static Key *keys;
    static uint16_t *x;
    static uint32_t table[1 << 17]; /* a vertex's number, and in the upper half the read it's from */
    static uint32_t reads;
    static int keys_room, x_room;
    const uint32_t *tag = m->chain;
    int coloured = m->kind != CLAY_MATERIAL && m->kind != CLAY_UNTEXTURED_MATERIAL;
    int textured = m->kind != CLAY_UNTEXTURED && m->kind != CLAY_UNTEXTURED_MATERIAL;
    int nv = 0, nx = 0, guard, last = 0, first = 1, i, k, seen[3] = { 0, 0, 0 };

    m->from = (uintptr_t)tag;
    m->to = (uintptr_t)(tag + 4);
    if (++reads == 65536) {
        memset(table, 0, sizeof table);
        reads = 1;
    }
    for (guard = 0; !last && guard < 4096; guard++) {
        uint32_t qwc = tag[0] & 0xFFFF, id = tag[0] >> 28 & 7;
        const uint32_t *q = tag + 4, *end = q + qwc * 4;

        if ((id != 1 && id != 2 && id != 6) || tag[2] != 0 || tag[3] != 0) {
            return 0;
        }
        m->from = (uintptr_t)tag < m->from ? (uintptr_t)tag : m->from;
        m->to = (uintptr_t)end > m->to ? (uintptr_t)end : m->to;
        while (q < end) {
            const ClayQ *head = (const ClayQ *)(q + 4), *gif = head + 1, *in = head + 2;
            uint32_t n = gif->u[0] & 0x7FFF, num = q[3] >> 16 & 0xFF, prim = gif->u[1] >> 15 & 0x7FF;

            /* STCYCL 4, 4; UNPACK V4-32 to the buffer's top; the strip; MSCNT */
            if (q[0] != 0 || q[1] != 0 || q[2] != 0x01000404u || q[3] >> 24 != 0x6C || (q[3] & 0x83FF) != 0x8000 ||
                (uint16_t)head->u[0] != 1 || n == 0 || (num ? num : 256) != n * (uint32_t)m->in_qw + 2 ||
                !(gif->u[1] >> 14 & 1) || (in + n * (uint32_t)m->in_qw)->u[0] >> 24 != 0x17) {
                return 0;
            }
            if (first) {
                m->prim = prim;
            } else if (prim != m->prim) {
                return 0;
            }
            keys = grown(keys, &keys_room, nv + (int)n, sizeof *keys);
            x = grown(x, &x_room, nx + 3 * (int)n, sizeof *x);
            for (i = 0; i < (int)n; i++, in += m->in_qw) {
                Key key;
                uint32_t h = 2166136261u;

                memset(&key, 0, sizeof key);
                for (k = 0; k < 3; k++) {
                    key.w[k] = in->u[k];
                    if (!plain(in->u[k])) {
                        return 0;
                    }
                }
                if (coloured && !whole_colour(&in[1], &key.w[3])) {
                    return 0;
                }
                if (textured) {
                    const ClayQ *st = &in[m->in_qw - 1];

                    if (!plain(st->u[0]) || !plain(st->u[1]) || st->f[2] != 1.0f) {
                        return 0;
                    }
                    key.w[4] = st->u[0];
                    key.w[5] = st->u[1];
                }
                for (k = 0; k < 6; k++) {
                    h = (h ^ key.w[k]) * 16777619u;
                    h ^= h >> 15;
                }
                h &= (1u << 17) - 1;
                while (table[h] >> 16 == reads && memcmp(&keys[table[h] & 0xFFFF], &key, sizeof key) != 0) {
                    h = (h + 1) & ((1u << 17) - 1);
                }
                if (table[h] >> 16 != reads) {
                    if (nv == 65535) {
                        return 0;
                    }
                    table[h] = reads << 16 | (uint32_t)nv;
                    keys[nv++] = key;
                }
                seen[0] = seen[1];
                seen[1] = seen[2];
                seen[2] = (int)(table[h] & 0xFFFF);
                if ((uint16_t)in->u[3] & 0x8000) {
                    continue;
                }
                if (first && i < 2) { /* (it would join the strip before it) */
                    return 0;
                }
                if (seen[0] != seen[1] && seen[1] != seen[2] && seen[0] != seen[2]) {
                    x[nx++] = (uint16_t)seen[0];
                    x[nx++] = (uint16_t)seen[1];
                    x[nx++] = (uint16_t)seen[2];
                }
            }
            first = 0;
            q = (const uint32_t *)(in + 1);
        }
        if (q != end) {
            return 0;
        }
        last = id == 6;
        tag = id == 2 ? (const uint32_t *)(uintptr_t)(tag[1] & 0x0FFFFFF0) : end;
    }
    if (!last || nx <= 3 * SMALL) {
        return 0;
    }
    m->v = calloc((size_t)(nv + 3) / 4, sizeof *m->v);
    m->x = malloc(sizeof *m->x * (size_t)nx);
    if (coloured) {
        m->rgba = calloc((size_t)PADDED(nv), sizeof *m->rgba);
        m->shaded = calloc((size_t)PADDED(nv), sizeof *m->shaded);
    }
    if (m->v == NULL || m->x == NULL || (coloured && (m->rgba == NULL || m->shaded == NULL))) {
        host_fatal("native: no room for a mesh");
    }
    m->colours_same = 1;
    for (i = 0; i < nv; i++) {
        Four *f = &m->v[i >> 2];

        memcpy(&f->x[i & 3], &keys[i].w[0], 4);
        memcpy(&f->y[i & 3], &keys[i].w[1], 4);
        memcpy(&f->z[i & 3], &keys[i].w[2], 4);
        memcpy(&f->s[i & 3], &keys[i].w[4], 4);
        memcpy(&f->t[i & 3], &keys[i].w[5], 4);
        if (coloured) {
            m->rgba[i] = keys[i].w[3];
            m->colours_same &= keys[i].w[3] == keys[0].w[3];
        }
    }
    for (; i < PADDED(nv); i++) { /* (the last again, so what it's outside of is theirs) */
        Four *f = &m->v[i >> 2];

        f->x[i & 3] = m->v[(nv - 1) >> 2].x[(nv - 1) & 3];
        f->y[i & 3] = m->v[(nv - 1) >> 2].y[(nv - 1) & 3];
        f->z[i & 3] = m->v[(nv - 1) >> 2].z[(nv - 1) & 3];
    }
    memcpy(m->x, x, sizeof *x * (size_t)nx);
    m->nv = nv;
    m->nx = nx;
    return 1;
}

static Mesh *mesh_new(const uint32_t *chain, const ClayProgram *p)
{
    Mesh *m = calloc(1, sizeof *m);

    if (m == NULL) {
        host_fatal("native: no room for a mesh");
    }
    m->chain = chain;
    m->in_qw = p->in_qw;
    m->kind = p->kind;
    memcpy(m->head, chain, sizeof m->head);
    if (mesh_read(m)) {
        stat_made++;
    } else {
        m->nv = m->nx = 0;
        stat_not++;
    }
    return m;
}

/* CFJ_MESH_CHECK: whether m is what the heap has */
static void mesh_check(const Mesh *m, const ClayProgram *p)
{
    Mesh *now = mesh_new(m->chain, p);

    if (now->nv != m->nv || now->nx != m->nx || now->prim != m->prim ||
        (m->nv > 0 && (memcmp(now->v, m->v, sizeof *m->v * (size_t)((m->nv + 3) / 4)) != 0 ||
                       memcmp(now->x, m->x, sizeof *m->x * (size_t)m->nx) != 0 ||
                       (m->rgba != NULL && memcmp(now->rgba, m->rgba, sizeof *m->rgba * (size_t)m->nv) != 0)))) {
        if (stat_stale++ < 8) {
            host_log("native: vsync %u: a mesh isn't what its clay has", host_vsyncs);
        }
    }
    mesh_free(now);
}

static Mesh *mesh_at(const uint32_t *chain, const ClayProgram *p)
{
    Mesh **bucket = &buckets[((uintptr_t)chain >> 4) * 2654435761u >> 23 & (BUCKETS - 1)], **at = bucket, *m;

    for (; (m = *at) != NULL; at = &m->next) {
        if (m->chain == chain && m->in_qw == p->in_qw && m->kind == p->kind) {
            if (memcmp(m->head, chain, sizeof m->head) == 0) {
                return m;
            }
            *at = m->next;
            mesh_free(m);
            break;
        }
    }
    m = mesh_new(chain, p);
    m->next = *bucket;
    *bucket = m;
    return m;
}

/* m's colours times fade, kept until the fade changes */
static const uint32_t *shade(Mesh *m, const ClayQ *fade)
{
    int i, f;

    if (fade == NULL || (fade->f[0] == 1.0f && fade->f[1] == 1.0f && fade->f[2] == 1.0f && fade->f[3] == 1.0f)) {
        return m->rgba;
    }
    if (m->shaded_ok && memcmp(&m->fade, fade, sizeof *fade) == 0) {
        return m->shaded;
    }
    for (i = 0; i < m->nv; i++) {
        uint32_t c = m->rgba[i], o = 0;

        if (i > 0 && c == m->rgba[i - 1]) {
            m->shaded[i] = m->shaded[i - 1];
            continue;
        }
        for (f = 0; f < 4; f++) {
            float v = (float)(c >> (8 * f) & 255) * fade->f[f];

            o |= (v >= 255.0f ? 255u : v > 0.0f ? (uint32_t)(int)v : 0u) << (8 * f);
        }
        m->shaded[i] = o;
    }
    m->fade = *fade;
    m->shaded_ok = 1;
    return m->shaded;
}

/* m's vertices through the matrices at mm (the screen's four columns, then the clip space's) and tex (or NULL) to
   the GPU's at o, one colour or each its own; codes: the planes each is outside of, in fours. The codes or'd (*any),
   and and'd (*all) */
static inline __attribute__((always_inline)) void vertices(const Mesh *m, const ClayQ *mm, const ClayQ *tex,
                                                           int textured, int snapped, const ClayView *view,
                                                           const uint32_t *rgba, uint32_t colour, GpuVertex *o,
                                                           uint32_t *codes, uint32_t *any, uint32_t *all)
{
    const float scale = (float)view->scale, ox = 0.5f - (float)(view->ofx * view->scale) / 16.0f,
                oy = 0.5f - (float)(view->ofy * view->scale) / 16.0f;
    const V4 zmax = v4((float)view->zmax), one = v4(1.0f), zero = v4(0.0f);
    int n = (m->nv + 3) / 4, b, i;
    uint32_t some = 0, each = 63;
    const uint32_t c4[4] = { colour, colour, colour, colour };

#define ROW(at, k) \
    v4_add(v4_mla(v4_mla(v4_mul(x, v4((at)[0].f[k])), y, (at)[1].f[k]), z, (at)[2].f[k]), v4((at)[3].f[k]))
    for (b = 0; b < n; b++, o += 4, codes += 4) {
        const Four *in = &m->v[b];
        V4 x = v4_load(in->x), y = v4_load(in->y), z = v4_load(in->z);
        V4 sx = ROW(mm, 0), sy = ROW(mm, 1), sz = ROW(mm, 2), q = v4_recip(ROW(mm, 3)), s = zero, t = zero;

        __builtin_prefetch(in + 2);
        v4_codes_out(codes, ROW(mm + 4, 0), ROW(mm + 4, 1), ROW(mm + 4, 2), ROW(mm + 4, 3));
        for (i = 0; i < 4; i++) {
            some |= codes[i];
            each &= codes[i];
        }
        sx = v4_mul(sx, q);
        sy = v4_mul(sy, q);
        sz = v4_mul(sz, q);
        if (snapped) {
            sx = v4_mul(v4_whole(v4_mul(sx, v4(16.0f))), v4(1.0f / 16.0f));
            sy = v4_mul(v4_whole(v4_mul(sy, v4(16.0f))), v4(1.0f / 16.0f));
        }
        sz = v4_whole(sz); /* (the game's sprites and models lie at the same whole Zs, the later over the earlier) */
        sx = v4_mla(v4(ox), sx, scale);
        sy = v4_mla(v4(oy), sy, scale);
        sz = v4_mul(v4_min(sz, zmax), v4(view->zscale));
        if (textured) {
            s = v4_load(in->s);
            t = v4_load(in->t);
            if (tex != NULL) {
                V4 s1 = v4_add(v4_mla(v4_mul(s, v4(tex[0].f[0])), t, tex[1].f[0]), v4(tex[2].f[0]));

                t = v4_add(v4_mla(v4_mul(s, v4(tex[0].f[1])), t, tex[1].f[1]), v4(tex[2].f[1]));
                s = s1;
            }
            s = v4_mul(s, q);
            t = v4_mul(t, q);
        } else {
            q = one;
        }
        v4_first(o, sx, sy, sz, s);
        v4_second(o, t, q, rgba != NULL ? &rgba[4 * b] : c4);
    }
#undef ROW
    *any = some;
    *all = each;
}

static GpuVertex *made;
static uint32_t *codes;
static int made_room, codes_room;

/* the mesh drawn with some of its vertices outside the clip space: the triangles all inside, only the vertices they
   use */
static void draw_some(const Mesh *m, const GSSetup *s, GpuImage *texture)
{
    static int *number;
    static int number_room;
    int i, k, nv = 0, nx = 0, base;
    GpuVertex *v;
    uint16_t *x;

    number = grown(number, &number_room, m->nv, sizeof *number);
    memset(number, -1, sizeof *number * (size_t)m->nv);
    if (!gpu_draw_mesh_room(m->nv, m->nx, &v, &x, &base)) {
        return;
    }
    for (i = 0; i < m->nx; i += 3) {
        const uint16_t *in = &m->x[i];

        if ((codes[in[0]] | codes[in[1]] | codes[in[2]]) != 0) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            if (number[in[k]] < 0) {
                number[in[k]] = nv;
                v[nv++] = made[in[k]];
            }
            x[nx++] = (uint16_t)(base + number[in[k]]);
        }
    }
    if (nx > 0) {
        gpu_draw_mesh(s, nv, nx, texture);
    }
}

int native_mesh_draw(const uint32_t *chain, int prog, const ClayQ *m, const ClayQ *material)
{
    const ClayProgram *p = clay_xform_program(prog);
    const ClayQ *mm = p->faded ? &m[1] : m, *tex = p->tex ? &m[p->tex] : NULL;
    const uint32_t *rgba = NULL;
    const GSSetup *s;
    GSDrawState st;
    ClayView view;
    GpuImage *texture;
    Mesh *mesh;
    uint32_t colour = 0, any, all;
    int textured, i;

    if (on < 0) {
        const char *e = getenv("CFJ_MESH");

        on = e == NULL || *e != '0';
        e = getenv("CFJ_MESH_SNAP");
        snap = e != NULL && *e == '1';
        e = getenv("CFJ_MESH_CHECK");
        check = e != NULL && *e == '1';
    }
    if (!on || gs_nodraw || gs_pipe_away() || (p->kind == CLAY_CLIPPER && p->fan == 12)) { /* (the fog's: as it comes) */
        return 0;
    }
    mesh = mesh_at(chain, p);
    if (check) {
        mesh_check(mesh, p);
    }
    if (mesh->nv == 0) {
        return 0;
    }
    for (i = 0; i < 32; i++) {
        if (!plain(mm[i >> 2].u[i & 3])) {
            return 0;
        }
    }
    gs_write_reg(GS_PRIM, mesh->prim);
    gs_draw_state_now(&st);
    s = native_clay_setup(&st, &view);
    if (p->material != NULL) {
        ClayQ c;

        p->material(&c, m, material);
        colour = (c.u[0] & 255) | (c.u[1] & 255) << 8 | (c.u[2] & 255) << 16 | (c.u[3] & 255) << 24;
    } else {
        if (!s->iip && !mesh->colours_same) {
            return 0;
        }
        rgba = shade(mesh, p->faded ? &m[0] : NULL);
    }
    textured = s->tme && p->kind != CLAY_UNTEXTURED && p->kind != CLAY_UNTEXTURED_MATERIAL;
    made = grown(made, &made_room, PADDED(mesh->nv), sizeof *made);
    codes = grown(codes, &codes_room, PADDED(mesh->nv), sizeof *codes);
    stat_draws++;
    stat_verts += (uint32_t)mesh->nv;
    stat_tris += (uint32_t)mesh->nx / 3;
    if (!snap) {
        if (textured) {
            vertices(mesh, mm, tex, 1, 0, &view, rgba, colour, made, codes, &any, &all);
        } else {
            vertices(mesh, mm, NULL, 0, 0, &view, rgba, colour, made, codes, &any, &all);
        }
    } else {
        vertices(mesh, mm, tex, textured, 1, &view, rgba, colour, made, codes, &any, &all);
    }
    if (all != 0) {
        stat_out++;
        return 1;
    }
    if (any != 0) {
        if (p->kind == CLAY_CLIPPER) {
            stat_cut++;
            return 0;
        }
        stat_some++;
    }
    if (!gpu_draw_mesh_takes(s, mesh->nx / 3) || !native_mesh_pass(&texture)) {
        return 1;
    }
    if (any != 0) {
        draw_some(mesh, s, texture);
    } else {
        GpuVertex *v;
        uint16_t *x;
        int base;

        if (!gpu_draw_mesh_room(mesh->nv, mesh->nx, &v, &x, &base)) {
            return 1;
        }
        memcpy(v, made, sizeof *v * (size_t)mesh->nv);
        for (i = 0; i < mesh->nx; i++) {
            x[i] = (uint16_t)(mesh->x[i] + base);
        }
        gpu_draw_mesh(s, mesh->nv, mesh->nx, texture);
    }
    return 1;
}

void native_mesh_report(void)
{
    if (stat_draws == 0 && stat_not == 0) {
        return;
    }
    host_log("native: %u meshes made (%u forgotten), %u chains not a mesh's; %u drawn, %u vertices, %u triangles, "
             "%u with some outside, %u all, %u left to be cut",
             stat_made, stat_forgot, stat_not, stat_draws, stat_verts, stat_tris, stat_some, stat_out, stat_cut);
    if (check) {
        host_log("native: %u meshes weren't what their clays had", stat_stale);
    }
}
