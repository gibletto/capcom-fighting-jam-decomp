/* native_clay.c  D3's walker (NATIVE.md 12): VIF1's packets read on the host, so a clay is drawn from its program's
   kernel (clay_xform.c) with no VIF1, VU1 or GIF. VIF1's words are taken as VIF1 takes them, but only as far as the
   clays need: the cycle, the double buffer's base and offset, UNPACK V4-32 into a copy of VU1's data memory, MPG
   (which program, by the Vu1Code_ array its code comes from), the materials' BIND marks and the program's calls. At
   MSCAL the matrices are kept; at each MSCNT the packet at the buffer's top is a material (its A+D writes to the GS
   registers, then what the program keeps of it) or a strip (its triangles made and drawn). The kernels' carry runs on
   across the frame's clays as VU1's registers would. The direct path turns it on (native_direct.c);
   CFJ_CLAY_WALK=1 does on the native queue's, for a test. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "clay_xform.h"
#include "gs.h"
#include "gs_pipe.h"
#include "host.h"
#include "native.h"

#define PROGRAMS_MAX 64
#define MATRIX_QW 16
#define IN_MOST (3 * 1024) /* a packet's quadwords at most (plat's check's bound) */

static struct {
    const char *name;
    const uint8_t *blob;
    uint32_t size;
    int kernel;
} programs[PROGRAMS_MAX];
static int nprograms;

static ClayQ mem[1024] __attribute__((aligned(16))); /* VU1's data memory, as far as the unpacks write it */
static struct {
    uint32_t cl, wl, base, offset, tops, top, dbf;
    uint32_t cmd, left;   /* the command whose words are coming, and how many */
    uint32_t addr, q[4];  /* an UNPACK's next quadword and its words so far */
    int nq;
    uint32_t bind_tex;
    int kernel;           /* the program loaded (its kernel), -1: none known */
} vif = { .kernel = -1 };
static ClayQ matrix[MATRIX_QW];
static ClayCarry carry;
static uint32_t unknown_calls, bad_commands;

#ifndef CFJ_NO_GS
/* a packet for the GS side: a material's or a strip's, with its quadwords */
typedef struct {
    int kernel, strip, n, nq;
    ClayQ m[MATRIX_QW];
    ClayQ tag;
} Packet;
#endif

static ClayTris out;
static int out_nv, out_nx;

/* a material's quadwords kept, or a strip's triangles made and drawn: in 16-byte aligned, m the matrix packet's */
static void packet_run(int kernel, int strip, int n, const ClayQ *m, const ClayQ *in, const ClayQ *tag)
{
    GSDrawState st;
    ClayView view;
    int room, corners;

    if (!strip) {
        clay_xform_header(kernel, &carry, in, tag);
        return;
    }
    room = clay_xform_room(kernel, n);
    corners = clay_xform_corners(kernel, n);
    if (room > out_nv || corners > out_nx) {
        out_nv = room * 2;
        out_nx = corners * 2;
        out.v = realloc(out.v, (size_t)out_nv * sizeof *out.v);
        out.x = realloc(out.x, (size_t)out_nx * sizeof *out.x);
        if (out.v == NULL || out.x == NULL) {
            host_fatal("native: out of memory");
        }
    }
    gs_draw_state_now(&st);
    native_clay_setup(&st, &view);
    clay_xform_strip(kernel, &carry, &view, m, in, n, tag, &out);
    native_clay_strip(&st, &view, &out);
}

#ifndef CFJ_NO_GS
static void packet_job(void *data, size_t size)
{
    static ClayQ in[IN_MOST] __attribute__((aligned(16))); /* (the kernels' alignment, which the ring's isn't) */
    const Packet *p = data;

    (void)size;
    memcpy(in, p + 1, (size_t)p->nq * sizeof in[0]);
    packet_run(p->kernel, p->strip, p->n, p->m, in, &p->tag);
}
#endif

/* the packet at the buffer's top: run where it lies, or, for the GS side's thread or when it goes past the memory's
   end, from a copy */
static void post(int strip, int n, int nq)
{
    static ClayQ in[IN_MOST] __attribute__((aligned(16)));
    uint32_t at = (vif.top + 2) & 0x3FF;
    const ClayQ *tag = &mem[(vif.top + 1) & 0x3FF], *from = &mem[at];
    int k, away = gs_pipe_away();

    if (away || at + (uint32_t)nq > 0x400) {
        for (k = 0; k < nq; k++) {
            in[k] = mem[(at + (uint32_t)k) & 0x3FF];
        }
        from = in;
    }
#ifndef CFJ_NO_GS
    if (away) {
        static union {
            Packet p;
            ClayQ align;
        } head;

        head.p.kernel = vif.kernel;
        head.p.strip = strip;
        head.p.n = n;
        head.p.nq = nq;
        head.p.tag = *tag;
        memcpy(head.p.m, matrix, sizeof matrix);
        gs_pipe_post_two(packet_job, &head.p, sizeof head.p, in, (size_t)nq * sizeof in[0]);
        return;
    }
#endif
    packet_run(vif.kernel, strip, n, matrix, from, tag);
}

/* MSCAL (addr) or MSCNT (~0) */
static void call(uint32_t addr)
{
    const ClayQ *head, *tag;
    uint32_t n, k;

    vif.top = vif.tops;
    vif.dbf ^= 1;
    vif.tops = vif.dbf ? vif.base + vif.offset : vif.base;
    if (vif.kernel < 0) {
        if (unknown_calls++ < 8) {
            host_log("native: clay walk: a program with no kernel called");
        }
        return;
    }
    if (addr != 0xFFFFFFFFu) {
        memcpy(matrix, &mem[1], sizeof matrix); /* (what MSCAL loads its matrices from) */
        return;
    }
    head = &mem[vif.top & 0x3FF];
    tag = &mem[(vif.top + 1) & 0x3FF];
    n = tag->u[0] & 0x7FFF;
    if ((uint16_t)head->u[0] != 1) {
        /* GS data: A+D pairs, sent as the program would send them, then what it keeps (the quadword after) */
        if (n + 1 > IN_MOST) {
            return;
        }
        for (k = 0; k < n; k++) {
            const ClayQ *q = &mem[(vif.top + 2 + k) & 0x3FF];

            gs_write_reg((int)(q->u[2] & 0xFF), q->u[0] | (uint64_t)q->u[1] << 32);
        }
        post(0, (int)n, (int)n + 1);
        return;
    }
    if (n == 0 || n * (uint32_t)clay_xform_in_qw(vif.kernel) + 1 > IN_MOST) {
        return;
    }
    if ((tag->u[1] >> 14) & 1) { /* (PRE: the tag's PRIM) */
        gs_write_reg(GS_PRIM, (tag->u[1] >> 15) & 0x7FF);
    }
    post(1, (int)n, (int)(n * (uint32_t)clay_xform_in_qw(vif.kernel)) + 1);
}

static void mpg(const uint32_t *w)
{
    int i;

    for (i = 0; i < nprograms; i++) {
        if ((const uint8_t *)w >= programs[i].blob && (const uint8_t *)w < programs[i].blob + programs[i].size) {
            vif.kernel = programs[i].kernel;
            return;
        }
    }
    vif.kernel = -1;
}

static void unpack(const uint32_t *w, uint32_t k)
{
    while (vif.nq == 0 && k >= 4) { /* (whole quadwords, to the memory's end at a time) */
        uint32_t at = vif.addr & 0x3FF, n = k / 4 < 0x400 - at ? k / 4 : 0x400 - at;

        memcpy(&mem[at], w, n * sizeof mem[0]);
        vif.addr += n;
        w += n * 4;
        k -= n * 4;
    }
    while (k-- > 0) {
        vif.q[vif.nq++] = *w++;
        if (vif.nq == 4) {
            memcpy(&mem[vif.addr & 0x3FF], vif.q, sizeof vif.q);
            vif.addr++;
            vif.nq = 0;
        }
    }
}

/* a command: the words that follow it */
static uint32_t command(uint32_t code, const uint32_t *next)
{
    uint32_t cmd = (code >> 24) & 0x7F, num = (code >> 16) & 0xFF, imm = code & 0xFFFF;

    vif.cmd = cmd;
    if (cmd == 0x6C) { /* UNPACK V4-32 */
        if (vif.wl != 0 && vif.cl < vif.wl && bad_commands++ < 8) {
            host_log("native: clay walk: an UNPACK that skips (CL %u, WL %u)", vif.cl, vif.wl);
        }
        vif.addr = (imm & 0x3FF) + ((imm & 0x8000) ? vif.tops : 0);
        vif.nq = 0;
        return (num ? num : 256) * 4;
    }
    if (cmd >= 0x60) {
        if (bad_commands++ < 8) {
            host_log("native: clay walk: UNPACK %02X not taken", cmd);
        }
        return 0; /* (its words then read as commands: the walk is lost, as the log says) */
    }
    switch (cmd) {
    case 0x00: /* NOP */
    case 0x04: /* ITOP */
    case 0x05: /* STMOD */
    case 0x10: /* FLUSHE */
    case 0x11: /* FLUSH */
    case 0x13: /* FLUSHA */
        return 0;
    case 0x01: /* STCYCL */
        vif.cl = imm & 0xFF;
        vif.wl = (imm >> 8) & 0xFF;
        return 0;
    case 0x02: /* OFFSET */
        vif.offset = imm & 0x3FF;
        vif.dbf = 0;
        vif.tops = vif.base;
        return 0;
    case 0x03: /* BASE */
        vif.base = imm & 0x3FF;
        return 0;
    case 0x07: /* MARK: a material's texture and palette */
        if (num == GS_VIF_BIND_TEX) {
            vif.bind_tex = imm;
        } else if (num == GS_VIF_BIND_PAL) {
            uint32_t bind[3] = { GS_CMD_BIND, vif.bind_tex, imm };

            gs_commands(bind, 3);
        }
        return 0;
    case 0x14: /* MSCAL */
    case 0x15: /* MSCALF */
        call(imm);
        return 0;
    case 0x17: /* MSCNT */
        call(0xFFFFFFFFu);
        return 0;
    case 0x20: /* STMASK */
        return 1;
    case 0x30: /* STROW */
    case 0x31: /* STCOL */
        return 4;
    case 0x4A: /* MPG */
        mpg(next);
        return (num ? num : 256) * 2;
    case 0x50: /* DIRECT */
    case 0x51: /* DIRECTHL */
        if (bad_commands++ < 8) {
            host_log("native: clay walk: DIRECT's data not taken");
        }
        return (imm ? imm : 65536) * 4;
    }
    if (bad_commands++ < 8) {
        host_log("native: clay walk: VIF1 command %02X not known", cmd);
    }
    return 0;
}

/* gs_vif1_walk: VIF1's n words at w */
static int words(const uint32_t *w, int n)
{
    while (n > 0) {
        if (vif.left > 0) {
            uint32_t k = (uint32_t)n < vif.left ? (uint32_t)n : vif.left;

            if (vif.cmd == 0x6C) {
                unpack(w, k);
            }
            w += k;
            n -= (int)k;
            vif.left -= k;
            continue;
        }
        vif.left = command(*w, w + 1);
        w++;
        n--;
    }
    return 0;
}

int native_clay_chain(const uint32_t *chain)
{
    return vif.kernel >= 0 && vif.left == 0 && native_mesh_draw(chain, vif.kernel, matrix, &carry.material);
}

void native_clay_start(void)
{
    gs_vif1_walk = words;
}

void native_clay_program(const char *name, const void *blob, uint32_t size)
{
    const char *e = getenv("CFJ_CLAY_WALK");

    if (nprograms == PROGRAMS_MAX) {
        host_fatal("native: more than %d VU1 programs", PROGRAMS_MAX);
    }
    programs[nprograms].name = name;
    programs[nprograms].blob = blob;
    programs[nprograms].size = size;
    programs[nprograms].kernel = clay_xform_find(name);
    nprograms++;
    if (e != NULL && *e == '1') {
        native_clay_start();
    }
}
