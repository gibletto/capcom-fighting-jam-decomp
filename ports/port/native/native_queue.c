/* native_queue.c  The native queue (native.h, NATIVE.md 5): the native modules' calls recorded as the GS side's
   commands (gs.h) in a list for the frame being built, in runs, one for each marker flps2dma.c queues; VIF1 meeting
   a marker in the frame's chain runs its run. The list is in the state: a save is made while the game waits for the
   vertical blank, between the frame's building and its send. */
#include <stdlib.h>
#include <string.h>

#include "gs.h"
#include "host.h"
#include "clay_xform.h"
#include "native.h"
#include "../state/state.h"

#if NATIVE_MARK != GS_MARK
#error "native.h's marker isn't gs.h's"
#endif
#if NATIVE_VIF_BIND_TEX != (0x07000000u | GS_VIF_BIND_TEX << 16) || NATIVE_VIF_BIND_PAL != (0x07000000u | GS_VIF_BIND_PAL << 16)
#error "native.h's material MARKs aren't gs.h's"
#endif
#if NATIVE_V_RGBAQ != GS_V_RGBAQ || NATIVE_V_ST != GS_V_ST || NATIVE_V_UV != GS_V_UV
#error "native.h's vertex flags aren't gs.h's"
#endif

#define LIST_WORDS (1 << 19) /* (2 MB: a 512 by 512 movie frame copied, and the rest) */
#define RUN 0x7F000000u /* a run's head: RUN | its words */
#define NONE 0xFFFFFFFFu

#define MARKS_MAX 4096

/* The list (made when the native GPU side starts it), its bytes used, and the open run's head (NONE: no run open);
   the frame's markers, DMA tags the chain reaches (here, not in the game's temporary buffer, whose packets a module
   may build before it queues them, a load's chained on to the next it allocates). In the state only what the game
   sees: whether a run is open (native_mark queues a marker for it) and the markers' bytes used (a marker's address
   goes into the game's queue). A load drops the frame's commands (queue_loaded). */
static uint32_t *list;
static uint32_t used_bytes;
static uint32_t open_at = NONE;
static uint32_t marks[MARKS_MAX * 4] __attribute__((aligned(16)));
static uint32_t marks_bytes;

static uint32_t regs_at = NONE; /* the last command's head when it's a GS_CMD_REG, which takes the next */

static uint32_t stat_runs, stat_frames, stat_most, stat_bad, stat_resent, stat_dropped;

/* The game's side's record of the host's texture copies (native_tex_has): each id's level 0 key as the last send
   recorded left it (0: not known). The host's alone, out of the state: a load forgets them and sends every texture in
   VRAM again (tex_loaded). */
#define TEX_IDS 512
#define RESENT_ROOM (512u * 1024) /* (the list's bytes left for the frame's own commands after a send carried again) */
static native_u64 tex_has[TEX_IDS];
static int tex_direct; /* sends straight to the host, not into the queue (a load's) */

static uint32_t *take(uint32_t words)
{
    uint32_t at = used_bytes / 4;

    if (open_at == NONE) {
        open_at = at++;
        list[open_at] = RUN;
    }
    if (at + words > LIST_WORDS) {
        host_fatal("native queue: a frame's commands past %u KB", (unsigned)(LIST_WORDS / 256));
    }
    used_bytes = (at + words) * 4;
    return &list[at];
}

/* a register into the run's last GS_CMD_REG if it's the last command, else a new one */
static void reg(int r, uint64_t value)
{
    uint32_t *w;

    if (regs_at != NONE && open_at != NONE && regs_at > open_at && regs_at < used_bytes / 4 &&
        regs_at + 1 + (list[regs_at] & GS_CMD_ARG) == used_bytes / 4) {
        w = take(3);
        list[regs_at] += 3;
    } else {
        w = take(4);
        regs_at = (uint32_t)(w - list);
        *w++ = GS_CMD_REG | 3;
    }
    w[0] = (uint32_t)r;
    w[1] = (uint32_t)value;
    w[2] = (uint32_t)(value >> 32);
}

void native_reg(int r, native_u64 value)
{
    reg(r, value);
}

static void put(uint32_t *w, uint64_t value)
{
    w[0] = (uint32_t)value;
    w[1] = (uint32_t)(value >> 32);
}

void native_quad(native_u64 prim, native_u64 tex0, native_u64 rgbaq, const native_u64 st[4], const native_u64 xyz[4])
{
    uint32_t *w = take(1 + GS_QUAD_WORDS);
    int i;

    w[0] = GS_CMD_QUAD;
    put(w + 1, prim);
    put(w + 3, tex0);
    put(w + 5, rgbaq);
    for (i = 0; i < 4; i++) {
        put(w + 7 + i * 4, st[i]);
        put(w + 9 + i * 4, xyz[i]);
    }
}

void native_prim(native_u64 prim, int n, const NativeVertex *v)
{
    uint32_t words = 1, *w;
    int i;

    for (i = 0; i < n; i++) {
        words += 3 + (v[i].flags & GS_V_RGBAQ ? 2 : 0) + (v[i].flags & GS_V_ST ? 2 : 0) + (v[i].flags & GS_V_UV ? 1 : 0);
    }
    w = take(1 + words);
    *w++ = GS_CMD_PRIM | words;
    *w++ = (uint32_t)prim;
    for (i = 0; i < n; i++) {
        *w++ = v[i].flags;
        if (v[i].flags & GS_V_RGBAQ) {
            put(w, v[i].rgbaq);
            w += 2;
        }
        if (v[i].flags & GS_V_ST) {
            put(w, v[i].st);
            w += 2;
        }
        if (v[i].flags & GS_V_UV) {
            *w++ = (uint32_t)v[i].uv;
        }
        put(w, v[i].xyz);
        w += 2;
    }
}

void native_reg_now(int r, native_u64 value)
{
    gs_write_reg(r, value);
}

/* a transfer's bits a texel */
static int psm_bits(uint32_t psm)
{
    switch (psm) {
    case GS_PSMCT24:
    case GS_PSMZ24:
        return 24;
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        return 16;
    case GS_PSMT8:
    case GS_PSMT8H:
        return 8;
    case GS_PSMT4:
    case GS_PSMT4HL:
    case GS_PSMT4HH:
        return 4;
    default:
        return 32;
    }
}

/* a transfer's registers */
static void trx_regs(native_u32 dbp, native_u32 dbw, native_u32 dpsm, int x, int y, int w, int h)
{
    reg(GS_BITBLTBUF, (uint64_t)(dbp & 0x3FFF) << 32 | (uint64_t)(dbw & 0x3F) << 48 | (uint64_t)(dpsm & 0x3F) << 56);
    reg(GS_TRXPOS, (uint64_t)(x & 0x7FF) << 32 | (uint64_t)(y & 0x7FF) << 48);
    reg(GS_TRXREG, (uint64_t)(w & 0xFFF) | (uint64_t)(h & 0xFFF) << 32);
    reg(GS_TRXDIR, 0);
}

void native_load_image(native_u32 dbp, native_u32 dbw, native_u32 dpsm, int x, int y, int w, int h, const void *src)
{
    size_t bytes = ((size_t)w * (size_t)h * (size_t)psm_bits(dpsm) + 7) / 8;
    uint32_t words = (uint32_t)((bytes + 15) / 16 * 4); /* (whole quadwords, as its packet sent) */
    uint32_t *d;

    trx_regs(dbp, dbw, dpsm, x, y, w, h);
    d = take(1 + words);
    d[0] = GS_CMD_DATA | words;
    memcpy(d + 1, src, bytes);
    memset((uint8_t *)(d + 1) + bytes, 0, (size_t)words * 4 - bytes);
}

void native_load_image_ref(native_u32 dbp, native_u32 dbw, native_u32 dpsm, int x, int y, int w, int h, const void *src,
                          native_u32 qwc)
{
    native_load_image_ref_key(dbp, dbw, dpsm, x, y, w, h, src, qwc, 0);
}

void native_load_image_ref_key(native_u32 dbp, native_u32 dbw, native_u32 dpsm, int x, int y, int w, int h,
                              const void *src, native_u32 qwc, native_u64 key)
{
    uint32_t *d;

    if (key != 0) {
        d = take(3);
        d[0] = GS_CMD_KEY;
        d[1] = (uint32_t)key;
        d[2] = (uint32_t)(key >> 32);
    }
    trx_regs(dbp, dbw, dpsm, x, y, w, h);
    d = take(3);
    d[0] = GS_CMD_REF | qwc * 4;
    d[1] = (uint32_t)(uintptr_t)src;
    d[2] = (uint32_t)((uint64_t)(uintptr_t)src >> 32);
}

void native_tex_sent(native_u32 id, int lv, native_u32 psm, native_u32 tbp, int tw, int th, int x, int y, int rw,
                     int rh, const void *src, native_u64 key, int carry)
{
    size_t bytes = ((size_t)rw * (size_t)rh * (size_t)psm_bits(psm) + 7) / 8;
    uint32_t words = carry && !tex_direct ? (uint32_t)((bytes + 3) / 4) : 0, head[1 + GS_TEX_WORDS];
    uint32_t *d = tex_direct ? head : take(1 + GS_TEX_WORDS + words);

    d[0] = GS_CMD_TEX | words;
    d[1] = id;
    d[2] = (uint32_t)lv;
    d[3] = (uint32_t)(x & 0xFFFF) | (uint32_t)y << 16;
    d[4] = (uint32_t)(rw & 0xFFFF) | (uint32_t)rh << 16;
    d[5] = (uint32_t)(tw & 0xFFFF) | (uint32_t)th << 16;
    d[6] = (psm & 0xFF) | (tbp & 0x3FFF) << 8;
    put(d + 7, key);
    put(d + 9, (uint64_t)(uintptr_t)src);
    if (words != 0) {
        memcpy(d + 1 + GS_TEX_WORDS, src, bytes);
        memset((uint8_t *)(d + 1 + GS_TEX_WORDS) + bytes, 0, (size_t)words * 4 - bytes);
    }
    if (lv == 0 && id >= 1 && id <= TEX_IDS) {
        tex_has[id - 1] = key;
    }
    if (tex_direct) {
        gs_commands(head, 1 + GS_TEX_WORDS); /* (src read, or copied, before it returns) */
    }
}

void native_tex_frame(native_u32 id, native_u32 tbp, int w, int h, const void *rows, native_u64 key)
{
    native_tex_sent(id, (int)GS_TEX_FRAME, GS_PSMCT32, tbp, w, h, 0, 0, w, h, rows, key, 0);
    if (id >= 1 && id <= TEX_IDS) {
        tex_has[id - 1] = key;
    }
}

int native_tex_has(native_u32 id, native_u64 key)
{
    return key != 0 && id >= 1 && id <= TEX_IDS && tex_has[id - 1] == key;
}

void native_tex_resent(native_u32 id, int lv, native_u32 psm, native_u32 tbp, int tw, int th, const void *src,
                       native_u64 key)
{
    size_t bytes = ((size_t)tw * (size_t)th * (size_t)psm_bits(psm) + 7) / 8;

    stat_resent++;
    /* (carried where there's room: a cell melted later in the frame into the page sent isn't in what the frame's
       draws before it sample) */
    native_tex_sent(id, lv, psm, tbp, tw, th, 0, 0, tw, th, src, key,
                    used_bytes + bytes + RESENT_ROOM <= LIST_WORDS * 4);
}

/* after a load (the GS side's hook first, which gives up the host's copies from the frames it went back from): the
   frame's commands dropped, its markers (the game's queue chains to them) left naming no run and a run open again
   if one was, empty; and every texture in VRAM sent again, straight to the host, from what the state has (the
   host's copy, its place in VRAM, and whether another's send wrote over it, all as the frames after left them) */
static void queue_loaded(void)
{
    uint32_t k;

    for (k = 0; k < marks_bytes / 4; k += 4) {
        marks[k] = 0xF0000000u; /* end, IRQ */
        marks[k + 1] = 0;
        marks[k + 2] = GS_MARK;
        marks[k + 3] = NONE;
    }
    used_bytes = 0;
    regs_at = NONE;
    if (open_at != NONE) {
        open_at = 0;
        list[0] = RUN;
        used_bytes = 4;
    }
    memset(tex_has, 0, sizeof tex_has);
    tex_direct = 1;
    flPS2NativeResync();
    tex_direct = 0;
}

void native_tex_bind(native_u32 tex, native_u32 pal)
{
    uint32_t *d = take(3);

    d[0] = GS_CMD_BIND;
    d[1] = tex;
    d[2] = pal;
}

int native_queue_open(void)
{
    return open_at != NONE;
}

native_u32 native_queue_close(void)
{
    uint32_t *tag = &marks[marks_bytes / 4];

    if (marks_bytes == sizeof marks) {
        host_fatal("native queue: more than %d markers in a frame", MARKS_MAX);
    }
    marks_bytes += 16;
    list[open_at] = RUN | (used_bytes / 4 - open_at - 1);
    tag[0] = 0xF0000000u; /* end, IRQ */
    tag[1] = 0;
    tag[2] = GS_MARK;
    tag[3] = open_at;
    open_at = NONE;
    stat_runs++;
    return (native_u32)(uintptr_t)tag;
}

void native_queue_sent(void)
{
    if (used_bytes > stat_most) {
        stat_most = used_bytes;
    }
    if (used_bytes > 0) {
        stat_frames++;
    }
    used_bytes = 0;
    open_at = NONE;
    marks_bytes = 0;
    native_mesh_frame();
}

const uint32_t *native_queue_run(uint32_t at, size_t *n)
{
    if (at == NONE) {
        stat_dropped++; /* (a marker from before a load) */
        return NULL;
    }
    if (at >= used_bytes / 4 || (list[at] & GS_CMD_KIND) != RUN || at + 1 + (list[at] & GS_CMD_ARG) > used_bytes / 4) {
        stat_bad++;
        return NULL;
    }
    *n = list[at] & GS_CMD_ARG;
    return &list[at + 1];
}

void native_queue_unseen(const uint32_t *w, size_t n, void (*run)(const uint32_t *w, size_t n))
{
    const uint32_t *end = w + n;

    while (w < end) {
        uint32_t kind = w[0] & GS_CMD_KIND, arg = w[0] & GS_CMD_ARG;
        size_t len = kind == GS_CMD_QUAD ? 1 + GS_QUAD_WORDS
                     : kind == GS_CMD_TEX ? 1 + GS_TEX_WORDS + arg
                     : kind == GS_CMD_DATA || kind == GS_CMD_REG || kind == GS_CMD_PRIM ? 1 + arg
                                                                                         : 3;

        if (kind == GS_CMD_TEX || kind == GS_CMD_KEY || kind == GS_CMD_DATA || kind == GS_CMD_REF) {
            run(w, len);
        } else if (kind == GS_CMD_REG) {
            uint32_t trx[1 + 3 * 4], k = 0;
            const uint32_t *r;

            for (r = w + 1; r < w + 1 + arg; r += 3) {
                if (r[0] >= GS_BITBLTBUF && r[0] <= GS_TRXDIR) {
                    memcpy(&trx[1 + k], r, 3 * sizeof r[0]);
                    k += 3;
                }
                if (k == 3 * 4 || (k > 0 && r + 3 >= w + 1 + arg)) {
                    trx[0] = GS_CMD_REG | k;
                    run(trx, 1 + k);
                    k = 0;
                }
            }
        }
        w += len;
    }
}

#ifndef CFJ_NO_GS
/* VIF1's: the marker of the run at at (in an unseen frame's send, native_queue_unseen's part of it) */
static void mark(uint32_t at)
{
    size_t n;
    const uint32_t *w = native_queue_run(at, &n);

    if (w == NULL) {
        return;
    }
    if (gs_sends_off) {
        native_queue_unseen(w, n, gs_commands);
    } else {
        gs_commands(w, n);
    }
}
#endif

void native_queue_state(void)
{
    list = malloc(LIST_WORDS * 4);
    if (list == NULL) {
        host_fatal("native queue: no room for its list (%u KB)", (unsigned)(LIST_WORDS / 256));
    }
    state_add(&open_at, sizeof open_at, "native queue run");
    state_add(&marks_bytes, sizeof marks_bytes, "native markers used");
    state_on_load(queue_loaded);
    native_mesh_start();
#ifndef CFJ_NO_GS /* (native_direct.c's) */
    gs_mark = mark;
#endif
}

void native_queue_report(void)
{
    host_log("native queue: %u runs in %u frames, %u KB at most in a frame", stat_runs, stat_frames, stat_most / 1024);
    if (stat_bad != 0) {
        host_log("native queue: %u markers to no run", stat_bad);
    }
    host_log("native queue: %u textures sent again for the host's copies, %u markers' runs dropped by a load", stat_resent,
             stat_dropped);
}
