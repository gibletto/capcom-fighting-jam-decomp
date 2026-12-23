/* clay_xform.h  A clay's transforms on the host (NATIVE.md S2): what VU1's program for a shader did to the clay's
   strips, from the matrix packet, the material and a strip's vertices as they lie in the clay heap to the GPU's
   triangles, those the GS would have drawn, in its order. The arithmetic is the programs' to the bit (gs/vu1_c.c's),
   NEON doing four lanes at once where that gives the same bits; the vertices then as gpu_draw.c's vertices()
   makes them. */
#ifndef CLAY_XFORM_H
#define CLAY_XFORM_H

#include <stdint.h>

#include "gpu_gs.h"

/* a quadword, as VU1's VF */
typedef union ClayQ {
    float f[4];
    uint32_t u[4];
    int32_t i[4];
} ClayQ;

/* the GS's view of the strips (from XYOFFSET and ZBUF, as gpu_draw.c's GSSetup has them): x = ((X - ofx) * scale)
   / 16 + 0.5, the same for y; z = min(Z, zmax) * zscale */
typedef struct ClayView {
    int ofx, ofy, scale;
    uint32_t zmax;
    float zscale;
} ClayView;

/* a strip packet's triangles: nt of them, three corners each in x, among the nv vertices v (a strip's each once, the
   triangles that share them naming it again). Not every vertex need be a triangle's */
typedef struct ClayTris {
    GpuVertex *v;
    uint16_t *x;
    int nv, nt;
} ClayTris;

/* a clay chain's, across its strip packets; zeroed at its start: the two vertices last transformed, which the next
   strip's first triangles join, the clip flags (the last vertices' judgements, which a vertex's ADC takes in), and
   what the program kept from the packet of GS data before (the material's colour) */
typedef struct ClayCarry {
    GpuVertex held[2]; /* the older first */
    uint32_t clip;
    ClayQ material;
    ClayQ clip_stage[9]; /* a clipper's last three vertices: ST, colour and clip-space position, the newest first */
} ClayCarry;

/* the program for a microcode, named as the game's array less Vu1Code_ ("0010_0002"): an index for the calls below,
   -1 if there's none yet */
int clay_xform_find(const char *name);
/* a program: how it shades (CLAY_CLIPPER: with triangles off the guard band cut), and what's where in its packets */
enum { CLAY_UNLIT, CLAY_MATERIAL, CLAY_UNTEXTURED, CLAY_UNTEXTURED_MATERIAL, CLAY_CLIPPER };
typedef struct ClayProgram {
    const char *name;
    int kind, in_qw, faded, tex, fan; /* faded: the fade (a clipper's light) the matrix packet's first quadword, its
                                         matrices after; tex: where the texture matrix starts in it (0: none); fan:
                                         a clipper's fan matrix */
    void (*material)(ClayQ *colour, const ClayQ *m, const ClayQ *data); /* one colour a material, or NULL */
} ClayProgram;
const ClayProgram *clay_xform_program(int prog);
/* its vertices' quadwords in the clay heap */
int clay_xform_in_qw(int prog);
/* the most vertices, and corners, clay_xform_strip puts out for a strip of n */
int clay_xform_room(int prog, int n);
int clay_xform_corners(int prog, int n);

/* a packet of GS data (header x not 1): in its NLOOP quadwords after giftag, then what the program keeps */
void clay_xform_header(int prog, ClayCarry *c, const ClayQ *in, const ClayQ *giftag);

/* a strip packet: its n vertices at in (16-byte aligned, clay_xform_in_qw quadwords each), m the matrix packet's
   quadwords from data memory's quadword 1 on (what MSCAL 0 loads its matrices from), giftag the strip's GIF tag.
   out takes the triangles in the GS's order (a clipper's fans before the strip's own), its v and x with room for
   clay_xform_room's vertices and clay_xform_corners' corners */
void clay_xform_strip(int prog, ClayCarry *c, const ClayView *view, const ClayQ *m, const ClayQ *in, int n,
                      const ClayQ *giftag, ClayTris *out);

/* the kernels' output drawn (native_gs.c): the setup for st as the native renderer has it, and the view its vertices
   are made in; then the triangles t, made in that view, drawn as the GS path draws the strip packet they're from */
const GSSetup *native_clay_setup(const GSDrawState *st, ClayView *view);
void native_clay_strip(const GSDrawState *st, const ClayView *view, const ClayTris *t);
/* native_mesh.c: the strips at chain (a material's, the DMA tags its packet calls) drawn as one mesh, m the matrix
   packet's quadwords and material what the program keeps of the material: 0 when they aren't a mesh's, for the
   packets to be taken as they come */
int native_mesh_draw(const uint32_t *chain, int prog, const ClayQ *m, const ClayQ *material);
void native_mesh_report(void);
/* the size bytes at p written with a clay's packets; the clays moved; a frame sent; and the
   meshes' start, before any state is saved */
void native_mesh_written(const void *p, uint32_t size);
void native_mesh_moved(void);
void native_mesh_frame(void);
void native_mesh_start(void);
/* the walker's (native_clay.c): native_mesh_draw with the program, matrices and material as VIF1's words left them */
int native_clay_chain(const uint32_t *chain);
/* the setup native_clay_setup made drawn with next: its pass begun, its texture in *texture; 0 when it draws nothing */
int native_mesh_pass(GpuImage **texture);

/* CFJ_CLAY_DRAW=1 (vu1_run.c), a test: a strip packet of n vertices v from a program with a kernel drawn from the
   kernel's triangles instead; whether it was taken so (drawn, or nothing when the GS draws nothing) */
int clay_draw_strip(const GSVertex *v, int n, const unsigned char *kick, const GSDrawState *st);

#endif
