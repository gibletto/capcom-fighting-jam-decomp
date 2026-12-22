/* gs_gpu.h  The GS's primitives as the software renderer keeps them, in batches, handed instead to a GPU renderer:
   each primitive's decoded state, its texture decoded (gs_draw.c's cache, a tile at a time) and its palette. The GS's
   memory stays the host's: what the GPU draws is read back into it when something else reads those pages, and what
   transfers write there is given to the GPU before it draws again. */
#ifndef GS_GPU_H
#define GS_GPU_H

#include "gs.h"

#define GS_TILE 32 /* a decoded texture's tiles, 32 by 32 texels */

/* a texture kept decoded, its texels in rows: a CLUT format's as their indices, a byte each, another's as colours */
typedef struct GSTexture {
    uint32_t tbp, tbw, tpsm, texa; /* texa: the TEXA bits its colours take */
    int w, h;                      /* the texels kept: all that wrapping reaches, in whole tiles */
    int indices;                   /* a byte a texel, or a word */
    void *texels;
    uint32_t *stamp;   /* each tile's when it was decoded, 0 for not yet */
    uint16_t *pages;   /* each tile's two pages (the same twice when it's in one) */
    uint32_t used;     /* when last wanted */
    uint32_t serial;   /* the batch that last wanted it */
    uint8_t *fresh;    /* each tile's: decoded since a renderer last took it */
    int fresh_n;       /* the tiles fresh */
    void *gpu;         /* a renderer's copy */
    uint64_t content;  /* not 0: a transfer's texels, by their data's id (kept whole, never decoded again) */
} GSTexture;

/* a primitive's state, decoded from its registers */
typedef struct GSSetup {
    uint32_t prim;
    int tme, fge, abe, fst, iip;
    /* frame and Z */
    uint32_t fbp, fbw, fpsm, fbmsk;
    uint32_t zbp, zpsm, zmsk, zmax;
    int scax0, scax1, scay0, scay1;
    int ofx, ofy;
    /* tests */
    int ate, atst, aref, afail, date, datm, zte, ztst;
    /* blend */
    int ba, bb, bc, bd, bfix, pabe, colclamp, fba;
    int dthe;
    int dimx[4][4];
    uint8_t fog_r, fog_g, fog_b;
    /* texture */
    uint32_t tbp, tbw, tpsm, tw, th, tcc, tfx, cpsm, csa;
    int wms, wmt, minu, maxu, minv, maxv;
    int mmag, mmin, lcm, l, k;
    int lin_fixed; /* bilinear (1) or not (0) whatever the level of detail, or -1 when it decides */
    int ta0, ta1, aem;
    const uint16_t *clut; /* the CLUT buffer as it was when the primitive came */
    /* the texture decoded (gs_draw.c's tex_find): its colours, or its indices and their colours (pal, the batch's
       palette 'palette'); NULL to read the memory */
    const uint32_t *tex32, *pal;
    const uint8_t *tex8;
    int tex_w;
    struct GSTexture *texture;
    int palette;
} GSSetup;

/* s decoded from the state st a primitive draws with, as gs_draw does it (its texture left to find) */
void gs_draw_setup(GSSetup *s, const GSDrawState *st);

/* a primitive kept in a batch */
typedef struct {
    int type;
    GSSetup s;
    GSVertex v[3];
    int y0, y1, cost; /* the rows it may draw, and a guess at its work in each */
} GSPrim;

/* a GPU renderer: the batches drawn by it rather than by the software renderer */
typedef struct {
    /* draws n primitives in order, their palettes (GSSetup's palette) palettes[0] to palettes[npal - 1] */
    void (*draw)(const GSPrim *p, int n, const uint32_t (*palettes)[256], int npal);
    /* what it drew in pages ps written into gs_mem */
    void (*read_back)(const GSPages *ps);
    /* pages ps of gs_mem written by something else since it drew there: to be taken before it draws again */
    void (*written)(const GSPages *ps);
    /* a texture given up: its copy let go */
    void (*texture_gone)(GSTexture *t);
} GSRenderer;

/* the renderer the batches go to, or NULL for the software renderer's threads */
extern const GSRenderer *gs_renderer;

/* a rectangle of a buffer: bp in blocks, bw in 64-pixel units */
typedef struct {
    uint32_t bp, bw, psm;
    int x, y, w, h;
} GSArea;

/* the main read circuit's picture (circuit 2's, or 1's if 2 is off): where it's read from. The primitives kept are
   drawn first, and what the CPU wrote since is given to the renderer. 0 when nothing is shown */
int gs_display_area(const GSCrtc *crtc, GSArea *a);
/* the same from the registers alone (gs_setup.c) */
int gs_crtc_area(const GSCrtc *crtc, GSArea *a);
/* gs_host.c: the read circuits' registers, as the game last wrote them */
void gs_host_crtc(GSCrtc *crtc);

#endif
