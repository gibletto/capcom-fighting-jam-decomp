/* VU1's calls (VIF1's MSCAL and MSCNT): the program in its code memory known by its code, then run as C where there
   is a C version, else interpreted; --vu1 check runs both and compares what they leave and send. */
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gs.h"
#include "host.h"
#include "vu1.h"
#include "state.h"
#include "clay_xform.h"

int gs_vu1_mode = GS_VU1_C;
int gs_vu1_four_check;
int gs_vu1_code_dirty = 1;

typedef struct {
    char name[40];
    uint32_t lo, hi; /* the code memory the program loads, in bytes */
    uint8_t *code;
    const VU1CProgram *c;
    uint32_t calls, carries, mismatches;
    int clay;         /* clay_xform.c's program for it (-1: none), for CFJ_CLAY_CHECK */
    ClayCarry clay_c; /* its material */
    ClayQ clay_m[16]; /* the matrix packet as MSCAL 0 found it */
} Known;

static Known known[32];
static int nknown;
static int current = -1;
static uint32_t unknown_calls;

/* who holds the registers' latest values: the interpreter or the C programs */
static VU1Regs regs;
static int regs_in_c;

/* a program from the game's array: a DMA tag, then VIF codes, the MPGs among them */
void gs_vu1_program(const char *name, const void *blob, uint32_t size)
{
    const uint32_t *w = blob;
    uint32_t n = size / 4, pos = 2, lo = 0x4000, hi = 0;
    static uint8_t image[0x4000];
    Known *k;
    int i;

    if (nknown == (int)(sizeof known / sizeof known[0])) {
        return;
    }
    memset(image, 0, sizeof image);
    while (pos < n) {
        uint32_t cmd = (w[pos] >> 24) & 0x7F;

        if (cmd == 0x4A) { /* MPG */
            uint32_t num = (w[pos] >> 16) & 0xFF, adr = (w[pos] & 0xFFFF) * 8;

            num = num ? num : 256;
            pos++;
            if (pos + num * 2 > n || adr + num * 8 > sizeof image) {
                break;
            }
            memcpy(&image[adr], &w[pos], num * 8);
            lo = adr < lo ? adr : lo;
            hi = adr + num * 8 > hi ? adr + num * 8 : hi;
            pos += num * 2;
        } else if (cmd == 0x00 || cmd == 0x10 || cmd == 0x11 || cmd == 0x13) {
            pos++;
        } else {
            break;
        }
    }
    if (hi <= lo) {
        host_log("vu1: no code in %s", name);
        return;
    }
    k = &known[nknown++];
    memset(k, 0, sizeof *k);
    snprintf(k->name, sizeof k->name, "%s", name);
    k->lo = lo;
    k->hi = hi;
    k->code = malloc(hi - lo);
    memcpy(k->code, &image[lo], hi - lo);
    for (i = 0; i < vu1_c_count; i++) {
        if (!strcmp(vu1_c_programs[i].name, name)) {
            k->c = &vu1_c_programs[i];
        }
    }
    k->clay = clay_xform_find(name);
}

static void identify(void)
{
    int i;

    gs_vu1_code_dirty = 0;
    current = -1;
    for (i = 0; i < nknown; i++) {
        if (!memcmp(&gs_vu1_code[known[i].lo], known[i].code, known[i].hi - known[i].lo)) {
            current = i;
            return;
        }
    }
}

/* XGKICK: its packet's walk timed as the parse's, so that --gs-prof's VU1 is the programs' own */
static void kick_gs(VU1Env *e, uint32_t qaddr)
{
    int prev = gs_prof_enter(GS_PROF_PARSE);

    gs_gif_path1((const uint8_t *)e->mem, qaddr);
    gs_prof_leave(prev);
}

/* ---- the check ---- */

/* XGKICK's packets as a call sends them: where, and the quadwords to the EOP */
typedef struct {
    int n, nqw;
    uint32_t at[64], start[64], len[64];
    VF qw[8192];
} Kicks;

static Kicks kicks_i, kicks_c;
static Kicks *capture;
static int capture_to_gs;

static uint32_t packet_len(const VF *mem, uint32_t qaddr)
{
    uint32_t len = 0;

    for (;;) {
        const VF *t = &mem[(qaddr + len) & 0x3FF];
        uint32_t nloop = t->u[0] & 0x7FFF, eop = (t->u[0] >> 15) & 1, flg = (t->u[1] >> 26) & 3;
        uint32_t nreg = (t->u[1] >> 28) & 15;

        nreg = nreg ? nreg : 16;
        len += 1 + (flg == 0 ? nloop * nreg : flg == 1 ? (nloop * nreg + 1) / 2 : nloop);
        if (eop || len >= 1024) {
            return len < 1024 ? len : 1024;
        }
    }
}

static void clay_kicked(const VF *mem, uint32_t qaddr);

static void kick_capture(VU1Env *e, uint32_t qaddr)
{
    Kicks *k = capture;
    uint32_t len = packet_len(e->mem, qaddr), j;

    if (k->n < 64 && k->nqw + (int)len <= 8192) {
        k->at[k->n] = qaddr;
        k->start[k->n] = (uint32_t)k->nqw;
        k->len[k->n] = len;
        for (j = 0; j < len; j++) {
            k->qw[k->nqw++] = e->mem[(qaddr + j) & 0x3FF];
        }
        k->n++;
    }
    if (capture_to_gs) {
        clay_kicked(e->mem, qaddr);
        kick_gs(e, qaddr);
    }
}

static int reports;

static void mismatch(Known *k, uint32_t addr, const char *what, uint32_t where, const VF *want, const VF *got)
{
    k->mismatches++;
    if (reports++ < 40) {
        host_log("vu1 check: %s call %u from %s: %s %u: interpreter %08X %08X %08X %08X (%g %g %g %g), "
                 "C %08X %08X %08X %08X (%g %g %g %g)",
                 k->name, k->calls + k->carries, addr == 0xFFFFFFFF ? "where it stopped" : "an MSCAL", what, where,
                 want->u[0], want->u[1], want->u[2], want->u[3], want->f[0], want->f[1], want->f[2], want->f[3],
                 got->u[0], got->u[1], got->u[2], got->u[3], got->f[0], got->f[1], got->f[2], got->f[3]);
    }
}

static void check(Known *k, uint32_t addr, uint32_t top, uint32_t itop)
{
    static VF before[1024], mem_c[1024];
    VU1Regs start, after_i, after_c;
    VU1Env ei = { (VF *)gs_vu1_data, top, itop, kick_capture };
    VU1Env ec = { mem_c, top, itop, kick_capture };
    const VF *mem_i = (const VF *)gs_vu1_data;
    uint32_t j;
    int r, f;

    vu1_interp_save(&start);
    memcpy(before, gs_vu1_data, sizeof before);
    kicks_i.n = kicks_i.nqw = 0;
    capture = &kicks_i;
    capture_to_gs = 1;
    vu1_interp_run(&ei, addr);
    vu1_interp_save(&after_i);

    memcpy(mem_c, before, sizeof mem_c);
    after_c = start;
    kicks_c.n = kicks_c.nqw = 0;
    capture = &kicks_c;
    capture_to_gs = 0;
    if (!k->c->run(&after_c, &ec, addr)) {
        return;
    }
    for (j = 0; j < 1024; j++) {
        if (memcmp(&mem_i[j], &mem_c[j], sizeof(VF))) {
            mismatch(k, addr, "data memory at quadword", j, &mem_i[j], &mem_c[j]);
            break;
        }
    }
    if (kicks_i.n != kicks_c.n) {
        VF a = { { 0 } }, b = { { 0 } };

        a.u[0] = (uint32_t)kicks_i.n;
        b.u[0] = (uint32_t)kicks_c.n;
        mismatch(k, addr, "XGKICKs, count", 0, &a, &b);
    } else {
        for (r = 0; r < kicks_i.n; r++) {
            if (kicks_i.at[r] != kicks_c.at[r] || kicks_i.len[r] != kicks_c.len[r] ||
                memcmp(&kicks_i.qw[kicks_i.start[r]], &kicks_c.qw[kicks_c.start[r]], kicks_i.len[r] * sizeof(VF))) {
                VF a = { { 0 } }, b = { { 0 } };

                a.u[0] = kicks_i.at[r];
                a.u[1] = kicks_i.len[r];
                b.u[0] = kicks_c.at[r];
                b.u[1] = kicks_c.len[r];
                mismatch(k, addr, "XGKICK (at, length)", (uint32_t)r, &a, &b);
                break;
            }
        }
    }
    for (r = 1; r < 32; r++) {
        if ((k->c->vf_kept >> r & 1) && memcmp(&after_i.vf[r], &after_c.vf[r], sizeof(VF))) {
            mismatch(k, addr, "vf", (uint32_t)r, &after_i.vf[r], &after_c.vf[r]);
        }
    }
    for (r = 1; r < 16; r++) {
        if ((k->c->vi_kept >> r & 1) && after_i.vi[r] != after_c.vi[r]) {
            VF a = { { 0 } }, b = { { 0 } };

            a.u[0] = after_i.vi[r];
            b.u[0] = after_c.vi[r];
            mismatch(k, addr, "vi", (uint32_t)r, &a, &b);
        }
    }
    if (after_i.pc != after_c.pc || (after_i.clip & 0xFFFFFF) != (after_c.clip & 0xFFFFFF)) {
        VF a = { { 0 } }, b = { { 0 } };

        a.u[0] = after_i.pc;
        a.u[1] = after_i.clip;
        b.u[0] = after_c.pc;
        b.u[1] = after_c.clip;
        mismatch(k, addr, "pc and clip flags", 0, &a, &b);
    }
    (void)f;
}

/* ---- CFJ_CLAY_CHECK=1: clay_xform.c's kernels against the C programs ---- */

static int clay_checking = -1;
static int clay_testing; /* the self-test's kicks go nowhere */
static uint32_t clay_strips, clay_tris, clay_fan_tris, clay_bad, clay_far, clay_carry_bad;
static const ClayView clay_view = { 0x7000, 0x7100, 2, 0xFFFFFF, 1.0f / 16777216.0f };

/* a strip packet's vertices as the GS takes them (STQ, RGBAQ and XYZF2 a vertex; or RGBAQ and XYZF2) as the GPU's,
   as gpu_draw.c's vertices() makes them (Q 1 where there's no STQ), and the kicks; their count, -1 if it isn't one */
static int clay_packet(const VF *q, GpuVertex *v, unsigned char *kick)
{
    uint32_t nloop = q[0].u[0] & 0x7FFF, i;
    int stq = (q[0].u[1] >> 28) == 3 && q[0].u[2] == 0x412, qw = stq ? 3 : 2;

    if (!stq && !((q[0].u[1] >> 28) == 2 && q[0].u[2] == 0x41)) {
        return -1;
    }
    for (i = 0; i < nloop; i++) {
        const VF *x = &q[1 + qw * i], *c = &x[qw - 2], *p = &x[qw - 1];
        uint32_t z = (p->u[2] >> 4) & 0xFFFFFF;

        v[i].x = (float)(((int)(p->u[0] & 0xFFFF) - clay_view.ofx) * clay_view.scale) / 16.0f + 0.5f;
        v[i].y = (float)(((int)(p->u[1] & 0xFFFF) - clay_view.ofy) * clay_view.scale) / 16.0f + 0.5f;
        v[i].z = (float)(z > clay_view.zmax ? clay_view.zmax : z) * clay_view.zscale;
        v[i].s = stq ? x[0].f[0] : 0.0f;
        v[i].t = stq ? x[0].f[1] : 0.0f;
        v[i].q = stq ? x[0].f[2] : 1.0f;
        v[i].rgba = (uint8_t)c->u[0] | (uint32_t)(uint8_t)c->u[1] << 8 | (uint32_t)(uint8_t)c->u[2] << 16 |
                    (uint32_t)(uint8_t)c->u[3] << 24;
        v[i].fog = (uint8_t)(p->u[3] >> 4);
        kick[i] = i >= 2 && !(p->u[3] & 0x8000);
    }
    return (int)nloop;
}

/* within the tolerance the GPU path takes: 1/16 pixel, colours within 2 */
static int clay_near(const GpuVertex *a, const GpuVertex *b)
{
    int f;

    if (fabsf(a->x - b->x) > clay_view.scale / 16.0f || fabsf(a->y - b->y) > clay_view.scale / 16.0f ||
        fabsf(a->z - b->z) > 1e-6f || fabsf(a->s - b->s) > 1e-5f * (1 + fabsf(b->s)) ||
        fabsf(a->t - b->t) > 1e-5f * (1 + fabsf(b->t)) || fabsf(a->q - b->q) > 1e-5f * (1 + fabsf(b->q)) ||
        a->fog != b->fog) {
        return 0;
    }
    for (f = 0; f < 32; f += 8) {
        if (abs((int)(a->rgba >> f & 0xFF) - (int)(b->rgba >> f & 0xFF)) > 2) {
            return 0;
        }
    }
    return 1;
}

/* ---- CFJ_CLAY_DRAW=1: each strip packet the GIF path draws from a program with a kernel drawn from the kernel's
   triangles instead (native_clay_strip), the kernel run on the GS's side with the strip's inputs as the call had them
   and the carry the C program had, in the setup's view ---- */

/* a strip's inputs, from its call to its packet's draw */
typedef struct {
    void *alloc;
    int prog, n, in_qw, textured;
    ClayCarry carry; /* (held made at the draw, from the packet's first two vertices) */
    ClayQ m[16], tag;
    uint16_t *xy; /* the packet's vertices' X and Y, to know it by */
    ClayQ *in;    /* 16-byte aligned */
} ClayStrip;

#define CLAY_RING 4096
static int clay_drawing;
static ClayStrip *clay_next; /* the call's, put in the ring at its strip packet's kick */
static ClayStrip *clay_ring[CLAY_RING];
static atomic_uint clay_put, clay_got;
static uint32_t clay_drawn, clay_full, clay_lost, clay_unknown, clay_short;

static void clay_strip_free(ClayStrip *c)
{
    if (c != NULL) {
        free(c->alloc);
    }
}

static ClayStrip *clay_strip_new(int prog, int n, int in_qw, const ClayQ *in, const ClayQ *m, const VF *tag,
                                 const ClayCarry *carry)
{
    size_t nin = (size_t)n * (size_t)in_qw + 1, size = sizeof(ClayStrip) + 15 + nin * sizeof(ClayQ) +
                                                     (size_t)(n + 2) * 2 * sizeof(uint16_t);
    char *p = malloc(size);
    ClayStrip *c;

    if (p == NULL) {
        host_fatal("vu1: out of memory");
    }
    c = (ClayStrip *)p;
    c->alloc = p;
    c->prog = prog;
    c->n = n;
    c->in_qw = in_qw;
    c->textured = 0;
    c->carry = *carry;
    memcpy(c->m, m, sizeof c->m);
    memcpy(&c->tag, tag, sizeof c->tag);
    c->in = (ClayQ *)(((uintptr_t)(p + sizeof(ClayStrip)) + 15) & ~(uintptr_t)15);
    memcpy(c->in, in, nin * sizeof(ClayQ));
    c->xy = (uint16_t *)(c->in + nin);
    return c;
}

/* a kick on its way to the GS: the call's strip packet's, its strip put in the ring first */
static void clay_kicked(const VF *mem, uint32_t qaddr)
{
    const VF *t = &mem[qaddr & 0x3FF];
    ClayStrip *c = clay_next;
    uint32_t nloop = t->u[0] & 0x7FFF, nreg = t->u[1] >> 28, put, i;
    int qw = nreg == 3 && t->u[2] == 0x412 ? 3 : nreg == 2 && t->u[2] == 0x41 ? 2 : 0;

    if (c == NULL || qw == 0 || ((t->u[1] >> 15) & 7) != GS_TRISTRIP || nloop != (uint32_t)c->n + 2) {
        return;
    }
    clay_next = NULL;
    c->textured = qw == 3;
    for (i = 0; i < nloop; i++) {
        const VF *p = &mem[(qaddr + 1 + i * (uint32_t)qw + (uint32_t)qw - 1) & 0x3FF];

        c->xy[2 * i] = (uint16_t)p->u[0];
        c->xy[2 * i + 1] = (uint16_t)p->u[1];
    }
    put = atomic_load_explicit(&clay_put, memory_order_relaxed);
    if (put - atomic_load_explicit(&clay_got, memory_order_acquire) >= CLAY_RING) {
        clay_full++;
        clay_strip_free(c);
        return;
    }
    clay_ring[put % CLAY_RING] = c;
    atomic_store_explicit(&clay_put, put + 1, memory_order_release);
}

/* GS vertex v as the kernels make a vertex, in view (STQ's or none) */
static GpuVertex clay_vertex(const GSVertex *v, const ClayView *view, int textured)
{
    GpuVertex o;
    uint32_t z = v->z > view->zmax ? view->zmax : v->z;

    o.x = (float)(((int)v->x - view->ofx) * view->scale) / 16.0f + 0.5f;
    o.y = (float)(((int)v->y - view->ofy) * view->scale) / 16.0f + 0.5f;
    o.z = (float)z * view->zscale;
    o.s = textured ? v->s : 0.0f;
    o.t = textured ? v->t : 0.0f;
    o.q = textured ? v->q : 1.0f;
    o.rgba = (uint32_t)v->r | (uint32_t)v->g << 8 | (uint32_t)v->b << 16 | (uint32_t)v->a << 24;
    o.fog = v->f;
    return o;
}

int clay_draw_strip(const GSVertex *v, int n, const unsigned char *kick, const GSDrawState *st)
{
    static GpuVertex out_v[10 * 1024 + 2];
    static uint16_t out_x[3 * 8 * 1024];
    ClayTris t = { out_v, out_x, 0, 0 };
    unsigned got = atomic_load_explicit(&clay_got, memory_order_relaxed), j, put;
    ClayStrip *c = NULL;
    const GSSetup *s;
    ClayView view;
    int i, textured, kicked = 0;

    put = atomic_load_explicit(&clay_put, memory_order_acquire);
    for (j = got; j != put && j - got < 64; j++) {
        c = clay_ring[j % CLAY_RING];
        if (c->n + 2 == n) {
            for (i = 0; i < n && c->xy[2 * i] == v[i].x && c->xy[2 * i + 1] == v[i].y; i++) {
            }
            if (i == n) {
                break;
            }
        }
    }
    if (j == put || j - got >= 64) {
        clay_unknown++;
        return 0;
    }
    for (; got != j; got++) {
        clay_lost++;
        clay_strip_free(clay_ring[got % CLAY_RING]);
    }
    atomic_store_explicit(&clay_got, j + 1, memory_order_release);
    if (gs_nodraw) { /* (a re-run's: taken, as the GS path takes it, and nothing drawn) */
        clay_strip_free(c);
        return 1;
    }
    for (i = 2; i < n; i++) {
        kicked += kick[i] != 0;
    }
    s = native_clay_setup(st, &view);
    c->carry.held[0] = clay_vertex(&v[0], &view, c->textured);
    c->carry.held[1] = clay_vertex(&v[1], &view, c->textured);
    clay_xform_strip(c->prog, &c->carry, &view, c->m, c->in, c->n, &c->tag, &t);
    textured = c->textured;
    clay_strip_free(c);
    if (t.nt < kicked) {
        clay_short++;
        return 0;
    }
    t.x += 3 * (t.nt - kicked); /* (a clipper's fans before: the GIF path's, drawn as ever) */
    if (textured && s->tme && s->fst) {
        /* (UV, which the packet doesn't write: as the GS has it) */
        for (i = 0; i < t.nv; i++) {
            t.v[i].s = (float)v[0].u / 16.0f;
            t.v[i].t = (float)v[0].v / 16.0f;
            t.v[i].q = 1.0f;
        }
    }
    t.nt = kicked;
    native_clay_strip(st, &view, &t);
    clay_drawn++;
    return 1;
}

/* a call of a program with a kernel: its matrix packet kept at an MSCAL, its material from a packet of GS data, and
   a strip transformed with the carry the C program had (the strip kick's first two vertices, the clip flags and
   stage before) and its triangles compared with the kicks' (a clipper's fans, then the strip), and its carry with
   the strip's last two vertices and the flags and stage after */
static int clay_run(Known *k, VU1Env *e, uint32_t addr)
{
    static ClayQ in[3 * 1024];
    static GpuVertex got_v[10 * 1024 + 2], want[3 * 8 * 1024], v[1024 + 2];
    static uint16_t got_x[3 * 8 * 1024];
    ClayTris got = { got_v, got_x, 0, 0 };
    static unsigned char kick[1024 + 2];
    const VF *mem = e->mem;
    VF tag = mem[(e->top + 1) & 0x3FF];
    uint32_t n = tag.u[0] & 0x7FFF, j, clip0 = regs.clip & 0xFFFFFF;
    int in_qw = clay_xform_in_qw(k->clay), clipper = clay_xform_room(k->clay, 1) > 3, count, ok, want_t = 0, r, i;
    int strip_seen = 0, bad = 0, far = 0;
    ClayQ stage0[9];
    void (*kick_was)(VU1Env *, uint32_t) = e->kick;

    if (addr != 0xFFFFFFFF) {
        memcpy(k->clay_m, &mem[1], sizeof k->clay_m);
        return k->c->run(&regs, e, addr);
    }
    for (j = 0; j < n * (uint32_t)in_qw + 1 && j < 3 * 1024; j++) {
        memcpy(&in[j], &mem[(e->top + 2 + j) & 0x3FF], sizeof in[j]);
    }
    if ((uint16_t)mem[e->top & 0x3FF].u[0] != 1) {
        ok = k->c->run(&regs, e, addr);
        if (ok) {
            clay_xform_header(k->clay, &k->clay_c, in, (const ClayQ *)&tag);
        }
        return ok;
    }
    if (n == 0 || n * (uint32_t)in_qw > 3 * 1024) {
        return k->c->run(&regs, e, addr);
    }
    memcpy(stage0, &mem[1015], sizeof stage0);
    if (clay_drawing && !clay_testing) {
        k->clay_c.clip = clip0;
        memcpy(k->clay_c.clip_stage, stage0, sizeof stage0);
        clay_next = clay_strip_new(k->clay, (int)n, in_qw, in, k->clay_m, &tag, &k->clay_c);
    }
    kicks_c.n = kicks_c.nqw = 0;
    capture = &kicks_c;
    capture_to_gs = !clay_testing;
    e->kick = kick_capture;
    ok = k->c->run(&regs, e, addr);
    e->kick = kick_was;
    capture_to_gs = 0;
    if (clay_next != NULL) {
        clay_lost++;
        clay_strip_free(clay_next);
        clay_next = NULL;
    }
    for (r = 0; r < kicks_c.n; r++) {
        const VF *q = &kicks_c.qw[kicks_c.start[r]];
        int type = (int)(q[0].u[1] >> 15) & 7, m = clay_packet(q, v, kick);

        if ((q[0].u[0] & 0x7FFF) == 0) {
            continue;
        }
        if (m < 0 || (type != GS_TRISTRIP && type != GS_TRIFAN)) {
            if (reports++ < 40) {
                host_log("clay check: %s strip %u: a kick's tag %08X %08X %08X %08X", k->name, clay_strips + 1,
                         q[0].u[0], q[0].u[1], q[0].u[2], q[0].u[3]);
            }
            continue;
        }
        if (type == GS_TRISTRIP && m == (int)n + 2) {
            strip_seen = 1;
            k->clay_c.held[0] = v[0];
            k->clay_c.held[1] = v[1];
        }
        for (i = 2; i < m; i++) {
            if (kick[i]) {
                want[3 * want_t] = type == GS_TRIFAN ? v[0] : v[i - 2];
                want[3 * want_t + 1] = v[i - 1];
                want[3 * want_t + 2] = v[i];
                want_t++;
                clay_fan_tris += type == GS_TRIFAN;
            }
        }
        if (type == GS_TRISTRIP && m == (int)n + 2) {
            v[0] = v[m - 2];
            v[1] = v[m - 1];
            break;
        }
    }
    clay_strips++;
    if (!strip_seen) {
        clay_bad++;
        if (reports++ < 40) {
            host_log("clay check: %s strip %u of %u vertices: no kick of %u", k->name, clay_strips, n, n + 2);
        }
        return ok;
    }
    k->clay_c.clip = clip0;
    memcpy(k->clay_c.clip_stage, stage0, sizeof stage0);
    clay_xform_strip(k->clay, &k->clay_c, &clay_view, k->clay_m, in, (int)n, (const ClayQ *)&tag, &got);
    count = got.nt;
    clay_tris += (uint32_t)want_t;
    for (i = 0; i < count && i < want_t; i++) {
        for (r = 0; r < 3; r++) {
            const GpuVertex *g = &got.v[got.x[3 * i + r]];

            if (memcmp(g, &want[3 * i + r], sizeof(GpuVertex))) {
                bad++;
                far += !clay_near(g, &want[3 * i + r]);
                break;
            }
        }
    }
    if (count != want_t) {
        bad++;
        far++;
    }
    clay_bad += bad != 0;
    clay_far += far != 0;
    if (bad && reports++ < 40) {
        host_log("clay check: %s strip %u of %u vertices: %d triangles, the program's %d; %d differing, %d beyond the "
                 "tolerance",
                 k->name, clay_strips, n, count, want_t, bad, far);
    }
    if (memcmp(&k->clay_c.held[0], &v[0], sizeof(GpuVertex)) || memcmp(&k->clay_c.held[1], &v[1], sizeof(GpuVertex)) ||
        k->clay_c.clip != (regs.clip & 0xFFFFFF) ||
        (clipper && memcmp(k->clay_c.clip_stage, &mem[1015], sizeof stage0))) {
        clay_carry_bad++;
        if (reports++ < 40) {
            host_log("clay check: %s strip %u: the carry differs (clip %06X/%06X)", k->name, clay_strips,
                     k->clay_c.clip, regs.clip & 0xFFFFFF);
        }
    }
    return ok;
}

/* CFJ_CLAY_CHECK=2: the clippers' cuts, which no route makes, checked on made-up strips first: a camera whose guard
   band is clip space's cube, vertices thrown about it, strip after strip through each clipper and its kernel */
static void clay_selftest(void)
{
    static VF mem[1024];
    VU1Regs keep = regs;
    VU1Env e = { mem, 0x40, 0, NULL };
    Known k;
    uint32_t seed = 12345, before = clay_strips, bad = clay_bad, fans = clay_fan_tris;
    int i, j, f, p, lit, screen, tex, fan;

    memset(&k, 0, sizeof k);
    for (p = 0; p < vu1_c_count; p++) {
        k.clay = clay_xform_find(vu1_c_programs[p].name);
        if (k.clay < 0 || clay_xform_room(k.clay, 1) <= 3) {
            continue;
        }
        k.c = &vu1_c_programs[p];
        snprintf(k.name, sizeof k.name, "%s", vu1_c_programs[p].name);
        memset(mem, 0, sizeof mem);
        memset(&regs, 0, sizeof regs);
        /* the matrix packet as each takes it: a light at 1 (not 003e), the screen's and clip space's matrices,
           a texture matrix (003e, 0057), the fan's (0057's fog's far w and scale its first row's x and y) */
        lit = strcmp(k.name, "003e_0002") != 0;
        screen = lit ? 2 : 1;
        tex = strcmp(k.name, "0006_0002") == 0 ? 0 : screen + 8;
        fan = tex ? tex + 3 : 10;
        if (lit) {
            mem[1].f[0] = 1.0f, mem[1].f[1] = 0.75f, mem[1].f[2] = 0.5f, mem[1].f[3] = 1.0f;
        }
        /* screen: 2048 + 300 x, 2048 + 200 y, Z 1000 + 500 z, w 1; clip space the position, w 1; the fan's the
           screen's with w for 1 */
        for (j = 0; j < 4; j++) {
            for (f = 0; f < 4; f++) {
                float sc = j == f ? (f == 0 ? 300.0f : f == 1 ? 200.0f : f == 2 ? 500.0f : 1.0f) : 0.0f;

                if (j == 3 && f < 3) {
                    sc = f == 2 ? 1000.0f : 2048.0f;
                }
                mem[screen + j].f[f] = sc;
                mem[screen + 4 + j].f[f] = j == f || (j == 3 && f == 3) ? 1.0f : 0.0f;
                mem[fan + j].f[f] = sc;
            }
        }
        mem[fan].f[1] = 0.002f;
        if (tex) {
            mem[tex].f[0] = 1.0f;
            mem[tex + 1].f[1] = 1.0f;
            mem[tex + 2].f[0] = 0.25f;
        }
        mem[934].u[0] = 0x8000;
        mem[934].u[1] = 3u << 28 | (GS_TRIFAN | 0x18) << 15 | 1u << 14;
        mem[934].u[2] = 0x412;
        clay_run(&k, &e, 0);
        for (i = 0; i < 3000; i++) {
            uint32_t n = 3 + i % 18; /* (the kicks a capture holds: 64) */

            mem[0x40].u[0] = 1;
            mem[0x40].u[1] = 0x100;
            mem[0x41].u[0] = n | 0x8000;
            mem[0x41].u[1] = 3u << 28 | (GS_TRISTRIP | 0x18) << 15 | 1u << 14;
            mem[0x41].u[2] = 0x412;
            mem[0x41].u[3] = 0;
            for (j = 0; j < (int)n; j++) {
                for (f = 0; f < 12; f++) {
                    seed = seed * 1103515245u + 12345u;
                    mem[0x42 + 3 * j + f / 4].f[f % 4] = (float)(seed >> 8) / 16777216.0f;
                }
                for (f = 0; f < 3; f++) {
                    mem[0x42 + 3 * j].f[f] = mem[0x42 + 3 * j].f[f] * 3.2f - 1.6f;
                    mem[0x43 + 3 * j].f[f] *= 200.0f;
                }
                mem[0x42 + 3 * j].u[3] = j < 2 || mem[0x42 + 3 * j].f[3] < 0.1f ? 0x8000 : 0;
            }
            clay_run(&k, &e, 0xFFFFFFFF);
        }
    }
    host_log("clay check: made-up strips: %u, %u differing, %u triangles in fans", clay_strips - before,
             clay_bad - bad, clay_fan_tris - fans);
    regs = keep;
}

/* ---- the call ---- */

/* A frame run again draws nothing (gs_replay_nodraw), so of a strip packet's vertices only what outlasts the packet
   counts: the last two the GS takes (its vertex registers and queue), the stage of two carried to the next packet,
   and the clip flags, the last four vertices' judgements. Those come from its last four vertices alone (a vertex's
   ADC from its own judgement and the two before), so the native side's re-runs give the program only those: the tag's
   NLOOP made four and their input moved up behind it. Programs whose in_qw is 0 run in full: the clipping ones, and
   those no route calls (--vu1-four-check hasn't seen them) */
static uint32_t four_of(const VU1Env *e, const VU1CProgram *c, uint32_t addr)
{
    const VF *m = e->mem;
    uint32_t top = e->top & 0x3FF, n = m[(top + 1) & 0x3FF].u[0] & 0x7FFF;

    return addr == 0xFFFFFFFF && c->in_qw != 0 && (uint16_t)m[top].u[0] == 1 && n > 4 ? n : 0;
}

static void last_four(VU1Env *e, const VU1CProgram *c, uint32_t addr)
{
    VF *m = e->mem;
    uint32_t top = e->top & 0x3FF, n = four_of(e, c, addr), k;

    if (n == 0) {
        return;
    }
    for (k = 0; k < 4u * c->in_qw; k++) {
        m[(top + 2 + k) & 0x3FF] = m[(top + 2 + (n - 4) * c->in_qw + k) & 0x3FF];
    }
    m[(top + 1) & 0x3FF].u[0] = (m[(top + 1) & 0x3FF].u[0] & ~0x7FFFu) | 4;
}

/* --vu1-four-check: the call run on copies, with all the packet's vertices and with its last four, and what outlasts
   the packet compared: the clip flags, the stage, the registers the C keeps, and the packet sent's tag and last two
   vertices (the GS's registers and queue after it). A difference is fatal: that program then runs in full */
static void four_check(const Known *k, const VU1Env *e, uint32_t addr)
{
    static VF full[1024], four[1024];
    VU1Regs rf = regs, r4 = regs;
    VU1Env ef = *e, e4 = *e;
    int keep = capture_to_gs, j, bad = 0;
    Kicks *was = capture;

    memcpy(full, e->mem, sizeof full);
    memcpy(four, e->mem, sizeof four);
    ef.mem = full;
    e4.mem = four;
    ef.kick = e4.kick = kick_capture;
    capture_to_gs = 0;
    kicks_i.n = kicks_i.nqw = kicks_c.n = kicks_c.nqw = 0;
    capture = &kicks_i;
    bad |= !k->c->run(&rf, &ef, addr);
    last_four(&e4, k->c, addr);
    capture = &kicks_c;
    bad |= !k->c->run(&r4, &e4, addr);
    capture = was;
    capture_to_gs = keep;
    bad |= (rf.clip != r4.clip || rf.pc != r4.pc) << 1;
    for (j = 0; j < 32; j++) {
        bad |= ((k->c->vf_kept >> j & 1) && memcmp(&rf.vf[j], &r4.vf[j], sizeof rf.vf[j]) != 0) << 2;
    }
    for (j = 0; j < 16; j++) {
        bad |= ((k->c->vi_kept >> j & 1) && rf.vi[j] != r4.vi[j]) << 2;
    }
    bad |= (memcmp(&full[1018], &four[1018], 6 * sizeof full[0]) != 0) << 3;
    if (kicks_i.n != kicks_c.n || kicks_i.n == 0) {
        bad |= 16;
    }
    for (j = 0; !(bad & 16) && j < kicks_i.n; j++) {
        const VF *a = &kicks_i.qw[kicks_i.start[j]], *b = &kicks_c.qw[kicks_c.start[j]];
        uint32_t q = 2 * ((a->u[1] >> 28) & 15);

        bad |= (a->u[1] != b->u[1] || a->u[2] != b->u[2] || a->u[3] != b->u[3] || kicks_i.len[j] < q ||
                kicks_c.len[j] < q ||
                memcmp(a + kicks_i.len[j] - q, b + kicks_c.len[j] - q, q * sizeof a[0]) != 0) << 5;
    }
    if (bad != 0) {
        host_fatal("vu1: %s's strip packet of %u vertices leaves other than its last four do (%d): run it in full",
                   k->name, e->mem[(e->top + 1) & 0x3FF].u[0] & 0x7FFF, bad);
    }
}

void gs_vu1_run(uint32_t addr, uint32_t top, uint32_t itop)
{
    VU1Env e = { (VF *)gs_vu1_data, top, itop, kick_gs };
    Known *k;

    if (gs_vu1_code_dirty) {
        identify();
    }
    if (current < 0) {
        unknown_calls++;
        if (regs_in_c) {
            vu1_interp_load(&regs);
            regs_in_c = 0;
        }
        vu1_interp_run(&e, addr);
        return;
    }
    k = &known[current];
    if (addr == 0xFFFFFFFF) {
        k->carries++;
    } else {
        k->calls++;
    }
    if (k->c != NULL && gs_vu1_mode == GS_VU1_CHECK) {
        if (regs_in_c) {
            vu1_interp_load(&regs);
            regs_in_c = 0;
        }
        check(k, addr, top, itop);
        return;
    }
    if (k->c != NULL && gs_vu1_mode == GS_VU1_C) {
        if (!regs_in_c) {
            vu1_interp_save(&regs);
            regs_in_c = 1;
        }
        if (gs_vu1_four_check && four_of(&e, k->c, addr) != 0) {
            four_check(k, &e, addr);
        }
        if (host_replay && gs_native != NULL) {
            last_four(&e, k->c, addr);
        }
        if (clay_checking < 0) {
            const char *d = getenv("CFJ_CLAY_DRAW"), *v = getenv("CFJ_CLAY_CHECK");

            clay_drawing = d != NULL && *d == '1';
            clay_checking = clay_drawing || (v != NULL && (*v == '1' || *v == '2'));
            if (v != NULL && *v == '2') {
                clay_testing = 1;
                clay_selftest();
                clay_testing = 0;
            }
        }
        if (clay_checking && k->clay >= 0 ? clay_run(k, &e, addr) : k->c->run(&regs, &e, addr)) {
            return;
        }
        host_log("vu1: %s has no C for its entry %u", k->name, addr);
    }
    if (regs_in_c) {
        vu1_interp_load(&regs);
        regs_in_c = 0;
    }
    vu1_interp_run(&e, addr);
}

void gs_vu1_report(void)
{
    int i;

    for (i = 0; i < nknown; i++) {
        if (known[i].calls + known[i].carries > 0) {
            host_log("vu1: %s, %u calls and %u carried on, %s%s", known[i].name, known[i].calls, known[i].carries,
                     known[i].c != NULL ? "as C" : "interpreted",
                     known[i].mismatches ? ", MISMATCHED" : gs_vu1_mode == GS_VU1_CHECK && known[i].c ? ", checked" : "");
            if (known[i].mismatches) {
                host_log("vu1:   %u mismatches", known[i].mismatches);
            }
        }
    }
    if (unknown_calls) {
        host_log("vu1: %u calls to code not among the game's programs", unknown_calls);
    }
    if (clay_checking > 0) {
        host_log("clay check: %u strips, %u triangles (%u in fans); %u strips differing, %u beyond the tolerance; %u "
                 "carries differing",
                 clay_strips, clay_tris, clay_fan_tris, clay_bad, clay_far, clay_carry_bad);
    }
    if (clay_drawing) {
        host_log("clay draw: %u strips drawn from the kernels; %u packets not known, %u strips lost, %u with the "
                 "ring full, %u with fewer triangles than kicks",
                 clay_drawn, clay_unknown, clay_lost, clay_full, clay_short);
    }
}

/* after a load the program in VU1's memory is found again (the registers, the C programs' or the interpreter's, are
   not in the state: gs_state) */
static void vu1_run_loaded(void)
{
    gs_vu1_code_dirty = 1;
    current = -1;
}

void vu1_run_state(void)
{
    state_on_load(vu1_run_loaded);
}
