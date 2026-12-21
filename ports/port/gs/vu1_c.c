/*
 * vu1_c.c  VU1's programs as C (decision 4), each as its microcode does it to the bit: the same arithmetic in the
 * same order, clamped as the interpreter clamps, and the same writes to VU1's data memory, its quadruple buffer of
 * vertices left over between calls included. vu1_run.c calls them; --vu1 check compares them with the interpreter.
 *
 * The programs share a shape. MSCAL 0 loads the matrices (flPS2AddMatrix_*) from the start of data memory; each MSCNT
 * after it takes a packet at TOP: a header (x: 1, vertices; else GS data to pass on), a GIF tag, then the data,
 * and kicks its output from TOP + 0xF8. Vertex output lags two vertices behind the input: a stage of two vertices
 * at quadwords 1018 to 1023 carries over from packet to packet (and from clay to clay), and goes out at the front
 * of the next packet's strip, the GIF tag's NLOOP raised by two to take it.
 */
#include <math.h>
#include <string.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#include "vu1.h"

#define MEM(a) (e->mem[(a) & 0x3FF])

/* ACC = m[0] * v.x, ACC += m[1] * v.y, ACC += m[2] * v.z, the result ACC + m[3] (MULAx, MADDAy, MADDAz, MADDw with
   vf0's w, 1) */
static void transform(VF *d, const VF *m, const VF *v)
{
    int f;

    for (f = 0; f < 4; f++) {
        float acc = vu_clamp(m[0].f[f] * v->f[0]);

        acc = vu_clamp(acc + m[1].f[f] * v->f[1]);
        acc = vu_clamp(acc + m[2].f[f] * v->f[2]);
        d->f[f] = vu_clamp(acc + m[3].f[f] * 1.0f);
    }
}

/* A word the clamps can't touch in a transform: zero, or between 2^-40 and 2^20 in size. With the matrices' words
   and a vertex's X, Y and Z all so, every product is 0 or at least 2^-80, so a multiple of 2^-103, and every sum
   0 or at least 2^-103; none is above 2^42: no denormal and no overflow anywhere, and the clamps change nothing */
static int tame(uint32_t u)
{
    return (u << 1) == 0 || ((u >> 23 & 0xFF) - 87u) <= 146u - 87u;
}

static int tame_matrices(const VF *m, int n)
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

static int tame_xyz(const VF *v)
{
    return tame(v->u[0]) && tame(v->u[1]) && tame(v->u[2]);
}

/* transform's arithmetic for tame words, the same products and sums in the same order without the clamps; with
   NEON, the four lanes at once (its flushing of denormals and its default NaN meet neither): VMLA rounds the
   product before it adds, and -0 added to the first product leaves it as it is */
static void transform_tame(VF *d, const VF *m, const VF *v)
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
    return vu_clamp(x != 0.0f ? 1.0f / x : signbit(x) ? -3.4028235e38f : 3.4028235e38f);
}

/* FTOI0 and FTOI4: the scale is 1 or 16, so the product is exact in single precision (or infinite), and the
   bounds are 2^31 and -2^31 as floats; no doubles, which the 3DS's and the MiSTer's VFP are slow at */
static int32_t ftoi(float x, float scale)
{
    float v = x * scale;

    return v >= 2147483648.0f ? 0x7FFFFFFF : v <= -2147483648.0f ? (int32_t)0x80000000 : (int32_t)v;
}

/* CLIP: the judgement of v against its w, shifted into the flags */
static uint32_t clip(uint32_t flags, const VF *v)
{
    float w = fabsf(v->f[3]);
    uint32_t j = 0;

    j |= v->f[0] > w ? 1 : 0;
    j |= v->f[0] < -w ? 2 : 0;
    j |= v->f[1] > w ? 4 : 0;
    j |= v->f[1] < -w ? 8 : 0;
    j |= v->f[2] > w ? 16 : 0;
    j |= v->f[2] < -w ? 32 : 0;
    return ((flags << 6) | j) & 0xFFFFFF;
}

/* MSCAL 0: the matrices from quadword first on into vf1 on */
static void load_matrices(VU1Regs *r, VU1Env *e, int first, int n, uint32_t pc)
{
    int k;

    for (k = 0; k < n; k++) {
        r->vf[1 + k] = MEM(first + k);
    }
    r->pc = pc;
}

/* the packet at TOP, its GIF tag copied to the output's front: 1 if its header's x says vertices */
typedef struct {
    uint16_t top, in, start, out, nloop, n;
} Packet;

static int packet_start(VU1Env *e, Packet *p, uint16_t out_offset)
{
    VF tag;

    p->top = (uint16_t)e->top;
    p->in = p->top + 2;
    p->start = p->out = p->top + out_offset;
    tag = MEM(p->top + 1);
    p->nloop = (uint16_t)tag.u[0];
    p->n = p->nloop & 0x7FFF;
    MEM(p->out) = tag;
    return (uint16_t)MEM(p->top).u[0] == 1;
}

/* GS data, passed on as it is: the NLOOP quadwords after the GIF tag; where the input ends */
static uint16_t pass_on(VU1Env *e, const Packet *p)
{
    uint16_t in = p->in, out = p->out, n = p->n;

    do {
        MEM(++out) = MEM(in++);
    } while (--n != 0);
    return in;
}

/* a strip's vertices go out two behind: the GIF tag takes the two left from the last packet */
static void strip_start(VU1Env *e, Packet *p)
{
    MEM(p->out).u[0] = (uint16_t)(p->nloop + 2);
    p->out++;
}

/* and the two held back go out at its end, n quadwords a vertex from the stage at 1024 - 2n */
static void strip_end(VU1Env *e, Packet *p, int n)
{
    VF held[6];
    int f;

    for (f = 0; f < n; f++) {
        held[f] = MEM(1024 - n + f);
        held[n + f] = MEM(1024 - 2 * n + f);
    }
    for (f = 0; f < 2 * n; f++) {
        MEM(p->out++) = held[f];
    }
    e->kick(e, p->start);
}

#define ENTRY(...)                                                                                                     \
    do {                                                                                                               \
        static const uint32_t pcs[] = { __VA_ARGS__ };                                                                 \
        unsigned k_;                                                                                                   \
                                                                                                                       \
        if (addr != 0xFFFFFFFF) {                                                                                      \
            return 0;                                                                                                  \
        }                                                                                                              \
        for (k_ = 0; k_ < sizeof pcs / sizeof pcs[0] && pcs[k_] != r->pc; k_++) {                                      \
        }                                                                                                              \
        if (k_ == sizeof pcs / sizeof pcs[0]) {                                                                        \
            return 0;                                                                                                  \
        }                                                                                                              \
    } while (0)

static void ftoi_all(VF *v, float scale)
{
#ifdef __ARM_NEON
    /* VCVT as ftoi's conversion is on ARM: toward zero, saturating, NaN to 0; with #4, by 16 exactly first (a
       denormal, which NEON takes as 0, comes to 0 either way) */
    float32x4_t f = vld1q_f32(v->f);

    vst1q_s32(v->i, scale == 16.0f ? vcvtq_n_s32_f32(f, 4) : vcvtq_s32_f32(f));
#else
    int f;

    for (f = 0; f < 4; f++) {
        v->i[f] = ftoi(v->f[f], scale);
    }
#endif
}

static void scale_all(VF *v, float q, int n)
{
    int f;

    for (f = 0; f < n; f++) {
        v->f[f] = vu_clamp(v->f[f] * q);
    }
}

/* the fast loops' condition: a strip's reads (in, n vertices of in_qw quadwords) and writes (out, out_qw a vertex)
   neither wrap past the end of data memory nor touch the stage (its top `stage` quadwords), so the stage can live
   in locals and memory be reached without the wrap */
static int stage_apart(const Packet *p, int in_qw, int out_qw, int stage)
{
    uint32_t in = p->in & 0x3FF, out = p->out & 0x3FF, n = p->n;

    return n != 0 && in + n * in_qw <= 1024u - stage && out + n * out_qw <= 1024u - stage;
}

/* 000f_0002: textured, unlit; vertices of position (w's low half: the ADC bit), colour and STQ */
static int prog_000f_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 1, 8, 0x0A);
        return 1;
    }
    ENTRY(0x0A, 0x23, 0x56);
    if (!packet_start(e, &p, 0xF8)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x23;
        return 1;
    }
    strip_start(e, &p);
    do {
        VF pos = MEM(p.in), colour = MEM(p.in + 1), stq = MEM(p.in + 2);
        VF screen, clipped, held[6];
        uint16_t adc = (uint16_t)pos.u[3];
        float q;
        int f;

        p.in += 3;
        transform(&screen, &r->vf[1], &pos);
        transform(&clipped, &r->vf[5], &pos);
        for (f = 0; f < 6; f++) {
            held[f] = MEM(1018 + f);
        }
        q = reciprocal(screen.f[3]);
        ftoi_all(&colour, 1.0f);
        /* the vertex two back goes out */
        MEM(p.out++) = held[3];
        MEM(p.out++) = held[4];
        MEM(p.out++) = held[5];
        r->clip = clip(r->clip, &clipped);
        MEM(1019) = colour;
        MEM(1021) = held[0];
        MEM(1022) = held[1];
        scale_all(&screen, q, 4);
        r->vf[24].f[0] = stq.f[0];
        r->vf[24].f[1] = stq.f[1];
        r->vf[24].f[2] = stq.f[2];
        scale_all(&r->vf[24], q, 3);
        /* a vertex with itself or the two before it off the guard band goes without a drawing kick (FCAND, read
           by the branch after it as it is) */
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        MEM(1023) = held[2];
        MEM(1018) = r->vf[24];
        MEM(1020).u[3] = adc;
        MEM(1020).u[0] = screen.u[0];
        MEM(1020).u[1] = screen.u[1];
        MEM(1020).u[2] = screen.u[2];
    } while (--p.n != 0);
    strip_end(e, &p, 3);
    r->pc = 0x56;
    return 1;
}

/* 000f_0006: untextured, unlit; vertices of position and colour, out as colour and XYZ */
static int prog_000f_0006(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;
    VF pos, colour, screen;
    uint16_t flags;

    if (addr == 0) {
        load_matrices(r, e, 1, 8, 0x0A);
        return 1;
    }
    ENTRY(0x0A, 0x24, 0x53);
    if (!packet_start(e, &p, 0xF8)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x24;
        return 1;
    }
    /* the loop works a vertex ahead: the screen transform of the next one goes with this one's clip test */
    pos = MEM(p.in);
    strip_start(e, &p);
    flags = (uint16_t)pos.u[3];
    colour = MEM(p.in + 1);
    p.in += 2;
    transform(&screen, &r->vf[1], &pos);
    if (stage_apart(&p, 2, 2, 4)) {
        /* as below, the stage (1020 to 1023: colour and XYZ, then the vertex before's) in locals */
        const VF *in = &e->mem[p.in];
        VF *out = &e->mem[p.out];
        VF m[8], s20 = MEM(1020), s21 = MEM(1021), s22 = MEM(1022), s23 = MEM(1023);
        uint32_t clipf = r->clip;
        uint16_t vi1 = r->vi[1], n = p.n;
        int tm;

        memcpy(m, &r->vf[1], sizeof m);
        tm = tame_matrices(m, 8);
        do {
            VF clipped, c;
            uint16_t adc = flags;
            float q;

            if (tm && tame_xyz(&pos)) {
                transform_tame(&clipped, &m[4], &pos);
            } else {
                transform(&clipped, &m[4], &pos);
            }
            pos = in[0];
            q = reciprocal(screen.f[3]);
            c = colour;
            ftoi_all(&c, 1.0f);
            flags = (uint16_t)in[0].u[3];
            colour = in[1];
            in += 2;
            clipf = clip(clipf, &clipped);
            out[0] = s22;
            out[1] = s23;
            out += 2;
            s22 = s20;
            s23 = s21;
            scale_all(&screen, q, 4);
            ftoi_all(&screen, 16.0f);
            vi1 = (clipf & 0x3FFFF) != 0;
            s20 = c;
            if (vi1 != 0) {
                adc = 0x8000;
            }
            s21.u[0] = screen.u[0];
            s21.u[1] = screen.u[1];
            s21.u[2] = screen.u[2];
            s21.u[3] = adc;
            if (tm && tame_xyz(&pos)) {
                transform_tame(&screen, m, &pos);
            } else {
                transform(&screen, m, &pos);
            }
        } while (--n != 0);
        MEM(1020) = s20;
        MEM(1021) = s21;
        MEM(1022) = s22;
        MEM(1023) = s23;
        r->clip = clipf;
        r->vi[1] = vi1;
        p.out = (uint16_t)(p.out + 2 * p.n);
        strip_end(e, &p, 2);
        r->pc = 0x53;
        return 1;
    }
    do {
        VF clipped, held[4], c;
        uint16_t adc = flags;
        float q;

        transform(&clipped, &r->vf[5], &pos);
        pos = MEM(p.in);
        q = reciprocal(screen.f[3]);
        c = colour;
        ftoi_all(&c, 1.0f);
        flags = (uint16_t)MEM(p.in).u[3];
        colour = MEM(p.in + 1);
        p.in += 2;
        r->clip = clip(r->clip, &clipped);
        held[0] = MEM(1022);
        held[1] = MEM(1023);
        held[2] = MEM(1020);
        held[3] = MEM(1021);
        scale_all(&screen, q, 4);
        MEM(p.out++) = held[0];
        MEM(p.out++) = held[1];
        MEM(1022) = held[2];
        ftoi_all(&screen, 16.0f);
        MEM(1023) = held[3];
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        MEM(1020) = c;
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        MEM(1021).u[0] = screen.u[0];
        MEM(1021).u[1] = screen.u[1];
        MEM(1021).u[2] = screen.u[2];
        MEM(1021).u[3] = adc;
        transform(&screen, &r->vf[1], &pos);
    } while (--p.n != 0);
    strip_end(e, &p, 2);
    r->pc = 0x53;
    return 1;
}

/* 0010_0002: textured, one colour a material; the material's GS data comes with the colour after it, the vertices
   with position and STQ */
static int prog_0010_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 1, 8, 0x0A);
        return 1;
    }
    ENTRY(0x0A, 0x2D, 0x5F);
    if (!packet_start(e, &p, 0xC8)) {
        VF colour = MEM(pass_on(e, &p));
        int f;

        r->i = 128.0f;
        r->vf[29] = colour;
        ftoi_all(&r->vf[29], 1.0f);
        r->vi[15] = (uint16_t)r->vf[29].u[3];
        for (f = 0; f < 4; f++) {
            float c = vu_clamp(colour.f[f] * 128.0f);

            r->vf[27].f[f] = c < 128.0f ? c : 128.0f;
        }
        ftoi_all(&r->vf[27], 1.0f);
        e->kick(e, p.start);
        r->pc = 0x2D;
        return 1;
    }
    strip_start(e, &p);
    if (stage_apart(&p, 2, 3, 6)) {
        /* as below, the stage (1018 to 1023: STQ, colour and XYZ, then the vertex before's) in locals; the colour
           (vf27's XYZ and vi15) is the same for every vertex */
        const VF *in = &e->mem[p.in];
        VF *out = &e->mem[p.out];
        VF m[8], s18 = MEM(1018), s19 = MEM(1019), s20 = MEM(1020), s21 = MEM(1021), s22 = MEM(1022),
                 s23 = MEM(1023), vf28 = r->vf[28], colour;
        uint32_t clipf = r->clip;
        uint16_t vi1 = r->vi[1], n = p.n;
        int tm;

        memcpy(m, &r->vf[1], sizeof m);
        tm = tame_matrices(m, 8);
        colour.u[0] = r->vf[27].u[0];
        colour.u[1] = r->vf[27].u[1];
        colour.u[2] = r->vf[27].u[2];
        colour.u[3] = r->vi[15];
        do {
            VF pos = in[0], stq = in[1], screen, clipped;
            uint16_t adc = (uint16_t)pos.u[3];
            float q;

            in += 2;
            if (tm && tame_xyz(&pos)) {
                transform_tame(&screen, m, &pos);
                transform_tame(&clipped, &m[4], &pos);
            } else {
                transform(&screen, m, &pos);
                transform(&clipped, &m[4], &pos);
            }
            q = reciprocal(screen.f[3]);
            out[0] = s21;
            out[1] = s22;
            out[2] = s23;
            out += 3;
            clipf = clip(clipf, &clipped);
            s21 = s18;
            s22 = s19;
            s23 = s20;
            s19 = colour;
            scale_all(&screen, q, 4);
            vf28.f[0] = stq.f[0];
            vf28.f[1] = stq.f[1];
            vf28.f[2] = stq.f[2];
            scale_all(&vf28, q, 3);
            vi1 = (clipf & 0x3FFFF) != 0;
            if (vi1 != 0) {
                adc = 0x8000;
            }
            ftoi_all(&screen, 16.0f);
            s18 = vf28;
            s20.u[0] = screen.u[0];
            s20.u[1] = screen.u[1];
            s20.u[2] = screen.u[2];
            s20.u[3] = adc;
        } while (--n != 0);
        MEM(1018) = s18;
        MEM(1019) = s19;
        MEM(1020) = s20;
        MEM(1021) = s21;
        MEM(1022) = s22;
        MEM(1023) = s23;
        r->vf[28] = vf28;
        r->clip = clipf;
        r->vi[1] = vi1;
        p.out = (uint16_t)(p.out + 3 * p.n);
        strip_end(e, &p, 3);
        r->pc = 0x5F;
        return 1;
    }
    do {
        VF pos = MEM(p.in), stq = MEM(p.in + 1), screen, clipped, held[6];
        uint16_t adc = (uint16_t)pos.u[3];
        float q;
        int f;

        p.in += 2;
        transform(&screen, &r->vf[1], &pos);
        for (f = 0; f < 3; f++) {
            held[f] = MEM(1021 + f);
        }
        held[3] = MEM(1018);
        held[4] = MEM(1019);
        transform(&clipped, &r->vf[5], &pos);
        q = reciprocal(screen.f[3]);
        held[5] = MEM(1020);
        MEM(p.out++) = held[0];
        MEM(p.out++) = held[1];
        MEM(p.out++) = held[2];
        r->clip = clip(r->clip, &clipped);
        MEM(1021) = held[3];
        MEM(1019).u[3] = r->vi[15];
        scale_all(&screen, q, 4);
        MEM(1019).u[0] = r->vf[27].u[0];
        MEM(1019).u[1] = r->vf[27].u[1];
        MEM(1019).u[2] = r->vf[27].u[2];
        r->vf[28].f[0] = stq.f[0];
        r->vf[28].f[1] = stq.f[1];
        r->vf[28].f[2] = stq.f[2];
        scale_all(&r->vf[28], q, 3);
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        MEM(1022) = held[4];
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        MEM(1023) = held[5];
        MEM(1018) = r->vf[28];
        MEM(1020).u[3] = adc;
        MEM(1020).u[0] = screen.u[0];
        MEM(1020).u[1] = screen.u[1];
        MEM(1020).u[2] = screen.u[2];
    } while (--p.n != 0);
    strip_end(e, &p, 3);
    r->pc = 0x5F;
    return 1;
}

/* 0011_0006: untextured, unlit, faded (flPS2AddMatrix_000F: the fade colour in vf9); position and colour */
static int prog_0011_0006(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;
    VF pos, colour;
    uint16_t flags;

    if (addr == 0) {
        load_matrices(r, e, 2, 8, 0x0B);
        r->vf[9] = MEM(1);
        return 1;
    }
    ENTRY(0x0B, 0x25, 0x51);
    if (!packet_start(e, &p, 0xF8)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x25;
        return 1;
    }
    pos = MEM(p.in);
    flags = (uint16_t)pos.u[3];
    colour = MEM(p.in + 1);
    p.in += 2;
    strip_start(e, &p);
    if (stage_apart(&p, 2, 2, 4)) {
        /* as below, the stage (1020 to 1023: colour and XYZ, then the vertex before's) in locals */
        const VF *in = &e->mem[p.in];
        VF *out = &e->mem[p.out];
        VF m[8], s20 = MEM(1020), s21 = MEM(1021), s22 = MEM(1022), s23 = MEM(1023), fade = r->vf[9];
        uint32_t clipf = r->clip;
        uint16_t vi1 = r->vi[1], n = p.n;
        int tm;

        memcpy(m, &r->vf[1], sizeof m);
        tm = tame_matrices(m, 8);
        do {
            VF screen, clipped;
            uint16_t adc = flags;
            float q;
            int f;

            if (tm && tame_xyz(&pos)) {
                transform_tame(&screen, m, &pos);
                transform_tame(&clipped, &m[4], &pos);
            } else {
                transform(&screen, m, &pos);
                transform(&clipped, &m[4], &pos);
            }
            q = reciprocal(screen.f[3]);
            for (f = 0; f < 4; f++) {
                colour.f[f] = vu_clamp(colour.f[f] * fade.f[f]);
            }
            out[0] = s22;
            out[1] = s23;
            out += 2;
            clipf = clip(clipf, &clipped);
            s22 = s20;
            ftoi_all(&colour, 1.0f);
            s23 = s21;
            flags = (uint16_t)in[0].u[3];
            scale_all(&screen, q, 4);
            pos = in[0];
            vi1 = (clipf & 0x3FFFF) != 0;
            s20 = colour;
            if (vi1 != 0) {
                adc = 0x8000;
            }
            ftoi_all(&screen, 16.0f);
            colour = in[1];
            in += 2;
            s21.u[0] = screen.u[0];
            s21.u[1] = screen.u[1];
            s21.u[2] = screen.u[2];
            s21.u[3] = adc;
        } while (--n != 0);
        MEM(1020) = s20;
        MEM(1021) = s21;
        MEM(1022) = s22;
        MEM(1023) = s23;
        r->clip = clipf;
        r->vi[1] = vi1;
        p.out = (uint16_t)(p.out + 2 * p.n);
        strip_end(e, &p, 2);
        r->pc = 0x51;
        return 1;
    }
    do {
        VF screen, clipped, held[4];
        uint16_t adc = flags;
        float q;
        int f;

        transform(&screen, &r->vf[1], &pos);
        transform(&clipped, &r->vf[5], &pos);
        held[0] = MEM(1022);
        held[1] = MEM(1023);
        held[2] = MEM(1020);
        q = reciprocal(screen.f[3]);
        for (f = 0; f < 4; f++) {
            colour.f[f] = vu_clamp(colour.f[f] * r->vf[9].f[f]);
        }
        held[3] = MEM(1021);
        MEM(p.out++) = held[0];
        MEM(p.out++) = held[1];
        r->clip = clip(r->clip, &clipped);
        MEM(1022) = held[2];
        ftoi_all(&colour, 1.0f);
        MEM(1023) = held[3];
        flags = (uint16_t)MEM(p.in).u[3];
        scale_all(&screen, q, 4);
        pos = MEM(p.in);
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        MEM(1020) = colour;
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        colour = MEM(p.in + 1);
        MEM(1021).u[3] = adc;
        p.in += 2;
        MEM(1021).u[0] = screen.u[0];
        MEM(1021).u[1] = screen.u[1];
        MEM(1021).u[2] = screen.u[2];
    } while (--p.n != 0);
    strip_end(e, &p, 2);
    r->pc = 0x51;
    return 1;
}

/* 0011_0002: textured, unlit, faded; position, colour and STQ */
static int prog_0011_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 2, 8, 0x0B);
        r->vf[9] = MEM(1);
        return 1;
    }
    ENTRY(0x0B, 0x25, 0x58);
    if (!packet_start(e, &p, 0xF8)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x25;
        return 1;
    }
    strip_start(e, &p);
    do {
        VF pos = MEM(p.in), colour = MEM(p.in + 1), stq = MEM(p.in + 2);
        VF screen, clipped, held[6];
        uint16_t adc = (uint16_t)pos.u[3];
        float q;
        int f;

        p.in += 3;
        transform(&screen, &r->vf[1], &pos);
        for (f = 0; f < 3; f++) {
            held[f] = MEM(1021 + f);
        }
        held[3] = MEM(1018);
        held[4] = MEM(1019);
        transform(&clipped, &r->vf[5], &pos);
        q = reciprocal(screen.f[3]);
        for (f = 0; f < 4; f++) {
            colour.f[f] = vu_clamp(colour.f[f] * r->vf[9].f[f]);
        }
        held[5] = MEM(1020);
        MEM(p.out++) = held[0];
        MEM(p.out++) = held[1];
        MEM(p.out++) = held[2];
        r->clip = clip(r->clip, &clipped);
        ftoi_all(&colour, 1.0f);
        MEM(1021) = held[3];
        MEM(1022) = held[4];
        scale_all(&screen, q, 4);
        MEM(1023) = held[5];
        r->vf[24].f[0] = stq.f[0];
        r->vf[24].f[1] = stq.f[1];
        r->vf[24].f[2] = stq.f[2];
        scale_all(&r->vf[24], q, 3);
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        MEM(1019) = colour;
        MEM(1018) = r->vf[24];
        MEM(1020).u[3] = adc;
        MEM(1020).u[0] = screen.u[0];
        MEM(1020).u[1] = screen.u[1];
        MEM(1020).u[2] = screen.u[2];
    } while (--p.n != 0);
    strip_end(e, &p, 3);
    r->pc = 0x58;
    return 1;
}

/* 0012_0002: textured, one colour a material, faded (the fade colour times the material's, kept in vf27);
   position and STQ */
static int prog_0012_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;
    VF pos, stq;
    uint16_t flags;

    if (addr == 0) {
        load_matrices(r, e, 2, 8, 0x0A);
        return 1;
    }
    ENTRY(0x0A, 0x31, 0x66);
    if (!packet_start(e, &p, 0xC8)) {
        VF *c = &r->vf[27];
        int f;

        *c = MEM(pass_on(e, &p));
        r->vf[28] = MEM(1);
        r->i = 128.0f;
        for (f = 0; f < 3; f++) {
            c->f[f] = vu_clamp(c->f[f] * 128.0f);
        }
        for (f = 0; f < 4; f++) {
            c->f[f] = c->f[f] < 128.0f ? c->f[f] : 128.0f;
            c->f[f] = vu_clamp(c->f[f] * r->vf[28].f[f]);
        }
        ftoi_all(c, 1.0f);
        e->kick(e, p.start);
        r->pc = 0x31;
        return 1;
    }
    strip_start(e, &p);
    flags = (uint16_t)MEM(p.in).u[3];
    pos = MEM(p.in);
    stq = MEM(p.in + 1);
    p.in += 2;
    do {
        VF screen, clipped, held[6];
        uint16_t adc = flags;
        float q;
        int f;

        for (f = 0; f < 3; f++) {
            held[f] = MEM(1021 + f);
        }
        held[3] = MEM(1018);
        held[4] = MEM(1019);
        transform(&screen, &r->vf[1], &pos);
        held[5] = MEM(1020);
        MEM(p.out++) = held[0];
        MEM(p.out++) = held[1];
        transform(&clipped, &r->vf[5], &pos);
        q = reciprocal(screen.f[3]);
        MEM(p.out++) = held[2];
        MEM(1021) = held[3];
        MEM(1022) = held[4];
        r->clip = clip(r->clip, &clipped);
        MEM(1023) = held[5];
        MEM(1019) = r->vf[27];
        flags = (uint16_t)MEM(p.in).u[3];
        scale_all(&screen, q, 4);
        pos = MEM(p.in);
        r->vf[28].f[0] = stq.f[0];
        r->vf[28].f[1] = stq.f[1];
        r->vf[28].f[2] = stq.f[2];
        scale_all(&r->vf[28], q, 3);
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        stq = MEM(p.in + 1);
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        p.in += 2;
        MEM(1018) = r->vf[28];
        MEM(1020).u[3] = adc;
        MEM(1020).u[0] = screen.u[0];
        MEM(1020).u[1] = screen.u[1];
        MEM(1020).u[2] = screen.u[2];
    } while (--p.n != 0);
    strip_end(e, &p, 3);
    r->pc = 0x66;
    return 1;
}

/* the texture matrix (vf9 to vf11) on ST: ACC.xy = vf9 * s, ACC.xy += vf10 * t, xy = ACC + vf11 */
static void tex_transform(VF *st, const VF *m)
{
    int f;

    for (f = 0; f < 2; f++) {
        float acc = vu_clamp(m[0].f[f] * st->f[0]);

        acc = vu_clamp(acc + m[1].f[f] * st->f[1]);
        st->f[f] = vu_clamp(acc + m[2].f[f] * 1.0f);
    }
}

/* the strip of 0022 and 0023: position and ST, the material's colour (vf29); STQ times Q in vf26 */
static void strip_texmatrix_material(VU1Regs *r, VU1Env *e, Packet *p)
{
    VF pos, st;

    strip_start(e, p);
    pos = MEM(p->in);
    st = MEM(p->in + 1);
    do {
        VF screen, clipped, held[6];
        uint16_t adc = (uint16_t)MEM(p->in).u[3];
        float q;
        int f;

        p->in += 2;
        transform(&screen, &r->vf[1], &pos);
        for (f = 0; f < 3; f++) {
            held[f] = MEM(1021 + f);
        }
        held[3] = MEM(1018);
        transform(&clipped, &r->vf[5], &pos);
        held[4] = MEM(1019);
        held[5] = MEM(1020);
        MEM(p->out++) = held[0];
        q = reciprocal(screen.f[3]);
        tex_transform(&st, &r->vf[9]);
        MEM(p->out++) = held[1];
        MEM(p->out++) = held[2];
        MEM(1021) = held[3];
        r->clip = clip(r->clip, &clipped);
        MEM(1022) = held[4];
        MEM(1023) = held[5];
        scale_all(&screen, q, 4);
        pos = MEM(p->in);
        r->vf[26].f[0] = st.f[0];
        r->vf[26].f[1] = st.f[1];
        r->vf[26].f[2] = st.f[2];
        scale_all(&r->vf[26], q, 3);
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        MEM(1019) = r->vf[29];
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        st = MEM(p->in + 1);
        MEM(1018) = r->vf[26];
        MEM(1020).u[3] = adc;
        MEM(1020).u[0] = screen.u[0];
        MEM(1020).u[1] = screen.u[1];
        MEM(1020).u[2] = screen.u[2];
    } while (--p->n != 0);
    strip_end(e, p, 3);
}

/* 0022_0002: texture-mapped through a matrix (flPS2AddMatrix_0009), one colour a material (I = 128 from the start
   call); position and ST */
static int prog_0022_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        r->i = 128.0f;
        load_matrices(r, e, 1, 11, 0x0E);
        return 1;
    }
    ENTRY(0x0E, 0x30, 0x62);
    if (!packet_start(e, &p, 0xC8)) {
        VF *c = &r->vf[29];
        int f;

        *c = MEM(pass_on(e, &p));
        for (f = 0; f < 3; f++) {
            c->f[f] = vu_clamp(c->f[f] * r->i);
        }
        for (f = 0; f < 3; f++) {
            c->f[f] = c->f[f] < r->i ? c->f[f] : r->i;
        }
        ftoi_all(c, 1.0f);
        e->kick(e, p.start);
        r->pc = 0x30;
        return 1;
    }
    strip_texmatrix_material(r, e, &p);
    r->pc = 0x62;
    return 1;
}

/* 0023_0002: 0022 faded (flPS2AddMatrix_0013) */
static int prog_0023_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 2, 11, 0x0D);
        return 1;
    }
    ENTRY(0x0D, 0x34, 0x66);
    if (!packet_start(e, &p, 0xBE)) {
        VF *c = &r->vf[29];
        int f;

        *c = MEM(pass_on(e, &p));
        r->vf[28] = MEM(1);
        r->i = 128.0f;
        for (f = 0; f < 3; f++) {
            c->f[f] = vu_clamp(c->f[f] * 128.0f);
        }
        for (f = 0; f < 4; f++) {
            c->f[f] = vu_clamp(c->f[f] * r->vf[28].f[f]);
        }
        for (f = 0; f < 3; f++) {
            c->f[f] = c->f[f] < 128.0f ? c->f[f] : 128.0f;
        }
        ftoi_all(c, 1.0f);
        e->kick(e, p.start);
        r->pc = 0x34;
        return 1;
    }
    strip_texmatrix_material(r, e, &p);
    r->pc = 0x66;
    return 1;
}

/* the strip of 0024 and 0025: position, colour (times the fade colour in 0025) and ST; STQ times Q in vf26 */
static void strip_texmatrix_colour(VU1Regs *r, VU1Env *e, Packet *p, const VF *fade)
{
    VF pos, colour;

    strip_start(e, p);
    pos = MEM(p->in);
    colour = MEM(p->in + 1);
    do {
        VF screen, clipped, held[6], st;
        uint16_t adc = (uint16_t)MEM(p->in).u[3];
        float q;
        int f;

        st = MEM(p->in + 2);
        p->in += 3;
        transform(&screen, &r->vf[1], &pos);
        for (f = 0; f < 3; f++) {
            held[f] = MEM(1021 + f);
        }
        held[3] = MEM(1018);
        transform(&clipped, &r->vf[5], &pos);
        held[4] = MEM(1019);
        held[5] = MEM(1020);
        MEM(p->out++) = held[0];
        q = reciprocal(screen.f[3]);
        if (fade != NULL) {
            for (f = 0; f < 4; f++) {
                colour.f[f] = vu_clamp(colour.f[f] * fade->f[f]);
            }
        }
        MEM(p->out++) = held[1];
        tex_transform(&st, &r->vf[9]);
        MEM(p->out++) = held[2];
        MEM(1021) = held[3];
        MEM(1022) = held[4];
        r->clip = clip(r->clip, &clipped);
        MEM(1023) = held[5];
        ftoi_all(&colour, 1.0f);
        scale_all(&screen, q, 4);
        pos = MEM(p->in);
        r->vf[26].f[0] = st.f[0];
        r->vf[26].f[1] = st.f[1];
        r->vf[26].f[2] = st.f[2];
        scale_all(&r->vf[26], q, 3);
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        MEM(1019) = colour;
        colour = MEM(p->in + 1);
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        MEM(1018) = r->vf[26];
        MEM(1020).u[3] = adc;
        MEM(1020).u[0] = screen.u[0];
        MEM(1020).u[1] = screen.u[1];
        MEM(1020).u[2] = screen.u[2];
    } while (--p->n != 0);
    strip_end(e, p, 3);
}

/* 0024_0002: texture-mapped through a matrix, unlit; position, colour and ST */
static int prog_0024_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 1, 11, 0x0D);
        return 1;
    }
    ENTRY(0x0D, 0x26, 0x59);
    if (!packet_start(e, &p, 0xFA)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x26;
        return 1;
    }
    strip_texmatrix_colour(r, e, &p, NULL);
    r->pc = 0x59;
    return 1;
}

/* 0025_0002: 0024 faded (the fade colour in vf12) */
static int prog_0025_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 2, 11, 0x0E);
        r->vf[12] = MEM(1);
        return 1;
    }
    ENTRY(0x0E, 0x28, 0x5B);
    if (!packet_start(e, &p, 0xF0)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x28;
        return 1;
    }
    strip_texmatrix_colour(r, e, &p, &r->vf[12]);
    r->pc = 0x5B;
    return 1;
}

/* the strip of 0010_0006 and 0012_0006: position only, the material's colour (vf28); out as colour and XYZ */
static void strip_untextured_material(VU1Regs *r, VU1Env *e, Packet *p)
{
    VF pos = MEM(p->in);
    uint16_t flags = (uint16_t)pos.u[3];

    p->in++;
    strip_start(e, p);
    do {
        VF screen, clipped, held[4];
        uint16_t adc = flags;
        float q;

        transform(&screen, &r->vf[1], &pos);
        held[0] = MEM(1022);
        held[1] = MEM(1023);
        held[2] = MEM(1020);
        held[3] = MEM(1021);
        transform(&clipped, &r->vf[5], &pos);
        q = reciprocal(screen.f[3]);
        MEM(p->out++) = held[0];
        MEM(p->out++) = held[1];
        MEM(1022) = held[2];
        MEM(1023) = held[3];
        pos = MEM(p->in);
        r->clip = clip(r->clip, &clipped);
        flags = (uint16_t)MEM(p->in).u[3];
        p->in++;
        scale_all(&screen, q, 4);
        r->vi[1] = (r->clip & 0x3FFFF) != 0;
        if (r->vi[1] != 0) {
            adc = 0x8000;
        }
        ftoi_all(&screen, 16.0f);
        MEM(1020) = r->vf[28];
        MEM(1021).u[3] = adc;
        MEM(1021).u[0] = screen.u[0];
        MEM(1021).u[1] = screen.u[1];
        MEM(1021).u[2] = screen.u[2];
    } while (--p->n != 0);
    strip_end(e, p, 2);
}

/* 0010_0006: untextured, one colour a material (I = 255) */
static int prog_0010_0006(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 1, 8, 0x0A);
        return 1;
    }
    ENTRY(0x0A, 0x2E, 0x5B);
    if (!packet_start(e, &p, 0xA0)) {
        VF *c = &r->vf[28];
        int f;

        *c = MEM(pass_on(e, &p));
        r->i = 255.0f;
        for (f = 0; f < 3; f++) {
            c->f[f] = vu_clamp(c->f[f] * 255.0f);
            c->f[f] = c->f[f] < 255.0f ? c->f[f] : 255.0f;
        }
        ftoi_all(c, 1.0f);
        e->kick(e, p.start);
        r->pc = 0x2E;
        return 1;
    }
    strip_untextured_material(r, e, &p);
    r->pc = 0x5B;
    return 1;
}

/* 0012_0006: 0010_0006 faded */
static int prog_0012_0006(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    Packet p;

    if (addr == 0) {
        load_matrices(r, e, 2, 8, 0x0A);
        return 1;
    }
    ENTRY(0x0A, 0x32, 0x61);
    if (!packet_start(e, &p, 0xA0)) {
        VF *c = &r->vf[28];
        int f;

        *c = MEM(pass_on(e, &p));
        r->vf[29] = MEM(1);
        r->i = 255.0f;
        for (f = 0; f < 3; f++) {
            c->f[f] = vu_clamp(c->f[f] * 255.0f);
            c->f[f] = c->f[f] < 255.0f ? c->f[f] : 255.0f;
        }
        for (f = 0; f < 4; f++) {
            c->f[f] = vu_clamp(c->f[f] * r->vf[29].f[f]);
        }
        ftoi_all(c, 1.0f);
        e->kick(e, p.start);
        r->pc = 0x32;
        return 1;
    }
    strip_untextured_material(r, e, &p);
    r->pc = 0x61;
    return 1;
}

/* ---- the clippers: a triangle off the guard band cut against clip space's six planes in VU1, sent as a fan ---- */

/* FCOR: 1 when the flags with mask's bits set are all set */
static uint16_t fcor(uint32_t flags, uint32_t mask)
{
    return ((flags | mask) & 0xFFFFFF) == 0xFFFFFF;
}

/* the whole transform, w too (MULAx, MADDAy, MADDAz, MADDw with v's w) */
static void transform4(VF *d, const VF *m, const VF *v)
{
    int f;

    for (f = 0; f < 4; f++) {
        float acc = vu_clamp(m[0].f[f] * v->f[0]);

        acc = vu_clamp(acc + m[1].f[f] * v->f[1]);
        acc = vu_clamp(acc + m[2].f[f] * v->f[2]);
        d->f[f] = vu_clamp(acc + m[3].f[f] * v->f[3]);
    }
}

/* where the edge from p to c (position, colour, ST) crosses the plane of component k against s times w: p and
   c's distances d = v.k - s * v.w, t = |dp / (dc - dp)| (DIV, its division by zero the VU's largest), and each
   quadword p + (c - p) * t */
static void clip_cross(VF *x, const VF *p, const VF *c, float s, int k)
{
    float pw = vu_clamp(p[0].f[3] * s), cw = vu_clamp(c[0].f[3] * s);
    float dp = vu_clamp(p[0].f[k] - pw), dc = vu_clamp(c[0].f[k] - cw), den = vu_clamp(dc - dp), t;
    int j, f;

    t = vu_clamp(den != 0.0f ? dp / den : signbit(dp) != signbit(den) ? -3.4028235e38f : 3.4028235e38f);
    t = fabsf(vu_clamp(0.0f + t));
    for (j = 0; j < 3; j++) {
        for (f = 0; f < 4; f++) {
            x[j].f[f] = vu_clamp(vu_clamp(vu_clamp(c[j].f[f] - p[j].f[f]) * t) + p[j].f[f]);
        }
    }
}

/* one plane: the polygon of n vertices at in (its first again at the end) into out, each edge's start kept when
   inside, its crossing added when it goes in or out; the first copied to the end. vi1 is FCGET's flags, or the
   link of the BAL to the crossing (0x153 and 0x15E in 0006, shift on in 0057). The vertices out. */
static int clip_plane(VU1Regs *r, VU1Env *e, uint16_t in, uint16_t out, uint16_t n, float s, int k, uint16_t was_out,
                      uint16_t is_out, uint16_t shift)
{
    VF c[3], pv[3], x[3], first[3];
    uint16_t o = out;
    int count = 0, j, f;

    for (j = 0; j < 3; j++) {
        c[j] = MEM(in++);
    }
    do {
        for (j = 0; j < 3; j++) {
            for (f = 0; f < 4; f++) {
                pv[j].f[f] = vu_clamp(c[j].f[f] * 1.0f);
            }
            c[j] = MEM(in++);
        }
        r->clip = clip(r->clip, &pv[0]);
        r->clip = clip(r->clip, &c[0]);
        r->vi[1] = (uint16_t)(r->clip & 0xFFF);
        if (r->vi[1] & was_out) {
            if (!(r->vi[1] & is_out)) {
                clip_cross(x, pv, c, s, k);
                r->vi[1] = (uint16_t)(0x153 + shift);
                for (j = 0; j < 3; j++) {
                    MEM(o++) = x[j];
                }
                count++;
            }
        } else if (r->vi[1] & is_out) {
            clip_cross(x, pv, c, s, k);
            r->vi[1] = (uint16_t)(0x15E + shift);
            for (j = 0; j < 3; j++) {
                MEM(o++) = pv[j];
            }
            for (j = 0; j < 3; j++) {
                MEM(o++) = x[j];
            }
            count += 2;
        } else {
            for (j = 0; j < 3; j++) {
                MEM(o++) = pv[j];
            }
            count++;
        }
    } while (--n != 0);
    for (j = 0; j < 3; j++) {
        first[j] = MEM(out + j);
    }
    for (j = 0; j < 3; j++) {
        MEM(o++) = first[j];
    }
    return count;
}

/* the clipper 0006 and 0057 share (0057's 0x59 instructions on): the registers saved under the fan's GIF tag at
   934, the triangle of the stage (1015 to 1023: ST, colour, clip-space position, newest first) cut against z-,
   z+, x-, x+, y- and y+, and the polygon left kicked as a fan at the packet's header y past the output:
   transformed by the matrix at matrix, its colour at most 128 (I) */
static void clip_triangle(VU1Regs *r, VU1Env *e, uint16_t matrix, uint16_t shift)
{
    static const struct {
        float s;
        int k;
        uint16_t was_out, is_out;
    } planes[6] = {
        { -1.0f, 2, 0x800, 0x20 }, { 1.0f, 2, 0x400, 0x10 }, { -1.0f, 0, 0x80, 0x02 },
        { 1.0f, 0, 0x40, 0x01 },   { -1.0f, 1, 0x200, 0x08 }, { 1.0f, 1, 0x100, 0x04 },
    };
    uint16_t save = 934, in = 0x3A7, out = 0x3CF, n = 3, start, fan;
    VF m[4], v[3], tag;
    int k, j, f;

    for (k = 21; k <= 31; k++) {
        MEM(--save) = r->vf[k];
    }
    for (k = 2; k <= 13; k += 4) {
        save--;
        for (f = 0; f < 4; f++) {
            MEM(save).u[f] = r->vi[k + f];
        }
    }
    for (k = 0; k < 3; k++) {
        VF pos = MEM(1023 - 3 * k), colour = MEM(1022 - 3 * k), st = MEM(1021 - 3 * k);

        for (f = 0; f < 4; f++) {
            colour.f[f] = (float)colour.i[f];
        }
        MEM(in + 3 * k) = pos;
        MEM(in + 3 * k + 1) = colour;
        MEM(in + 3 * k + 2) = st;
        if (k == 0) {
            MEM(in + 9) = pos;
            MEM(in + 10) = colour;
            MEM(in + 11) = st;
        }
    }
    for (k = 0; k < 6; k++) {
        uint16_t t;

        n = (uint16_t)clip_plane(r, e, in, out, n, planes[k].s, planes[k].k, planes[k].was_out, planes[k].is_out,
                                 shift);
        if (n == 0) {
            goto restore;
        }
        t = in;
        in = out;
        out = t;
    }
    /* the fan: its GIF tag kicked as it stands (NLOOP 0), NLOOP then raised by the vertices, which follow */
    fan = (uint16_t)(MEM(r->vi[2]).u[1] + r->vi[3]);
    tag = MEM(934);
    for (j = 0; j < 4; j++) {
        m[j] = MEM(matrix + j);
    }
    start = fan;
    MEM(fan++) = tag;
    e->kick(e, start);
    MEM(start).u[0] = (uint16_t)(tag.u[0] + n);
    do {
        VF screen;
        float q;

        for (j = 0; j < 3; j++) {
            v[j] = MEM(in++);
        }
        transform4(&screen, m, &v[0]);
        r->i = 128.0f;
        for (f = 0; f < 3; f++) {
            v[1].f[f] = vu_clamp(v[1].f[f] < 128.0f ? v[1].f[f] : 128.0f);
        }
        q = reciprocal(screen.f[3]);
        ftoi_all(&v[1], 1.0f);
        scale_all(&screen, q, 4);
        scale_all(&v[2], q, 3);
        ftoi_all(&screen, 16.0f);
        fan += 3;
        MEM(fan - 3) = v[2];
        MEM(fan - 2) = v[1];
        MEM(fan - 1) = screen;
    } while (--n != 0);
    e->kick(e, start);
restore:
    save = 934 - 14;
    for (k = 10; k >= 2; k -= 4) {
        for (f = 0; f < 4; f++) {
            r->vi[k + f] = (uint16_t)MEM(save).u[f];
        }
        save++;
    }
    for (k = 31; k >= 21; k--) {
        r->vf[k] = MEM(save++);
    }
    r->vi[14] = 934;
}

/* 0006_0002: 000f_0002's vertices lit by the material colour (vf9), drawn as a strip from TOP + 0xC8, the last two
   held at 914 to 919 for the next packet; a triangle off the guard band goes to clip_triangle, and goes without a
   drawing kick in the strip */
static int prog_0006_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    static const uint32_t planes_out[6] = { 0xFDF7DF, 0xFEFBEF, 0xFF7DF7, 0xFFBEFB, 0xFFDF7D, 0xFFEFBE };
    Packet p;
    VF held[6];
    int j;

    if (addr == 0) {
        load_matrices(r, e, 2, 8, 0x0B);
        r->vf[9] = MEM(1);
        return 1;
    }
    ENTRY(0x0B, 0x25, 0x76);
    r->vi[2] = (uint16_t)e->top;
    r->vi[3] = (uint16_t)(e->top + 0xC8);
    r->vi[6] = (uint16_t)MEM(e->top).u[0];
    r->vi[11] = 1;
    if (!packet_start(e, &p, 0xC8)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x25;
        return 1;
    }
    strip_start(e, &p);
    r->vi[8] = (uint16_t)(p.nloop + 2);
    for (j = 0; j < 3; j++) {
        held[j] = MEM(917 + j);
        held[3 + j] = MEM(914 + j);
    }
    for (j = 0; j < 6; j++) {
        MEM(p.out++) = held[j];
    }
    do {
        VF pos = MEM(p.in), colour = MEM(p.in + 1), st = MEM(p.in + 2);
        VF screen, clipped, stage[6];
        uint16_t adc = (uint16_t)pos.u[3];
        float q;
        int f;

        transform(&screen, &r->vf[1], &pos);
        stage[0] = MEM(1020);
        stage[1] = MEM(1017);
        stage[2] = MEM(1019);
        stage[3] = MEM(1016);
        stage[4] = MEM(1018);
        stage[5] = MEM(1015);
        for (f = 0; f < 4; f++) {
            colour.f[f] = vu_clamp(colour.f[f] * r->vf[9].f[f]);
        }
        transform(&clipped, &r->vf[5], &pos);
        q = reciprocal(screen.f[3]);
        MEM(1023) = stage[0];
        ftoi_all(&colour, 1.0f);
        MEM(1020) = stage[1];
        MEM(1022) = stage[2];
        r->clip = clip(r->clip, &stage[0]);
        MEM(1019) = stage[3];
        r->clip = clip(r->clip, &stage[1]);
        MEM(1021) = stage[4];
        MEM(p.out + 1) = colour;
        r->clip = clip(r->clip, &clipped);
        MEM(1016) = colour;
        scale_all(&screen, q, 4);
        MEM(1017) = clipped;
        for (f = 0; f < 3; f++) {
            r->vf[26].f[f] = vu_clamp(st.f[f] * q);
        }
        MEM(1018) = stage[5];
        MEM(1015) = st;
        p.out += 3;
        p.in += 3;
        ftoi_all(&screen, 16.0f);
        MEM(p.out - 3) = r->vf[26];
        p.n--;
        MEM(p.out - 1).u[0] = screen.u[0];
        MEM(p.out - 1).u[1] = screen.u[1];
        MEM(p.out - 1).u[2] = screen.u[2];
        /* the registers the clipper saves, as the microcode has them */
        r->vf[27] = clipped;
        r->vf[28] = screen;
        r->vf[29] = pos;
        r->vf[30] = colour;
        r->vf[31] = st;
        r->vi[4] = p.out;
        r->vi[5] = p.in;
        r->vi[7] = p.n;
        r->vi[9] = adc;
        if (adc == 0) {
            /* FCAND: any of the three off the guard band; FCOR: all three off one plane, the triangle left out;
               else cut. The FCOR after a branch's runs in its delay slot. */
            r->vi[1] = (r->clip & 0x3FFFF) != 0;
            if (r->vi[1] != 0) {
                uint16_t res = fcor(r->clip, planes_out[0]);
                int k;

                r->vi[1] = res;
                for (k = 0; k < 6; k++) {
                    uint16_t tested = res;

                    if (k < 5) {
                        res = fcor(r->clip, planes_out[k + 1]);
                        r->vi[1] = res;
                    }
                    if (tested) {
                        break;
                    }
                }
                if (k == 6) {
                    clip_triangle(r, e, 10, 0);
                    r->vi[15] = 0x63;
                    p.out = r->vi[4];
                    p.in = r->vi[5];
                    p.n = r->vi[7];
                }
                adc = 0x8000;
                r->vi[9] = adc;
            }
        }
        MEM(p.out - 1).u[3] = adc;
    } while (p.n != 0);
    for (j = 0; j < 6; j++) {
        held[j] = MEM(p.out - 1 - j);
    }
    MEM(916) = held[0];
    MEM(915) = held[1];
    MEM(914) = held[2];
    MEM(919) = held[3];
    MEM(918) = held[4];
    MEM(917) = held[5];
    r->vi[4] = (uint16_t)(p.out - 6);
    e->kick(e, p.start);
    r->pc = 0x76;
    return 1;
}

/* 0057_0002: 0006 with the texture matrix (vf9 to vf11) on ST's xy and fog (vf12: x its far w, y its scale) in
   the vertices' F, the fog of the vertex before in vi13 and vf24; the strip from TOP + 0xB4 */
/* 0006 with a texture matrix (vf9 to vf11, flPS2AddMatrix_0026) for the ST's X and Y in place of the colour's
   scale: the matrices from quadword 1, the fan's at 12, and the next vertex's XYZW read ahead into vf29 before the
   clipper saves it */
static int prog_003e_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    static const uint32_t planes_out[6] = { 0xFDF7DF, 0xFEFBEF, 0xFF7DF7, 0xFFBEFB, 0xFFDF7D, 0xFFEFBE };
    Packet p;
    VF held[6];
    int j;

    if (addr == 0) {
        load_matrices(r, e, 1, 11, 0x0D);
        return 1;
    }
    ENTRY(0x0D, 0x27, 0x79);
    r->vi[2] = (uint16_t)e->top;
    r->vi[3] = (uint16_t)(e->top + 0xC8);
    r->vi[6] = (uint16_t)MEM(e->top).u[0];
    r->vi[11] = 1;
    if (!packet_start(e, &p, 0xC8)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x27;
        return 1;
    }
    strip_start(e, &p);
    r->vi[8] = (uint16_t)(p.nloop + 2);
    for (j = 0; j < 3; j++) {
        held[j] = MEM(917 + j);
        held[3 + j] = MEM(914 + j);
    }
    for (j = 0; j < 6; j++) {
        MEM(p.out++) = held[j];
    }
    r->vf[29] = MEM(p.in);
    do {
        VF pos = r->vf[29], colour = MEM(p.in + 1), st = MEM(p.in + 2);
        VF screen, clipped, stage[6];
        uint16_t adc = (uint16_t)MEM(p.in).u[3];
        float q, uv[2];
        int f;

        p.in += 3;
        transform(&screen, &r->vf[1], &pos);
        stage[0] = MEM(1020);
        stage[1] = MEM(1017);
        stage[2] = MEM(1019);
        stage[3] = MEM(1016);
        stage[4] = MEM(1018);
        stage[5] = MEM(1015);
        for (f = 0; f < 2; f++) {
            float acc = vu_clamp(r->vf[9].f[f] * st.f[0]);

            acc = vu_clamp(acc + r->vf[10].f[f] * st.f[1]);
            uv[f] = vu_clamp(acc + r->vf[11].f[f] * 1.0f);
        }
        st.f[0] = uv[0];
        st.f[1] = uv[1];
        r->clip = clip(r->clip, &stage[0]);
        q = reciprocal(screen.f[3]);
        r->clip = clip(r->clip, &stage[1]);
        MEM(1023) = stage[0];
        MEM(1020) = stage[1];
        MEM(1015) = st;
        transform(&clipped, &r->vf[5], &pos);
        ftoi_all(&colour, 1.0f);
        MEM(1022) = stage[2];
        MEM(1019) = stage[3];
        MEM(1021) = stage[4];
        MEM(1018) = stage[5];
        scale_all(&screen, q, 4);
        for (f = 0; f < 3; f++) {
            r->vf[26].f[f] = vu_clamp(st.f[f] * q);
        }
        MEM(1016) = colour;
        MEM(p.out + 1) = colour;
        r->clip = clip(r->clip, &clipped);
        MEM(1017) = clipped;
        ftoi_all(&screen, 16.0f);
        r->vf[29] = MEM(p.in);
        MEM(p.out) = r->vf[26];
        p.n--;
        MEM(p.out + 2).u[0] = screen.u[0];
        MEM(p.out + 2).u[1] = screen.u[1];
        MEM(p.out + 2).u[2] = screen.u[2];
        /* the registers the clipper saves, as the microcode has them: the output not yet past this vertex */
        r->vf[27] = clipped;
        r->vf[28] = screen;
        r->vf[30] = colour;
        r->vf[31] = st;
        r->vi[4] = p.out;
        r->vi[5] = p.in;
        r->vi[7] = p.n;
        r->vi[9] = adc;
        if (adc == 0) {
            r->vi[1] = (r->clip & 0x3FFFF) != 0;
            if (r->vi[1] != 0) {
                uint16_t res = fcor(r->clip, planes_out[0]);
                int k;

                r->vi[1] = res;
                for (k = 0; k < 6; k++) {
                    uint16_t tested = res;

                    if (k < 5) {
                        res = fcor(r->clip, planes_out[k + 1]);
                        r->vi[1] = res;
                    }
                    if (tested) {
                        break;
                    }
                }
                if (k == 6) {
                    clip_triangle(r, e, 12, 3);
                    r->vi[15] = 0x65;
                    p.out = r->vi[4];
                    p.in = r->vi[5];
                    p.n = r->vi[7];
                }
                adc = 0x8000;
                r->vi[9] = adc;
            }
        }
        p.out += 3;
        MEM(p.out - 1).u[3] = adc;
    } while (p.n != 0);
    for (j = 0; j < 6; j++) {
        held[j] = MEM(p.out - 1 - j);
    }
    MEM(916) = held[0];
    MEM(915) = held[1];
    MEM(914) = held[2];
    MEM(919) = held[3];
    MEM(918) = held[4];
    MEM(917) = held[5];
    r->vi[4] = (uint16_t)(p.out - 6);
    e->kick(e, p.start);
    r->pc = 0x79;
    return 1;
}

static int prog_0057_0002(VU1Regs *r, VU1Env *e, uint32_t addr)
{
    static const uint32_t planes_out[6] = { 0xFDF7DF, 0xFEFBEF, 0xFF7DF7, 0xFFBEFB, 0xFFDF7D, 0xFFEFBE };
    Packet p;
    VF held[6];
    int j;

    if (addr == 0) {
        load_matrices(r, e, 2, 12, 0x0F);
        r->vf[13] = MEM(1);
        return 1;
    }
    ENTRY(0x0F, 0x2B, 0xCF);
    r->vi[2] = (uint16_t)e->top;
    r->vi[3] = (uint16_t)(e->top + 0xB4);
    r->vi[6] = (uint16_t)MEM(e->top).u[0];
    r->vi[11] = 1;
    if (!packet_start(e, &p, 0xB4)) {
        pass_on(e, &p);
        e->kick(e, p.start);
        r->pc = 0x2B;
        return 1;
    }
    strip_start(e, &p);
    r->vi[8] = (uint16_t)(p.nloop + 2);
    for (j = 0; j < 3; j++) {
        held[j] = MEM(917 + j);
        held[3 + j] = MEM(914 + j);
    }
    for (j = 0; j < 6; j++) {
        MEM(p.out++) = held[j];
    }
    do {
        VF pos = MEM(p.in), colour = MEM(p.in + 1), st = MEM(p.in + 2);
        VF screen, clipped, stage[6];
        uint16_t adc = (uint16_t)pos.u[3];
        float q, fog;
        int32_t fog_i;
        int f;

        p.in += 3;
        for (j = 0; j < 6; j++) {
            stage[j] = MEM(1020 - j);
        }
        for (j = 0; j < 6; j++) {
            MEM(1023 - j) = stage[j];
        }
        for (f = 0; f < 4; f++) {
            r->vf[25].f[f] = vu_clamp(colour.f[f] * r->vf[13].f[f]);
        }
        ftoi_all(&r->vf[25], 1.0f);
        MEM(1016) = r->vf[25];
        MEM(p.out + 1) = r->vf[25];
        transform(&screen, &r->vf[1], &pos);
        q = reciprocal(screen.f[3]);
        transform(&clipped, &r->vf[5], &pos);
        MEM(1017) = clipped;
        r->clip = clip(r->clip, &stage[0]);
        r->clip = clip(r->clip, &stage[3]);
        r->clip = clip(r->clip, &clipped);
        {
            float sx = st.f[0], sy = st.f[1];

            for (f = 0; f < 2; f++) {
                float acc = vu_clamp(r->vf[9].f[f] * sx);

                acc = vu_clamp(acc + r->vf[10].f[f] * sy);
                st.f[f] = vu_clamp(acc + r->vf[11].f[f] * 1.0f);
            }
        }
        MEM(1015) = st;
        scale_all(&screen, q, 3);
        for (f = 0; f < 3; f++) {
            r->vf[26].f[f] = vu_clamp(st.f[f] * q);
        }
        /* the registers the clipper saves, as the microcode has them */
        r->vf[21] = stage[3];
        r->vf[22] = stage[4];
        r->vf[23] = stage[5];
        r->vf[27] = clipped;
        r->vf[28] = screen;
        r->vf[29] = pos;
        r->vf[30] = colour;
        r->vf[31] = st;
        r->vi[4] = p.out;
        r->vi[5] = p.in;
        r->vi[7] = p.n;
        r->vi[9] = adc;
        if (adc == 0) {
            /* FCAND: any of the three off the guard band; FCOR: all three off one plane, the triangle left out;
               else cut */
            r->vi[1] = (r->clip & 0x3FFFF) != 0;
            if (r->vi[1] != 0) {
                int k;

                for (k = 0; k < 6; k++) {
                    r->vi[1] = fcor(r->clip, planes_out[k]);
                    if (r->vi[1]) {
                        break;
                    }
                }
                if (k == 6) {
                    clip_triangle(r, e, 13, 0x59);
                    r->vi[15] = 0x92;
                    p.out = r->vi[4];
                    p.in = r->vi[5];
                    p.n = r->vi[7];
                }
                adc = 0x8000;
            }
        }
        ftoi_all(&screen, 16.0f);
        screen.f[3] = r->vf[28].f[3];
        r->vf[28] = screen;
        MEM(p.out) = r->vf[26];
        MEM(p.out + 2).u[0] = screen.u[0];
        MEM(p.out + 2).u[1] = screen.u[1];
        MEM(p.out + 2).u[2] = screen.u[2];
        /* fog: (far - w) * scale * 255, kept to 0 to 255, in the F of XYZF */
        fog = vu_clamp(r->vf[12].f[0] - screen.f[3]);
        fog = vu_clamp(fog * r->vf[12].f[1]);
        r->i = 255.0f;
        fog = vu_clamp(fog * 255.0f);
        fog = vu_clamp(fog < 255.0f ? fog : 255.0f);
        fog = vu_clamp(fog > 0.0f ? fog : 0.0f);
        fog_i = ftoi(fog, 16.0f);
        r->vf[24].i[0] = fog_i;
        r->vi[13] = (uint16_t)fog_i;
        adc = (uint16_t)(adc + r->vi[13]);
        r->vi[9] = adc;
        MEM(p.out + 2).u[3] = adc;
        p.out += 3;
        p.n--;
    } while (p.n != 0);
    for (j = 0; j < 6; j++) {
        held[j] = MEM(p.out - 1 - j);
    }
    MEM(916) = held[0];
    MEM(915) = held[1];
    MEM(914) = held[2];
    MEM(919) = held[3];
    MEM(918) = held[4];
    MEM(917) = held[5];
    r->vi[4] = (uint16_t)(p.out - 6);
    r->vi[7] = p.n;
    e->kick(e, p.start);
    r->pc = 0xCF;
    return 1;
}

#define VF_MATRICES 0x1FEu /* vf1 to vf8 */

const VU1CProgram vu1_c_programs[] = {
    { "0006_0002", prog_0006_0002, VF_MATRICES | 1u << 9 | 31u << 21, 1u << 1 | 1u << 10 | 1u << 12 | 1u << 13, 0 },
    { "003e_0002", prog_003e_0002, VF_MATRICES | 7u << 9 | 31u << 21, 1u << 1 | 1u << 10 | 1u << 12 | 1u << 13, 0 },
    { "0057_0002", prog_0057_0002, VF_MATRICES | 31u << 9 | 1u << 24 | 1u << 26,
      1u << 1 | 1u << 10 | 1u << 12 | 1u << 13, 0 },
    { "000f_0002", prog_000f_0002, VF_MATRICES | 1u << 24, 1u << 1, 3 },
    { "000f_0006", prog_000f_0006, VF_MATRICES, 1u << 1, 2 },
    { "0010_0002", prog_0010_0002, VF_MATRICES | 1u << 27 | 1u << 28, 1u << 1 | 1u << 15, 2 },
    { "0010_0006", prog_0010_0006, VF_MATRICES | 1u << 28, 1u << 1, 0 },
    { "0011_0002", prog_0011_0002, VF_MATRICES | 1u << 9 | 1u << 24, 1u << 1, 3 },
    { "0011_0006", prog_0011_0006, VF_MATRICES | 1u << 9, 1u << 1, 2 },
    { "0012_0002", prog_0012_0002, VF_MATRICES | 1u << 27 | 1u << 28, 1u << 1, 2 },
    { "0012_0006", prog_0012_0006, VF_MATRICES | 1u << 28, 1u << 1, 0 },
    { "0022_0002", prog_0022_0002, VF_MATRICES | 7u << 9 | 1u << 26 | 1u << 29, 1u << 1, 2 },
    { "0023_0002", prog_0023_0002, VF_MATRICES | 7u << 9 | 1u << 26 | 1u << 29, 1u << 1, 2 },
    { "0024_0002", prog_0024_0002, VF_MATRICES | 7u << 9 | 1u << 26, 1u << 1, 3 },
    { "0025_0002", prog_0025_0002, VF_MATRICES | 15u << 9 | 1u << 26, 1u << 1, 3 },
};
const int vu1_c_count = sizeof vu1_c_programs / sizeof vu1_c_programs[0];
