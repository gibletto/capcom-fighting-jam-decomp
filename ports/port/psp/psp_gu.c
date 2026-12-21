/* psp_gu.c  The GS's batches drawn by the PSP's GE: gpu_gs.c's back end (gpu_gs.h) on the GU.

   The targets. A target (a frame or a Z buffer the game draws into) is kept in VRAM at the screen's size, not the
   GS's: 512 pixels a row (the display's) by 272, the GS's pixels scaled onto the picture's place on the screen (4:3
   with bars at the sides, or the whole screen), so that the display shows a frame target as it is, and two frames
   and a Z buffer fit the 2 MB. gpu_gs.c sees GS-sized images: what it uploads into a target and downloads from it
   (the pages the CPU writes or reads, rare) is scaled here, nearest. A colour image is a target when it is
   GPU_TARGET_H rows high, which no texture is: the build's 504 is no texture's, theirs being whole 32-row tiles.

   The textures. gs_draw.c's decoded texels are drawn from where they are, in main RAM: the GE reads 32-bit colours
   with red in the low byte, as gs_draw.c keeps them, and a CLUT format's indices as T8 with the palette's row as its
   CLUT. So nothing is copied; a pass is drawn to its end (the list kicked and waited for) before gs_draw.c decodes
   or frees again. The native path's uploads come from a buffer it uses again, so there each texture has a copy of
   its own in main RAM, its uploads copied in.

   The colours. Alpha stays the GS's (128 is 1): the blend's alpha factors are the GE's doubled ones; MODULATE's
   colour is the product doubled (the GE's colour doubling), and its alpha, texel times vertex, takes the vertex's
   alpha doubled. DECAL is the GE's REPLACE. What it draws otherwise than gpu_gs.c's shaders (psp_gu_report counts
   them): HIGHLIGHT and HIGHLIGHT2 as MODULATE; region clamping and repeating as clamping and repeating; fog and FBA
   not drawn; a texture past 512 texels cut there; the frame's alpha is the GE's (its stencil). A target drawn from
   (EU's flip copy) is sampled in VRAM, its texels the screen's: the GS's mapped as the picture is.

   Perspective. A draw whose vertices' Q differ (by more than a part in 2^16) is drawn in the GE's transform mode, the
   rest in through mode: the matrices give back each vertex's place on the screen (W 1, so its colour is interpolated
   across the screen as in through mode), and S, T and Q go in as its normal, which the texture matrix (texture
   projection from the normal) scales to the texture's size; the GE then divides by Q at each pixel, as the GS does.

   The GE beside the CPU (the native path's). A pass's list is given to the GE and not waited for: the CPU goes on to
   the next pass, and from the frame's last to the game's next frame, while the GE draws. The lists take turns in
   LISTS buffers, each named by its FINISH's id, which the GE's finish callback says it has reached; the CPU waits
   only for what it is about to change: a list's buffer before it is written again, a texture's copy before it is
   written or let go (the list that last sampled it), VRAM before it is read back or cleared, and an image drawn in
   place before its texels are written (native_gs.c asks, through gpu_gs.h's wait). The picture is shown by a thread
   of its own (the shower) as soon as the GE has drawn it, at the next vertical blank; the game makes the next frame
   meanwhile and waits only for the picture before to have been shown, so it runs a frame ahead at most and a late
   frame doesn't wait a whole blank more. The exact path draws gs_draw.c's texels where they are, so its passes are
   still waited for as they are given. */
#include <malloc.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <pspdisplay.h>
#include <pspge.h>
#include <pspgu.h>
#include <pspkernel.h>

#include "gpu_gs.h"
#include "host.h"
#include "prof.h"
#include "psp_gu.h"

#define SCR_W 480
#define SCR_H 272
#define BUF_W 512
#define VRAM_BYTES (2u << 20)
#define VRAM_CACHED ((uint8_t *)0x04000000)
#define VRAM_UNCACHED ((uint8_t *)0x44000000)
#define LIST_BYTES (256u << 10)
#define LISTS 2 /* (512 KB in all, as the one list was: the arcade has no more room) */
#define FRAME_H 448 /* the GS's rows the screen shows */

struct GpuImage {
    int kind;
    int target;        /* in VRAM at the screen's scale */
    int w, h;          /* as gpu_gs.c made it: GS pixels or texels */
    const uint8_t *texels; /* a texture's: gs_draw.c's, found at its first upload, or its own copy */
    uint8_t *own;      /* (the native path's: its uploads are copied in) */
    int stride;        /* a texture's bytes a row */
    int bits;          /* drawn in place (image_in_place): its bits a texel; or 0 */
    uint32_t vram;     /* a target's offset in VRAM */
    int bytes;         /* and its size there */
    uint32_t id;       /* the last list that drew from it or into it (its number) */
};

enum { ODD_HIGHLIGHT, ODD_REGION, ODD_FOG, ODD_FBA, ODD_SIZE, ODD_VRAM, ODD_N };
static const char *const odd_names[ODD_N] = {
    "HIGHLIGHT drawn as MODULATE", "region clamping or repeating", "fog", "FBA", "textures past 512 texels",
    "targets with no room in VRAM",
};
static unsigned odd[ODD_N];
static unsigned stat_passes, stat_draws, stat_kicks, stat_perspective, stat_sprites;
static uint64_t wait_us; /* waiting for the GE (psp_gu_waited) */
static int copies;        /* textures copied in at their uploads (the native path's) */
int psp_gu_overlap = 1;
static size_t own_bytes, own_most;
static unsigned stat_own; /* the textures copied in */
static unsigned stat_in_place;

static unsigned int lists[LISTS][LIST_BYTES / 4] __attribute__((aligned(64)));
static unsigned int start_list[256] __attribute__((aligned(64))); /* (psp_gu_start's) */
static int list_open, list_cur;
static size_t list_used; /* about what the open list holds, to start another before it's full */
static int async;          /* lists given to the GE and not waited for (the native path's) */
/* the lists are numbered from 1 (0: none); a list's FINISH carries its number's low 16 bits */
static uint32_t list_id[LISTS];   /* each buffer's list when last given to the GE */
static uint32_t id_open, id_last; /* the open list's number; the last given to the GE */
static volatile uint32_t id_done; /* the last finished, as the finish callback heard it */
static volatile uint32_t id_synced; /* the last given when the GE was last found idle */
static unsigned stat_unheard;     /* waits that heard no finish in UNHEARD_US, and waited for the GE's end */
#define UNHEARD_US 100000
static const uint32_t (*pal_rows)[256];
static int pal_n;
static int pic_x0, pic_w; /* the picture's columns on the screen */
static uint32_t shown_at; /* the picture shown: its place in VRAM, if shown */
static int shown;
static uint32_t overlay_at; /* the menu's buffer in VRAM, if overlay */
static int overlay;

/* a vertex as the GE takes it in through mode */
typedef struct {
    float u, v;
    uint32_t colour;
    float x, y, z;
} Vert;

/* and in transform mode, with perspective: S, T and Q as its normal */
typedef struct {
    uint32_t colour;
    float s, t, q;
    float x, y, z;
} PerspectiveVert;

static int tex_w, tex_h; /* the texture's size as the GE was given it */
static int tex_target;   /* and whether it is a target: its texels are the screen's, not the GS's */

/* ---- VRAM ---- */

#define BLOCKS_MAX 16
static struct {
    uint32_t at, bytes;
} blocks[BLOCKS_MAX]; /* taken, by address */
static int blocks_n;

static int vram_take(uint32_t bytes, uint32_t *at)
{
    uint32_t from = 0;
    int i;

    for (i = 0; i <= blocks_n; i++) {
        uint32_t to = i < blocks_n ? blocks[i].at : VRAM_BYTES;

        if (to - from >= bytes && blocks_n < BLOCKS_MAX) {
            memmove(&blocks[i + 1], &blocks[i], sizeof blocks[0] * (size_t)(blocks_n - i));
            blocks[i].at = from;
            blocks[i].bytes = bytes;
            blocks_n++;
            *at = from;
            return 1;
        }
        if (i < blocks_n) {
            from = blocks[i].at + blocks[i].bytes;
        }
    }
    return 0;
}

static void vram_give(uint32_t at)
{
    int i;

    for (i = 0; i < blocks_n; i++) {
        if (blocks[i].at == at) {
            memmove(&blocks[i], &blocks[i + 1], sizeof blocks[0] * (size_t)(blocks_n - i - 1));
            blocks_n--;
            return;
        }
    }
}

/* ---- the GS's pixels on the screen ---- */

static int to_x(int x)
{
    return pic_x0 + x * pic_w / 640;
}

static int to_y(int y)
{
    return y * SCR_H / FRAME_H;
}

/* a vertex's place: gpu_gs.c's (a pixel's centre at .5, as OpenGL's) on the screen, less half a pixel across, the
   GE sampling a pixel at its corner, as the GS does, and a quarter down (the least difference from the GS's
   pictures in PPSSPP: half a pixel there moved them as far the other way; not yet seen on a PSP) */
static float to_xf(float x)
{
    return (float)pic_x0 + x * (float)pic_w / 640.0f - 0.5f;
}

static float to_yf(float y)
{
    return y * (float)SCR_H / (float)FRAME_H - 0.25f;
}

/* ---- the lists ---- */

/* the GE's finish callback: our lists' FINISH ids, their numbers' low 16 bits, in the order the GE reaches them
   (psp_gu_start's list's is 0); fewer than 65536 lists are ever given and not yet finished */
static void on_finish(int id)
{
    uint32_t done = id_done;

    if (id != 0) {
        id_done = done + (uint16_t)((uint16_t)id - (uint16_t)done);
    }
}

/* list id drawn */
static int drawn(uint32_t id)
{
    return id <= id_done || id <= id_synced;
}

/* until list id is drawn: the GE waited for to its end when it is the last given (or no finish is heard), else
   looked at a while */
static void ge_wait(uint32_t id)
{
    uint64_t t;

    if (drawn(id)) {
        return;
    }
    prof_in(PROF_WAIT);
    t = sceKernelGetSystemTimeWide();
    while (!drawn(id)) {
        if (id == id_last || sceKernelGetSystemTimeWide() - t > UNHEARD_US) {
            stat_unheard += id != id_last;
            sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
            id_synced = id_last;
            break;
        }
        sceKernelDelayThread(100);
    }
    wait_us += sceKernelGetSystemTimeWide() - t;
    prof_out(PROF_WAIT);
}

static void list_begin(void)
{
    if (!list_open) {
        list_cur = (list_cur + 1) % LISTS;
        ge_wait(list_id[list_cur]); /* (its buffer's last list drawn) */
        id_open = id_last + 1 + ((id_last + 1) % 0x10000 == 0); /* (a FINISH id of 0 is the start's) */
        /* the texels written since the last list in memory before this one starts: the GE runs a list as it is
           made (each draw moves its stall address on), so the writeback at its end would be too late for them.
           (The list itself, its vertices and CLUTs are written through the uncached addresses: sceGuStart's) */
        sceKernelDcacheWritebackAll();
        sceGuStart(GU_DIRECT, lists[list_cur]);
        list_open = 1;
        list_used = 0;
    }
}

/* everything drawn so far given to the GE, and waited for unless async */
static void list_end(void)
{
    if (list_open) {
        sceKernelDcacheWritebackAll();
        sceGuFinishId(id_open & 0xFFFF);
        list_id[list_cur] = id_last = id_open;
        list_open = 0;
        stat_kicks++;
        if (!async) {
            ge_wait(id_last);
        }
    }
}

/* everything drawn so far drawn */
static void ge_idle(void)
{
    list_end();
    ge_wait(id_last);
}

/* ---- the shower: a picture shown once the GE has drawn it ---- */

static SceUID show_sema = -1;
static volatile uint32_t flip_at;  /* the picture asked for: its place in VRAM */
static volatile uint32_t flip_id;  /* the list that finishes it */
static volatile int flip_paced;    /* shown at a vertical blank, and that blank waited for */
static volatile unsigned flips_asked, flips_done;
static uint32_t on_screen = ~0u;   /* the picture shown before the one asked for (its place in VRAM) */

static int shower(SceSize args, void *argp)
{
    (void)args;
    (void)argp;
    for (;;) {
        uint64_t t;

        sceKernelWaitSema(show_sema, 1, NULL);
        t = sceKernelGetSystemTimeWide();
        while (!drawn(flip_id)) {
            if (sceKernelGetSystemTimeWide() - t > UNHEARD_US) { /* (the GE's queue empty at some time: it, too) */
                stat_unheard++;
                sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
                break;
            }
            sceKernelDelayThread(100);
        }
        sceDisplaySetFrameBuf(VRAM_CACHED + flip_at, BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888,
                              flip_paced ? PSP_DISPLAY_SETBUF_NEXTFRAME : PSP_DISPLAY_SETBUF_IMMEDIATE);
        if (flip_paced) {
            sceDisplayWaitVblankStart();
        }
        flips_done++;
    }
    return 0;
}

/* until the picture asked for is on the screen */
static void flip_settle(void)
{
    uint64_t t;

    if (flips_done == flips_asked) {
        return;
    }
    prof_in(PROF_WAIT);
    t = sceKernelGetSystemTimeWide();
    while (flips_done != flips_asked) {
        sceKernelDelayThread(100);
    }
    wait_us += sceKernelGetSystemTimeWide() - t;
    prof_out(PROF_WAIT);
}

/* until the lists that used image im are drawn, before its memory is written or let go */
static void image_wait(GpuImage *im)
{
    if (list_open && im->id == id_open) {
        list_end();
    }
    ge_wait(im->id);
}

/* ---- images ---- */

static GpuImage *image_new(int w, int h, int kind)
{
    GpuImage *im = calloc(1, sizeof *im);

    if (im == NULL) {
        return NULL;
    }
    im->kind = kind;
    im->w = w;
    im->h = h;
    im->target = kind == GPU_DEPTH || (kind == GPU_RGBA8 && h == GPU_TARGET_H);
    if (im->target) {
        im->bytes = BUF_W * SCR_H * (kind == GPU_DEPTH ? 2 : 4);
        if (!vram_take((uint32_t)im->bytes, &im->vram)) {
            odd[ODD_VRAM]++;
            free(im);
            return NULL;
        }
        ge_idle(); /* (the VRAM may have been another target's) */
        memset(VRAM_UNCACHED + im->vram, 0, (size_t)im->bytes); /* (before the GE first draws there) */
    }
    return im;
}

static void image_free(GpuImage *im)
{
    if (im == NULL) {
        return;
    }
    image_wait(im);
    if (im->target) {
        vram_give(im->vram);
    }
    if (im->own != NULL) {
        own_bytes -= (size_t)im->bytes;
        stat_own--;
        free(im->own);
    }
    free(im);
}

/* the GS's rectangle (x, y, w, h) on the target's pixels: their first and past-the-end columns and rows */
static void rect_to_screen(int x, int y, int w, int h, int *x0, int *y0, int *x1, int *y1)
{
    *x0 = to_x(x);
    *y0 = to_y(y);
    *x1 = to_x(x + w);
    *y1 = to_y(y + h);
    *x1 = *x1 > BUF_W ? BUF_W : *x1;
    *y1 = *y1 > SCR_H ? SCR_H : *y1;
}

/* the staging rows for a transfer between a target and the memory, 64-byte aligned (the cache's lines) */
static uint32_t *stage(size_t bytes)
{
    static uint32_t *buf;
    static size_t room;

    if (bytes > room) {
        free(buf);
        room = (bytes + 0xFFFF) & ~(size_t)0xFFFF;
        buf = memalign(64, room);
        if (buf == NULL) {
            host_fatal("gu: no room for a transfer of %u KB", (unsigned)(bytes >> 10));
        }
    }
    return buf;
}

/* rows of a buffer in VRAM (at, 512 pixels a row) and the memory copied by the GE (a block transfer, which an
   emulator sees as well) */
static void block(uint32_t at, int x0, int y0, int w, int h, uint32_t *rows, int row_w, int to_vram)
{
    list_begin();
    if (to_vram) {
        sceGuCopyImage(GU_PSM_8888, 0, 0, w, h, row_w, rows, x0, y0, BUF_W, VRAM_CACHED + at);
    } else {
        sceGuCopyImage(GU_PSM_8888, x0, y0, w, h, BUF_W, VRAM_CACHED + at, 0, 0, row_w, rows);
    }
    sceGuTexSync();
    ge_idle(); /* (the rows used again, or read) */
}

static void transfer(GpuImage *im, int x0, int y0, int w, int h, uint32_t *rows, int row_w, int to_target)
{
    block(im->vram, x0, y0, w, h, rows, row_w, to_target);
}

/* the native path's copy of texture im, made at its first upload: rows of whole 16-byte blocks (the GE's) */
static void own_copy(GpuImage *im)
{
    im->stride = im->kind == GPU_R8 ? (im->w + 15) & ~15 : ((im->w + 3) & ~3) * 4;
    im->bytes = im->stride * im->h;
    im->own = memalign(64, (size_t)im->bytes);
    if (im->own == NULL) {
        host_fatal("gu: no room for a %d by %d texture (%u KB copied in already, in %u textures)", im->w, im->h,
                   (unsigned)(own_bytes >> 10), stat_own);
    }
    im->texels = im->own;
    stat_own++;
    own_bytes += (size_t)im->bytes;
    own_most = own_bytes > own_most ? own_bytes : own_most;
}

static void upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride);

static void image_upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    prof_in(PROF_SUBMIT);
    prof_count(PROF_UPLOADS, 1);
    prof_count(PROF_UP_BYTES, (uint64_t)w * (uint64_t)h * (im->kind == GPU_R8 ? 1u : 4u));
    upload(im, x, y, w, h, pixels, stride);
    prof_out(PROF_SUBMIT);
}

static void upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    int x0, y0, x1, y1, i, j, row_w;
    uint32_t *rows;

    if (copies && !im->target && im->kind != GPU_DEPTH && im->own == NULL && im->bits == 0) {
        own_copy(im);
    }
    if (im->own != NULL) {
        int bpp = im->kind == GPU_R8 ? 1 : 4;

        image_wait(im); /* (the lists drawing from what it had drawn first) */
        for (j = 0; j < h && y + j < im->h; j++) {
            memcpy(im->own + (size_t)(y + j) * im->stride + (size_t)x * bpp,
                   (const uint8_t *)pixels + (size_t)j * stride, (size_t)(x + w > im->w ? im->w - x : w) * bpp);
        }
        return;
    }
    if (!im->target) {
        /* gs_draw.c's texels themselves: where its tile (x, y) is, its first texel's place */
        if (im->texels == NULL) {
            im->texels = (const uint8_t *)pixels - (size_t)y * stride - (size_t)x * (im->kind == GPU_R8 ? 1 : 4);
            im->stride = stride;
        }
        return;
    }
    if (im->kind == GPU_DEPTH) {
        return; /* (gpu_gs.c uploads none) */
    }
    rect_to_screen(x, y, w, h, &x0, &y0, &x1, &y1);
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    row_w = (x1 - x0 + 7) & ~7;
    rows = stage((size_t)row_w * (y1 - y0) * 4);
    for (j = y0; j < y1; j++) {
        uint32_t *row = rows + (size_t)(j - y0) * row_w;
        int sy = (j * FRAME_H + FRAME_H / 2) / SCR_H - y;

        sy = sy < 0 ? 0 : sy >= h ? h - 1 : sy;
        for (i = x0; i < x1; i++) {
            int sx = ((i - pic_x0) * 640 + 320) / pic_w - x;
            uint32_t c;

            sx = sx < 0 ? 0 : sx >= w ? w - 1 : sx;
            c = ((const uint32_t *)((const uint8_t *)pixels + (size_t)sy * stride))[sx];
            /* (the alpha gpu_gs.c gives, 255 for 128, as the GS's) */
            row[i - x0] = (c & 0xFFFFFFu) | (uint32_t)((c >> 24) + 1) / 2 << 24;
        }
    }
    transfer(im, x0, y0, x1 - x0, y1 - y0, rows, row_w, 1);
}

/* the native path's texture drawn from its surface where it is: the GE reads main RAM, rows of whole 16-byte blocks
   from a 16-byte boundary (list_end writes the cache back before each kick) */
static int image_in_place(GpuImage *im, const void *texels, int stride, int bits)
{
    if (im->target || im->kind == GPU_DEPTH || ((uintptr_t)texels & 15) != 0 || stride % 16 != 0) {
        return 0;
    }
    if (im->own != NULL) {
        image_wait(im);
        own_bytes -= (size_t)im->bytes;
        stat_own--;
        free(im->own);
        im->own = NULL;
    }
    im->texels = texels;
    im->stride = stride;
    im->bits = bits;
    stat_in_place++;
    return 1;
}

static void image_download(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    int x0, y0, x1, y1, i, j, row_w;
    uint32_t *rows = NULL;

    if (!im->target) {
        memset(rgba, 0, (size_t)w * h * 4);
        return;
    }
    rect_to_screen(x, y, w, h, &x0, &y0, &x1, &y1);
    x1 = x1 <= x0 ? x0 + 1 : x1;
    y1 = y1 <= y0 ? y0 + 1 : y1;
    row_w = (x1 - x0 + 7) & ~7;
    if (im->kind != GPU_DEPTH) {
        size_t bytes = ((size_t)row_w * (y1 - y0) * 4 + 63) & ~(size_t)63;

        rows = stage(bytes);
        sceKernelDcacheWritebackInvalidateRange(rows, bytes);
        transfer(im, x0, y0, x1 - x0, y1 - y0, rows, row_w, 0);
        sceKernelDcacheInvalidateRange(rows, bytes);
    } else {
        ge_idle();
    }
    for (j = 0; j < h; j++) {
        int ty = to_y(y + j);

        ty = ty < y0 ? y0 : ty >= y1 ? y1 - 1 : ty;
        for (i = 0; i < w; i++) {
            int tx = to_x(x + i);
            uint32_t c, a;

            tx = tx < x0 ? x0 : tx >= x1 ? x1 - 1 : tx;
            if (im->kind == GPU_DEPTH) {
                c = ((const uint16_t *)(VRAM_UNCACHED + im->vram))[(size_t)ty * BUF_W + tx];
            } else {
                c = rows[(size_t)(ty - y0) * row_w + (tx - x0)];
                a = (c >> 24) * 2;
                c = (c & 0xFFFFFFu) | (a > 255 ? 255u : a) << 24;
            }
            rgba[(size_t)j * w + i] = c;
        }
    }
}

static void palettes(const uint32_t (*p)[256], int n)
{
    pal_rows = p;
    pal_n = n;
}

/* ---- the draws ---- */

static const int alpha_func[8] = { GU_NEVER, GU_ALWAYS, GU_LESS, GU_LEQUAL, GU_EQUAL, GU_GEQUAL, GU_GREATER, GU_NOTEQUAL };
static const int alpha_inverse[8] = { GU_ALWAYS, GU_NEVER, GU_GEQUAL, GU_GREATER, GU_NOTEQUAL, GU_LESS, GU_LEQUAL, GU_EQUAL };
static const int depth_func[4] = { GU_NEVER, GU_ALWAYS, GU_GEQUAL, GU_GREATER };
static const int blend_op[3] = { GU_ADD, GU_SUBTRACT, GU_REVERSE_SUBTRACT };

/* a blend factor of gpu_gs.h's as the GE's, with its fixed colour when it has one */
static int factor(int f, float k, unsigned *fix)
{
    unsigned c;

    switch (f) {
    case GPU_F_SRC_A:
        return GU_DOUBLE_SRC_ALPHA;
    case GPU_F_INV_SRC_A:
        return GU_ONE_MINUS_DOUBLE_SRC_ALPHA;
    case GPU_F_DST_A:
        return GU_DOUBLE_DST_ALPHA;
    case GPU_F_INV_DST_A:
        return GU_ONE_MINUS_DOUBLE_DST_ALPHA;
    case GPU_F_ONE:
        *fix = 0xFFFFFF;
        return GU_FIX;
    case GPU_F_CONST:
    case GPU_F_INV_CONST:
        c = (unsigned)(k * 255.0f + 0.5f);
        c = f == GPU_F_INV_CONST ? 255 - c : c;
        *fix = c | c << 8 | c << 16;
        return GU_FIX;
    default:
        *fix = 0;
        return GU_FIX;
    }
}

static int log2up(int n)
{
    int k = 0;

    while ((1 << k) < n) {
        k++;
    }
    return k;
}

/* the texture's image, sampling and function for a draw; 0 when it has none to draw from */
static int texture(GpuImage *im, const GpuConsts *c)
{
    int tfx = c->tex[0] / GPU_TFX & 3, tcc = (c->tex[0] & GPU_TCC) != 0, indexed = (c->tex[0] & GPU_INDEXED) != 0;
    int f = c->tex[0] / GPU_FILTER & 3, linear = f == 1 || (f == 2 && (c->fog[3] & 1));
    int w = im->w > 512 ? 512 : im->w, h = im->h > 512 ? 512 : im->h, fn;

    tex_target = 0;
    im->id = id_open;
    if (im->target) {
        /* a frame drawn into (EU's flip copy): sampled where the GE drew it, in VRAM */
        if (im->kind != GPU_RGBA8) {
            return 0;
        }
        sceGuTexMode(GU_PSM_8888, 0, 0, 0);
        sceGuTexImage(0, 512, 512, BUF_W, VRAM_CACHED + im->vram);
        tex_w = tex_h = 512;
        tex_target = 1;
    } else if (im->texels == NULL) {
        return 0;
    }
    odd[ODD_SIZE] += !tex_target && (im->w > 512 || im->h > 512);
    odd[ODD_HIGHLIGHT] += tfx >= 2;
    odd[ODD_REGION] += c->wrap[0] >= 2 || c->wrap[1] >= 2;
    if (!tex_target && indexed) {
        const uint32_t *row = c->test[3] < pal_n ? pal_rows[c->test[3]] : pal_rows[0];
        void *clut = (void *)(((uintptr_t)sceGuGetMemory(256 * 4 + 12) + 15) & ~(uintptr_t)15); /* (16-byte aligned) */

        memcpy(clut, row, 256 * 4);
        sceGuClutMode(GU_PSM_8888, 0, 0xFF, 0);
        sceGuClutLoad(256 / 8, clut);
        sceGuTexMode(im->bits == 4 ? GU_PSM_T4 : GU_PSM_T8, 0, 0, 0);
        sceGuTexImage(0, 1 << log2up(w), 1 << log2up(h), im->bits == 4 ? im->stride * 2 : im->stride, im->texels);
    } else if (!tex_target) {
        sceGuTexMode(GU_PSM_8888, 0, 0, 0);
        sceGuTexImage(0, 1 << log2up(w), 1 << log2up(h), im->stride / 4, im->texels);
    }
    if (!tex_target) {
        tex_w = 1 << log2up(w);
        tex_h = 1 << log2up(h);
    }
    sceGuTexFlush();
    sceGuTexFilter(linear ? GU_LINEAR : GU_NEAREST, linear ? GU_LINEAR : GU_NEAREST);
    sceGuTexWrap((c->wrap[0] & 1) ? GU_CLAMP : GU_REPEAT, (c->wrap[1] & 1) ? GU_CLAMP : GU_REPEAT);
    /* TFUNC: DECAL is REPLACE; MODULATE (and HIGHLIGHT) the GE's, its colour doubled (bit 16) */
    fn = tfx == 1 ? GU_TFX_REPLACE : GU_TFX_MODULATE | 1 << 16;
    sceGuSendCommandi(0xC9, fn | (tcc ? GU_TCC_RGBA : GU_TCC_RGB) << 8);
    return 1;
}

/* transform mode's matrices: the screen's place back (the viewport and offset of psp_gu_start undone), W 1, and Z
   from 0 to 65535 as through mode's */
static void transform_set(void)
{
    static const ScePspFMatrix4 one = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } };
    static const ScePspFMatrix4 screen = {
        { 2.0f / SCR_W, 0, 0, 0 }, { 0, -2.0f / SCR_H, 0, 0 }, { 0, 0, 1.0f / 32767.5f, 0 }, { -1, 1, -1, 1 }
    };

    sceGuSetMatrix(GU_PROJECTION, &screen);
    sceGuSetMatrix(GU_VIEW, &one);
    sceGuSetMatrix(GU_MODEL, &one);
    sceGuSendCommandf(68, 32767.5f); /* ZSCALE and ZPOS: Z -1 to 1 as 0 to 65535 */
    sceGuSendCommandf(71, 32767.5f);
    /* REGION1 and REGION2, the drawing region: the screen (left at 0, 0, PPSSPP drew some draws and not others) */
    sceGuSendCommandi(0x15, 0);
    sceGuSendCommandi(0x16, (SCR_H - 1) << 10 | (SCR_W - 1));
    sceGuDisable(GU_LIGHTING);
}

/* a draw with Q, in transform mode: S and T scaled from the GS's texture to the GE's */
static void draw_perspective(const GpuPass *p, const GpuDraw *d, float su, float sv, int modulate_a)
{
    ScePspFMatrix4 tm = { { su / (float)tex_w, 0, 0, 0 }, { 0, sv / (float)tex_h, 0, 0 }, { 0, 0, 1, 0 },
                          { 0, 0, 0, 0 } };
    PerspectiveVert *o = sceGuGetMemory(d->count * (int)sizeof(PerspectiveVert));
    int i;

    if (tex_target) {
        /* the GS's texels to the target's pixels, where the picture is on the screen */
        tm.x.x *= (float)pic_w / 640.0f;
        tm.y.y *= (float)SCR_H / 448.0f;
        tm.z.x = (float)pic_x0 / (float)tex_w;
    }

    sceGuTexMapMode(GU_TEXTURE_MATRIX, 0, 0);
    sceGuTexProjMapMode(GU_NORMAL);
    sceGuSetMatrix(GU_TEXTURE, &tm);
    for (i = 0; i < d->count; i++) {
        const GpuVertex *v = &p->v[d->first + i];
        uint32_t rgba = v->rgba, a = (rgba >> 24) * 2;

        o[i].colour = modulate_a ? (rgba & 0xFFFFFFu) | (a > 255 ? 255u : a) << 24 : rgba;
        o[i].s = v->s;
        o[i].t = v->t;
        o[i].q = v->q;
        o[i].x = to_xf(v->x);
        o[i].y = to_yf(v->y);
        o[i].z = v->z * 65535.0f;
    }
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_NORMAL_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_3D, d->count,
                   NULL, o);
    sceGuTexMapMode(GU_TEXTURE_COORDS, 0, 0);
    stat_perspective++;
}

/* the draw's vertices' Q differ by more than a part in 2^16 (less moves a texel of a 512-texel texture by under a
   hundredth: through mode's S / Q at each vertex draws as well) */
static int has_perspective(const GpuPass *p, const GpuDraw *d)
{
    float q0 = p->v[d->first].q, most = fabsf(q0) * (1.0f / 65536.0f);
    int i;

    for (i = 1; i < d->count; i++) {
        if (fabsf(p->v[d->first + i].q - q0) > most) {
            return 1;
        }
    }
    return 0;
}

static void pass(const GpuPass *p)
{
    GpuImage *colour = p->colour, *depth = p->depth;
    int k, i, n, rects, transform = 0;

    if (colour == NULL || !colour->target) {
        return;
    }
    if (depth != NULL && !depth->target) {
        depth = NULL;
    }
    stat_passes++;
    prof_in(PROF_SUBMIT);
    prof_count(PROF_PASSES, 1);
    prof_count(PROF_DRAWS, (uint64_t)p->nd);
    if (async && flips_asked != flips_done && on_screen - colour->vram < (uint32_t)colour->bytes) {
        flip_settle(); /* (the buffer on the screen until the picture asked for is shown) */
    }
    list_begin();
    colour->id = id_open;
    if (depth != NULL) {
        depth->id = id_open;
    }
    sceGuDrawBufferList(GU_PSM_8888, (void *)colour->vram, BUF_W);
    if (depth != NULL) {
        sceGuDepthBuffer((void *)depth->vram, BUF_W);
    }
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_CLIP_PLANES);
    sceGuDisable(GU_DITHER);
    sceGuDisable(GU_FOG);
    for (k = 0; k < p->nd; k++) {
        const GpuDraw *d = &p->d[k];
        const GpuConsts *c = &d->c;
        uint32_t key = d->key, mask = GPU_KEY_MASK(key);
        int tme = (c->tex[0] & GPU_TME) != 0 && d->texture != NULL, fst = (c->tex[0] & GPU_FST) != 0;
        int modulate_a = 0, x0, y0, x1, y1;
        float su = 1.0f, sv = 1.0f;
        Vert *o;

        stat_draws++;
        /* (a list near full drawn, and another begun: the GE keeps its state) */
        list_used += (size_t)d->count * sizeof(PerspectiveVert) + 256 * 4 + 512;
        if (list_used > LIST_BYTES - 64 * 1024) {
            list_end();
            list_begin();
            list_used = (size_t)d->count * sizeof(PerspectiveVert) + 256 * 4 + 512;
            colour->id = id_open;
            if (depth != NULL) {
                depth->id = id_open;
            }
        }
        /* the blend */
        if (key & GPU_KEY_BLEND) {
            unsigned fs = 0, fd = 0;
            int s = factor(GPU_KEY_SRC(key), d->blend_const, &fs), t = factor(GPU_KEY_DST(key), d->blend_const, &fd);

            sceGuEnable(GU_BLEND);
            sceGuBlendFunc(blend_op[GPU_KEY_OP(key) % 3], s, t, fs, fd);
        } else {
            sceGuDisable(GU_BLEND);
        }
        /* Z, the channels written, the alpha test */
        if (depth != NULL) {
            sceGuEnable(GU_DEPTH_TEST);
            sceGuDepthFunc(depth_func[GPU_KEY_ZTST(key)]);
            sceGuDepthMask(key & GPU_KEY_ZWRITE ? 0 : 1);
        } else {
            sceGuDisable(GU_DEPTH_TEST);
            sceGuDepthMask(1);
        }
        sceGuPixelMask((mask & 1 ? 0 : 0xFFu) | (mask & 2 ? 0 : 0xFF00u) | (mask & 4 ? 0 : 0xFF0000u) |
                       (mask & 8 ? 0 : 0xFF000000u));
        if (c->test[2] == GPU_PASS_ALL) {
            sceGuDisable(GU_ALPHA_TEST);
        } else {
            sceGuEnable(GU_ALPHA_TEST);
            sceGuAlphaFunc((c->test[2] == GPU_PASS_PASSING ? alpha_func : alpha_inverse)[c->test[0] & 7],
                           c->test[1], 0xFF);
        }
        odd[ODD_FOG] += (c->tex[0] & GPU_FGE) != 0;
        odd[ODD_FBA] += (c->tex[0] & GPU_FBA) != 0;
        rect_to_screen(d->sx0, d->sy0, d->sx1 - d->sx0, d->sy1 - d->sy0, &x0, &y0, &x1, &y1);
        if (x0 >= x1 || y0 >= y1) {
            continue;
        }
        sceGuSendCommandi(0xD4, y0 << 10 | x0); /* SCISSOR1, SCISSOR2: the first and last pixels */
        sceGuSendCommandi(0xD5, (y1 - 1) << 10 | (x1 - 1));
        /* the texture */
        if (tme && texture(d->texture, c)) {
            sceGuEnable(GU_TEXTURE_2D);
            modulate_a = (c->tex[0] / GPU_TFX & 3) != 1 && (c->tex[0] & GPU_TCC);
            if (!fst) {
                su = (float)(1 << c->tex[1]);
                sv = (float)(1 << c->tex[2]);
            }
        } else {
            sceGuDisable(GU_TEXTURE_2D);
            tme = 0;
        }
        /* the vertices */
        if (tme && !fst && has_perspective(p, d)) {
            if (!transform) {
                transform_set();
                transform = 1;
            }
            draw_perspective(p, d, su, sv, modulate_a);
            continue;
        }
        /* a sprite's rectangle as the GE's sprite, its two corners (gpu_draw.c's first and sixth vertices of six):
           the same edges as the GS's, a third of the vertices */
        rects = (d->flags & GPU_DRAW_RECT) && d->count % 6 == 0;
        n = rects ? d->count / 3 : d->count;
        o = sceGuGetMemory(n * (int)sizeof(Vert));
        for (i = 0; i < n; i++) {
            const GpuVertex *v = &p->v[d->first + (rects ? i / 2 * 6 + (i & 1) * 5 : i)];
            uint32_t rgba = v->rgba;

            if (modulate_a) {
                uint32_t a = (rgba >> 24) * 2;

                rgba = (rgba & 0xFFFFFFu) | (a > 255 ? 255u : a) << 24;
            }
            o[i].x = to_xf(v->x);
            o[i].y = to_yf(v->y);
            o[i].z = v->z * 65535.0f;
            o[i].colour = rgba;
            if (tme && !fst) {
                float q = v->q > 1e-20f ? v->q : 1e-20f;

                o[i].u = v->s / q * su;
                o[i].v = v->t / q * sv;
            } else {
                o[i].u = v->s;
                o[i].v = v->t;
            }
            if (tme && tex_target) { /* (the GS's texels to the target's pixels) */
                o[i].u = (float)pic_x0 + o[i].u * (float)pic_w / 640.0f;
                o[i].v = o[i].v * (float)SCR_H / 448.0f;
            }
        }
        sceGuDrawArray(rects ? GU_SPRITES : GU_TRIANGLES,
                       GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, n, NULL, o);
        stat_sprites += rects ? (unsigned)n / 2 : 0;
    }
    list_end();
    prof_out(PROF_SUBMIT);
}

static void flush(void)
{
    list_end();
}

static const GpuApi psp_api = { image_new, image_free, image_upload, image_download, palettes, pass, flush,
                                image_in_place, image_wait };

/* ---- the start, the picture ---- */

void psp_gu_start(int stretch)
{
    pic_w = stretch ? SCR_W : SCR_H * 4 / 3;
    copies = strcmp(host_render, "native") == 0; /* (its uploads come from a buffer it reuses) */
    pic_x0 = (SCR_W - pic_w) / 2;
    sceGuInit();
    sceGuSetCallback(GU_CALLBACK_FINISH, on_finish);
    if (copies && psp_gu_overlap) {
        SceUID th;

        show_sema = sceKernelCreateSema("shown", 0, 0, 1, NULL);
        th = sceKernelCreateThread("shower", shower, sceKernelGetThreadCurrentPriority() - 2, 0x1000,
                                   PSP_THREAD_ATTR_USER, NULL);
        async = show_sema >= 0 && th >= 0 && sceKernelStartThread(th, 0, NULL) >= 0;
    }
    host_log("gu: %s", async ? "the GE draws beside the CPU, each picture shown as soon as it's drawn"
                             : "each pass waited for as it's given to the GE");
    sceGuStart(GU_DIRECT, start_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_W);
    sceGuDispBuffer(SCR_W, SCR_H, (void *)0, BUF_W);
    sceGuOffset(2048 - SCR_W / 2, 2048 - SCR_H / 2);
    sceGuViewport(2048, 2048, SCR_W, SCR_H);
    sceGuShadeModel(GU_SMOOTH);
    sceGuDepthRange(65535, 0); /* (and the Z kept: all of it) */
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceGuDisplay(GU_TRUE);
    gpu_gs_start(&psp_api);
    gs_host_shot_hook = gpu_gs_shot;
}

int psp_gu_present(int paced)
{
    GpuImage *im;
    uint32_t cleared;
    int x, y, w, h;

    if (!gpu_gs_picture(&im, &x, &y, &w, &h, &cleared) || !im->target) {
        if (async) {
            flip_settle();
        }
        if (paced) {
            prof_in(PROF_WAIT);
            sceDisplayWaitVblankStart();
            prof_out(PROF_WAIT);
        }
        return 0;
    }
    if (async) { /* (the picture before shown first: the game a frame ahead at most) */
        list_end();
        flip_settle();
        on_screen = shown ? shown_at : ~0u;
        shown_at = im->vram + (uint32_t)to_y(y) * BUF_W * 4;
        shown = 1;
        flip_at = shown_at;
        flip_id = id_last;
        flip_paced = paced;
        flips_asked++;
        sceKernelSignalSema(show_sema, 1);
        return 1;
    }
    shown_at = im->vram + (uint32_t)to_y(y) * BUF_W * 4;
    shown = 1;
    sceDisplaySetFrameBuf(VRAM_CACHED + shown_at, BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888,
                          paced ? PSP_DISPLAY_SETBUF_NEXTFRAME : PSP_DISPLAY_SETBUF_IMMEDIATE);
    if (paced) {
        prof_in(PROF_WAIT);
        sceDisplayWaitVblankStart();
        prof_out(PROF_WAIT);
    }
    return 1;
}

int psp_gu_grab(uint32_t *rgb)
{
    uint32_t *rows;
    int i;

    psp_gu_idle();
    if (!shown) {
        memset(rgb, 0, SCR_W * SCR_H * 4);
        return 0;
    }
    rows = stage(SCR_W * SCR_H * 4);
    sceKernelDcacheWritebackInvalidateRange(rows, SCR_W * SCR_H * 4);
    block(shown_at, 0, 0, SCR_W, SCR_H, rows, SCR_W, 0);
    sceKernelDcacheInvalidateRange(rows, SCR_W * SCR_H * 4);
    for (i = 0; i < SCR_W * SCR_H; i++) { /* (the GE's red in the low byte, the picture's high) */
        uint32_t c = rows[i];

        rgb[i] = (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
    }
    return 1;
}

void psp_gu_show(const uint32_t *rgb, int paced)
{
    uint32_t *rows;
    int i;

    psp_gu_idle();
    if (rgb == NULL) { /* the menu closed: its buffer let go */
        if (overlay) {
            vram_give(overlay_at);
            overlay = 0;
        }
        return;
    }
    rows = stage(SCR_W * SCR_H * 4);
    if (!overlay) { /* a buffer of its own while it's shown, if VRAM has room; else over the picture shown */
        overlay = vram_take(BUF_W * SCR_H * 4, &overlay_at);
    }
    if (!overlay && !shown) {
        return;
    }
    for (i = 0; i < SCR_W * SCR_H; i++) {
        uint32_t c = rgb[i];

        rows[i] = 0xFF000000u | (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
    }
    block(overlay ? overlay_at : shown_at, 0, 0, SCR_W, SCR_H, rows, SCR_W, 1);
    sceDisplaySetFrameBuf(VRAM_CACHED + (overlay ? overlay_at : shown_at), BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888,
                          paced ? PSP_DISPLAY_SETBUF_NEXTFRAME : PSP_DISPLAY_SETBUF_IMMEDIATE);
    if (paced) {
        sceDisplayWaitVblankStart();
    }
}

void psp_gu_state(void)
{
    host_log("gu: list %u given last, %u heard finished, %u when the GE was last found idle, one %s; picture %u asked "
             "for, %u shown", (unsigned)id_last, (unsigned)id_done, (unsigned)id_synced, list_open ? "open" : "not open",
             flips_asked, flips_done);
}

void psp_gu_idle(void)
{
    ge_idle();
    flip_settle();
}

unsigned psp_gu_waited(void)
{
    unsigned us = (unsigned)wait_us;

    wait_us = 0;
    return us;
}

void psp_gu_report(void)
{
    int i;

    host_log("gu: %u passes, %u draws (%u with perspective), %u lists kicked; %u sprites", stat_passes, stat_draws,
             stat_perspective, stat_kicks, stat_sprites);
    if (async) {
        host_log("gu: %u pictures shown as drawn; %u waits heard no finish and waited for the GE's end", flips_done,
                 stat_unheard);
    }
    if (copies) {
        host_log("gu: textures copied in, %u KB at the most; %u drawn in place", (unsigned)(own_most >> 10),
                 stat_in_place);
    }
    for (i = 0; i < ODD_N; i++) {
        if (odd[i] != 0) {
            host_log("gu: drawn otherwise than the GS: %s, %u", odd_names[i], odd[i]);
        }
    }
}
