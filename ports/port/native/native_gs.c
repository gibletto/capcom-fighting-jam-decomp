/* native_gs.c  The native renderer's GS side (NATIVE.md 6), in place of gpu_gs.c: what gs_gif.c's registers and
   vertex queue hand on (gs_native), without GS memory's layout or gs_draw.c's bookkeeping.

   - A primitive goes straight into the frame list (gpu_draw.c). Its state is decoded only when a register that
     changes it was written (gs_setup_gen); its targets are the frame and Z buffers it names, kept by their base,
     with no pages.
   - A transfer from the host writes a surface: a plain copy in the rows it came in, at its buffer's block address
     in gs_mem, the texture's width its stride. What it changed is marked, and taken up to
     the surface's image when a draw next samples it. A whole reload of texels the surface has had before (its key's)
     writes nothing there: the texels are held on the host, and written into gs_mem only when it's read there.
   - A texture is its surface's image, a texel a byte (the indices, with the CLUT buffer's colours as a palette
     row) or RGBA. The CLUT buffer loads from the surfaces as the GS loads it from memory.

   Measured on the US and arcade routes: every texture and CLUT read is of a surface a transfer started at its
   corner, with the same width and format; the game loads CLUTs with CLD 2 only; nothing is copied local to local,
   and nothing read back. The one texture wider than its buffer is the movie's (its columns past the buffer are
   the buffer's rows further down, as on the GS). The counts of what was met otherwise are in gpu_gs_report. */
#include <stdlib.h>
#include <string.h>

#include "clay_xform.h"
#include "gpu_draw.h"
#include "host.h"
#include "native.h"
#include "../sys/prof.h"
#include "../state/state.h"

#define SURFACES_MAX 512
#define TARGETS_MAX 8
#define TILE GS_TILE

#ifndef CFJ_NO_GS
/* a transfer's buffer (bw 0: none) */
typedef struct {
    uint32_t bp, bw, psm;
    int w, h;      /* the stride in pixels, and the rows */
    uint32_t size; /* its bytes at gs_mem + bp * 256 */
    uint64_t ver;  /* the last write's number (epoch << 32 | count): one a write, never the same twice */
    uint64_t key; /* its texels' key, when a transfer with one wrote it whole (GSNative's key): valid while ver is
                     key_ver */
    uint64_t key_ver;
    unsigned key_at; /* the vsync its key came (a load to it or before takes the key's texels for another's) */
} Surface;

/* a surface's image of the back end's: the host's alone, made again from the surface after a load */
typedef struct {
    GpuImage *im;
    uint32_t bp, bw, psm;
    int w, h;
    uint32_t texa;      /* the TEXA bits its colours were made with (CT24, CT16), or 0 */
    uint64_t ver;       /* the surface's write it has */
    int whole;          /* to be taken whole (made, or after a load), not by the rectangle below */
    int x0, y0, x1, y1; /* what's changed since (x1 at most x0: nothing) */
    unsigned pass;      /* the pass that last sampled it (gpu_stat_passes then) */
    uint64_t key;       /* the surface's key it has, when key_ok: all its texels a surface's written whole */
    int key_ok;
    unsigned key_at;
    int in_place;       /* drawn by the back end from its surface where it is (image_in_place) */
    int place_off;      /* not again: its surface was written while a pass sampled it in place */
} Image;

/* An image kept after its surface was written whole with other texels, for when they come back: the game reloads
   several textures in turn into one place in VRAM every frame (flSetRenderState's), with the same texels each time.
   Each such reload then takes its kept image back, with no upload; a texture its surface has once is made again
   in place, as before. Found by the key the module that sent them gave (flps2vram.c's: a texture's number and the
   version of its texels). */
typedef struct {
    GpuImage *im; /* NULL: free */
    uint32_t bp, bw, psm;
    int w, h;
    uint32_t texa;
    uint64_t key;
    unsigned key_at;
    unsigned used; /* when last kept or taken */
    unsigned pass; /* the last pass that sampled it (an upload into it after, in that pass, ends the pass) */
} Kept;

#define KEPT_MAX 32
#define SEEN_MAX 256

/* A surface's texels held on the host by their key, for a whole reload of them into it (flSetRenderState's textures
   again, each frame) to write nothing into gs_mem: the surface takes the held texels as its own, written into
   gs_mem only when something reads them there (settle): a partial transfer, a pixel or CLUT read, an upload from
   it, its widening or dropping, or the memory read whole (gs_draw_sync, a state's load or dump). */
typedef struct {
    uint8_t *texels; /* NULL: free */
    uint32_t bp, bw, psm, size;
    int w, h;
    uint64_t key;
    unsigned key_at;
    unsigned used; /* when last held or taken */
} Held;

#define HELD_MAX 32
#define HELD_BYTES_MOST (256 * 1024) /* (a texture of more isn't held) */
#endif

typedef struct {
    GpuTarget g;
    uint32_t bp, bw, psm;
    int depth;
} Target;

enum {
    ODD_NO_SURFACE,
    ODD_FORMAT,
    ODD_PIXEL,
    ODD_REFIT,
    ODD_EVICTED,
    ODD_LOCAL,
    ODD_OUTSIDE,
    ODD_N
};
static const char *const odd_names[ODD_N] = {
    "textures with no surface", "transfers and textures in formats not kept", "pixels read from no surface",
    "surfaces widened", "surfaces written over by another", "local-to-local copies",
    "transfers past their surface or memory",
};
static unsigned odd[ODD_N];

static uint32_t send_count; /* the transfers and textures sent: a version's low half */

#ifndef CFJ_NO_GS
static Surface surfaces[SURFACES_MAX];
static struct {
    int surface; /* the transfer's surface, or -1 */
    int sub;     /* the byte of a 24-bit pixel it's at */
} trx;

static Image images[SURFACES_MAX];
static Kept kept[KEPT_MAX];
static unsigned kept_clock, stat_kept_taken, stat_kept, stat_kept_dropped, stat_keyed, stat_unchanged;
/* the times each (block address, key) was written whole lately, by a hash of the two: a surface's texels are kept
   when they've come before */
static struct {
    uint32_t bp;
    uint64_t key;
    unsigned n;
} seen[SEEN_MAX];
static uint64_t next_key, trx_key; /* the next transfer's key (GSNative's key), the one's going on */
static Held held[HELD_MAX];
static uint8_t held_by[SURFACES_MAX]; /* the held texels surface k has in place of its own in gs_mem, plus 1 */
static int held_surfaces;             /* those with held texels */
static int held_most = HELD_MAX;      /* CFJ_HELD: the most held at once (0: none, every reload written as before) */
static unsigned held_clock, stat_held, stat_held_taken, stat_held_settled;
static int16_t at_bp[16384]; /* the surface at each block, plus 1 */
static int16_t cover[16384]; /* the surface each block is in, plus 1 */
static unsigned place_pass = ~0u; /* the last pass that sampled an image in place */
#endif

static uint32_t epoch;
static Target targets[TARGETS_MAX];
static uint32_t setup_gen = ~0u;
static uint32_t setup_changes; /* transfers, keys, loads and new back ends or scales: a setup made before is made again */
static GSSetup setup;
static GpuImage *setup_texture;
static int setup_missing;
static Target *setup_colour, *setup_depth;
static uint8_t *scratch;
static size_t scratch_size;
static unsigned stat_up_bytes, stat_ups, stat_breaks;
#ifndef CFJ_NO_GS
static unsigned stat_trx_bytes, stat_past, stat_in_place, stat_place_rows, stat_place_off;
#endif

/* the palettes rows the passes take, by their colours (a row is added for colours not there yet) */
#define ROWS_MAX 256
static uint32_t rows[ROWS_MAX][256];
static uint32_t row_hash[ROWS_MAX];
static int rows_n, rows_sent;
static uint32_t row_key[6];
static int row_last = -1;
/* the rows made from the keys seen lately (the palette, its format, offset, size and alpha): a key's row while the
   rows last, rows_made telling them apart */
#define ROW_KEYS 64
static struct {
    uint32_t key[6];
    uint32_t made;
    int row;
} row_keys[ROW_KEYS];
static uint32_t rows_made = 1;
static unsigned stat_rows_new, stat_rows_keyed;

/* The host's textures, by the game's handles (NATIVE.md 7; native.h's native_tex_sent): each texture's and
   palette's texels as the game last sent them to VRAM, the host's own copy, which a draw naming it (native_tex_bind)
   samples, not GS memory: what each was last sent as (its shape, VRAM blocks, the send's key and version), which
   sent the VRAM each block has, the copies, in an arena, and their images. The host's alone, none of it in the
   state: after a load the game's side sends again what the copies haven't (flPS2NativeResync), from the system
   copies, which are; of those only the rows written or put back since are compared, and only the cells that differ
   go to the image. */
#define HOST_IDS 512                  /* (the game's FL_TEXTURE_MAX textures, then its FL_PALETTE_MAX palettes) */
#define HOST_BANDS 64                 /* (1024 rows) */
#define HOST_ARENA (4u * 1024 * 1024) /* (at most 2 MB in use on the four routes) */

typedef struct {
    uint32_t psm, tbp;
    int w, h;         /* level 0's texels */
    uint64_t ver;     /* its last send's (epoch << 32 | count); 0: never sent */
    uint64_t key;     /* that send's key, when it sent the system copy whole (else 0) */
    uint32_t at, size; /* its copy's place in the arena (size 0: none): rows of w, packed as VRAM's */
    int has;          /* the copy has its last send's texels */
    const uint8_t *from;       /* the system copy it was last the same as whole, at moment since (NULL: none) */
    uint32_t since;
    int stale;        /* it had, of frames a load went back from: not to draw from, but its image is made from them */
    int clobbered;    /* another's send has written VRAM it's in since */
    uint32_t cover_bp, covers; /* host_cover names it in the covers blocks from cover_bp (0: not all of them) */
    int rows;         /* a first send whole in the pipe's pieces (GS_TEX_CUT): the rows from the top in so far */
    int sent;         /* the last send has changed the version (once, whatever its pieces) */
    int same;         /* the last send's key said its texels were the copy's (for all its pieces) */
    const uint32_t *frame; /* a movie's: its texels are these rows (native_tex_frame), not a copy */
} HostRec;

typedef struct {
    GpuImage *im;       /* its image, iw by ih, of psm and texa, made from the copy at im_ver */
    int iw, ih;
    uint32_t psm, texa;
    uint64_t im_ver;
    int whole;          /* the image to be taken whole */
    unsigned pass;      /* the pass that last sampled it */
    int b0, b1;         /* else the rows of 16 (b0 to b1 - 1) that may have changed since */
    struct {
        uint16_t x0, x1; /* and each one's texels (x1 0: none) */
    } band[HOST_BANDS];
} HostTex;

static HostRec host_recs[HOST_IDS];
/* the id whose send last wrote each VRAM block (0: none) */
static int16_t host_cover[16384];
static uint32_t host_bound[2]; /* the texture and palette the last TEX0 named */
static uint8_t host_arena[HOST_ARENA];
static HostTex host_texs[HOST_IDS];
static int host_on = 1; /* CFJ_HOST_TEX=0: off */
#ifndef CFJ_NO_GS
static int host_check; /* CFJ_HOST_CHECK: each palette checked against the CLUT's */
#endif
static unsigned stat_host_sends, stat_host_same, stat_host_draws, stat_host_surface, stat_host_lost,
    stat_host_pal_bad, stat_host_levels, stat_host_freed, stat_host_full;
enum {
    HOST_NO_BIND,
    HOST_NOT_SENT,
    HOST_CLOBBERED,
    HOST_OTHER_PLACE,
    HOST_NO_COPY,
    HOST_PALETTE,
    HOST_WHY_N
};
static unsigned stat_host_why[HOST_WHY_N];
static const char *const host_why_names[HOST_WHY_N] = {
    "named no texture", "named one never sent", "named one whose VRAM another's send wrote",
    "named one elsewhere in VRAM or in another format", "named one with no copy", "named a palette not to be had",
};

/* ---- surfaces ---- */

/* a format's bits a pixel as kept (24-bit ones as 32), or 0 for those not kept */
static int kept_bits(uint32_t psm)
{
    switch (psm) {
    case GS_PSMCT32:
    case GS_PSMCT24:
    case GS_PSMZ32:
    case GS_PSMZ24:
        return 32;
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        return 16;
    case GS_PSMT8:
        return 8;
    case GS_PSMT4:
        return 4;
    default:
        return 0;
    }
}

#ifndef CFJ_NO_GS
static uint32_t surface_bytes(int w, int h, int bits)
{
    return (uint32_t)(((uint64_t)w * (uint64_t)h * (uint64_t)bits + 7) / 8);
}

/* surface k's held texels written into gs_mem, its own from then on */
static void settle(int k)
{
    const Held *e;

    if (held_by[k] == 0) {
        return;
    }
    e = &held[held_by[k] - 1];
    memcpy(gs_mem + surfaces[k].bp * 256, e->texels, e->size);
    held_by[k] = 0;
    held_surfaces--;
    stat_held_settled++;
}

static void settle_all(void)
{
    int k;

    for (k = 0; held_surfaces > 0 && k < SURFACES_MAX; k++) {
        settle(k);
    }
}

static void surface_drop(int k)
{
    Surface *s = &surfaces[k];
    uint32_t b;

    settle(k); /* (gs_mem has what it held where nothing writes over it) */

    if (s->bw != 0 && at_bp[s->bp] == k + 1) {
        at_bp[s->bp] = 0;
    }
    if (s->bw != 0) {
        for (b = s->bp; b < 16384 && b * 256 < s->bp * 256 + s->size; b++) {
            if (cover[b] == k + 1) {
                cover[b] = 0;
            }
        }
    }
    s->bw = 0;
}

/* the surface at bp, or -1 */
static int surface_at(uint32_t bp)
{
    return at_bp[bp & 16383] - 1;
}

/* surface k now (w, h) at its base: those it overlaps given up, or 0 when it doesn't fit in memory */
static int surface_fit(int k, int w, int h)
{
    Surface *s = &surfaces[k];
    uint32_t size = surface_bytes(w, h, kept_bits(s->psm)), lo = s->bp * 256, hi = lo + size;
    uint32_t b;
    int j;

    settle(k);
    if (hi > GS_MEM_SIZE) {
        odd[ODD_OUTSIDE]++;
        surface_drop(k);
        return 0;
    }
    s->w = w;
    s->h = h;
    s->size = size;
    for (j = 0; j < SURFACES_MAX; j++) {
        const Surface *o = &surfaces[j];

        if (j != k && o->bw != 0 && o->bp * 256 < hi && o->bp * 256 + o->size > lo) {
            odd[ODD_EVICTED]++;
            surface_drop(j);
        }
    }
    for (b = lo / 256; b * 256 < hi; b++) {
        cover[b] = (int16_t)(k + 1);
    }
    return 1;
}

/* surface k's rows moved to the wider stride w (the same pixels where they were): 0 when it doesn't fit */
static int surface_widen(int k, int w, int h)
{
    Surface *s = &surfaces[k];
    int old = s->w, rows = s->h, bits = kept_bits(s->psm), y, x;
    uint8_t *base = gs_mem + s->bp * 256;

    settle(k);
    if (!surface_fit(k, w, h)) {
        return 0;
    }
    for (y = rows - 1; y > 0; y--) { /* (the last row first: each moves on, past where the next one starts) */
        if (bits == 4) {
            for (x = old - 1; x >= 0; x--) {
                size_t from = (size_t)y * (size_t)old + (size_t)x, to = (size_t)y * (size_t)w + (size_t)x;
                uint8_t v = (uint8_t)((base[from / 2] >> ((from & 1) * 4)) & 15), *b = base + to / 2;

                *b = (uint8_t)((to & 1) ? (*b & 15) | v << 4 : (*b & 0xF0) | v);
            }
        } else {
            size_t px = (size_t)(bits / 8);

            memmove(base + (size_t)y * (size_t)w * px, base + (size_t)y * (size_t)old * px, (size_t)old * px);
        }
    }
    odd[ODD_REFIT]++;
    images[k].bw = 0; /* (its image made again) */
    return 1;
}

/* the surface a transfer of (w, h) at (x, y) in buffer bp (bw, psm) writes, made or fitted to it; -1 for none. A
   surface's stride is its first transfer's width (a buffer's width for one inside it), and only grows: a buffer
   (base, width, format) puts a pixel in one place whatever writes it */
static int surface_for(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int w, int h)
{
    int k = surface_at(bp), stride;
    Surface *s;

    if (k >= 0) {
        s = &surfaces[k];
        if (s->bw == bw && kept_bits(s->psm) == kept_bits(psm)) {
            int rows = y + h > s->h ? y + h : s->h;

            s->psm = psm;
            if (x + w <= s->w) {
                return rows > s->h && !surface_fit(k, s->w, rows) ? -1 : k;
            }
            return surface_widen(k, (int)bw * 64 > x + w ? (int)bw * 64 : x + w, rows) ? k : -1;
        }
        surface_drop(k);
    } else {
        for (k = 0; k < SURFACES_MAX && surfaces[k].bw != 0; k++) {
        }
        if (k == SURFACES_MAX) {
            host_fatal("native: more than %d surfaces", SURFACES_MAX);
        }
    }
    stride = x == 0 && y == 0 ? w : (int)bw * 64 > x + w ? (int)bw * 64 : x + w;
    s = &surfaces[k];
    s->bp = bp;
    s->bw = bw;
    s->psm = psm;
    if (!surface_fit(k, stride, y + h)) {
        return -1;
    }
    at_bp[bp] = (int16_t)(k + 1);
    return k;
}

/* surface k written in (x, y, w, h) */
static void surface_written(int k, int x, int y, int w, int h)
{
    Image *im = &images[k];
    Surface *s = &surfaces[k];

    s->ver = (uint64_t)epoch << 32 | ++send_count;
    if (im->bp != s->bp || im->bw != s->bw || kept_bits(im->psm) != kept_bits(s->psm)) {
        return; /* (its image is another's: made again when drawn) */
    }
    if (im->x1 <= im->x0) {
        im->x0 = x;
        im->y0 = y;
        im->x1 = x + w;
        im->y1 = y + h;
    } else {
        im->x0 = x < im->x0 ? x : im->x0;
        im->y0 = y < im->y0 ? y : im->y0;
        im->x1 = x + w > im->x1 ? x + w : im->x1;
        im->y1 = y + h > im->y1 ? y + h : im->y1;
    }
}

/* a transfer about to write (x, y, w, h) of buffer bp (bw, psm): when the pass being made samples an image in place
   in the memory it writes, the pass ends first, so its draws have the texels they were given. Such an image has
   texels of its own from then on, uploaded as others' are, so that later writes end a pass only where it is sampled
   again before its upload, as a copied image's do (the fighters' cells, written one at a time between draws). A back
   end that draws beside the CPU is asked to wait for the passes before that drew from an image in place there */
static void place_break(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int w, int h)
{
    int k = surface_at(bp), stride = (int)bw * 64 > x + w ? (int)bw * 64 : x + w;
    uint32_t b, end;

    if (place_pass == ~0u || (place_pass != gpu_stat_passes && gpu_api->image_wait == NULL)) {
        return;
    }
    stride = k >= 0 && surfaces[k].w > stride ? surfaces[k].w : stride;
    end = bp + (surface_bytes(stride, y + h, kept_bits(psm)) + 255) / 256;
    for (b = bp; b < end && b < 16384; b++) {
        k = cover[b] - 1;
        if (k >= 0 && images[k].in_place && images[k].pass != gpu_stat_passes && gpu_api->image_wait != NULL) {
            gpu_api->image_wait(images[k].im); /* (an earlier pass's, perhaps still being drawn) */
        } else if (k >= 0 && images[k].in_place && images[k].pass == gpu_stat_passes) {
            gpu_draw_end_pass();
            stat_breaks++;
            gpu_draw_image_gone(images[k].im);
            images[k].im = NULL;
            images[k].in_place = 0;
            images[k].place_off = 1;
            stat_place_off++;
            return;
        }
    }
}

static unsigned *seen_count(uint32_t bp, uint64_t key);
static unsigned seen_now(uint32_t bp, uint64_t key);

/* the texels held for buffer bp (bw, psm, w by h) under key, or NULL */
static Held *held_find(uint32_t bp, uint32_t bw, uint32_t psm, int w, int h, uint64_t key)
{
    int i;

    for (i = 0; i < HELD_MAX; i++) {
        Held *e = &held[i];

        if (e->texels != NULL && e->key == key && e->bp == bp && e->bw == bw && e->psm == psm && e->w == w &&
            e->h == h) {
            return e;
        }
    }
    return NULL;
}

/* surface k's texels in gs_mem, its key's, held for their return: when they've come there before and aren't held
   yet (in the room of those least lately used) */
static void held_keep(int k)
{
    const Surface *f = &surfaces[k];
    Held *e = NULL;
    int i;

    if (held_most == 0 || held_by[k] != 0 || f->key_ver != f->ver || f->size > HELD_BYTES_MOST || seen_now(f->bp, f->key) < 2 ||
        held_find(f->bp, f->bw, f->psm, f->w, f->h, f->key) != NULL) {
        return;
    }
    for (i = 0; i < held_most; i++) {
        Held *c = &held[i];

        if (c->texels == NULL) {
            e = c;
            break;
        }
        if (e == NULL || c->used < e->used) {
            e = c;
        }
    }
    if (e->texels != NULL) {
        for (i = 0; held_surfaces > 0 && i < SURFACES_MAX; i++) {
            if (held_by[i] == e - held + 1) {
                settle(i);
            }
        }
        if (e->size != f->size) {
            free(e->texels);
            e->texels = NULL;
        }
    }
    if (e->texels == NULL) {
        e->texels = malloc(f->size);
        if (e->texels == NULL) {
            return; /* (not held, then) */
        }
    }
    memcpy(e->texels, gs_mem + f->bp * 256, f->size);
    e->bp = f->bp;
    e->bw = f->bw;
    e->psm = f->psm;
    e->size = f->size;
    e->w = f->w;
    e->h = f->h;
    e->key = f->key;
    e->key_at = f->key_at;
    e->used = ++held_clock;
    stat_held++;
}

static void n_trx_start(void)
{
    uint32_t bp = GS_BITS(gs.bitbltbuf, 32, 14), bw = GS_BITS(gs.bitbltbuf, 48, 6), psm = GS_BITS(gs.bitbltbuf, 56, 6);
    int x = (int)GS_BITS(gs.trxpos, 32, 11), y = (int)GS_BITS(gs.trxpos, 48, 11);
    int w = (int)GS_BITS(gs.trxreg, 0, 12), h = (int)GS_BITS(gs.trxreg, 32, 12);

    setup_changes++;
    trx_key = next_key;
    next_key = 0;
    switch (GS_BITS(gs.trxdir, 0, 2)) {
    case 0:
        trx.surface = -1;
        trx.sub = 0;
        if (!gs.trx_active) {
            return;
        }
        if (kept_bits(psm) == 0) {
            odd[ODD_FORMAT]++;
            return;
        }
        if (trx_key != 0 && x == 0 && y == 0 && at_bp[bp] != 0) {
            int k = at_bp[bp] - 1;
            Surface *f = &surfaces[k];
            Held *e;

            if (f->key == trx_key && f->key_ver == f->ver && f->bw == bw && f->psm == psm && f->w == w &&
                f->h == h) {
                /* the texels the surface has, unchanged since: nothing to write, nor to upload after */
                gs.trx_active = 0;
                stat_unchanged++;
                return;
            }
            if (f->bw == bw && f->psm == psm && f->w == w && f->h == h && !images[k].in_place) {
                held_keep(k); /* (the texels it has, for their return) */
                e = held_find(bp, bw, psm, w, h, trx_key);
                if (e != NULL) {
                    /* texels it has had before: its own as they're held, nothing written (its version counted on
                       twice, as a transfer's start and end count it) */
                    place_break(bp, bw, psm, x, y, w, h);
                    held_surfaces += held_by[k] == 0;
                    held_by[k] = (uint8_t)(e - held + 1);
                    e->used = ++held_clock;
                    trx.surface = k;
                    trx.sub = 0;
                    surface_written(k, 0, 0, w, h);
                    f->ver = (uint64_t)epoch << 32 | ++send_count;
                    f->key = trx_key;
                    f->key_ver = f->ver;
                    f->key_at = e->key_at;
                    ++*seen_count(bp, trx_key);
                    stat_keyed++;
                    stat_held_taken++;
                    gs.trx_active = 0;
                    return;
                }
            }
        }
        place_break(bp, bw, psm, x, y, w, h);
        trx.surface = surface_for(bp, bw, psm, x, y, w, h);
        if (trx.surface >= 0) {
            settle(trx.surface);
            surface_written(trx.surface, x, y, w, h);
        }
        break;
    case 2:
        odd[ODD_LOCAL]++;
        break;
    }
}

static unsigned *seen_count(uint32_t bp, uint64_t key)
{
    unsigned k = (unsigned)(key ^ key >> 32 ^ bp * 0x9E3779B1u) % SEEN_MAX;

    if (seen[k].bp != bp || seen[k].key != key) {
        seen[k].bp = bp;
        seen[k].key = key;
        seen[k].n = 0;
    }
    return &seen[k].n;
}

/* the times (bp, key) was written whole lately, as seen_count has them, the table as it was */
static unsigned seen_now(uint32_t bp, uint64_t key)
{
    unsigned k = (unsigned)(key ^ key >> 32 ^ bp * 0x9E3779B1u) % SEEN_MAX;

    return seen[k].bp == bp && seen[k].key == key ? seen[k].n : 0;
}

/* the transfer's cursor on a pixel; at its end, a surface it wrote whole given the transfer's key */
static void trx_next(int w, int h)
{
    if (++gs.trx_x >= w) {
        gs.trx_x = 0;
        if (++gs.trx_y >= h) {
            gs.trx_active = 0;
            if (trx.surface >= 0) {
                Surface *f = &surfaces[trx.surface];

                f->ver = (uint64_t)epoch << 32 | ++send_count;
                if (trx_key != 0 && GS_BITS(gs.trxpos, 32, 11) == 0 && GS_BITS(gs.trxpos, 48, 11) == 0 &&
                    w == f->w && h == f->h) {
                    f->key = trx_key;
                    f->key_ver = f->ver;
                    f->key_at = host_vsyncs;
                    ++*seen_count(f->bp, f->key);
                    stat_keyed++;
                }
            }
        }
    }
}

static void n_trx_data(const uint8_t *p, int n)
{
    uint32_t psm = GS_BITS(gs.bitbltbuf, 56, 6);
    int x0 = (int)GS_BITS(gs.trxpos, 32, 11), y0 = (int)GS_BITS(gs.trxpos, 48, 11);
    int w = (int)GS_BITS(gs.trxreg, 0, 12), h = (int)GS_BITS(gs.trxreg, 32, 12);
    int bits = kept_bits(psm), bytes;
    const Surface *s = trx.surface >= 0 ? &surfaces[trx.surface] : NULL;
    uint8_t *base = s != NULL ? gs_mem + s->bp * 256 : NULL;

    setup_changes++;
    stat_trx_bytes += (unsigned)n;
    if (s == NULL) {
        gs.trx_active = 0; /* (nothing kept: the rest of its data passes over) */
        return;
    }
    prof_in(PROF_GSMEM);
    while (n > 0 && gs.trx_active) {
        size_t at = (size_t)(y0 + gs.trx_y) * (size_t)s->w + (size_t)(x0 + gs.trx_x);

        if (psm == GS_PSMCT24 || psm == GS_PSMZ24) {
            base[at * 4 + (size_t)trx.sub] = *p++;
            n--;
            if (++trx.sub == 3) {
                trx.sub = 0;
                trx_next(w, h);
            }
        } else if (bits == 4) {
            /* two pixels a byte, the first in the low half */
            int i;

            for (i = 0; i < 2 && gs.trx_active; i++) {
                uint8_t v = (uint8_t)((*p >> (i * 4)) & 15);
                uint8_t *b = base + at / 2;

                *b = (uint8_t)((at & 1) ? (*b & 15) | v << 4 : (*b & 0xF0) | v);
                trx_next(w, h);
                at = (size_t)(y0 + gs.trx_y) * (size_t)s->w + (size_t)(x0 + gs.trx_x);
            }
            p++;
            n--;
        } else {
            /* the whole pixels to the row's end at once */
            int px = bits / 8, left = w - gs.trx_x, k = n / px < left ? n / px : left;

            if (k == 0) {
                gs.trx_active = 0; /* (a part of a pixel: not the game's) */
                break;
            }
            bytes = k * px;
            memcpy(base + at * (size_t)px, p, (size_t)bytes);
            p += bytes;
            n -= bytes;
            gs.trx_x += k - 1;
            trx_next(w, h);
        }
    }
    prof_out(PROF_GSMEM);
}

/* the pixel (x, y) of buffer bp (bw, psm), from its surface */
static uint32_t n_pixel(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y)
{
    int k = surface_at(bp);
    const Surface *s;
    const uint8_t *base;
    size_t at;

    (void)bw;
    if (k < 0 || kept_bits(surfaces[k].psm) != kept_bits(psm) || x >= surfaces[k].w || y >= surfaces[k].h) {
        odd[ODD_PIXEL]++;
        return 0;
    }
    settle(k);
    s = &surfaces[k];
    base = gs_mem + s->bp * 256;
    at = (size_t)y * (size_t)s->w + (size_t)x;
    switch (kept_bits(psm)) {
    case 32: {
        uint32_t v;

        memcpy(&v, base + at * 4, 4);
        return psm == GS_PSMCT24 || psm == GS_PSMZ24 ? v & 0xFFFFFF : v;
    }
    case 16: {
        uint16_t v;

        memcpy(&v, base + at * 2, 2);
        return v;
    }
    case 8:
        return base[at];
    default:
        return (base[at / 2] >> ((at & 1) * 4)) & 15;
    }
}

/* the surface at bp's pixels, as pixel reads them */
static const uint8_t *n_pixels(uint32_t bp, uint32_t psm, int *w, int *h)
{
    int k = surface_at(bp);

    if (k < 0 || kept_bits(surfaces[k].psm) != kept_bits(psm) || kept_bits(psm) < 16) {
        return NULL;
    }
    settle(k);
    *w = surfaces[k].w;
    *h = surfaces[k].h;
    return gs_mem + surfaces[k].bp * 256;
}
#endif

/* ---- textures ---- */

/* a 16-bit colour as RGBA, its alpha from TEXA (gs_draw.c's expand16) */
static uint32_t expand16(const GSSetup *s, uint32_t c)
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

#ifndef CFJ_NO_GS
/* the n colours of primitive s's CLUT (gs_draw.c's palette), from the CLUT buffer */
static void clut_colours(const GSSetup *s, int n, uint32_t *pal)
{
    uint32_t off = n == 256 ? 0 : (s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24) ? (s->csa & 15) * 16 : s->csa * 16;
    int i;

    for (i = 0; i < n; i++) {
        uint32_t x = off + (uint32_t)i;

        if (s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24) {
            pal[i] = gs.clut[x & 255] | (uint32_t)gs.clut[(x & 255) + 256] << 16;
        } else {
            pal[i] = expand16(s, gs.clut[x & 511]);
        }
    }
}
#endif

static void host_colours(const GSSetup *s, int pal_id, int n, uint32_t *pal);

/* the palette row of primitive s's CLUT colours: one the passes have, or added. pal_id: the host's palette (by its
   handle) whose colours they are, else 0 (the CLUT buffer's) */
static int palette_row(const GSSetup *s, int pal_id)
{
    int t4 = s->tpsm == GS_PSMT4, n = t4 ? 16 : 256, i;
    uint32_t off = !t4 ? 0 : (s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24) ? (s->csa & 15) * 16 : s->csa * 16;
    uint32_t key[6], pal[256], h;
    int slot;

    key[0] = pal_id != 0 ? (uint32_t)host_recs[pal_id - 1].ver : gs.clut_gen;
    key[1] = s->cpsm;
    key[2] = off;
    key[3] = (uint32_t)n;
    key[4] = s->cpsm == GS_PSMCT32 || s->cpsm == GS_PSMCT24 ? 0 : (uint32_t)(s->ta0 | s->ta1 << 8 | s->aem << 16);
    key[5] = pal_id != 0 ? (uint32_t)(host_recs[pal_id - 1].ver >> 32) | 0x80000000u : 0;
    if (row_last >= 0 && memcmp(key, row_key, sizeof key) == 0) {
        return row_last;
    }
    h = 2166136261u;
    for (i = 0; i < 6; i++) {
        h = (h ^ key[i]) * 16777619u;
    }
    slot = (int)(h % ROW_KEYS);
    if (row_keys[slot].made == rows_made && memcmp(row_keys[slot].key, key, sizeof key) == 0) {
        memcpy(row_key, key, sizeof key);
        stat_rows_keyed++;
        return row_last = row_keys[slot].row;
    }
    stat_rows_new++;
    memset(pal + n, 0, (size_t)(256 - n) * sizeof pal[0]);
    if (pal_id != 0) {
        host_colours(s, pal_id, n, pal);
#ifndef CFJ_NO_GS
        if (host_check) {
            uint32_t clut[256];

            clut_colours(s, n, clut);
            stat_host_pal_bad += memcmp(clut, pal, (size_t)n * sizeof pal[0]) != 0;
        }
    } else {
        clut_colours(s, n, pal);
#endif
    }
    h = 2166136261u ^ (uint32_t)n; /* (its colours hashed, a word at a time, as the row is made) */
    for (i = 0; i < n; i++) {
        h = (h ^ pal[i]) * 16777619u;
    }
    memcpy(row_key, key, sizeof key);
    for (i = 0; i < rows_n && !(row_hash[i] == h && memcmp(rows[i], pal, sizeof pal) == 0); i++) {
    }
    if (i == rows_n) {
        if (rows_n == ROWS_MAX) {
            gpu_draw_end_pass();
            rows_n = rows_sent = 0;
            rows_made++;
        }
        i = rows_n++;
        memcpy(rows[i], pal, sizeof pal);
        row_hash[i] = h;
    }
    memcpy(row_keys[slot].key, key, sizeof key);
    row_keys[slot].made = rows_made;
    row_keys[slot].row = i;
    return row_last = i;
}

/* a page's pixels each way for a format of bits a pixel */
static void page_size(int bits, int *w, int *h)
{
    *w = bits >= 16 ? 64 : 128;
    *h = bits == 32 ? 32 : bits == 4 ? 128 : 64;
}

static uint8_t *scratch_room(size_t n)
{
    if (n > scratch_size) {
        free(scratch);
        scratch = malloc(n);
        if (scratch == NULL) {
            host_fatal("native: no room for %u bytes of upload", (unsigned)n);
        }
        scratch_size = n;
    }
    return scratch;
}

#ifndef CFJ_NO_GS
/* ---- what the GS has past a surface's pixels: the bytes the other surfaces put there ---- */

/* each kept format's page: its pixels by the 4-bit units of the page they lie in, x | y << 8 | the unit's place in
   the pixel << 16 | 1 << 24 (made when first wanted) */
static const uint32_t map_psm[5] = { GS_PSMCT32, GS_PSMCT16, GS_PSMCT16S, GS_PSMT8, GS_PSMT4 };
static uint32_t *page_map[5];

/* psm's map, or -1 for a format with none (Z buffers') */
static int map_kind(uint32_t psm)
{
    switch (psm) {
    case GS_PSMCT32:
    case GS_PSMCT24:
        return 0;
    case GS_PSMCT16:
        return 1;
    case GS_PSMCT16S:
        return 2;
    case GS_PSMT8:
        return 3;
    case GS_PSMT4:
        return 4;
    default:
        return -1;
    }
}

static const uint32_t *map_of(int kind)
{
    int bits = kept_bits(map_psm[kind]), w, h, x, y, i;

    if (page_map[kind] == NULL) {
        page_map[kind] = calloc(16384, sizeof *page_map[kind]);
        if (page_map[kind] == NULL) {
            host_fatal("native: no room for a page's map");
        }
        page_size(bits, &w, &h);
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                /* (a buffer one page wide) */
                uint32_t at = gs_pixel_nibble(0, bits >= 16 ? 1 : 2, map_psm[kind], x, y);

                for (i = 0; i < bits / 4; i++) {
                    page_map[kind][(at + (uint32_t)i) & 16383] =
                        (uint32_t)x | (uint32_t)y << 8 | (uint32_t)i << 16 | 1u << 24;
                }
            }
        }
    }
    return page_map[kind];
}

/* the 4-bit unit at n of the memory, from the surface it lies in (a texture's pixels past its own are what the GS
   has there: the next row of pages', another texture's, a palette's), or 0 */
static int memory_nibble(uint32_t n)
{
    int k = cover[n / 512 & 16383] - 1, bits, kind, pw, ph, across, x, y;
    const Surface *f;
    const uint8_t *base;
    uint32_t rel, page, e, v;
    size_t at;

    if (k < 0) {
        return 0;
    }
    settle(k);
    f = &surfaces[k];
    bits = kept_bits(f->psm);
    kind = map_kind(f->psm);
    if (kind < 0) {
        return 0;
    }
    page_size(bits, &pw, &ph);
    across = bits >= 16 ? (int)f->bw : (int)f->bw >> 1;
    across = across < 1 ? 1 : across;
    rel = n - f->bp * 512;
    page = rel / 16384;
    e = map_of(kind)[rel % 16384];
    x = (int)(page % (uint32_t)across) * pw + (int)(e & 255);
    y = (int)(page / (uint32_t)across) * ph + (int)(e >> 8 & 255);
    if (!(e >> 24 & 1) || x >= f->w || y >= f->h) {
        return 0;
    }
    base = gs_mem + f->bp * 256;
    at = (size_t)y * (size_t)f->w + (size_t)x;
    switch (bits) {
    case 32:
        memcpy(&v, base + at * 4, 4);
        break;
    case 16: {
        uint16_t h16;

        memcpy(&h16, base + at * 2, 2);
        v = h16;
        break;
    }
    case 8:
        v = base[at];
        break;
    default:
        v = (base[at / 2] >> ((at & 1) * 4)) & 15;
        break;
    }
    return (int)((v >> ((e >> 16 & 7) * 4)) & 15);
}

/* texel (x, y) of buffer bp (bw, psm) as the GS has it in its memory */
static uint32_t memory_texel(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y)
{
    uint32_t n = gs_pixel_nibble(bp, bw, psm, x, y), v = 0;
    int units = psm == GS_PSMCT24 ? 6 : kept_bits(psm) / 4, i;

    for (i = 0; i < units; i++) {
        v |= (uint32_t)memory_nibble((n + (uint32_t)i) & (GS_MEM_SIZE * 2 - 1)) << (i * 4);
    }
    return v;
}
#endif

/* n texels of a surface from pixel at on (base its memory), as primitive t reads them, to o */
static void texels(uint8_t *o, const uint8_t *base, size_t at, int n, const GSSetup *t)
{
    int x;

    switch (t->tpsm) {
    case GS_PSMT8:
        memcpy(o, base + at, (size_t)n);
        break;
    case GS_PSMT4:
        for (x = 0; x < n; x++, at++) {
            o[x] = (uint8_t)((base[at / 2] >> ((at & 1) * 4)) & 15);
        }
        break;
    case GS_PSMCT32:
        memcpy(o, base + at * 4, (size_t)n * 4);
        break;
    case GS_PSMCT24:
        for (x = 0; x < n; x++, at++) {
            uint32_t c;

            memcpy(&c, base + at * 4, 4);
            c &= 0xFFFFFF;
            c |= (t->aem && c == 0) ? 0 : (uint32_t)t->ta0 << 24;
            memcpy(o + (size_t)x * 4, &c, 4);
        }
        break;
    default: /* CT16, CT16S */
        for (x = 0; x < n; x++, at++) {
            uint16_t c;
            uint32_t e;

            memcpy(&c, base + at * 2, 2);
            e = expand16(t, c);
            memcpy(o + (size_t)x * 4, &e, 4);
        }
        break;
    }
}

#ifndef CFJ_NO_GS
/* rows y0 to y1 - 1, columns x0 to x1 - 1, of image im taken from surface f, as primitive t reads them. Where the
   surface is its buffer's width, a column past it is the buffer's row a row of pages down, as the GS addresses it;
   a texel past the surface's rows is the GS's memory there */
static void image_up(Image *im, const Surface *f, const GSSetup *t, int x0, int y0, int x1, int y1)
{
    const uint8_t *base = gs_mem + f->bp * 256;
    int bpp = t->tpsm == GS_PSMT8 || t->tpsm == GS_PSMT4 ? 1 : 4, bw64 = (int)f->bw * 64, wraps = f->w == bw64;
    int w, pw, ph, x, y;
    uint8_t *out;

    x1 = x1 > im->w ? im->w : x1;
    y1 = y1 > im->h ? im->h : y1;
    if (x1 <= x0 || y1 <= y0) {
        return;
    }
    page_size(kept_bits(f->psm), &pw, &ph);
    w = x1 - x0;
    out = scratch_room((size_t)w * (size_t)(y1 - y0) * (size_t)bpp);
    for (y = y0; y < y1; y++) {
        uint8_t *o = out + (size_t)(y - y0) * (size_t)w * (size_t)bpp;

        for (x = x0; x < x1;) {
            int sx = wraps ? x % bw64 : x, sy = wraps ? y + x / bw64 * ph : y, n, i;

            n = (wraps || x < f->w ? f->w - sx : x1 - x);
            n = n < x1 - x ? n : x1 - x;
            if (sy < f->h && sx < f->w) {
                texels(o + (size_t)(x - x0) * (size_t)bpp, base, (size_t)sy * (size_t)f->w + (size_t)sx, n, t);
            } else {
                for (i = 0; i < n; i++) {
                    uint32_t v = memory_texel(t->tbp, t->tbw, t->tpsm, x + i, y);

                    texels(o + (size_t)(x + i - x0) * (size_t)bpp, (const uint8_t *)&v, 0, 1, t);
                }
                stat_past += (unsigned)n;
            }
            x += n;
        }
    }
    prof_in(PROF_IMAGES);
    gpu_api->image_upload(im->im, x0, y0, w, y1 - y0, out, w * bpp);
    prof_out(PROF_IMAGES);
    stat_up_bytes += (unsigned)(w * (y1 - y0) * bpp);
    stat_ups++;
}

/* Image im of surface f, which was written whole since it was made: its kept image of f's texels (psm, at least w by
   h, texa) taken back, the texels it has kept in turn when they've been written there before. Its image is NULL
   after when neither was. */
static void kept_swap(Image *im, const Surface *f, uint32_t psm, int w, int h, uint32_t texa)
{
    Kept *e = NULL, *slot = NULL, old;
    int i, keep = im->im != NULL && im->key_ok;

    for (i = 0; i < KEPT_MAX; i++) {
        Kept *c = &kept[i];

        if (c->im != NULL && c->key == f->key && c->bp == f->bp && c->bw == f->bw && c->psm == psm &&
            c->texa == texa && c->w >= w && c->h >= h) {
            e = c;
            break;
        }
    }
    keep = keep && *seen_count(im->bp, im->key) >= 2;
    if (e == NULL && !keep) {
        return; /* (made again in place) */
    }
    if (keep) {
        old.im = im->im;
        old.bp = im->bp;
        old.bw = im->bw;
        old.psm = im->psm;
        old.w = im->w;
        old.h = im->h;
        old.texa = im->texa;
        old.key = im->key;
        old.key_at = im->key_at;
        old.pass = im->pass;
    }
    if (e != NULL) {
        if (!keep && im->im != NULL) {
            gpu_draw_image_gone(im->im); /* (texels not kept: given up) */
        }
        im->im = e->im;
        im->bp = e->bp;
        im->bw = e->bw;
        im->psm = e->psm;
        im->w = e->w;
        im->h = e->h;
        im->texa = e->texa;
        im->key = e->key;
        im->key_at = e->key_at;
        im->key_ok = 1;
        im->in_place = 0;
        im->ver = f->ver;
        im->whole = 0;
        im->x0 = im->y0 = im->x1 = im->y1 = 0;
        im->pass = e->pass;
        e->im = NULL;
        slot = e;
        stat_kept_taken++;
    } else {
        im->im = NULL; /* (made below) */
    }
    if (keep) {
        if (slot == NULL) {
            slot = &kept[0];
            for (i = 0; i < KEPT_MAX && slot->im != NULL; i++) {
                if (kept[i].im == NULL || kept[i].used < slot->used) {
                    slot = &kept[i];
                }
            }
            if (slot->im != NULL) {
                gpu_draw_image_gone(slot->im);
                stat_kept_dropped++;
            }
        }
        *slot = old;
        slot->used = ++kept_clock;
        stat_kept++;
    } else if (im->im == NULL) {
        im->key_ok = 0;
    }
}

/* image im drawn by the back end from surface f where it is, if it can be: CT32, T8 or T4, its columns within the
   surface's, the surface's rows whole 16-byte blocks */
static int in_place(const Image *im, const Surface *f, const GSSetup *s)
{
    int bits = s->tpsm == GS_PSMCT32 ? 32 : s->tpsm == GS_PSMT8 ? 8 : s->tpsm == GS_PSMT4 ? 4 : 0;

    if (gpu_api->image_in_place == NULL || im->place_off || bits == 0 || im->w > f->w || f->w * bits % 128 != 0 ||
        !gpu_api->image_in_place(im->im, gs_mem + f->bp * 256, f->w * bits / 8, bits)) {
        return 0;
    }
    stat_in_place++;
    stat_place_rows += im->h > f->h; /* (its rows past the surface's are the memory after it) */
    return 1;
}
#endif

/* ---- the host's textures, by the game's handles ---- */

static int host_bits(uint32_t psm)
{
    return psm == GS_PSMT4 ? 4 : psm == GS_PSMT8 ? 8 : psm == GS_PSMCT16 || psm == GS_PSMCT16S ? 16 : 32;
}

static size_t host_row(const HostRec *r)
{
    return ((size_t)r->w * (size_t)host_bits(r->psm) + 7) / 8;
}

/* the VRAM blocks w by h texels of psm take */
static uint32_t host_blocks(int w, int h, uint32_t psm)
{
    return (uint32_t)((((size_t)w * (size_t)h * (size_t)host_bits(psm) + 7) / 8 + 255) / 256);
}

/* the arena's first gap of n bytes (16-byte aligned) no copy is in, or HOST_ARENA */
static uint32_t host_gap(uint32_t n)
{
    uint32_t at = 0;
    int k, moved = 1;

    while (moved) { /* (past each copy it would meet, until it meets none: the copies are few) */
        moved = 0;
        for (k = 0; k < HOST_IDS; k++) {
            const HostRec *o = &host_recs[k];

            if (o->size != 0 && o->at < at + n && at < o->at + o->size) {
                at = (o->at + o->size + 15) & ~15u;
                moved = 1;
            }
        }
        if (at + n > HOST_ARENA) {
            return HOST_ARENA;
        }
    }
    return at;
}

/* rec r's copy made the size its texels take (what it had gone if it wasn't): 0 when there's no room, even with
   the copies of those whose VRAM another's send wrote given up */
static int host_room(HostRec *r)
{
    uint32_t n = (uint32_t)(host_row(r) * (size_t)r->h), at;
    int k;

    if (r->size == n && n != 0) {
        return 1;
    }
    r->size = 0;
    r->has = r->stale = 0;
    at = host_gap(n);
    for (k = 0; k < HOST_IDS && at == HOST_ARENA; k++) {
        if (host_recs[k].size != 0 && host_recs[k].clobbered) {
            host_recs[k].size = 0;
            host_recs[k].has = host_recs[k].stale = 0;
            stat_host_freed++;
            at = host_gap(n);
        }
    }
    if (at == HOST_ARENA) {
        stat_host_full++;
        return 0;
    }
    r->at = at;
    r->size = n;
    return 1;
}

/* rw by rh texels at (x, y) of rec r's copy from src, rows packed (those past r's texels left out) */
static void host_put(const HostRec *r, int x, int y, int rw, int rh, const uint8_t *src)
{
    int bits = host_bits(r->psm), cw = x + rw > r->w ? r->w - x : rw, j, i;
    size_t row = host_row(r), srow = ((size_t)rw * (size_t)bits + 7) / 8;

    for (j = 0; j < rh && y + j < r->h && cw > 0; j++) {
        const uint8_t *sr = src + (size_t)j * srow;
        uint8_t *dr = host_arena + r->at + (size_t)(y + j) * row;

        if (bits != 4) {
            memcpy(dr + (size_t)x * (size_t)bits / 8, sr, (size_t)cw * (size_t)bits / 8);
            continue;
        }
        for (i = 0; i < cw; i++) {
            int v = sr[i / 2] >> ((i & 1) * 4) & 15, at = x + i;

            dr[at / 2] = (uint8_t)((dr[at / 2] & (at & 1 ? 0x0F : 0xF0)) | v << ((at & 1) * 4));
        }
    }
}

/* texels x0 to x1 - 1 of rows y0 to y1 - 1 changed: copy t's image has them to take */
static void host_changed(HostTex *t, int x0, int y0, int x1, int y1)
{
    int b;

    if (y1 > HOST_BANDS * 16) {
        t->whole = 1;
        return;
    }
    if (t->b1 <= t->b0) {
        t->b0 = y0 / 16;
        t->b1 = t->b0;
    }
    for (b = y0 / 16; b * 16 < y1; b++) {
        if (t->band[b].x1 == 0) {
            t->band[b].x0 = (uint16_t)x0;
            t->band[b].x1 = (uint16_t)x1;
        } else {
            t->band[b].x0 = (uint16_t)(x0 < t->band[b].x0 ? x0 : t->band[b].x0);
            t->band[b].x1 = (uint16_t)(x1 > t->band[b].x1 ? x1 : t->band[b].x1);
        }
        t->b0 = b < t->b0 ? b : t->b0;
        t->b1 = b + 1 > t->b1 ? b + 1 : t->b1;
    }
}

static void host_clean(HostTex *t)
{
    int b;

    for (b = t->b0; b < t->b1; b++) {
        t->band[b].x1 = 0;
    }
    t->b0 = t->b1 = 0;
    t->whole = 0;
}

/* rec r's texels whole at src, its copy having others (or the same): those that differ copied, in each row of 16 from
   the first cell of 16 that does to the last. Whether any did. since: src's rows not touched from then on (state.h) are
   the copy's (0: not known) */
static int host_differ(const HostRec *r, HostTex *t, const uint8_t *src, uint32_t since)
{
    size_t row = host_row(r), cell = 2 * (size_t)host_bits(r->psm), lo, hi, k;
    int y, j, any = 0;

    for (y = 0; y < r->h; y += 16) {
        int end = y + 16 < r->h ? y + 16 : r->h;

        if (since != 0 && state_untouched(src + (size_t)y * row, (size_t)(end - y) * row, since)) {
            continue;
        }
        lo = row;
        hi = 0;
        for (j = y; j < end; j++) {
            const uint8_t *a = host_arena + r->at + (size_t)j * row, *b = src + (size_t)j * row;

            if ((lo == 0 && hi >= row) || memcmp(a, b, row) == 0) {
                continue;
            }
            for (k = 0; k < lo && memcmp(a + k, b + k, k + cell < row ? cell : row - k) == 0; k += cell) {
            }
            lo = k < lo ? k : lo;
            for (k = (row - 1) / cell * cell; k + 1 > hi && memcmp(a + k, b + k, k + cell < row ? cell : row - k) == 0;
                 k -= cell) {
            }
            hi = k + cell > hi ? k + cell : hi;
        }
        if (hi == 0) {
            continue;
        }
        hi = hi < row ? hi : row;
        for (j = y; j < end; j++) {
            memcpy(host_arena + r->at + (size_t)j * row + lo, src + (size_t)j * row + lo, hi - lo);
        }
        host_changed(t, (int)(lo * 8 / (size_t)host_bits(r->psm)), y,
                     hi == row ? r->w : (int)(hi * 8 / (size_t)host_bits(r->psm)), end);
        any = 1;
    }
    return any;
}

/* whether rw by rh texels at (x, y) from src (as host_put takes them) are those rec r's copy has already */
static int host_has(const HostRec *r, int x, int y, int rw, int rh, const uint8_t *src)
{
    int bits = host_bits(r->psm), cw = x + rw > r->w ? r->w - x : rw, j;
    size_t row = host_row(r), srow = ((size_t)rw * (size_t)bits + 7) / 8;

    if (!r->has || (bits == 4 && ((x | cw) & 1) != 0)) {
        return 0;
    }
    for (j = 0; j < rh && y + j < r->h && cw > 0; j++) {
        if (memcmp(host_arena + r->at + (size_t)(y + j) * row + (size_t)x * (size_t)bits / 8, src + (size_t)j * srow,
                   (size_t)cw * (size_t)bits / 8) != 0) {
            return 0;
        }
    }
    return 1;
}

/* rec r's copy is now the same as the system copy at src (NULL: not known to be any's) */
static void host_same(HostRec *r, const uint8_t *src)
{
    r->from = src;
    r->since = src != NULL ? state_moment() : 0;
}

/* a GS_CMD_TEX's: a texture's or palette's texels sent */
static void n_tex(const uint32_t *w, const uint8_t *data)
{
    uint32_t id = w[0], psm = w[5] & 0xFF, tbp = w[5] >> 8, blocks, b, cut = w[1] & GS_TEX_CUT, on = w[1] & GS_TEX_ON;
    int lv = (int)(w[1] & ~(GS_TEX_CUT | GS_TEX_ON | GS_TEX_FRAME)), x = (int)(w[2] & 0xFFFF), y = (int)(w[2] >> 16), rw = (int)(w[3] & 0xFFFF);
    int rh = (int)(w[3] >> 16), tw = (int)(w[4] & 0xFFFF), th = (int)(w[4] >> 16);
    uint64_t key = w[6] | (uint64_t)w[7] << 32;
    const uint8_t *src = data != NULL ? data : (const uint8_t *)(uintptr_t)(w[8] | (uint64_t)w[9] << 32);
    HostRec *r;
    HostTex *t;

    if (id == 0 || id > HOST_IDS) {
        return;
    }
    if (lv != 0) {
        stat_host_levels++; /* (a mipmap's: drawn with level 0's texels, as the native side draws them) */
        return;
    }
    stat_host_sends++;
    setup_gen = gs_setup_gen - 1;
    setup_changes++;
    r = &host_recs[id - 1];
    t = &host_texs[id - 1];
    blocks = host_blocks(tw, th, psm);
    if (r->covers != blocks || r->cover_bp != tbp) { /* (else the same blocks again, all still its own) */
        for (b = tbp; b < tbp + blocks && b < 16384; b++) {
            if (host_cover[b] != 0 && host_cover[b] != (int16_t)id) {
                HostRec *o = &host_recs[host_cover[b] - 1];

                /* (its own, if it's still there: not one it was sent to before) */
                o->clobbered |= b >= o->tbp && b < o->tbp + host_blocks(o->w, o->h, o->psm);
                o->covers = 0;
            }
            host_cover[b] = (int16_t)id;
        }
        r->cover_bp = tbp;
        r->covers = blocks;
    }
    if (r->psm != psm || r->w != tw || r->h != th) {
        r->psm = psm;
        r->w = tw;
        r->h = th;
        r->ver = 0;
        r->has = r->stale = 0;
        r->rows = 0;
        t->whole = 1;
    }
    if (!on) {
        r->sent = 0;
        r->same = key != 0 && key == r->key && r->has;
    }
    r->tbp = tbp;
    r->clobbered = 0;
    if ((w[1] & GS_TEX_FRAME) != 0) {
        r->frame = (const uint32_t *)src;
        r->key = key;
        r->ver = (uint64_t)epoch << 32 | ++send_count;
        r->size = 0; /* (its copy's room given up) */
        r->has = 1;
        t->whole = 1;
        return;
    }
    if (r->frame != NULL) {
        r->frame = NULL;
        r->has = r->stale = 0;
        r->same = 0;
    }
    if (r->same) {
        stat_host_same++; /* (the same texels again) */
        return;
    }
    r->key = key;
    if (src != NULL && (r->has || r->stale) && x == 0 && y == 0 && rw == tw && rh == th) {
        /* (whole, as after a load: what differs of it) */
        int differ;

        prof_in(PROF_TEXCOPY);
        differ = host_differ(r, t, src, data == NULL && r->from == src ? r->since : 0);
        host_same(r, data == NULL ? src : NULL);
        prof_out(PROF_TEXCOPY);
        r->has = 1;
        r->stale = 0;
        r->rows = 0;
        if (!differ) {
            stat_host_same++;
        } else if (!r->sent) {
            r->ver = (uint64_t)epoch << 32 | ++send_count;
            r->sent = 1;
        }
        return;
    }
    if (src != NULL && host_has(r, x, y, rw, rh, src)) {
        stat_host_same++; /* (texels the copy has, by another key: the version stays, and what's made from it) */
        return;
    }
    if (!r->sent) {
        r->ver = (uint64_t)epoch << 32 | ++send_count;
        r->sent = 1;
    }
    if (src != NULL && cut && !r->has && x == 0 && rw == tw && (on ? r->rows > 0 && y == r->rows : y == 0) &&
        host_room(r)) {
        /* (a first send whole, in pieces: the copy has its texels once the last row is in) */
        r->stale = 0;
        host_put(r, x, y, rw, rh, src);
        r->rows = y + rh;
        if (r->rows >= th) {
            r->has = 1;
            r->rows = 0;
            r->from = NULL;
            t->whole = 1;
        }
        return;
    }
    r->rows = 0;
    if (src == NULL || (!(x == 0 && y == 0 && rw == tw && rh == th) && !r->has) || !host_room(r)) {
        /* (texels not taken, a part of texels the copy hasn't the rest of, or no room: none to draw from until
           they're sent whole) */
        r->has = r->stale = 0;
        stat_host_lost += src != NULL;
        return;
    }
    prof_in(PROF_TEXCOPY);
    host_put(r, x, y, rw, rh, src);
    prof_out(PROF_TEXCOPY);
    r->has = 1;
    if (x == 0 && y == 0 && rw == tw && rh == th) {
        host_same(r, data == NULL ? src : NULL);
        t->whole = 1;
    } else {
        host_changed(t, x, y, x + rw < tw ? x + rw : tw, y + rh < th ? y + rh : th);
    }
}

/* a GS_CMD_BIND's */
static void n_bind(uint32_t tex, uint32_t pal)
{
    if (tex != host_bound[0] || pal != host_bound[1]) {
        host_bound[0] = tex;
        host_bound[1] = pal;
        setup_gen = gs_setup_gen - 1;
        setup_changes++;
    }
}

/* the n colours of palette pal_id's copy as primitive s's CLUT has them, loaded (CSM1) from it */
static void host_colours(const GSSetup *s, int pal_id, int n, uint32_t *pal)
{
    const HostRec *r = &host_recs[pal_id - 1];
    int i;

    for (i = 0; i < n; i++) {
        int x = n == 256 ? (i & 7) | (i & 0x10) >> 1 : i & 7, y = n == 256 ? (i >> 5) << 1 | (i >> 3 & 1) : i >> 3;
        size_t at = (size_t)y * (size_t)r->w + (size_t)x;
        uint32_t c = 0;

        if (x < r->w && y < r->h) {
            if (r->psm == GS_PSMCT32 || r->psm == GS_PSMCT24) {
                memcpy(&c, host_arena + r->at + at * 4, 4);
            } else {
                uint16_t c16;

                memcpy(&c16, host_arena + r->at + at * 2, 2);
                c = expand16(s, c16);
            }
        }
        pal[i] = c;
    }
}

/* rows y0 to y1 - 1, columns x0 to x1 - 1, of copy t's image (of rec r), as primitive s reads them: texels past
   r's are 0 */
static void host_up(const HostRec *r, HostTex *t, const GSSetup *s, int x0, int y0, int x1, int y1)
{
    int bpp = s->tpsm == GS_PSMT8 || s->tpsm == GS_PSMT4 ? 1 : 4, w, x, y, n, pw, ph;
    uint8_t *out;

    x1 = x1 > t->iw ? t->iw : x1;
    y1 = y1 > t->ih ? t->ih : y1;
    if (x1 <= x0 || y1 <= y0) {
        return;
    }
    if (r->frame != NULL) {
        w = r->w + NATIVE_FRAME_PAD;
        y1 = r->h + NATIVE_FRAME_PAD;
        prof_in(PROF_IMAGES);
        gpu_api->image_upload(t->im, 0, 0, w, y1, r->frame, w * 4);
        prof_out(PROF_IMAGES);
        stat_up_bytes += (unsigned)(w * y1 * 4);
        stat_ups++;
        return;
    }
    w = x1 - x0;
    out = scratch_room((size_t)w * (size_t)(y1 - y0) * (size_t)bpp);
    memset(out, 0, (size_t)w * (size_t)(y1 - y0) * (size_t)bpp);
    page_size(kept_bits(r->psm), &pw, &ph);
    for (y = y0; y < y1; y++) {
        uint8_t *o = out + (size_t)(y - y0) * (size_t)w * (size_t)bpp;

        /* (columns past its texels, when they're its buffer's width, are its rows a row of pages down, as the GS
           addresses them) */
        for (x = x0; x < x1; x += n) {
            int sx = x % r->w, sy = y + x / r->w * ph;

            n = r->w - sx < x1 - x ? r->w - sx : x1 - x;
            if (sy < r->h && (x < r->w || r->w == (int)s->tbw * 64)) {
                texels(o + (size_t)(x - x0) * (size_t)bpp, host_arena + r->at, (size_t)sy * (size_t)r->w + (size_t)sx,
                       n, s);
            }
        }
    }
    prof_in(PROF_IMAGES);
    gpu_api->image_upload(t->im, x0, y0, w, y1 - y0, out, w * bpp);
    prof_out(PROF_IMAGES);
    stat_up_bytes += (unsigned)(w * (y1 - y0) * bpp);
    stat_ups++;
}

/* whether the pass being made samples texels of copy t's image that have changed */
static int host_sampled(const HostTex *t)
{
    int b;

    for (b = t->b0; b < t->b1; b++) {
        if (t->band[b].x1 != 0 && gpu_draw_samples(t->im, t->band[b].x0, b * 16, t->band[b].x1, b * 16 + 16)) {
            return 1;
        }
    }
    return 0;
}

/* primitive s's texture as the host has it, by the texture (and palette) the last TEX0 named, w by h at least: NULL
   when that's not to be had (the surface's then) */
static GpuImage *host_texture(GSSetup *s, int w, int h, uint32_t texa, int indices)
{
    uint32_t id = host_bound[0], pid = host_bound[1];
    const HostRec *r, *pr;
    HostTex *t;
    int why = -1;

    if (id == 0 || id > HOST_IDS) {
        stat_host_why[HOST_NO_BIND]++;
        return NULL;
    }
    r = &host_recs[id - 1];
    t = &host_texs[id - 1];
    if (r->ver == 0) {
        why = HOST_NOT_SENT;
    } else if (r->clobbered) {
        why = HOST_CLOBBERED;
    } else if (r->tbp != s->tbp || r->psm != s->tpsm || (uint32_t)(r->w / 64) != s->tbw) {
        why = HOST_OTHER_PLACE;
    } else if (!r->has) {
        why = HOST_NO_COPY;
    } else if (indices) {
        pr = pid != 0 && pid <= HOST_IDS ? &host_recs[pid - 1] : NULL;
        if (pr == NULL || pr->ver == 0 || pr->clobbered || pr->tbp != gs.cbp[0] || pr->psm != s->cpsm ||
            !pr->has || s->csa != 0) {
            why = HOST_PALETTE;
        }
    }
    if (why >= 0) {
        stat_host_why[why]++;
        return NULL;
    }
    if (t->im == NULL || t->psm != s->tpsm || t->iw < w || t->ih < h) {
        if (t->im != NULL) {
            gpu_draw_image_gone(t->im);
            if (t->psm == s->tpsm) {
                w = w > t->iw ? w : t->iw;
                h = h > t->ih ? h : t->ih;
            }
        }
        prof_in(PROF_IMAGES);
        t->im = gpu_api->image_new(w, h, indices ? GPU_R8 : GPU_RGBA8);
        prof_out(PROF_IMAGES);
        if (t->im == NULL) {
            host_fatal("native: no room for a %d by %d texture", w, h);
        }
        t->iw = w;
        t->ih = h;
        t->psm = s->tpsm;
        t->whole = 1;
        t->pass = ~0u;
    }
    if (t->texa != texa) {
        t->texa = texa;
        t->whole = 1;
    }
    if (t->whole || t->im_ver != r->ver) {
        /* (the draws before in the pass being made may sample what it had where it changed: the pass ends first) */
        if (t->pass == gpu_stat_passes &&
            (t->whole || t->iw > r->w || host_sampled(t))) {
            gpu_draw_end_pass();
            stat_breaks += t->pass != gpu_stat_passes;
        }
        if (t->whole || t->iw > r->w) { /* (a part changed reaches the columns past it too) */
            host_up(r, t, s, 0, 0, t->iw, t->ih);
        } else {
            int b, to;

            for (b = t->b0; b < t->b1; b = to) { /* (the rows of 16 changed alike at once) */
                for (to = b + 1; to < t->b1 && t->band[to].x0 == t->band[b].x0 && t->band[to].x1 == t->band[b].x1;
                     to++) {
                }
                host_up(r, t, s, t->band[b].x0, b * 16, t->band[b].x1, to * 16);
            }
        }
        t->im_ver = r->ver;
        host_clean(t);
    }
    t->pass = gpu_stat_passes;
    s->tex_w = t->iw;
    if (indices) {
        s->tex8 = host_arena + r->at;
        s->palette = palette_row(s, (int)pid);
        if (rows_sent != rows_n) {
            gpu_api->palettes((const uint32_t (*)[256])rows, rows_n);
            rows_sent = rows_n;
        }
    } else {
        s->tex32 = r->frame != NULL ? r->frame : (const uint32_t *)(host_arena + r->at);
    }
    stat_host_draws++;
    return t->im;
}

/* primitive s's texture: its surface's image, up to date; NULL when there's none */
static GpuImage *texture(GSSetup *s)
{
    int n = 1 << s->tw, m = 1 << s->th, w, h, indices;
    uint32_t texa = 0;
#ifndef CFJ_NO_GS
    int k = surface_at(s->tbp);
    const Surface *f;
    Image *im;
#endif

    switch (s->tpsm) {
    case GS_PSMCT32:
    case GS_PSMCT24:
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMT8:
    case GS_PSMT4:
        break;
    default:
        odd[ODD_FORMAT]++;
        return NULL;
    }
    indices = s->tpsm == GS_PSMT8 || s->tpsm == GS_PSMT4;
    /* the texels wrapping reaches, in whole tiles (gs_draw.c's tex_find) */
    w = s->wms == 3 ? (s->minu | s->maxu) + 1 : s->wms == 2 ? (s->minu > s->maxu ? s->minu : s->maxu) + 1 : 0;
    h = s->wmt == 3 ? (s->minv | s->maxv) + 1 : s->wmt == 2 ? (s->minv > s->maxv ? s->minv : s->maxv) + 1 : 0;
    w = (w > n ? w : n) + TILE - 1;
    h = (h > m ? h : m) + TILE - 1;
    w -= w % TILE;
    h -= h % TILE;
    if (s->tpsm == GS_PSMCT24 || s->tpsm == GS_PSMCT16 || s->tpsm == GS_PSMCT16S) {
        texa = (uint32_t)(s->ta0 | s->ta1 << 8 | s->aem << 16 | 1 << 24);
    }
    if (host_on) {
        GpuImage *g = host_texture(s, w, h, texa, indices);

        if (g != NULL) {
            return g;
        }
        stat_host_surface++;
    }
#ifdef CFJ_NO_GS /* (the host's copies are all there is) */
    odd[ODD_NO_SURFACE]++;
    return NULL;
#else
    if (k < 0 || surfaces[k].bw != s->tbw || kept_bits(surfaces[k].psm) != kept_bits(s->tpsm)) {
        odd[ODD_NO_SURFACE]++;
        return NULL;
    }
    f = &surfaces[k];
    im = &images[k];
    if (!im->in_place && im->ver != f->ver && f->key_ver == f->ver && w <= f->w && h <= f->h) {
        /* (an image drawn in place has no texels of its own to keep) */
        kept_swap(im, f, s->tpsm, w, h, texa);
    }
    if (im->im == NULL || im->bp != f->bp || im->bw != f->bw || im->psm != s->tpsm || im->w < w || im->h < h) {
        if (im->im != NULL) {
            gpu_draw_image_gone(im->im);
            if (im->bp == f->bp && im->bw == f->bw && im->psm == s->tpsm) {
                w = w > im->w ? w : im->w;
                h = h > im->h ? h : im->h;
            }
        }
        prof_in(PROF_IMAGES);
        im->im = gpu_api->image_new(w, h, indices ? GPU_R8 : GPU_RGBA8);
        prof_out(PROF_IMAGES);
        if (im->im == NULL) {
            host_fatal("native: no room for a %d by %d texture", w, h);
        }
        im->bp = f->bp;
        im->bw = f->bw;
        im->psm = s->tpsm;
        im->w = w;
        im->h = h;
        im->whole = 1;
        im->ver = f->ver - 1;
        im->pass = ~0u;
        settle(k); /* (drawn from gs_mem, perhaps) */
        im->in_place = in_place(im, f, s);
    }
    if (im->texa != texa) {
        im->texa = texa;
        im->whole = 1;
        im->ver = f->ver - 1;
    }
    if (im->in_place) {
        im->ver = f->ver; /* (its draws see the surface; a transfer into it ends the pass first) */
        place_pass = gpu_stat_passes;
    } else if (im->ver != f->ver) {
        /* (the draws before in the pass being made sample what it had: the pass ends first) */
        if (im->pass == gpu_stat_passes) {
            gpu_draw_end_pass();
            stat_breaks += im->pass != gpu_stat_passes;
        }
        settle(k);
        if (im->whole) {
            image_up(im, f, s, 0, 0, im->w, im->h);
        } else {
            int bw64 = (int)f->bw * 64, ph, pw, k2;

            image_up(im, f, s, im->x0, im->y0, im->x1, im->y1);
            /* (where the image is wider than its buffer, the columns past it are the buffer's rows a row of pages
               down) */
            page_size(kept_bits(f->psm), &pw, &ph);
            for (k2 = 1; bw64 > 0 && f->w == bw64 && im->x0 + k2 * bw64 < im->w && im->y1 - k2 * ph > 0; k2++) {
                image_up(im, f, s, im->x0 + k2 * bw64, im->y0 - k2 * ph < 0 ? 0 : im->y0 - k2 * ph,
                         im->x1 + k2 * bw64, im->y1 - k2 * ph);
            }
        }
        im->ver = f->ver;
        im->whole = 0;
        im->x0 = im->y0 = im->x1 = im->y1 = 0;
        im->key = f->key;
        im->key_at = f->key_at;
        im->key_ok = f->key_ver == f->ver && im->w <= f->w && im->h <= f->h;
    }
    im->pass = gpu_stat_passes;
    s->tex_w = im->w;
    if (indices) {
        s->tex8 = gs_mem + f->bp * 256;
        s->palette = palette_row(s, 0);
        if (rows_sent != rows_n) {
            gpu_api->palettes((const uint32_t (*)[256])rows, rows_n);
            rows_sent = rows_n;
        }
    } else {
        s->tex32 = (const uint32_t *)(gs_mem + f->bp * 256);
    }
    return im->im;
#endif
}

/* ---- targets ---- */

static void target_free(Target *t)
{
    if (gpu_draw_in_pass(&t->g)) {
        gpu_draw_end_pass();
    }
    gpu_draw_image_gone(t->g.im);
    memset(t, 0, sizeof *t);
}

/* the target for buffer bp (bw, psm), made (cleared) if there's none; NULL when make is 0 and there's none */
static Target *target(uint32_t bp, uint32_t bw, uint32_t psm, int depth, int make)
{
    Target *t;
    int k, w = (int)bw * 64 * gpu_scale, h = GPU_TARGET_H * gpu_scale;

    for (k = 0; k < TARGETS_MAX; k++) {
        t = &targets[k];
        if (t->g.im != NULL && t->bp == bp && t->bw == bw && t->psm == psm && t->depth == depth) {
            return t;
        }
    }
    if (!make) {
        return NULL;
    }
    for (k = 0; k < TARGETS_MAX && targets[k].g.im != NULL; k++) {
    }
    if (k == TARGETS_MAX) {
        gpu_odd[GPU_ODD_TARGETS]++;
        target_free(&targets[0]);
        k = 0;
    }
    t = &targets[k];
    prof_in(PROF_IMAGES);
    t->g.im = gpu_api->image_new(w, h, depth ? GPU_DEPTH : GPU_RGBA8);
    prof_out(PROF_IMAGES);
    if (t->g.im == NULL) {
        host_fatal("native: no room for a %d by %d target", w, h);
    }
    if (!depth) {
        memset(scratch_room((size_t)w * (size_t)h * 4), 0, (size_t)w * (size_t)h * 4);
        prof_in(PROF_IMAGES);
        gpu_api->image_upload(t->g.im, 0, 0, w, h, scratch, w * 4);
        prof_out(PROF_IMAGES);
    }
    t->bp = bp;
    t->bw = bw;
    t->psm = psm;
    t->depth = depth;
    t->g.w = (int)bw * 64;
    t->g.kept = 0xFFFFFFFFu;
    return t;
}

/* ---- the primitives ---- */

/* the primitives' setup for the registers as they are, made again when one that makes it was written: but kept as
   it was (its texture, targets and gpu_draw's last draw with it) when the registers come out as the last's did and
   nothing since could change what texture() and target() found: no transfer or key (setup_changes), no pass ended,
   the CLUT buffer not loaded */
static void setup_now(const GSDrawState *st)
{
    static GSSetup decoded; /* the last as gs_draw_setup made it, before texture() */
    static uint32_t at_changes = ~0u, at_passes, at_clut;
    GSSetup next;

    if (setup_gen == gs_setup_gen) {
        return;
    }
    setup_gen = gs_setup_gen;
    memset(&next, 0, sizeof next); /* (its padding too, for the compare) */
    gs_draw_setup(&next, st);
    next.clut = gs.clut;
    next.palette = -1;
    if (at_changes == setup_changes && at_passes == gpu_stat_passes && at_clut == gs.clut_gen &&
        memcmp(&next, &decoded, sizeof next) == 0) {
        return;
    }
    decoded = next;
    setup = next;
    setup_texture = setup.tme ? texture(&setup) : NULL;
    gpu_draw_setup_changed();
    setup_missing = setup.tme && setup_texture == NULL;
    setup_colour = NULL;
    setup_depth = NULL;
    at_changes = setup_changes;
    at_passes = gpu_stat_passes;
    at_clut = gs.clut_gen;
}

static void n_kick(int type, const GSVertex *v, const GSDrawState *st)
{
    int box[4];

    if (gs_nodraw) {
        return;
    }
    if (gpu_api == NULL) {
        gpu_api = &gpu_null_api;
    }
    setup_now(st);
    if (!gpu_draw_box(type, &setup, v, setup_missing, box)) {
        return;
    }
    if (setup_colour == NULL) {
        setup_colour = target(setup.fbp, setup.fbw, setup.fpsm, 0, 1);
        if ((setup.zte && setup.ztst >= 2) || !setup.zmsk) {
            setup_depth = target(setup.zbp, setup.fbw, setup.zpsm, 1, 1);
        }
    }
    gpu_draw_pass(&setup_colour->g, setup_depth != NULL ? &setup_depth->g : NULL);
    gpu_draw_prim(type, &setup, v, setup_texture);
}

#ifndef CFJ_NO_GS
static int clay_draw = -1; /* CFJ_CLAY_DRAW */
#endif

/* a strip's n vertices, the triangles ending at those i (from 2 on) that kick[i] says: as n_kick takes each in
   turn (nothing but vertices comes between them, so the setup, the targets and the pass are the first's) */
static void n_strip(const GSVertex *v, int n, const unsigned char *kick, const GSDrawState *st)
{
    static unsigned char drawn[1024];
    int i;

#ifndef CFJ_NO_GS
    if (clay_draw < 0) {
        const char *e = getenv("CFJ_CLAY_DRAW");

        clay_draw = e != NULL && *e == '1';
    }
    if (clay_draw && clay_draw_strip(v, n, kick, st)) {
        return;
    }
#endif
    if (gs_nodraw) {
        return;
    }
    if (n > (int)sizeof drawn) {
        for (i = 2; i < n; i++) {
            if (kick[i]) {
                n_kick(GS_TRISTRIP, &v[i - 2], st);
            }
        }
        return;
    }
    for (i = 2; i < n && !kick[i]; i++) {
    }
    if (i >= n) {
        return;
    }
    if (gpu_api == NULL) {
        gpu_api = &gpu_null_api;
    }
    setup_now(st);
    if (!gpu_draw_strip_boxes(&setup, v, n, kick, setup_missing, drawn)) {
        return;
    }
    if (setup_colour == NULL) {
        setup_colour = target(setup.fbp, setup.fbw, setup.fpsm, 0, 1);
        if ((setup.zte && setup.ztst >= 2) || !setup.zmsk) {
            setup_depth = target(setup.zbp, setup.fbw, setup.zpsm, 1, 1);
        }
    }
    gpu_draw_pass(&setup_colour->g, setup_depth != NULL ? &setup_depth->g : NULL);
    gpu_draw_strip(&setup, v, n, drawn, setup_texture);
}

const GSSetup *native_clay_setup(const GSDrawState *st, ClayView *view)
{
    if (gpu_api == NULL) {
        gpu_api = &gpu_null_api;
    }
    setup_now(st);
    view->ofx = setup.ofx;
    view->ofy = setup.ofy;
    view->scale = gpu_scale;
    view->zmax = setup.zmax;
    view->zscale = setup.zpsm == GS_PSMZ24                                ? 1.0f / 16777216.0f
                   : setup.zpsm == GS_PSMZ32 || setup.zpsm == GS_PSMCT32 ||
                         setup.zpsm == GS_PSMCT24                         ? (float)(1.0 / 4294967296.0)
                                                                          : 1.0f / 65536.0f; /* (gpu_draw.c's) */
    return &setup;
}

/* a strip packet's triangles made by its program's kernel: as n_strip takes the packet */
void native_clay_strip(const GSDrawState *st, const ClayView *view, const ClayTris *t)
{
    static unsigned char *drawn;
    static int drawn_n, views_bad;
    ClayView want;

    if (gs_nodraw || t->nt <= 0) {
        return;
    }
    native_clay_setup(st, &want);
    if (memcmp(view, &want, sizeof want) != 0 && views_bad++ < 8) {
        host_log("native: a clay strip's view (%d %d %d %06X) isn't the setup's (%d %d %d %06X)", view->ofx,
                 view->ofy, view->scale, view->zmax, want.ofx, want.ofy, want.scale, want.zmax);
    }
    if (t->nt > drawn_n) {
        drawn_n = t->nt * 2;
        drawn = realloc(drawn, (size_t)drawn_n);
        if (drawn == NULL) {
            host_fatal("native: out of memory");
        }
    }
    if (!gpu_draw_triangle_boxes(&setup, t->v, t->nv, t->x, t->nt, setup_missing, drawn)) {
        return;
    }
    if (setup_colour == NULL) {
        setup_colour = target(setup.fbp, setup.fbw, setup.fpsm, 0, 1);
        if ((setup.zte && setup.ztst >= 2) || !setup.zmsk) {
            setup_depth = target(setup.zbp, setup.fbw, setup.zpsm, 1, 1);
        }
    }
    gpu_draw_pass(&setup_colour->g, setup_depth != NULL ? &setup_depth->g : NULL);
    gpu_draw_triangles(&setup, t->v, t->nv, t->x, t->nt, drawn, setup_texture);
}

int native_mesh_pass(GpuImage **texture)
{
    if (setup_missing) {
        gpu_odd[GPU_ODD_TEXTURE]++;
        return 0;
    }
    if (setup_colour == NULL) {
        setup_colour = target(setup.fbp, setup.fbw, setup.fpsm, 0, 1);
        if ((setup.zte && setup.ztst >= 2) || !setup.zmsk) {
            setup_depth = target(setup.zbp, setup.fbw, setup.zpsm, 1, 1);
        }
    }
    gpu_draw_pass(&setup_colour->g, setup_depth != NULL ? &setup_depth->g : NULL);
    *texture = setup_texture;
    return 1;
}

static void n_flush(void)
{
    if (gpu_api != NULL) {
        gpu_draw_end_pass();
    }
}

#ifndef CFJ_NO_GS
static uint64_t n_version(uint32_t bp)
{
    int k = surface_at(bp);

    return k >= 0 ? surfaces[k].ver : 0;
}

/* the next transfer's key */
static void n_key(uint64_t key)
{
    setup_changes++;
    next_key = key;
}
#endif

static const GSNative native = {
    .kick = n_kick,
    .strip = n_strip,
    .flush = n_flush,
    .tex = n_tex,
    .bind = n_bind,
#ifndef CFJ_NO_GS
    .trx_start = n_trx_start,
    .trx_data = n_trx_data,
    .pixel = n_pixel,
    .pixels = n_pixels,
    .version = n_version,
    .key = n_key,
    .settle = settle_all,
#endif
};

/* ---- the state ---- */

static void loaded(void)
{
    native_u32 last;
    int k;

    epoch++;
    setup_gen = gs_setup_gen - 1;
    setup_changes++;
    row_last = -1;
    rows_made++;
#ifndef CFJ_NO_GS
    /* The keys' versions go back with the game's state, so a key that came at the state's vsync or after may come
       again with other texels: the images, kept and held texels of those given up. The rest are the same in both
       (the surfaces' images by their versions, which never come twice). A rollback then uploads only what it
       changed. (The surfaces were settled before the load, so none holds held texels now.) */
    for (k = 0; k < KEPT_MAX; k++) {
        if (kept[k].im != NULL && kept[k].key_at >= host_vsyncs) {
            gpu_draw_image_gone(kept[k].im);
            kept[k].im = NULL;
        }
    }
    for (k = 0; k < HELD_MAX; k++) {
        if (held[k].texels != NULL && held[k].key_at >= host_vsyncs) {
            free(held[k].texels);
            held[k].texels = NULL;
        }
    }
    for (k = 0; k < SURFACES_MAX; k++) {
        images[k].key_ok = images[k].key_ok && images[k].key_at < host_vsyncs;
    }
    memset(held_by, 0, sizeof held_by);
    held_surfaces = 0;
    next_key = trx_key = 0;
    memset(at_bp, 0, sizeof at_bp);
    memset(cover, 0, sizeof cover);
    for (k = 0; k < SURFACES_MAX; k++) {
        const Surface *f = &surfaces[k];
        uint32_t b;

        if (f->bw != 0) {
            at_bp[f->bp] = (int16_t)(k + 1);
            for (b = f->bp; b * 256 < f->bp * 256 + f->size; b++) {
                cover[b] = (int16_t)(k + 1);
            }
        }
        images[k].whole = 1;
    }
#endif
    /* A host copy whose key came from the frames the load went back from has texels the game's state hasn't: none
       to draw from (nor a part sent to melt into) until it's sent whole again. */
    last = flPS2NativeVerLast();
    for (k = 0; k < HOST_IDS; k++) {
        if ((native_u32)(host_recs[k].key >> 32) > last) {
            host_recs[k].stale |= host_recs[k].has;
            host_recs[k].has = 0;
        }
    }
}

void gpu_gs_state(void)
{
    epoch = 1;
    state_on_load(loaded); /* (none of the native side in the state: gs_state) */
#ifndef CFJ_NO_GS
    trx.surface = -1;
    host_on = getenv("CFJ_HOST_TEX") == NULL || atoi(getenv("CFJ_HOST_TEX")) != 0;
    host_check = getenv("CFJ_HOST_CHECK") != NULL;
    if (getenv("CFJ_HELD") != NULL) {
        held_most = atoi(getenv("CFJ_HELD"));
        held_most = held_most < 0 ? 0 : held_most > HELD_MAX ? HELD_MAX : held_most;
    }
#endif
    gs_native = &native;
    native_queue_state();
}

/* ---- gpu_gs.h's calls ---- */

void gpu_gs_start(const GpuApi *a)
{
    int k;

    if (gpu_api != NULL) {
        gpu_draw_end_pass();
    }
    if (gpu_api == &gpu_null_api) { /* (its images are nothing: forgotten) */
        memset(targets, 0, sizeof targets);
#ifndef CFJ_NO_GS
        for (k = 0; k < SURFACES_MAX; k++) {
            images[k].im = NULL;
        }
        memset(kept, 0, sizeof kept);
#endif
        for (k = 0; k < HOST_IDS; k++) {
            host_texs[k].im = NULL;
        }
    }
    gpu_api = a;
    setup_gen = gs_setup_gen - 1;
    setup_changes++;
    rows_n = rows_sent = 0;
    row_last = -1;
    rows_made++;
}

void gpu_gs_set_scale(int n)
{
    int k;

    n = n < 1 ? 1 : n > GPU_SCALE_MAX ? GPU_SCALE_MAX : n;
    if (n == gpu_scale) {
        return;
    }
    if (gpu_api != NULL) {
        gpu_draw_end_pass();
        for (k = 0; k < TARGETS_MAX; k++) { /* (made again at the new scale: the next frame draws them) */
            if (targets[k].g.im != NULL) {
                target_free(&targets[k]);
            }
        }
    }
    setup_gen = gs_setup_gen - 1;
    setup_changes++;
    gpu_scale = n;
}

int gpu_gs_scale(void)
{
    return gpu_scale;
}

int gpu_gs_picture(GpuImage **im, int *x, int *y, int *w, int *h, uint32_t *cleared)
{
    GSCrtc crtc;
    GSArea a;
    Target *t;

    if (gpu_api == NULL) {
        return 0;
    }
    gs_host_crtc(&crtc);
    if (!gs_display_area(&crtc, &a) || a.w <= 0 || a.h <= 0) {
        return 0;
    }
    if (a.y + a.h > GPU_TARGET_H) {
        a.h = GPU_TARGET_H - a.y;
    }
    if (a.x + a.w > (int)a.bw * 64) {
        a.w = (int)a.bw * 64 - a.x;
    }
    t = target(a.bp, a.bw, a.psm, 0, 0);
    if (t == NULL || a.w <= 0 || a.h <= 0) {
        return 0;
    }
    gpu_api->flush();
    *im = t->g.im;
    *x = a.x * gpu_scale;
    *y = a.y * gpu_scale;
    *w = a.w * gpu_scale;
    *h = a.h * gpu_scale;
    *cleared = gpu_draw_partial(t->g.kept);
    return 1;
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

void gpu_gs_report(void)
{
    int i;
#ifdef CFJ_NO_GS

    host_log("native: %u primitives, %u draws in %u passes (%u ended for a texture written while sampled); %u KB up "
             "in %u uploads", gpu_stat_prims, gpu_stat_draws, gpu_stat_passes, stat_breaks, stat_up_bytes / 1024, stat_ups);
#else
    int live = 0;

    for (i = 0; i < SURFACES_MAX; i++) {
        live += surfaces[i].bw != 0;
    }
    host_log("native: %u primitives, %u draws in %u passes (%u ended for a texture written while sampled); "
             "%u surfaces; %u KB transferred, %u KB up in %u uploads (%u texels past their surfaces)",
             gpu_stat_prims, gpu_stat_draws, gpu_stat_passes, stat_breaks, live, stat_trx_bytes / 1024,
             stat_up_bytes / 1024, stat_ups, stat_past);
    host_log("native: %u surfaces written whole with a key, %u reloads with the texels already there; %u images kept "
             "for their texels' return, %u taken back, %u dropped for room", stat_keyed, stat_unchanged, stat_kept,
             stat_kept_taken, stat_kept_dropped);
    host_log("native: %u textures' texels held on the host, %u reloads taken from them with nothing written, %u "
             "written in later as read", stat_held, stat_held_taken, stat_held_settled);
    if (stat_in_place != 0) {
        host_log("native: %u images drawn in place (%u with rows past their surfaces), %u of them copied from a "
                 "write while sampled on", stat_in_place, stat_place_rows, stat_place_off);
    }
#endif
    host_log("native: palette rows: %u made from their colours, %u from their keys", stat_rows_new, stat_rows_keyed);
    for (i = 0; i < ODD_N; i++) {
        if (odd[i] != 0) {
            host_log("native: %u %s", odd[i], odd_names[i]);
        }
    }
    if (host_on) {
        host_log("native: textures by the game's handles: %u sends (%u the same texels again, %u of a mipmap's "
                 "level), %u setups drawn from them, %u from surfaces; %u copies lost (%u for want of room, %u given "
                 "up for room); %u palettes not the CLUT's", stat_host_sends, stat_host_same, stat_host_levels,
                 stat_host_draws, stat_host_surface, stat_host_lost, stat_host_full, stat_host_freed,
                 stat_host_pal_bad);
        for (i = 0; i < HOST_WHY_N; i++) {
            if (stat_host_why[i] != 0) {
                host_log("native: %u setups from a surface: the TEX0 %s", stat_host_why[i], host_why_names[i]);
            }
        }
    }
    native_queue_report();
    native_mesh_report();
    gpu_draw_report();
}
