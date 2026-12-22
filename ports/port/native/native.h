/* native.h  What port/native's copies of the foundation library's drawing modules call in place of the GS packets
   they built (NATIVE.md 5): the native queue. A call is recorded in the host's list for the frame being built
   (native_queue.c); the next packet the game queues, or the frame's send, first queues a one-tag marker for those
   recorded since the last, so the DMA queue keeps its order. flPS2DmaSend's chain meets the markers where the packets
   would have been and runs their commands straight into the GS side (gs_commands): no packet bytes, no parse. */
#ifndef NATIVE_H
#define NATIVE_H

/* (the game's files have no stdint.h, and the prefix makes their long 64 bits) */
#ifdef PORT_PREFIX_H
typedef unsigned long native_u64;
#else
typedef unsigned long long native_u64;
#endif
typedef unsigned int native_u32;

/* GS register reg (SCE_GS_PRIM, SCE_GS_RGBAQ, SCE_GS_XYZ2, SCE_GS_TEX0_1...) set to value, as a packet's A+D would:
   the register file, the vertex queue and its kicks are the GS path's (gs_gif.c), so a primitive is the one the GS
   would draw */
void native_reg(int reg, native_u64 value);

/* the same, now rather than in the frame's queue: as a packet sent straight to the GIF at the vertical blank
   (flPS2SwapDBuff's), after what the GS side was sent before */
void native_reg_now(int reg, native_u64 value);

/* a vertex of native_prim's: its RGBAQ, ST and UV values where its flags (gs.h's GS_V_RGBAQ, GS_V_ST, GS_V_UV) say
   they're written, and its XYZ2 */
typedef struct NativeVertex {
    native_u32 flags;
    native_u32 uv;
    native_u64 rgbaq;
    native_u64 st;
    native_u64 xyz;
} NativeVertex;
#define NATIVE_V_RGBAQ 1u
#define NATIVE_V_ST 2u
#define NATIVE_V_UV 4u

/* a sprite, line or triangle: as native_reg's PRIM set to prim, then each of its n vertices' registers, its XYZ2
   last; one command in the queue, which the GS side draws whole */
void native_prim(native_u64 prim, int n, const NativeVertex *v);

/* a quad as native_reg's PRIM, TEX0_1 and RGBAQ set to prim, tex0 and rgbaq, then ST and XYZ2 set to st[i] and
   xyz[i] for each of its 4 corners: one command in the queue, which the GS side draws whole */
void native_quad(native_u64 prim, native_u64 tex0, native_u64 rgbaq, const native_u64 st[4], const native_u64 xyz[4]);

/* a host-to-VRAM transfer, as BITBLTBUF (dbp, dbw, dpsm), TRXPOS (x, y) and TRXREG (w, h) set one up: the texels at
   src, rows of w packed as the transfer sends them (4-bit texels two to a byte), copied now, so src may go as soon
   as this returns */
void native_load_image(native_u32 dbp, native_u32 dbw, native_u32 dpsm, int x, int y, int w, int h, const void *src);
/* the same, its qwc quadwords of texels left at src and read when the frame's queue is sent, as a REF tag's are: the
   game's memory, which it keeps as it is until then */
void native_load_image_ref(native_u32 dbp, native_u32 dbw, native_u32 dpsm, int x, int y, int w, int h, const void *src,
                          native_u32 qwc);
/* the same, the texels named by key (0: none), which stands for them: the same key, the same texels (the sink's
   GSNative key) */
void native_load_image_ref_key(native_u32 dbp, native_u32 dbw, native_u32 dpsm, int x, int y, int w, int h,
                              const void *src, native_u32 qwc, native_u64 key);
/* flps2dma.c's: flPS2VIF1MakeLoadImage's transfers through native_load_image_ref_key, in its pieces, each named by
   key */
void flPS2NativeLoadImage(unsigned int data_ptr, unsigned int size, short dbp, short dbw, short dpsm, short x, short y,
                          short w, short h, native_u64 key);

/* flps2vram.c's: texture th's texels in its system copy written other than through flps2vram.c (a movie's frame):
   its loads' key changes */
void flPS2NativeTextureWritten(unsigned int th);

/* The host's textures, by the game's handles (NATIVE.md 7): what's sent to VRAM, said by whose texels they are,
   so the GS side draws a texture from its own copy of them, not from GS memory.
   Texture or palette id (1 + its number, plus FL_TEXTURE_MAX for a palette)'s level lv, tw by th texels of psm at
   VRAM block tbp: the rectangle (x, y, rw, rh) of it sent from src, its rows packed (4-bit texels two to a byte).
   key: the texels' key when src is its system copy whole (flPS2NativeTexelKey), or when it's a part of it and the
   host's copy has the rest (native_tex_has), else 0. carry: the texels copied
   into the queue now, for a source that changes before the frame's queue is sent (else read then, as a REF's).
   src NULL: texels the host doesn't take (the movie's frames, drawn from GS memory until it has its own path): none
   to draw from until sent whole. */
void native_tex_sent(native_u32 id, int lv, native_u32 psm, native_u32 tbp, int tw, int th, int x, int y, int rw,
                     int rh, const void *src, native_u64 key, int carry);
/* a movie's frame, w by h of 32-bit texels, texture id's only level: drawn from rows as they are (each of w and
   NATIVE_FRAME_PAD texels, NATIVE_FRAME_PAD rows more after the last), which stay as they are until the next is sent */
#define NATIVE_FRAME_PAD 8
void native_tex_frame(native_u32 id, native_u32 tbp, int w, int h, const void *rows, native_u64 key);
/* a Sofdec frame's buffmt when it's such rows (cri_host.c's, with movie_ahead): in the 8 bits an enum has on the
   3DS */
#define NATIVE_SFD_ROWS 0x80
/* the next TEX0 written names texture tex and palette pal (ids as above; 0: none) */
void native_tex_bind(native_u32 tex, native_u32 pal);
/* whether the host's copy of id's level 0, as the queue leaves it, has the texels key names (a send's key, 0:
   none): the game's side's record of what it sent (none of it in the state) */
int native_tex_has(native_u32 id, native_u64 key);
/* native_tex_sent's, for a texture sent again because the host's copy hasn't its texels (flPS2NativeResync) */
void native_tex_resent(native_u32 id, int lv, native_u32 psm, native_u32 tbp, int tw, int th, const void *src,
                       native_u64 key);

/* flps2vram.c's: each texture and palette in VRAM whose texels the host's copy hasn't (native_tex_has) sent again
   whole from its system copy: as each frame's drawing starts (frames run with nothing sent), and at a load, all of
   them, straight to the host (the copies aren't in the state, and the queue the load left may draw from them) */
void flPS2NativeResync(void);
/* flSFD.c's: texture number no's movie frame, in its system copy in Sofdec's layout, sent again by key */
void flSfdNativeResent(int no, native_u64 key);
/* texture th's level 0 key (flPS2NativeTexelKey) */
native_u64 flPS2NativeKey(unsigned int th);
/* the last version given (texel_ver_next): a key past it came from frames a load went back from */
native_u32 flPS2NativeVerLast(void);

/* flps2d3d.c's: a clay material's texture and palette (ids as native_tex_bind's, 0: none) named in its packet's DMA
   tag, whose two VIF codes are MARKs: NATIVE_VIF_BIND_TEX | the texture, then NATIVE_VIF_BIND_PAL | the palette (gs.h's
   GS_VIF_BIND_TEX and GS_VIF_BIND_PAL); its strips are drawn from them */
#define NATIVE_VIF_BIND_TEX 0x07C10000u
#define NATIVE_VIF_BIND_PAL 0x07C20000u

/* flps2dma.c's: a marker's VIF codes, NATIVE_MARK and the place of its run (gs.h's GS_MARK) */
#define NATIVE_MARK 0x004ECF1Au
/* commands recorded since the last marker (0: none); and those closed into a run, and its marker made: the tag's
   address, an end tag asking for an interrupt, for the DMA queue */
int native_queue_open(void);
native_u32 native_queue_close(void);
/* the frame's queue sent: the list starts again */
void native_queue_sent(void);
/* native_gs.c's: the queue's lists in the state, and its report */
void native_queue_state(void);
void native_queue_report(void);

#ifdef GS_H
/* a marker's run: the commands of the run at at, n words (NULL: none, a marker from before a load or of no run) */
const uint32_t *native_queue_run(uint32_t at, size_t *n);
/* an unseen frame's run, n words at w: only what leaves memory as a seen frame's run would, handed to run in pieces
   (the textures sent, and the transfers to VRAM with their registers); nothing drawn */
void native_queue_unseen(const uint32_t *w, size_t n, void (*run)(const uint32_t *w, size_t n));
/* native_clay.c's: a VU1 program, the game's Vu1Code_ array (its name less that), for the walk; and the walk in
   place of VIF1 and VU1 */
void native_clay_program(const char *name, const void *blob, uint32_t size);
void native_clay_start(void);
#endif

#endif
