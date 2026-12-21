/* native_direct.c  The direct path's commands (NATIVE.md 12): the native queue's runs written straight into the
   registers the primitives draw with, and the primitives handed to the native renderer (gs_native), with no GS
   memory behind them. A texture's and a palette's texels reach the renderer as the host's copies (GS_CMD_TEX,
   GS_CMD_BIND), so the transfers to VRAM and the CLUT loads the same runs make are passed over: their registers, data
   and keys change nothing a primitive draws with. */
#include <string.h>

#include "gs.h"
#include "host.h"
#include "native.h"

static float as_float(uint32_t bits)
{
    float f;

    memcpy(&f, &bits, sizeof f);
    return f;
}

static uint64_t words64(const uint32_t *w)
{
    return w[0] | (uint64_t)w[1] << 32;
}

static void draw_state(GSDrawState *st)
{
    uint32_t attr = GS_BITS(gs.prmodecont, 0, 1) ? (uint32_t)gs.prim : (uint32_t)gs.prmode;

    st->prim = GS_BITS(gs.prim, 0, 3) | (attr & 0x7F8);
    st->ctx = &gs.ctx[GS_BITS(attr, 9, 1)];
    st->texa = gs.texa;
    st->fogcol = gs.fogcol;
    st->dthe = gs.dthe;
    st->dimx = gs.dimx;
    st->colclamp = gs.colclamp;
    st->pabe = gs.pabe;
}

/* a vertex into the queue; kick draws the primitive it completes */
static void vertex(int kick)
{
    int type = (int)GS_BITS(gs.prim, 0, 3), need;
    GSDrawState st;

    gs.queue[gs.queue_n++] = gs.vtx;
    switch (type) {
    case GS_POINT:
        need = 1;
        break;
    case GS_LINE:
    case GS_LINESTRIP:
    case GS_SPRITE:
        need = 2;
        break;
    case GS_TRI:
    case GS_TRISTRIP:
    case GS_TRIFAN:
        need = 3;
        break;
    default:
        gs.queue_n = 0;
        return;
    }
    if (gs.queue_n < need) {
        return;
    }
    if (kick) {
        draw_state(&st);
        gs_native->kick(type, gs.queue, &st);
    }
    switch (type) {
    case GS_LINESTRIP:
        gs.queue[0] = gs.queue[1];
        gs.queue_n = 1;
        break;
    case GS_TRISTRIP:
        gs.queue[0] = gs.queue[1];
        gs.queue[1] = gs.queue[2];
        gs.queue_n = 2;
        break;
    case GS_TRIFAN:
        gs.queue[1] = gs.queue[2];
        gs.queue_n = 2;
        break;
    default:
        gs.queue_n = 0;
        break;
    }
}

/* the register a primitive's state keeps reg's value in (NULL: none) */
static uint64_t *state_reg(int reg)
{
    switch (reg) {
    case GS_CLAMP_1:
    case GS_CLAMP_2:
        return &gs.ctx[reg - GS_CLAMP_1].clamp;
    case GS_TEX1_1:
    case GS_TEX1_2:
        return &gs.ctx[reg - GS_TEX1_1].tex1;
    case GS_XYOFFSET_1:
    case GS_XYOFFSET_2:
        return &gs.ctx[reg - GS_XYOFFSET_1].xyoffset;
    case GS_MIPTBP1_1:
    case GS_MIPTBP1_2:
        return &gs.ctx[reg - GS_MIPTBP1_1].miptbp1;
    case GS_MIPTBP2_1:
    case GS_MIPTBP2_2:
        return &gs.ctx[reg - GS_MIPTBP2_1].miptbp2;
    case GS_SCISSOR_1:
    case GS_SCISSOR_2:
        return &gs.ctx[reg - GS_SCISSOR_1].scissor;
    case GS_ALPHA_1:
    case GS_ALPHA_2:
        return &gs.ctx[reg - GS_ALPHA_1].alpha;
    case GS_TEST_1:
    case GS_TEST_2:
        return &gs.ctx[reg - GS_TEST_1].test;
    case GS_FBA_1:
    case GS_FBA_2:
        return &gs.ctx[reg - GS_FBA_1].fba;
    case GS_FRAME_1:
    case GS_FRAME_2:
        return &gs.ctx[reg - GS_FRAME_1].frame;
    case GS_ZBUF_1:
    case GS_ZBUF_2:
        return &gs.ctx[reg - GS_ZBUF_1].zbuf;
    case GS_PRMODECONT:
        return &gs.prmodecont;
    case GS_PRMODE:
        return &gs.prmode;
    case GS_TEXA:
        return &gs.texa;
    case GS_FOGCOL:
        return &gs.fogcol;
    case GS_DIMX:
        return &gs.dimx;
    case GS_DTHE:
        return &gs.dthe;
    case GS_COLCLAMP:
        return &gs.colclamp;
    case GS_PABE:
        return &gs.pabe;
    default:
        return NULL;
    }
}

/* a register written as an A+D would: the renderer's setup made again only when a write changes it
   (gs_setup_gen) */
void native_direct_reg(int reg, uint64_t v)
{
    uint64_t *r;

    switch (reg) {
    case GS_PRIM:
        gs_setup_gen += v != gs.prim;
        gs.prim = v;
        gs.queue_n = 0;
        break;
    case GS_RGBAQ:
        gs.vtx.r = (uint8_t)v;
        gs.vtx.g = (uint8_t)(v >> 8);
        gs.vtx.b = (uint8_t)(v >> 16);
        gs.vtx.a = (uint8_t)(v >> 24);
        gs.vtx.q = as_float((uint32_t)(v >> 32));
        break;
    case GS_ST:
        gs.vtx.s = as_float((uint32_t)v);
        gs.vtx.t = as_float((uint32_t)(v >> 32));
        break;
    case GS_UV:
        gs.vtx.u = (uint16_t)(v & 0x3FFF);
        gs.vtx.v = (uint16_t)((v >> 16) & 0x3FFF);
        break;
    case GS_XYZF2:
    case GS_XYZF3:
        gs.vtx.x = (uint32_t)(v & 0xFFFF);
        gs.vtx.y = (uint32_t)((v >> 16) & 0xFFFF);
        gs.vtx.z = (uint32_t)((v >> 32) & 0xFFFFFF);
        gs.vtx.f = (uint8_t)(v >> 56);
        vertex(reg == GS_XYZF2);
        break;
    case GS_XYZ2:
    case GS_XYZ3:
        gs.vtx.x = (uint32_t)(v & 0xFFFF);
        gs.vtx.y = (uint32_t)((v >> 16) & 0xFFFF);
        gs.vtx.z = (uint32_t)(v >> 32);
        vertex(reg == GS_XYZ2);
        break;
    case GS_FOG:
        gs.vtx.f = (uint8_t)(v >> 56);
        break;
    case GS_TEX0_1:
    case GS_TEX0_2:
        /* (the CLUT buffer's base its load leaves, which a palette's copy is drawn from where it was sent: the load
           itself is the copy's) */
        switch (GS_BITS(v, 61, 3)) {
        case 2:
        case 4:
            gs.cbp[0] = GS_BITS(v, 37, 14);
            break;
        case 3:
        case 5:
            gs.cbp[1] = GS_BITS(v, 37, 14);
            break;
        default:
            break;
        }
        gs_setup_gen += v != gs.ctx[reg - GS_TEX0_1].tex0;
        gs.ctx[reg - GS_TEX0_1].tex0 = v;
        break;
    case GS_TEX2_1:
    case GS_TEX2_2: {
        uint64_t keep = (0x3FULL << 20) | (0x7FFFFFFULL << 37), *t = &gs.ctx[reg - GS_TEX2_1].tex0;

        gs_setup_gen++;
        *t = (*t & ~keep) | (v & keep);
        break;
    }
    default:
        /* (a transfer's, the CLUT's or a signal's: nothing a primitive draws with) */
        r = state_reg(reg);
        if (r != NULL) {
            gs_setup_gen += *r != v;
            *r = v;
        }
        break;
    }
}

/* a GS_CMD_QUAD's words: a sprite's two triangles as a strip of 4 */
static void quad_run(const uint32_t *q)
{
    static const unsigned char kick[4] = { 0, 0, 1, 1 };
    GSVertex v[4];
    GSDrawState st;
    int i;

    native_direct_reg(GS_PRIM, words64(q));
    native_direct_reg(GS_TEX0_1, words64(q + 2));
    native_direct_reg(GS_RGBAQ, words64(q + 4));
    q += 6;
    if (GS_BITS(gs.prim, 0, 3) != GS_TRISTRIP) {
        for (i = 0; i < 4; i++) {
            native_direct_reg(GS_ST, words64(q + i * 4));
            native_direct_reg(GS_XYZ2, words64(q + i * 4 + 2));
        }
        return;
    }
    for (i = 0; i < 4; i++, q += 4) {
        gs.vtx.s = as_float(q[0]);
        gs.vtx.t = as_float(q[1]);
        gs.vtx.x = q[2] & 0xFFFF;
        gs.vtx.y = q[2] >> 16;
        gs.vtx.z = q[3];
        v[i] = gs.vtx;
    }
    draw_state(&st);
    gs_native->strip(v, 4, kick, &st);
    gs.queue[0] = v[2];
    gs.queue[1] = v[3];
    gs.queue_n = 2;
}

/* a GS_CMD_PRIM's n words: PRIM written, each vertex's registers into the vertex, and a sprite, line or triangle
   drawn once it has its vertices (any other primitive's vertices written one by one) */
static void prim_run(const uint32_t *w, uint32_t n)
{
    const uint32_t *end = w + n;
    GSVertex v[3];
    GSDrawState st;
    int k = 0, need, type;

    native_direct_reg(GS_PRIM, w[0]);
    type = (int)GS_BITS(gs.prim, 0, 3);
    need = type == GS_TRI ? 3 : type == GS_SPRITE || type == GS_LINE ? 2 : 0;
    for (w++; w < end; w += 2) {
        uint32_t flags = *w++;

        if (flags & GS_V_RGBAQ) {
            native_direct_reg(GS_RGBAQ, words64(w));
            w += 2;
        }
        if (flags & GS_V_ST) {
            native_direct_reg(GS_ST, words64(w));
            w += 2;
        }
        if (flags & GS_V_UV) {
            native_direct_reg(GS_UV, *w++);
        }
        if (need == 0) {
            native_direct_reg(GS_XYZ2, words64(w));
            continue;
        }
        gs.vtx.x = w[0] & 0xFFFF;
        gs.vtx.y = w[0] >> 16;
        gs.vtx.z = w[1];
        if (k < 3) {
            v[k] = gs.vtx;
        }
        k++;
    }
    if (need == 0) {
        return;
    }
    if (k != need) {
        host_fatal("direct: a primitive command of %d vertices for type %d", k, type);
    }
    draw_state(&st);
    gs_native->kick(type, v, &st);
    memcpy(gs.queue, v, (size_t)need * sizeof v[0]);
    gs.queue_n = 0;
}

void native_direct_commands(const uint32_t *w, size_t n)
{
    while (n > 0) {
        uint32_t arg = w[0] & GS_CMD_ARG;
        size_t len;
        const uint32_t *r;

        switch (w[0] & GS_CMD_KIND) {
        case GS_CMD_DATA: /* (a transfer's: VRAM's) */
            len = 1 + arg;
            break;
        case GS_CMD_REF:
        case GS_CMD_KEY:
            len = 3;
            break;
        case GS_CMD_QUAD:
            quad_run(w + 1);
            len = 1 + GS_QUAD_WORDS;
            break;
        case GS_CMD_TEX:
            gs_native->tex(w + 1, arg != 0 ? (const uint8_t *)(w + 1 + GS_TEX_WORDS) : NULL);
            len = 1 + GS_TEX_WORDS + arg;
            break;
        case GS_CMD_BIND:
            gs_native->bind(w[1], w[2]);
            len = 3;
            break;
        case GS_CMD_PRIM:
            prim_run(w + 1, arg);
            len = 1 + arg;
            break;
        default:
            for (r = w + 1; r < w + 1 + arg; r += 3) {
                native_direct_reg((int)r[0], r[1] | (uint64_t)r[2] << 32);
            }
            len = 1 + arg;
            break;
        }
        w += len;
        n -= len;
    }
}

/* VIF1's: the marker of the run at at (in an unseen frame's send, native_queue_unseen's part of it) */
static void mark(uint32_t at)
{
    size_t n;
    const uint32_t *w = native_queue_run(at, &n);

    if (w == NULL) {
        return;
    }
    if (gs_sends_off) {
        native_queue_unseen(w, n, native_direct_commands);
    } else {
        native_direct_commands(w, n);
    }
}

void native_direct_start(void)
{
    gs_mark = mark;
}
