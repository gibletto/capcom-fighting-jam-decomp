/* The host's Graphics Synthesizer: the DMA chains, VIF1 and GIF streams the foundation library builds, run into a
   GS of the host's. Its local memory keeps the GS's page and block layouts, so that what the game uploads, draws and
   reads back in one format and reads in another comes out as it does on the PS2. The software reference renderer
   (gs_draw.c) draws into it; the platforms' renderers take the same primitives. */
#ifndef GS_H
#define GS_H

#include <stddef.h>
#include <stdint.h>

#define GS_MEM_SIZE 0x400000 /* 4 MB */

/* the pixel formats (PSM) */
enum {
    GS_PSMCT32 = 0x00,
    GS_PSMCT24 = 0x01,
    GS_PSMCT16 = 0x02,
    GS_PSMCT16S = 0x0A,
    GS_PSMT8 = 0x13,
    GS_PSMT4 = 0x14,
    GS_PSMT8H = 0x1B,
    GS_PSMT4HL = 0x24,
    GS_PSMT4HH = 0x2C,
    GS_PSMZ32 = 0x30,
    GS_PSMZ24 = 0x31,
    GS_PSMZ16 = 0x32,
    GS_PSMZ16S = 0x3A,
};

/* the registers, by their GIF address */
enum {
    GS_PRIM = 0x00,
    GS_RGBAQ = 0x01,
    GS_ST = 0x02,
    GS_UV = 0x03,
    GS_XYZF2 = 0x04,
    GS_XYZ2 = 0x05,
    GS_TEX0_1 = 0x06,
    GS_TEX0_2 = 0x07,
    GS_CLAMP_1 = 0x08,
    GS_CLAMP_2 = 0x09,
    GS_FOG = 0x0A,
    GS_XYZF3 = 0x0C,
    GS_XYZ3 = 0x0D,
    GS_TEX1_1 = 0x14,
    GS_TEX1_2 = 0x15,
    GS_TEX2_1 = 0x16,
    GS_TEX2_2 = 0x17,
    GS_XYOFFSET_1 = 0x18,
    GS_XYOFFSET_2 = 0x19,
    GS_PRMODECONT = 0x1A,
    GS_PRMODE = 0x1B,
    GS_TEXCLUT = 0x1C,
    GS_SCANMSK = 0x22,
    GS_MIPTBP1_1 = 0x34,
    GS_MIPTBP1_2 = 0x35,
    GS_MIPTBP2_1 = 0x36,
    GS_MIPTBP2_2 = 0x37,
    GS_TEXA = 0x3B,
    GS_FOGCOL = 0x3D,
    GS_TEXFLUSH = 0x3F,
    GS_SCISSOR_1 = 0x40,
    GS_SCISSOR_2 = 0x41,
    GS_ALPHA_1 = 0x42,
    GS_ALPHA_2 = 0x43,
    GS_DIMX = 0x44,
    GS_DTHE = 0x45,
    GS_COLCLAMP = 0x46,
    GS_TEST_1 = 0x47,
    GS_TEST_2 = 0x48,
    GS_PABE = 0x49,
    GS_FBA_1 = 0x4A,
    GS_FBA_2 = 0x4B,
    GS_FRAME_1 = 0x4C,
    GS_FRAME_2 = 0x4D,
    GS_ZBUF_1 = 0x4E,
    GS_ZBUF_2 = 0x4F,
    GS_BITBLTBUF = 0x50,
    GS_TRXPOS = 0x51,
    GS_TRXREG = 0x52,
    GS_TRXDIR = 0x53,
    GS_HWREG = 0x54,
    GS_SIGNAL = 0x60,
    GS_FINISH = 0x61,
    GS_LABEL = 0x62,
};

/* a field of a 64-bit register */
#define GS_BITS(v, lo, n) ((uint32_t)(((v) >> (lo)) & ((1ULL << (n)) - 1)))

/* one context's drawing registers */
typedef struct {
    uint64_t tex0, clamp, tex1, xyoffset, miptbp1, miptbp2, scissor, alpha, test, fba, frame, zbuf;
} GSContext;

/* a vertex as the GS keeps it */
typedef struct {
    uint32_t x, y; /* 12.4, before XYOFFSET */
    uint32_t z;
    uint8_t r, g, b, a, f;
    float s, t, q;
    uint16_t u, v; /* 10.4 */
} GSVertex;

/* the state a primitive draws with: the context's registers and the shared ones it reads */
typedef struct {
    uint32_t prim;           /* PRIM's (or PRMODE's) bits, with the primitive type */
    const GSContext *ctx;
    uint64_t texa, fogcol, dthe, dimx, colclamp, pabe;
} GSDrawState;

typedef struct {
    GSContext ctx[2];
    uint64_t prim, prmode, prmodecont, texclut, scanmsk, texa, fogcol, dimx, dthe, colclamp, pabe;
    uint64_t bitbltbuf, trxpos, trxreg, trxdir, signal, finish, label;
    GSVertex vtx;            /* the vertex being built */
    float internal_q;        /* PACKED ST's Q, until RGBAQ takes it */
    GSVertex queue[3];
    int queue_n;             /* vertices in the queue */
    int strip_n;             /* vertices since PRIM, for the strips' and fans' first primitive */
    /* the transfer under way */
    int trx_x, trx_y, trx_active;
    uint16_t clut[512];      /* the CLUT buffer: 16-bit colours, or 32-bit ones' low halves then their high halves */
    uint32_t cbp[2];         /* CBP0, CBP1 */
    uint32_t clut_gen;       /* bumped each time a load changes the CLUT buffer */
} GSState;

extern GSState gs;
extern uint8_t gs_mem[GS_MEM_SIZE];

/* the primitive types */
enum { GS_POINT, GS_LINE, GS_LINESTRIP, GS_TRI, GS_TRISTRIP, GS_TRIFAN, GS_SPRITE, GS_PRIM_INVALID };

/* gs_mem.c: a pixel of buffer bp (in 256-byte blocks), bw (in 64-pixel units), format psm */
uint32_t gs_read_pixel(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y);
/* an n by n tile of buffer bp (bw, psm) from (x0, y0), whole blocks (x0, y0 and n multiples of 32), each pixel as
   gs_read_pixel gives it: a byte for T8, T4, T8H, T4HL and T4HH, a word for the others; rows stride pixels apart */
void gs_read_tile(uint32_t bp, uint32_t bw, uint32_t psm, int x0, int y0, int n, void *out, int stride);
/* builds the tables gs_write_row, gs_read_tile and gs_fill_row take: before gs_fill_row is called on several
   threads at once (the others build them themselves) */
void gs_mem_tables(void);
/* n pixels of row y from x into out, as gs_read_pixel gives each */
void gs_read_row(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int n, uint32_t *out);
/* n pixels of row y from x set to value, as gs_write_pixel sets each (x + n at most 2048) */
void gs_fill_row(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int n, uint32_t value);
void gs_write_pixel(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, uint32_t value);
uint32_t gs_pixel_bits(uint32_t psm);
/* where a pixel starts in the memory, in 4-bit units (its byte's address twice, and 1 for a high half) */
uint32_t gs_pixel_nibble(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y);
/* n pixels of row y from x, from a transfer's packed bytes (4-bit pixels two a byte, so n even; 24-bit in three) */
void gs_write_row(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, const uint8_t *p, int n);

/* gs_gif.c */
void gs_reset(void);
void gs_write_reg(int reg, uint64_t value);
/* runs a DMA chain from tag on VIF1 (channel 1) or the GIF (channel 2); tte sends VIF1 the tags' VIF codes, tie
   stops the chain at a tag asking for an interrupt */
void gs_dma_chain(int channel, const void *tag, int tte, int tie);
/* the native queue's marker (port/native/native_queue.c, NATIVE.md 5): a DMA tag whose VIF codes are GS_MARK
   (a NOP) and the place of a run of commands; VIF1 meeting one hands the place to gs_mark, which runs them */
#define GS_MARK 0x004ECF1Au
/* a VIF MARK whose NUM is GS_VIF_BIND_TEX or GS_VIF_BIND_PAL: the texture or palette (the native renderer's ids) a clay
   material's strips are drawn from, the palette's coming second (native.h's NATIVE_VIF_BIND_TEX) */
#define GS_VIF_BIND_TEX 0xC1u
#define GS_VIF_BIND_PAL 0xC2u
extern void (*gs_mark)(uint32_t at);
/* the commands, a list of words: GS_CMD_REG | n and n words, n / 3 registers written in turn as an A+D would, each
   its number and its value's low and high words; GS_CMD_DATA | n and n words, a transfer's data as its IMAGE packet's (n a multiple of 4); GS_CMD_REF | n
   and a pointer's low and high words, the same data where it lies (as a REF tag's); GS_CMD_KEY and a key's low and
   high words, for the next transfer (GSNative's key); GS_CMD_QUAD and GS_QUAD_WORDS words, PRIM's, TEX0_1's and
   RGBAQ's values, then each of 4 corners' ST and XYZ2 (low and high words each), as written one by one */
#define GS_CMD_REG 0x01000000u
#define GS_CMD_DATA 0x02000000u
#define GS_CMD_REF 0x03000000u
#define GS_CMD_KEY 0x04000000u
#define GS_CMD_QUAD 0x05000000u
#define GS_QUAD_WORDS 22
/* GS_CMD_PRIM | n and n words: a sprite, line or triangle, PRIM's value and then each vertex its registers would
   have set: GS_V_ flags, then RGBAQ's low and high words, ST's two and UV's one where they say, then XYZ2's two */
#define GS_CMD_PRIM 0x08000000u
#define GS_V_RGBAQ 1u
#define GS_V_ST 2u
#define GS_V_UV 4u
/* the host's own (the native renderer's, by the game's texture handles): GS_CMD_TEX | n and GS_TEX_WORDS words, a
   texture's or palette's texels sent to VRAM (native.h's native_tex_sent), then n words of them when they're
   carried (0: they're where its pointer says, read when it runs); GS_CMD_BIND and two words, the texture and the
   palette the next TEX0 names (native_tex_bind) */
#define GS_CMD_TEX 0x06000000u
#define GS_TEX_WORDS 10
/* in a GS_CMD_TEX's level word: one of the pieces of whole rows the pipe cut a send into, and one after the first
   (the rows that go on from the GS_CMD_TEX before it) */
#define GS_TEX_CUT 0x10000u
#define GS_TEX_ON 0x20000u
/* and a movie's frame, drawn from its rows where they are (native.h's native_tex_frame) */
#define GS_TEX_FRAME 0x40000u
#define GS_CMD_BIND 0x07000000u
#define GS_CMD_KIND 0xFF000000u
#define GS_CMD_ARG 0x00FFFFFFu
/* runs n words of them, after what was sent before (through the pipe when it's on) */
void gs_commands(const uint32_t *w, size_t n);
/* the FINISH writes found since it was last asked (for the GS interrupt at a chain's end) */
int gs_finish_taken(void);
/* sends VIF1 or the GIF qwc quadwords at p (normal mode) */
void gs_dma_normal(int channel, const void *p, int qwc);
/* GIF data, path 1 to 3: qwc quadwords; the GIF keeps its place between calls (an IMAGE may span DIRECTs) */
void gs_gif(const uint32_t *qw, int qwc);
/* PATH1: the packet XGKICK sends from VU1's data memory at quadword qaddr */
void gs_gif_path1(const uint8_t *vu_mem, uint32_t qaddr);
/* reads back qwc quadwords of the local-to-host transfer set up (TRXDIR 1) */
void gs_read_back(void *dst, int qwc);
/* the D?_CHCR value a chain leaves: its last tag's top half, and the mode */
extern uint32_t gs_dma_last_tag;
/* VIF1's MSCAL: runs the VU1 program at addr (in 8-byte units) over VU1's data memory */
extern uint8_t gs_vu1_data[0x4000], gs_vu1_code[0x4000];
void gs_vu1_run(uint32_t addr, uint32_t top, uint32_t itop);
/* the game's programs, known by their code (a Vu1Code_ array: name, the array, its size); MPG marks the code
   memory changed */
void gs_vu1_program(const char *name, const void *blob, uint32_t size);
extern int gs_vu1_code_dirty;
/* how VU1 runs: interpreted, as C (interpreted where there is no C), or both and compared (--vu1) */
enum { GS_VU1_INTERP, GS_VU1_C, GS_VU1_CHECK };
extern int gs_vu1_mode;
extern int gs_vu1_four_check; /* --vu1-four-check: each strip packet run with all its vertices and its last four, the
                                 two compared (vu1_run.c's last_four) */
/* the programs' calls, as C or interpreted, and the check's mismatches, to the log */
void gs_vu1_report(void);
/* the whole transfers kept, logged */
void gs_trx_report(void);
/* the room the kept transfers (16 MB at the start) and the decoded textures (64 MB) may take: less on the 3DS */
void gs_trx_room(size_t bytes);
void gs_draw_room(size_t bytes);

/* the GS's costs, for --gs-prof: the time in each part (the parse is the DMA, VIF and GIF walk and the registers;
   the draw, the reference renderer's; VU1, its programs' own, C or interpreted, their XGKICKs' walk being the
   parse's; the transfers, images into the GS's memory; UNPACK, the clays' data into VU1's memory; the GPU, a GPU
   renderer's own: the batches handed to it, read back), timed when the host sets gs_clock (nanoseconds) */
enum { GS_PROF_NONE, GS_PROF_PARSE, GS_PROF_DRAW, GS_PROF_VU1, GS_PROF_TRX, GS_PROF_UNPACK, GS_PROF_GPU, GS_PROF_N };
typedef struct {
    uint64_t ns[GS_PROF_N];
    uint32_t chains, tags, qwords, prims, vertices, mscal, kicks, trx_bytes, unpack_words, clock_reads;
    uint32_t pixels, texels, blends; /* the pixels drawn inside the scissor, those textured, those blended */
    uint32_t batches;                /* the kept primitives drawn on the threads, so many times */
} GSProfile;
/* a variable each thread has its own of; on the PSP one (one core, no gs_pipe), its compiler's thread-locals being
   library calls */
#ifdef PSP
#define GS_THREAD_OWN
#else
#define GS_THREAD_OWN __thread
#endif
extern GS_THREAD_OWN GSProfile gs_prof; /* each thread's own (the GS side's thread's, with gs_pipe) */
extern uint64_t (*gs_clock)(void);
int gs_prof_enter(int part);
void gs_prof_leave(int prev);
/* this thread's counts added into *into, and started again */
void gs_prof_take(GSProfile *into);

/* gs_draw.c: the software reference renderer */
void gs_draw(int type, const GSVertex *v, const GSDrawState *st);
/* the threads it draws on (--gs-threads): 1 draws each primitive as it comes; more keep them and draw them on
   that many threads at once, with the same result; 0, the default, as many as the machine has, up to 16 */
extern int gs_threads;
/* the GS's 8 KB pages, as a set */
typedef struct {
    uint64_t bits[8];
} GSPages;
/* adds the pages a rectangle of buffer bp (bw, psm) lies in */
void gs_pages(GSPages *p, uint32_t bp, uint32_t bw, uint32_t psm, int x0, int y0, int x1, int y1);
/* the primitives kept drawn first, if a read (or write) of pages p needs them done */
void gs_draw_touch(const GSPages *p, int write);
/* when pages p were last written, as a count that only grows (not with gs_plain's drawing) */
uint32_t gs_draw_stamp(const GSPages *p);
/* the primitives kept drawn */
void gs_draw_flush(void);
/* a transfer from the host done into the rectangle (x, y, w, h) of buffer bp (bw, psm), its data's id (not 0) */
void gs_draw_transferred(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y, int w, int h, uint64_t id);
/* the primitives kept drawn, and all a GPU renderer drew read back into gs_mem */
void gs_draw_sync(void);
/* the state (port/state): the GS side's lists, and the caches made to follow a load */
void vu1_run_state(void);
void gs_draw_loaded(void);
/* a check of the GPU renderers' bookkeeping (--gs-renderer shadow): the batches go to a stand-in GPU, whose memory
   is a copy of gs_mem it draws into with the software renderer and whose textures are its own copies, taken only
   from the tiles marked fresh; what gs_mem has stale is overwritten until it's read back. Its pictures and hashes
   match --gs-plain's when the bookkeeping is right */
void gs_draw_shadow(void);
void gs_load_clut(uint64_t tex0);

/* the native renderer (port/native/native_gs.c, NATIVE.md 6), when set: the primitives, the transfers' data and
   the pixels CLUT loads and read-backs take go to it, not to gs_draw.c and GS memory's layout */
typedef struct {
    void (*kick)(int type, const GSVertex *v, const GSDrawState *st);
    void (*trx_start)(void); /* TRXDIR written: gs's BITBLTBUF, TRXPOS, TRXREG and TRXDIR say what */
    void (*trx_data)(const uint8_t *p, int n); /* a host-to-local transfer's next bytes; it clears trx_active */
    uint32_t (*pixel)(uint32_t bp, uint32_t bw, uint32_t psm, int x, int y);
    void (*flush)(void); /* the frame's drawing handed on (gs_draw_flush) */
    /* the surface at bp's version, changed by each write to it (0: none): a CLUT load from one unchanged is
       skipped */
    uint64_t (*version)(uint32_t bp);
    /* the next transfer's texels named by key (not 0), as the module that sent them knows them: the same key, the
       same texels (NULL: none taken) */
    void (*key)(uint64_t key);
    /* a triangle strip's n vertices, kick[i] (i from 2 on) set where vertex i completes a triangle drawn, as kick
       would take them in turn (NULL: kick does) */
    void (*strip)(const GSVertex *v, int n, const unsigned char *kick, const GSDrawState *st);
    /* the pixels of the buffer at bp as psm's (32 or 16 bits), rows of *w, *h rows, for a CLUT load to read
       straight (NULL: none there, or not as psm's; pixel then) */
    const uint8_t *(*pixels)(uint32_t bp, uint32_t psm, int *w, int *h);
    /* the memory as the transfers left it, before it's read whole (gs_draw_sync): what the sink kept elsewhere in
       place of a transfer's texels written in (NULL: nothing kept) */
    void (*settle)(void);
    /* a GS_CMD_TEX's words (after its head) and its texels (data: carried, else at its pointer); a GS_CMD_BIND's
       two */
    void (*tex)(const uint32_t *w, const uint8_t *data);
    void (*bind)(uint32_t tex, uint32_t pal);
} GSNative;
extern const GSNative *gs_native;
/* frames run again (netplay's corrections): their primitives not drawn on the GS side, in order with what was sent;
   transfers, registers and VU1 as ever, so the GS's memory and the state are what a drawn run leaves. With the native
   renderer (whose textures are the host's copies, and which keeps nothing of the GS in the state) their sends are
   walked for their tags alone (gs_sends_off): the channel's tags and interrupts as ever, no VIF1, VU1 or GIF work, and
   of the markers' runs and the registers written directly only the textures sent and the transfers to VRAM
   (native_queue_unseen), so the registers stay as the last frame drawn left them, in order with its sends */
extern int gs_nodraw;
extern int gs_sends_off;
/* native_clay.c's walk of VIF1's words, in place of VIF1 and VU1 when set (the native renderer's) */
extern int (*gs_vif1_walk)(const uint32_t *w, int n);
/* the primitives' state as the registers have it now */
void gs_draw_state_now(GSDrawState *st);
void gs_replay_nodraw(int on);
/* counts the register writes that change a primitive's state (all but the vertex's own; for the native side, only
   those that change it, a TEX0's CLUT load too) */
extern uint32_t gs_setup_gen;
/* the GPU side's own state lists, from gs_state (gpu_gs.c's none; native_gs.c's its surfaces, and its hooks set) */
void gpu_gs_state(void);

/* the CRTC's registers, as the game last wrote them */
typedef struct GSCrtc {
    uint64_t pmode, dispfb1, display1, dispfb2, display2, bgcolor;
} GSCrtc;

/* the two read circuits merged as PMODE says (the game's anti-flicker blend, a softer picture), or 0, the
   default: the main circuit alone, sharp, as PCSX2 shows it */
extern int gs_crtc_merge;
/* the reference renderer's fast paths off (a clear written straight, a sprite's columns worked out once, a
   triangle's rows from its edges, the filter chosen once a primitive, the textures kept decoded, a transfer
   written a row at a time, the threads): each pixel through every stage, one primitive after another, to check
   them by (--gs-plain) */
extern int gs_plain;

/* the displayed picture, as 0x00RRGGBB: the size of circuit 2's DISPLAY (circuit 1's if 2 is off) */
int gs_display(uint32_t *out, int max_w, int max_h, int *w, int *h, const GSCrtc *crtc);

#endif
