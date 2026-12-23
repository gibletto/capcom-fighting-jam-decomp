/* gpu_gl1.c  gpu_gs.c's back end on fixed-function OpenGL 1.4 with framebuffer objects (GL_EXT_framebuffer_object):
   the MiSTer's GPU core through its driver's OpenGL, and a desktop driver's compatibility profile for testing.

   The images. Each is a texture of a power-of-two size (the MiSTer's driver resamples others), its first row the
   GS's row 0: a target (the frame) is drawn into through a framebuffer object with the GS's rows as OpenGL's from
   the bottom, so nothing is turned over until the picture is shown. A Z buffer is a 24-bit renderbuffer of its frame's
   size. A CLUT format's indices are a paletted texture (GL_EXT_paletted_texture) for each palette it is drawn with,
   so the driver looks the colours up and a filter works on colours; where the driver has no palettes (a desktop's),
   the indices are kept here and each palette's texture made of their colours.
   A texture that has been drawn into is written by drawing the pixels over it, which a tiling GPU keeps.
   The MiSTer's driver makes a paletted texture's whole image again through its palette for any indices written, so
   a CLUT image written in part holds colours from then on, and indices again once half of it is written; a draw
   from one holding colours takes a tile of it, the part its texels lie in, made as it's drawn from, not the whole
   image; indices sent again write only those that changed. Sprites go to the driver as their four corners. CLUT
   images' index buffers come from memory touched at the start, and those given up are kept for the next image of
   their size.

   The draws. gpu_gs.c's draw is the blend, the Z test and the channels written, the alpha test as its passing or
   failing pixels, and the shading in the texture environment's combiners. The GS's alpha 128 is OpenGL's 1: the
   texels' and vertices' alpha bytes are over 255, so the combiners scale them by 2 (one of them) or 4 (a product of
   two), an untextured draw's vertices are scaled here, and the frame's alpha (min(A, 128) / 128, as gpu_gs.c keeps
   it) is OpenGL's. MODULATE's colour, texel times vertex over 128, is the product scaled by 2; HIGHLIGHT's added
   vertex alpha is the second texture unit's. The vertices are window coordinates, x and y in the target's pixels,
   Z the GS's over its range and 1/w the GS's Q, through the driver's GL_PND_window_vertices where it has it, else
   an orthographic projection of (x w, y w, z w, w).

   What it draws otherwise than gpu_gs.c's shaders (gpu_gl1_report counts them): region clamping and repeating,
   fog and FBA aren't drawn; the combiners round to 8 bits at each step, so a colour or alpha can be 1 off; a
   reverse-subtracting blend keeps the frame's alpha, not the source's, and where the driver can't keep the
   blend's alpha factors apart (the MiSTer's) a blend blends the alpha too; the bits FBMSK keeps aren't cleared in
   the picture. Where the GPU keeps no Z buffer across framebuffers (the MiSTer's tiles), a pass back into a target
   after another's starts from a cleared Z buffer. The self-test at the start finds both. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

#include "gpu_gl1.h"
#include "gpu_gs.h"
#include "host.h"
#include "prof.h"

#ifdef _WIN32
#define GL1_CALL __stdcall
#else
#define GL1_CALL
#endif

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef float GLfloat;
typedef double GLdouble;

enum {
    GL_TRIANGLES = 0x0004,
    GL_TRIANGLE_STRIP = 0x0005,
    GL_ZERO = 0,
    GL_ONE = 1,
    GL_SRC_COLOR = 0x0300,
    GL_SRC_ALPHA = 0x0302,
    GL_ONE_MINUS_SRC_ALPHA = 0x0303,
    GL_DST_ALPHA = 0x0304,
    GL_ONE_MINUS_DST_ALPHA = 0x0305,
    GL_CONSTANT_ALPHA = 0x8003,
    GL_ONE_MINUS_CONSTANT_ALPHA = 0x8004,
    GL_FUNC_ADD = 0x8006,
    GL_FUNC_SUBTRACT = 0x800A,
    GL_FUNC_REVERSE_SUBTRACT = 0x800B,
    GL_NEVER = 0x0200,
    GL_LESS = 0x0201,
    GL_EQUAL = 0x0202,
    GL_LEQUAL = 0x0203,
    GL_GREATER = 0x0204,
    GL_NOTEQUAL = 0x0205,
    GL_GEQUAL = 0x0206,
    GL_ALWAYS = 0x0207,
    GL_CULL_FACE = 0x0B44,
    GL_LIGHTING = 0x0B50,
    GL_FOG = 0x0B60,
    GL_DEPTH_TEST = 0x0B71,
    GL_ALPHA_TEST = 0x0BC0,
    GL_DITHER = 0x0BD0,
    GL_BLEND = 0x0BE2,
    GL_SCISSOR_TEST = 0x0C11,
    GL_UNPACK_ROW_LENGTH = 0x0CF2,
    GL_UNPACK_ALIGNMENT = 0x0CF5,
    GL_PACK_ALIGNMENT = 0x0D05,
    GL_TEXTURE_2D = 0x0DE1,
    GL_UNSIGNED_BYTE = 0x1401,
    GL_UNSIGNED_SHORT = 0x1403,
    GL_UNSIGNED_INT = 0x1405,
    GL_FLOAT = 0x1406,
    GL_MODELVIEW = 0x1700,
    GL_PROJECTION = 0x1701,
    GL_TEXTURE = 0x1702,
    GL_COLOR_INDEX = 0x1900,
    GL_RGBA = 0x1908,
    GL_VENDOR = 0x1F00,
    GL_RENDERER = 0x1F01,
    GL_VERSION = 0x1F02,
    GL_EXTENSIONS = 0x1F03,
    GL_MODULATE = 0x2100,
    GL_TEXTURE_ENV_MODE = 0x2200,
    GL_TEXTURE_ENV = 0x2300,
    GL_NEAREST = 0x2600,
    GL_LINEAR = 0x2601,
    GL_TEXTURE_MAG_FILTER = 0x2800,
    GL_TEXTURE_MIN_FILTER = 0x2801,
    GL_TEXTURE_WRAP_S = 0x2802,
    GL_TEXTURE_WRAP_T = 0x2803,
    GL_REPEAT = 0x2901,
    GL_ADD = 0x0104,
    GL_REPLACE = 0x1E01,
    GL_RGBA8 = 0x8058,
    GL_VERTEX_ARRAY = 0x8074,
    GL_COLOR_ARRAY = 0x8076,
    GL_TEXTURE_COORD_ARRAY = 0x8078,
    GL_MULTISAMPLE = 0x809D,
    GL_COLOR_INDEX8_EXT = 0x80E5,
    GL_DEPTH_COMPONENT = 0x1902,
    GL_DEPTH_COMPONENT24 = 0x81A6,
    GL_CLAMP_TO_EDGE = 0x812F,
    GL_TEXTURE0 = 0x84C0,
    GL_TEXTURE1 = 0x84C1,
    GL_COMBINE = 0x8570,
    GL_COMBINE_RGB = 0x8571,
    GL_COMBINE_ALPHA = 0x8572,
    GL_RGB_SCALE = 0x8573,
    GL_PRIMARY_COLOR = 0x8577,
    GL_PREVIOUS = 0x8578,
    GL_SOURCE0_RGB = 0x8580,
    GL_SOURCE1_RGB = 0x8581,
    GL_SOURCE0_ALPHA = 0x8588,
    GL_SOURCE1_ALPHA = 0x8589,
    GL_OPERAND0_RGB = 0x8590,
    GL_OPERAND1_RGB = 0x8591,
    GL_OPERAND0_ALPHA = 0x8598,
    GL_OPERAND1_ALPHA = 0x8599,
    GL_ALPHA_SCALE = 0x0D1C,
    GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
    GL_COLOR_ATTACHMENT0 = 0x8CE0,
    GL_DEPTH_ATTACHMENT = 0x8D00,
    GL_FRAMEBUFFER = 0x8D40,
    GL_RENDERBUFFER = 0x8D41,
    GL_COLOR_BUFFER_BIT = 0x4000,
    GL_DEPTH_BUFFER_BIT = 0x0100,
    /* the MiSTer driver's (its pinedra.h) */
    GL_WINDOW_VERTICES_PND = 0x1D105,
    GL_LOWER_LEFT = 0x8CA1,
    GL_UPPER_LEFT = 0x8CA2,
    GL_ALPHA_BITS = 0x0D55,
};

/* the functions: those every driver must have (by their own names only: some drivers' EXT ones of the same names
   take other arguments), then the optional ones */
#define GL1_NEEDED(X)                                                                                                  \
    X(const unsigned char *, GetString, (GLenum))                                                                      \
    X(void, GenTextures, (GLsizei, GLuint *))                                                                          \
    X(void, DeleteTextures, (GLsizei, const GLuint *))                                                                 \
    X(void, BindTexture, (GLenum, GLuint))                                                                             \
    X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))                \
    X(void, TexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *))             \
    X(void, TexParameteri, (GLenum, GLenum, GLint))                                                                    \
    X(void, TexEnvi, (GLenum, GLenum, GLint))                                                                          \
    X(void, PixelStorei, (GLenum, GLint))                                                                              \
    X(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *))                                      \
    X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))                                                                \
    X(void, Scissor, (GLint, GLint, GLsizei, GLsizei))                                                                 \
    X(void, Enable, (GLenum))                                                                                          \
    X(void, Disable, (GLenum))                                                                                         \
    X(void, BlendFunc, (GLenum, GLenum))                                                                               \
    X(void, AlphaFunc, (GLenum, GLfloat))                                                                              \
    X(void, DepthFunc, (GLenum))                                                                                       \
    X(void, DepthMask, (GLboolean))                                                                                    \
    X(void, ColorMask, (GLboolean, GLboolean, GLboolean, GLboolean))                                                   \
    X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat))                                                          \
    X(void, ClearDepth, (GLdouble))                                                                                    \
    X(void, Clear, (GLbitfield))                                                                                       \
    X(void, DrawArrays, (GLenum, GLint, GLsizei))                                                                      \
    X(void, DrawElements, (GLenum, GLsizei, GLenum, const void *))                                                     \
    X(void, EnableClientState, (GLenum))                                                                               \
    X(void, DisableClientState, (GLenum))                                                                              \
    X(void, VertexPointer, (GLint, GLenum, GLsizei, const void *))                                                     \
    X(void, ColorPointer, (GLint, GLenum, GLsizei, const void *))                                                      \
    X(void, TexCoordPointer, (GLint, GLenum, GLsizei, const void *))                                                   \
    X(void, MatrixMode, (GLenum))                                                                                      \
    X(void, LoadIdentity, (void))                                                                                      \
    X(void, LoadMatrixf, (const GLfloat *))                                                                            \
    X(void, ActiveTexture, (GLenum))                                                                                   \
    X(void, ClientActiveTexture, (GLenum))
/* the framebuffer objects', by the extension's names (GL_EXT_framebuffer_object) or OpenGL 3's */
#define GL1_FBO(X)                                                                                                     \
    X(void, GenFramebuffers, (GLsizei, GLuint *))                                                                      \
    X(void, DeleteFramebuffers, (GLsizei, const GLuint *))                                                             \
    X(void, BindFramebuffer, (GLenum, GLuint))                                                                         \
    X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))                                             \
    X(void, FramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint))                                                 \
    X(GLenum, CheckFramebufferStatus, (GLenum))                                                                        \
    X(void, GenRenderbuffers, (GLsizei, GLuint *))                                                                     \
    X(void, DeleteRenderbuffers, (GLsizei, const GLuint *))                                                            \
    X(void, BindRenderbuffer, (GLenum, GLuint))                                                                        \
    X(void, RenderbufferStorage, (GLenum, GLenum, GLsizei, GLsizei))
#define GL1_OPTIONAL(X)                                                                                                \
    X(void, BlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum))                                                       \
    X(void, BlendEquation, (GLenum))                                                                                   \
    X(void, BlendColor, (GLfloat, GLfloat, GLfloat, GLfloat))                                                          \
    X(void, ColorTableEXT, (GLenum, GLenum, GLsizei, GLenum, GLenum, const void *))                                    \
    X(void, DrawRangeElements, (GLenum, GLuint, GLuint, GLsizei, GLenum, const void *))                                \
    X(void, WindowOriginPND, (GLenum))                                                                               \
    X(void, GetIntegerv, (GLenum, GLint *))

static struct {
#define GL1_MEMBER(ret, name, args) ret(GL1_CALL *name) args;
    GL1_NEEDED(GL1_MEMBER)
    GL1_FBO(GL1_MEMBER)
    GL1_OPTIONAL(GL1_MEMBER)
#undef GL1_MEMBER
} gl;

/* a texture's sampling as last set */
typedef struct {
    GLint filter, wrap_s, wrap_t;
} Sampling;

/* the most textures a CLUT image has, one a palette, as Pinedra's driver keeps up to eight images of a paletted
   texture. A texture of its own for each palette, its palette set once: going back to one is a bind, not a palette
   the driver must look for among its images (2850 of the US route's 2930 palettes set, all but 75 of them to one an
   image had had) */
#define VARIANTS 8

/* A CLUT image whose indices are written in part after it's drawn with (a fight's sprites, cells of 16 by 16 melted
   into 256 by 256 pictures) is drawn from tiles: textures of the part of it a draw takes, each made whole again when
   it's drawn with after a write into it. Pinedra's driver writes a texture's whole image into the GPU's memory again
   after any glTexSubImage2D (256 KB for a 256 by 256 one), but a texture made whole, a power of two, without mipmaps,
   in one pass (1 KB a cell's). A tile's sides are each a power of two from TILE_MIN, its corner on TILE_MIN's
   multiples, holding the box of texels its draw takes (its filter's reach too); a side is the image's whole width
   or height, repeating as the draw does, where the box wraps there. The TILES of a palette's last drawn with are
   kept */
#define TILE_MIN 16
#define TILES 16

typedef struct {
    GLuint tex;
    Sampling smp;
    int x, y, w, h;  /* its texels': the image's from (x, y), w by h */
    unsigned used;   /* when last drawn with */
    int fresh;       /* its texels as the indices and palette are now */
} Tile;

/* a CLUT image's texture for one palette: the indices with the palette set (paletted textures), or the colours
   made from them */
typedef struct {
    GLuint tex;
    Sampling smp;
    uint32_t pal[256];
    int nx0, ny0, nx1, ny1; /* the box of indices written since it last took them (none: nx0 >= nx1) */
    unsigned used;          /* when last drawn with */
    int colours;            /* its texture holds the colours (not the indices with the palette) */
    int whole;              /* its texture to be made whole when next drawn with (new, or for another palette) */
    Tile *tiles;            /* its tiles (none until a draw from one), ntiles of TILES */
    int ntiles;
} Variant;

/* A window image's frame (direct): the passes drawn into it since one began with a clear of the whole picture,
   kept as given, with the palette rows its draws used and the versions of the textures they read. The window holds
   one frame at a time and starts black after each swap: an image drawn into while the window holds another's (or
   none), not clearing it first, or shown so, has its frame drawn again there first. Exact while the textures it read
   are as they were */
typedef struct {
    GpuImage *depth;
    int v0, nv, x0, nx, d0, nd;
} KeptPass;

typedef struct {
    GpuImage *im;
    unsigned ver;
} KeptTex;

typedef struct {
    GpuVertex *v;
    uint16_t *x;
    GpuDraw *d;
    KeptPass *p;
    KeptTex *t;
    uint32_t (*pal)[256];
    int nv, nx, nd, np, nt, npal, room_v, room_x, room_d, room_p, room_t, room_pal;
    unsigned serial; /* the textures' marks for it */
    int whole;       /* it began with a clear of the picture's colour */
    int ok;          /* all kept, the textures as they were */
} Frame;

struct GpuImage {
    GLuint tex, rb; /* the texture (none for a CLUT image: its variants'), or a Z buffer's renderbuffer */
    int kind;
    int w, h;       /* as made */
    int tw, th;     /* the texture's */
    int drawn;      /* drawn into: written by drawing over it */
    int cleared;    /* a Z buffer cleared to 0 */
    int z_written;  /* a Z buffer written since */
    Sampling smp;
    uint8_t *indices; /* a CLUT image's indices, given to its variants as they're drawn with */
    Variant var[VARIANTS];
    int nvar;
    int colours; /* its variants hold colours even with paletted textures: indices written into part of it */
    int parted;  /* indices written into it after it was drawn with: its draws may take tiles */
    int window;    /* a shown frame buffer drawn straight into the window (direct), its pixel (x, y) at the window's
                      (x + ox, y + oy) from its top left, inside the picture's rectangle (px0, py0)-(px1, py1) */
    int ox, oy, px0, py0, px1, py1;
    int no_window; /* not again: read or written otherwise than by drawing, its pixels taken from the window */
    unsigned ver;       /* its texels' version: one more at each write */
    unsigned kept_mark; /* (the Frame it was last kept for) */
    Frame kept;         /* (a window image's) */
};

/* a vertex as the driver takes it */
typedef struct {
    float x, y, z, w;
    float s, t;
    uint32_t rgba;
} Vert;

#define FBOS_MAX 32

typedef struct {
    GpuImage *colour, *depth;
    GLuint fbo;
} Fbo;

enum { ODD_REGION, ODD_FOG, ODD_FBA, ODD_ALPHA_BLEND, ODD_DEPTH_SIZE, ODD_SIZE, ODD_N };
static const char *const odd_names[ODD_N] = {
    "region clamping or repeating", "fog", "FBA", "a blend's alpha (blended, or reverse-subtracted)",
    "Z buffers not of their frame's size", "images past 2048 by 2048",
};
static unsigned odd[ODD_N];
static unsigned stat_z_lost; /* passes back into a target whose Z buffer had been written, after another's */
static unsigned stat_z_boxes; /* of those, the ones with draws that test Z: cleared where they reach */
static uint64_t stat_z_box_pixels;
static int z_lost;            /* the GPU keeps no Z buffer across framebuffers (the self-test's finding) */
static int z_lost_test;       /* CFJ_GL1_Z_LOST (a test's): Z treated as lost on a GPU that keeps it, and the Z it
                                 held where it's cleared looked at */
/* the MiSTer driver's own counts (its pnd_gl_get_stats, pinedra_gl.h: the fields up to tex_binds), logged every
   600 pictures where the driver has them */
typedef struct {
    uint32_t frame, fence;
    uint64_t draws, triangles_in, triangles_out, clipped, vertex_bytes, state_packets;
    uint64_t tex_uploads, tex_upload_bytes, tex_binds, clears;
} DriverStats;
static const DriverStats *(*driver_stats)(void);
static int sums_test;         /* CFJ_GL1_SUMS (a test's): each picture's sum in the log */
/* the window images' frames kept, to draw one again where the window has another's (none of the routes do; a shot
   or the pause's picture of a buffer not the window's): on but on the MiSTer, where the copy (about 125 KB a frame)
   is the game thread's for nothing played, and a frame not kept is drawn over the window's as it is; CFJ_GL1_KEEP=0
   or 1 (a test's) */
static int keep_frames = 1;
static int keep_indices;      /* CFJ_GL1_KEEP_INDICES (a test's): CLUT images keep indices however written */
static int whole_indices = 1; /* CLUT images written whole given indices again (CFJ_GL1_WHOLE_INDICES=0, a test's: not) */
static unsigned stat_clut_colours; /* CLUT images given colours, not indices, for their indices written in part */
static unsigned stat_clut_whole;   /* CLUT images given indices again, for their indices written whole */
/* CLUT images' indices given up, kept for the next image of their size: a new buffer's pages are first touched as
   it's written, many at once at a scene's load (on the MiSTer about 12 us a page, against 4 us to clear one kept) */
#define SPARE_MAX 64
#define SPARE_BYTES (8u << 20)
static struct {
    uint8_t *p;
    size_t n;
} spare[SPARE_MAX];
static int nspare;
static size_t spare_bytes;
static int spare_on = 1;      /* (CFJ_GL1_SPARE=0, a test's: none kept) */
static unsigned stat_spare_used, stat_spare_new;
/* new CLUT images' indices carved from memory touched once at the start, not first touched as a round's load writes
   them (the MiSTer's round start: about 400 pages in one frame); past it, calloc's */
#define RESERVE_KB 4096
static uint8_t *reserve;
static size_t reserve_size, reserve_used;
static unsigned stat_reserve_n, stat_beyond_n;
static unsigned stat_z_held;  /* (z_lost_test) of the boxes cleared, those where the Z held wasn't all 0 */
static uint64_t stat_z_held_pixels;
static uint32_t *z_read;
static size_t z_read_room;
static unsigned stat_clears, stat_z_clears; /* clears of colour, and of Z */
static int alpha_apart = 1;   /* the blend's alpha factors kept apart from the colour's (the self-test's) */
static unsigned stat_passes, stat_draws, stat_uploads, stat_copies, stat_downloads, stat_palettes, stat_expanded;
static unsigned stat_expanded_part; /* CLUT textures given only the indices written since */
static uint64_t stat_expanded_texels; /* and their texels */
static unsigned stat_variants, stat_variants_reused; /* CLUT textures made for a palette, and made over another */
static unsigned var_clock;
static unsigned stat_tex_made, stat_tex_live, stat_tex_most; /* GL textures made, there now, and at most */
static unsigned stat_tile_draws, stat_tiles_made, stat_tiles_wrapped; /* draws from a tile, tiles made whole, and
                                                                         those a whole side of their image */
static uint64_t stat_tile_texels;                                    /* the texels made */
static unsigned stat_uploads_same; /* uploads into CLUT images that changed no index */
static unsigned stat_quads; /* sprites drawn by their four corners */
static uint64_t stat_corners, stat_corners_shared; /* the triangles' corners, and those that name a vertex again */
static unsigned stat_unlit;   /* draws none of whose pixels the alpha test lets through: not drawn */
static uint64_t stat_unlit_pixels;
static uint64_t ns_pass, ns_upload, ns_download;
/* CFJ_GL1_UPTIME=from,to (a test's): each vsync's uploads in the log, and the textures made at draws */
static int uptime_from = -1, uptime_to = -1;
static uint64_t up_made_ns, up_last_ns, up_last_n, up_last_bytes;
/* (of the textures made at draws: the colours expanded here, the driver's texture calls; whole images as indices,
   as colours, boxes given again, tiles as indices, as colours) */
static uint64_t up_expand_ns, up_calls_ns;
static unsigned up_whole_ix, up_whole_rgba, up_boxes, up_tiles_ix, up_tiles_rgba;

static uint64_t up_clock(void)
{
    return uptime_to >= 0 ? host_clock_ns() : 0;
}

static int started, window_vertices, paletted;
/* Direct: the shown frame buffers' passes drawn into the window itself where the picture is shown one to one (the
   MiSTer's 640 by 480, the 448 lines 16 down), not into their textures and then copied: the driver takes its fast
   path for window vertices only there, and the core is spared the copy. The window holds one frame, black after
   each swap: a buffer shown again undrawn since its swap leaves that picture up (present's 2, no swap); a buffer
   drawn over, or shown, while the window holds another's frame or none has its own (kept: Frame) drawn again there
   first. CFJ_GL1_DIRECT=0 (a test's): off; =test: into a window of its own (win_fbo), cleared at each swap as the
   MiSTer's is, then shown as a picture, unflipped (a desktop GPU's pixels differ by a bit or two flipped); =testup:
   so, flipped as the MiSTer's */
static int direct, direct_said;
static int want_picture; /* gpu_gl1_want_picture's */
static int test_oy = 16; /* the test's window: the picture's lines down (CFJ_GL1_DIRECT_OY; 0 for sums: the
                            desktop GPU's pixels differ by a bit or two at another place) */
static GLuint win_fbo, win_tex, win_rb; /* the window's framebuffer: 0, or the test's */
static int win_w, win_h, win_alpha;
static int win_up; /* the window's rows counted from its top (the real window's; the test's as a texture's) */
static GpuImage *win_holds;  /* the image whose frame the window has (since its last swap) */
static GpuImage *win_z;      /* the Z buffer whose values the window's has, since then */
static GpuImage *win_shown;  /* the image whose frame was swapped in last, at its version win_shown_ver */
static unsigned win_shown_ver;
static int map_on, map_ox, map_oy, map_x0, map_y0, map_x1, map_y1; /* the pass's: into the window */
static uint32_t last_sum;
static GpuImage *wins[8];  /* the window images */
static int nwins;
static unsigned frame_serial;
static int *row_at, row_room; /* (frame_keep's: a pass's palette rows in its frame's) */
static unsigned *row_pass, keep_serial;
static unsigned stat_replayed, stat_replay_shown, stat_unkept, stat_unkept_shown;
static uint64_t stat_kept_bytes;
static unsigned stat_direct_passes, stat_direct_frames, stat_reshown, stat_demoted, stat_dst_alpha, stat_z_split;
static Fbo fbos[FBOS_MAX];
static int nfbos;
static GLuint white, scratch;     /* a white texel for the second unit; the pixels drawn over a drawn image */
static int scratch_w, scratch_h;
static Vert *verts;
static int verts_room;
static uint16_t *corners_index; /* (sprites by their corners) its room is corner_room */
static const uint32_t (*pal_rows)[256];
static int pal_n;
static uint32_t *expand_buf;
static size_t expand_room;

/* what OpenGL was last given, to skip what's unchanged (valid when cur.valid) */
static struct {
    int valid;
    GLuint fbo;
    int view_w, view_h, view_flip, view_x, view_y;
    int blend, alpha_test, depth_test, tex0, tex1;
    uint32_t blend_key;
    float blend_const;
    GLenum ztest;
    int zwrite, mask;
    GLenum alpha_func;
    int alpha_ref;
    int sx0, sy0, sx1, sy1, scissor;
    GLuint bound;
    uint32_t combine;
} cur;

/* ---- the state ---- */

static int pow2(int n)
{
    int p = 8;

    while (p < n) {
        p <<= 1;
    }
    return p;
}

static void enable(GLenum cap, int on, int *now)
{
    if (!cur.valid || *now != on) {
        *now = on;
        if (on) {
            gl.Enable(cap);
        } else {
            gl.Disable(cap);
        }
    }
}

/* the viewport (w by h at x, y), and without window vertices the projection taking (x w, y w, z w, w) to the
   window's x, y and z; flip: y counted from the top (the window's, drawn into directly), else from the bottom (a
   texture's first row) */
static void view(int w, int h, int flip, int x, int y)
{
    if (cur.valid && cur.view_w == w && cur.view_h == h && cur.view_flip == flip && cur.view_x == x &&
        cur.view_y == y) {
        return;
    }
    cur.view_w = w;
    cur.view_h = h;
    cur.view_flip = flip;
    cur.view_x = x;
    cur.view_y = y;
    gl.Viewport(x, y, w, h);
    if (window_vertices) {
        gl.WindowOriginPND(flip ? GL_UPPER_LEFT : GL_LOWER_LEFT);
    } else {
        float m[16] = { 0 };

        m[0] = 2.0f / (float)w;
        m[5] = (flip ? -2.0f : 2.0f) / (float)h;
        m[10] = 2.0f;
        m[12] = -1.0f;
        m[13] = flip ? 1.0f : -1.0f;
        m[14] = -1.0f;
        m[15] = 1.0f;
        gl.MatrixMode(GL_PROJECTION);
        gl.LoadMatrixf(m);
        gl.MatrixMode(GL_MODELVIEW);
    }
}

static void bind_fbo(GLuint fbo)
{
    if (!cur.valid || cur.fbo != fbo) {
        cur.fbo = fbo;
        gl.BindFramebuffer(GL_FRAMEBUFFER, fbo);
    }
}

static void bind_texture(GLuint tex)
{
    if (!cur.valid || cur.bound != tex) {
        cur.bound = tex;
        gl.BindTexture(GL_TEXTURE_2D, tex);
    }
}

/* the bound texture's sampling, smp as last set */
static void sample(Sampling *smp, GLint filter, GLint wrap_s, GLint wrap_t)
{
    if (smp->filter != filter) {
        smp->filter = filter;
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    }
    if (smp->wrap_s != wrap_s) {
        smp->wrap_s = wrap_s;
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
    }
    if (smp->wrap_t != wrap_t) {
        smp->wrap_t = wrap_t;
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
    }
}

/* a new texture bound, sampled as image_new's are */
static GLuint new_texture(Sampling *smp)
{
    GLuint tex;

    gl.GenTextures(1, &tex);
    stat_tex_made++;
    stat_tex_most = ++stat_tex_live > stat_tex_most ? stat_tex_live : stat_tex_most;
    bind_texture(tex);
    smp->filter = GL_NEAREST;
    smp->wrap_s = smp->wrap_t = GL_CLAMP_TO_EDGE;
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return tex;
}

/* the framebuffer drawing into colour (and depth) */
static GLuint fbo_for(GpuImage *colour, GpuImage *depth)
{
    Fbo *f;
    int i;

    for (i = 0; i < nfbos; i++) {
        if (fbos[i].colour == colour && fbos[i].depth == depth) {
            return fbos[i].fbo;
        }
    }
    if (nfbos == FBOS_MAX) { /* the oldest let go */
        gl.DeleteFramebuffers(1, &fbos[0].fbo);
        memmove(fbos, fbos + 1, sizeof fbos[0] * (FBOS_MAX - 1));
        nfbos--;
    }
    f = &fbos[nfbos++];
    f->colour = colour;
    f->depth = depth;
    gl.GenFramebuffers(1, &f->fbo);
    gl.BindFramebuffer(GL_FRAMEBUFFER, f->fbo);
    cur.fbo = f->fbo;
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colour->tex, 0);
    if (depth != NULL) {
        gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth->rb);
    }
    if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        host_fatal("gpu: OpenGL won't draw into a %d by %d target", colour->tw, colour->th);
    }
    return f->fbo;
}

/* a framebuffer drawing into im, the one last bound if it's one (so that a read or a copy doesn't leave the
   framebuffer a pass draws into, whose Z buffer some GPUs then lose) */
static GLuint fbo_of(GpuImage *im)
{
    int i;

    for (i = 0; i < nfbos; i++) {
        if (fbos[i].colour == im && fbos[i].fbo == cur.fbo) {
            return cur.fbo;
        }
    }
    for (i = 0; i < nfbos; i++) {
        if (fbos[i].colour == im) {
            return fbos[i].fbo;
        }
    }
    return fbo_for(im, NULL);
}

/* the texture environment for a draw: TFX, TCC, textured, or a copy (the texels as they are) */
enum { COMBINE_COPY = 0x100 };

static void tex_env_unit(GLenum rgb, GLenum src0_rgb, GLenum src1_rgb, GLenum op1_rgb, int rgb_scale, GLenum alpha,
                         GLenum src0_alpha, GLenum src1_alpha, int alpha_scale)
{
    gl.TexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, (GLint)rgb);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, (GLint)src0_rgb);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, (GLint)src1_rgb);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, (GLint)op1_rgb);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE, rgb_scale);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, (GLint)alpha);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, (GLint)src0_alpha);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA, (GLint)src1_alpha);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_ALPHA, GL_SRC_ALPHA);
    gl.TexEnvi(GL_TEXTURE_ENV, GL_ALPHA_SCALE, alpha_scale);
}

static void combine(uint32_t key)
{
    int tcc = key >> 1 & 1, tfx = key >> 2 & 3;
    GLenum rgb, alpha;
    int rgb_scale, alpha_scale;

    if (cur.valid && cur.combine == key) {
        return;
    }
    cur.combine = key;
    if (!(key & 1)) { /* untextured: the texture units off */
        enable(GL_TEXTURE_2D, 0, &cur.tex0);
        if (cur.tex1) {
            gl.ActiveTexture(GL_TEXTURE1);
            gl.Disable(GL_TEXTURE_2D);
            gl.ActiveTexture(GL_TEXTURE0);
            cur.tex1 = 0;
        }
        return;
    }
    enable(GL_TEXTURE_2D, 1, &cur.tex0);
    if (key & COMBINE_COPY) {
        tex_env_unit(GL_REPLACE, GL_TEXTURE, GL_PRIMARY_COLOR, GL_SRC_COLOR, 1, GL_REPLACE, GL_TEXTURE,
                     GL_PRIMARY_COLOR, 1);
    } else {
        rgb = tfx == 1 ? GL_REPLACE : GL_MODULATE; /* DECAL, or MODULATE and HIGHLIGHT's product */
        rgb_scale = tfx == 1 ? 1 : 2;
        if (!tcc) {
            alpha = GL_REPLACE;
            alpha_scale = 2;
        } else if (tfx == 0) {
            alpha = GL_MODULATE;
            alpha_scale = 4;
        } else if (tfx == 2) { /* HIGHLIGHT: At + Av */
            alpha = GL_ADD;
            alpha_scale = 2;
        } else {
            alpha = GL_REPLACE;
            alpha_scale = 2;
        }
        tex_env_unit(rgb, GL_TEXTURE, GL_PRIMARY_COLOR, GL_SRC_COLOR, rgb_scale, alpha, tcc ? GL_TEXTURE : GL_PRIMARY_COLOR,
                     GL_PRIMARY_COLOR, alpha_scale);
    }
    /* HIGHLIGHT and HIGHLIGHT2 add the vertex's alpha to the colour, on the second unit */
    if (!(key & COMBINE_COPY) && tfx >= 2) {
        gl.ActiveTexture(GL_TEXTURE1);
        if (!cur.tex1) {
            gl.Enable(GL_TEXTURE_2D);
            gl.BindTexture(GL_TEXTURE_2D, white);
            tex_env_unit(GL_ADD, GL_PREVIOUS, GL_PRIMARY_COLOR, GL_SRC_ALPHA, 1, GL_REPLACE, GL_PREVIOUS,
                         GL_PRIMARY_COLOR, 1);
            cur.tex1 = 1;
        }
        gl.ActiveTexture(GL_TEXTURE0);
    } else if (cur.tex1) {
        gl.ActiveTexture(GL_TEXTURE1);
        gl.Disable(GL_TEXTURE_2D);
        gl.ActiveTexture(GL_TEXTURE0);
        cur.tex1 = 0;
    }
}

static const GLenum factor[8] = { GL_ZERO, GL_ONE, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
                                  GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA };
static const GLenum equation[3] = { GL_FUNC_ADD, GL_FUNC_SUBTRACT, GL_FUNC_REVERSE_SUBTRACT };
static const GLenum ztest[4] = { GL_NEVER, GL_ALWAYS, GL_GEQUAL, GL_GREATER };
static const GLenum alpha_func[8] = { GL_NEVER, GL_ALWAYS, GL_LESS, GL_LEQUAL, GL_EQUAL, GL_GEQUAL, GL_GREATER,
                                      GL_NOTEQUAL };
static const GLenum alpha_inverse[8] = { GL_ALWAYS, GL_NEVER, GL_GEQUAL, GL_GREATER, GL_NOTEQUAL, GL_LESS, GL_LEQUAL,
                                         GL_EQUAL };

/* the blend (the source's alpha written as it is), the channels written, the Z test */
static void blend_state(uint32_t key, float blend_const, int depth)
{
    uint32_t bk = key & 0x1FF; /* the blend's bits */
    int mask = (int)GPU_KEY_MASK(key);

    enable(GL_BLEND, (key & GPU_KEY_BLEND) != 0, &cur.blend);
    if ((key & GPU_KEY_BLEND) && (!cur.valid || cur.blend_key != bk)) {
        GLenum src = factor[GPU_KEY_SRC(key)], dst = factor[GPU_KEY_DST(key)];

        cur.blend_key = bk;
        if (gl.BlendFuncSeparate != NULL) {
            gl.BlendFuncSeparate(src, dst, GL_ONE, GL_ZERO);
        } else {
            gl.BlendFunc(src, dst);
        }
        if (gl.BlendEquation != NULL) {
            gl.BlendEquation(equation[GPU_KEY_OP(key)]);
        }
    }
    if ((key & GPU_KEY_BLEND) && (mask & 8) && (GPU_KEY_OP(key) == GPU_OP_REV_SUB || !alpha_apart)) {
        odd[ODD_ALPHA_BLEND]++;
    }
    if ((key & GPU_KEY_BLEND) && (GPU_KEY_SRC(key) >= GPU_F_CONST || GPU_KEY_DST(key) >= GPU_F_CONST) &&
        gl.BlendColor != NULL && (!cur.valid || cur.blend_const != blend_const)) {
        cur.blend_const = blend_const;
        gl.BlendColor(0.0f, 0.0f, 0.0f, blend_const);
    }
    if (!cur.valid || cur.mask != mask) {
        cur.mask = mask;
        gl.ColorMask(mask & 1, mask >> 1 & 1, mask >> 2 & 1, mask >> 3 & 1);
    }
    /* the depth test only for a draw that tests Z or writes it: one that passes always and writes nothing needn't
       have the driver read the Z buffer (the GS's ALWAYS is 1) */
    depth = depth && (GPU_KEY_ZTST(key) != 1 || (key & GPU_KEY_ZWRITE));
    enable(GL_DEPTH_TEST, depth, &cur.depth_test);
    if (depth) {
        GLenum zt = ztest[GPU_KEY_ZTST(key)];
        int zw = (key & GPU_KEY_ZWRITE) != 0;

        if (!cur.valid || cur.ztest != zt) {
            cur.ztest = zt;
            gl.DepthFunc(zt);
        }
        if (!cur.valid || cur.zwrite != zw) {
            cur.zwrite = zw;
            gl.DepthMask((GLboolean)zw);
        }
    }
}

static void alpha_state(const GpuConsts *c)
{
    enable(GL_ALPHA_TEST, c->test[2] != GPU_PASS_ALL, &cur.alpha_test);
    if (c->test[2] != GPU_PASS_ALL) {
        GLenum f = (c->test[2] == GPU_PASS_PASSING ? alpha_func : alpha_inverse)[c->test[0] & 7];
        int ref = c->test[1] * 2 > 255 ? 255 : c->test[1] * 2;

        if (!cur.valid || cur.alpha_func != f || cur.alpha_ref != ref) {
            cur.alpha_func = f;
            cur.alpha_ref = ref;
            gl.AlphaFunc(f, (float)ref / 255.0f);
        }
    }
}

static void scissor(int on, int x0, int y0, int x1, int y1)
{
    if (on && map_on) { /* (a box of the image's into the window's, inside the picture, rows from the bottom) */
        int t;

        x0 = x0 + map_ox > map_x0 ? x0 + map_ox : map_x0;
        y0 = y0 + map_oy > map_y0 ? y0 + map_oy : map_y0;
        x1 = x1 + map_ox < map_x1 ? x1 + map_ox : map_x1;
        y1 = y1 + map_oy < map_y1 ? y1 + map_oy : map_y1;
        x1 = x1 > x0 ? x1 : x0;
        y1 = y1 > y0 ? y1 : y0;
        if (win_up) {
            t = win_h - y1;
            y1 = win_h - y0;
            y0 = t;
        }
    }
    enable(GL_SCISSOR_TEST, on, &cur.scissor);
    if (on && (!cur.valid || cur.sx0 != x0 || cur.sy0 != y0 || cur.sx1 != x1 || cur.sy1 != y1)) {
        cur.sx0 = x0;
        cur.sy0 = y0;
        cur.sx1 = x1;
        cur.sy1 = y1;
        gl.Scissor(x0, y0, x1 - x0, y1 - y0);
    }
}

/* a vertex at window (x, y), depth z, 1/w rhw */
static inline void place(Vert *o, float x, float y, float z, float rhw)
{
    if (window_vertices) {
        o->x = x;
        o->y = y;
        o->z = z;
        o->w = rhw;
    } else {
        float w = 1.0f / rhw;

        o->x = x * w;
        o->y = y * w;
        o->z = z * w;
        o->w = w;
    }
}

/* The triangles moved an eighth of a pixel towards the target's first row and column, their texture coordinates
   with them, so that no edge lies on a pixel's centre: the GS's sprites have their edges there (the GS samples at
   the pixels' corners, the targets' pixels half a pixel on), and the MiSTer's GPU core decides such a centre
   otherwise than OpenGL's rule (lines of the next texels along sprites' edges). The texture coordinates are moved by each triangle's gradient (as if affine), so
   each pixel's centre samples where it did */
#define EDGE_OFF (1.0f / 32.0f)
/* and a 4096th of a texel on: a texture coordinate the GS has on a texel's edge at a pixel's centre (a sprite's)
   comes out a little under it after the move, which a nearest sample would take as the texel before */
#define TEXEL_NUDGE (1.0f / 4096.0f)

static int sprites_only = 1;

static void off_centres(Vert *o, int n, int textured)
{
    int i;

    for (i = 0; i + 2 < n; i += 3) {
        Vert *a = &o[i], *b = &o[i + 1], *c = &o[i + 2];

        if (sprites_only && !((a->x == b->x || a->x == c->x || b->x == c->x) &&
                              (a->y == b->y || a->y == c->y || b->y == c->y))) {
            continue;
        }
        if (textured) {
            float x1 = b->x - a->x, y1 = b->y - a->y, x2 = c->x - a->x, y2 = c->y - a->y;
            float den = x1 * y2 - x2 * y1;

            if (den > 1e-6f || den < -1e-6f) {
                float s1 = b->s - a->s, s2 = c->s - a->s, t1 = b->t - a->t, t2 = c->t - a->t;
                float ds = ((s1 * y2 - s2 * y1) + (x1 * s2 - x2 * s1)) / den * EDGE_OFF;
                float dt = ((t1 * y2 - t2 * y1) + (x1 * t2 - x2 * t1)) / den * EDGE_OFF;

                a->s -= ds;
                b->s -= ds;
                c->s -= ds;
                a->t -= dt;
                b->t -= dt;
                c->t -= dt;
            }
        }
        a->x -= EDGE_OFF;
        b->x -= EDGE_OFF;
        c->x -= EDGE_OFF;
        a->y -= EDGE_OFF;
        b->y -= EDGE_OFF;
        c->y -= EDGE_OFF;
    }
}

/* off_centres for sprites drawn by their four corners, each quad's two triangles (a, b, c) and (b, c, d): the move
   (a, b, c) gives, which is (b, c, d)'s to the bit, as both are the rectangle's */
static const int corner[4] = { 0, 1, 2, 5 }; /* a quad's corners among its six vertices */

static void off_centres_quads(Vert *o, int quads, int textured)
{
    int i;

    for (i = 0; i < quads; i++, o += 4) {
        Vert *a = &o[0], *b = &o[1], *c = &o[2], *e = &o[3];

        if (textured) {
            float x1 = b->x - a->x, y1 = b->y - a->y, x2 = c->x - a->x, y2 = c->y - a->y;
            float den = x1 * y2 - x2 * y1;

            if (den > 1e-6f || den < -1e-6f) {
                float s1 = b->s - a->s, s2 = c->s - a->s, t1 = b->t - a->t, t2 = c->t - a->t;
                float ds = ((s1 * y2 - s2 * y1) + (x1 * s2 - x2 * s1)) / den * EDGE_OFF;
                float dt = ((t1 * y2 - t2 * y1) + (x1 * t2 - x2 * t1)) / den * EDGE_OFF;

                a->s -= ds;
                b->s -= ds;
                c->s -= ds;
                e->s -= ds;
                a->t -= dt;
                b->t -= dt;
                c->t -= dt;
                e->t -= dt;
            }
        }
        a->x -= EDGE_OFF;
        b->x -= EDGE_OFF;
        c->x -= EDGE_OFF;
        e->x -= EDGE_OFF;
        a->y -= EDGE_OFF;
        b->y -= EDGE_OFF;
        c->y -= EDGE_OFF;
        e->y -= EDGE_OFF;
    }
}

/* whether sprite draw d's vertices are its quads' six each as gpu_draw.c makes them, a, b, c, b, c, d (so each
   quad's four corners may be drawn once), and its indices fit 16 bits */
static int shared_corners(const GpuPass *p, const GpuDraw *d)
{
    const GpuVertex *v = &p->v[d->first];
    int i;

    if (!(d->flags & GPU_DRAW_RECT) || d->count % 6 != 0 || d->first + d->count > 65536) {
        return 0;
    }
    for (i = 0; i < d->count; i += 6) {
        if (memcmp(&v[i + 3], &v[i + 1], sizeof *v) != 0 || memcmp(&v[i + 4], &v[i + 2], sizeof *v) != 0) {
            return 0;
        }
    }
    return 1;
}

/* a triangle off_centres moves, which gives its corners places of their own */
static int off_centre(const GpuVertex *v)
{
    return !sprites_only || ((v[0].x == v[1].x || v[0].x == v[2].x || v[1].x == v[2].x) &&
                             (v[0].y == v[1].y || v[0].y == v[2].y || v[1].y == v[2].y));
}

/* room for the quads' corners, n of them */
static int corner_room;

static void corners_fit(int n)
{
    if (n <= corner_room) {
        return;
    }
    free(corners_index);
    corner_room = n + 1024;
    corners_index = malloc(sizeof *corners_index * (size_t)corner_room);
    if (corners_index == NULL) {
        host_fatal("gpu: no room for %d corners", n);
    }
}

static void arrays(const Vert *v)
{
    gl.VertexPointer(4, GL_FLOAT, sizeof(Vert), &v->x);
    gl.TexCoordPointer(2, GL_FLOAT, sizeof(Vert), &v->s);
    gl.ColorPointer(4, GL_UNSIGNED_BYTE, sizeof(Vert), &v->rgba);
}

/* texture tex's (s0, t0)-(s1, t1) over the window's (x0, y0)-(x1, y1), as a strip */
static void quad(float x0, float y0, float x1, float y1, float s0, float t0, float s1, float t1)
{
    static Vert q[4];
    int i;

    for (i = 0; i < 4; i++) {
        place(&q[i], i & 1 ? x1 : x0, i & 2 ? y1 : y0, 0.0f, 1.0f);
        q[i].s = i & 1 ? s1 : s0;
        q[i].t = i & 2 ? t1 : t0;
        q[i].rgba = 0xFFFFFFFFu;
    }
    arrays(q);
    gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

/* the state for a copy or the picture: no blend, tests or scissor, every channel written, the texels as they are */
static void plain_state(void)
{
    enable(GL_BLEND, 0, &cur.blend);
    enable(GL_ALPHA_TEST, 0, &cur.alpha_test);
    enable(GL_DEPTH_TEST, 0, &cur.depth_test);
    scissor(0, 0, 0, 0, 0);
    if (!cur.valid || cur.mask != 15) {
        cur.mask = 15;
        gl.ColorMask(1, 1, 1, 1);
    }
    combine(COMBINE_COPY | 1);
}

/* ---- the images ---- */

/* the real window to be read as drawn so far: its Z, which the read ends, cleared whole to the far value first (the
   MiSTer's driver reads the frame before while the window holds Z a later draw could test), then to the GS's 0 */
static void window_read_ready(void)
{
    win_z = NULL;
    if (direct == 1 && cur.fbo == 0) {
        scissor(0, 0, 0, 0, 0);
        if (!cur.valid || !cur.zwrite) {
            cur.zwrite = 1;
            gl.DepthMask(1);
        }
        gl.ClearDepth(1.0);
        gl.Clear(GL_DEPTH_BUFFER_BIT);
    }
}

/* (after the read) */
static void window_read_done(void)
{
    if (direct == 1 && cur.fbo == 0) {
        gl.ClearDepth(0.0);
        gl.Clear(GL_DEPTH_BUFFER_BIT);
    }
}

/* image im's pixels in the box at (x, y), w by h, from the window (im's frame there: win_holds), as image_download
   gives them (its first row first, R in the low byte); outside the picture 0 */
static void window_read(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    int x0 = x > im->px0 ? x : im->px0, y0 = y > im->py0 ? y : im->py0;
    int x1 = x + w < im->px1 ? x + w : im->px1, y1 = y + h < im->py1 ? y + h : im->py1, j;
    uint32_t *rows;

    memset(rgba, 0, (size_t)w * (size_t)h * 4);
    if (x1 <= x0 || y1 <= y0 || (rows = malloc((size_t)(x1 - x0) * (size_t)(y1 - y0) * 4)) == NULL) {
        return;
    }
    bind_fbo(win_fbo);
    window_read_ready();
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl.ReadPixels(x0 + im->ox, win_up ? win_h - (y1 + im->oy) : y0 + im->oy, x1 - x0, y1 - y0, GL_RGBA,
                  GL_UNSIGNED_BYTE, rows);
    window_read_done();
    for (j = 0; j < y1 - y0; j++) { /* (the real window's rows count up from its bottom) */
        memcpy(rgba + (size_t)(win_up ? y1 - 1 - j - y : y0 + j - y) * (size_t)w + (size_t)(x0 - x),
               rows + (size_t)j * (size_t)(x1 - x0), (size_t)(x1 - x0) * 4);
    }
    free(rows);
}

static int frame_good(const Frame *f);
static void frame_again(GpuImage *im);

/* image im drawn into its texture from now on, as before direct: read, sampled or written otherwise than by drawing
   (none of which the routes do). Its frame taken from the window, drawn there again if the window has another's;
   else (not kept) its texture's pixels are an older frame's */
static void demote(GpuImage *im)
{
    int w = im->px1 - im->px0, h = im->py1 - im->py0;
    uint32_t *px;

    if (win_holds != im && im->kept.whole && frame_good(&im->kept)) {
        frame_again(im);
    }
    if (win_holds == im && (px = malloc((size_t)w * (size_t)h * 4)) != NULL) {
        window_read(im, im->px0, im->py0, w, h, px);
        bind_texture(im->tex);
        gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, im->px0, im->py0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
        free(px);
    }
    if (win_holds == im) {
        win_holds = NULL;
    }
    im->window = 0;
    im->no_window = 1;
    if (win_shown == im) {
        win_shown = NULL;
    }
    stat_demoted++;
    host_log("gpu: vsync %u: a shown frame buffer read or written otherwise than by drawing: drawn off the window from "
             "now on", host_vsyncs);
}


static uint8_t *indices_new(size_t n)
{
    int i;

    for (i = nspare - 1; i >= 0; i--) {
        if (spare[i].n == n) {
            uint8_t *p = spare[i].p;

            spare_bytes -= n;
            spare[i] = spare[--nspare];
            memset(p, 0, n);
            stat_spare_used++;
            return p;
        }
    }
    stat_spare_new++;
    if (reserve_size - reserve_used >= n) { /* (still 0 from the start) */
        uint8_t *p = reserve + reserve_used;

        reserve_used += (n + 63) & ~(size_t)63;
        reserve_used = reserve_used < reserve_size ? reserve_used : reserve_size;
        stat_reserve_n++;
        return p;
    }
    stat_beyond_n++;
    return calloc(n, 1);
}

static void indices_drop(uint8_t *p)
{
    if (p < reserve || p >= reserve + reserve_size) {
        free(p);
    }
}

static void indices_free(uint8_t *p, size_t n)
{
    if (p == NULL) {
        return;
    }
    if (spare_on && n <= SPARE_BYTES) {
        while (nspare > 0 && (nspare == SPARE_MAX || spare_bytes + n > SPARE_BYTES)) { /* the oldest given up */
            indices_drop(spare[0].p);
            spare_bytes -= spare[0].n;
            memmove(spare, spare + 1, sizeof spare[0] * (size_t)--nspare);
        }
        spare[nspare].p = p;
        spare[nspare].n = n;
        nspare++;
        spare_bytes += n;
        return;
    }
    indices_drop(p);
}

static GpuImage *image_new(int w, int h, int kind)
{
    GpuImage *im = calloc(1, sizeof *im);
    void *zero;

    if (im == NULL) {
        return NULL;
    }
    im->kind = kind;
    im->w = w;
    im->h = h;
    im->tw = pow2(w);
    im->th = pow2(h);
    if (im->tw > 2048 || im->th > 2048) {
        odd[ODD_SIZE]++;
        im->tw = im->tw > 2048 ? 2048 : im->tw;
        im->th = im->th > 2048 ? 2048 : im->th;
    }
    if (kind == GPU_DEPTH) {
        gl.GenRenderbuffers(1, &im->rb);
        gl.BindRenderbuffer(GL_RENDERBUFFER, im->rb);
        gl.RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, im->tw, im->th);
        return im;
    }
    /* new images start at 0, as the GS's memory does; a CLUT image's textures are made as it's drawn with */
    if (kind == GPU_R8) {
        im->indices = indices_new((size_t)im->tw * (size_t)im->th);
        if (im->indices == NULL) {
            free(im);
            return NULL;
        }
        return im;
    }
    zero = calloc((size_t)im->tw * (size_t)im->th, 4);
    if (zero == NULL) {
        free(im);
        return NULL;
    }
    im->tex = new_texture(&im->smp);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, im->tw, im->th, 0, GL_RGBA, GL_UNSIGNED_BYTE, zero);
    free(zero);
    return im;
}

static void drop_tiles(Variant *v)
{
    int i;

    for (i = 0; i < v->ntiles; i++) {
        if (cur.bound == v->tiles[i].tex) {
            cur.bound = 0;
        }
        gl.DeleteTextures(1, &v->tiles[i].tex);
        stat_tex_live--;
    }
    free(v->tiles);
    v->tiles = NULL;
    v->ntiles = 0;
}

/* the tiles of variant v that the box x0, y0 to x1, y1 (ends excluded) reaches: not fresh */
static void tiles_written(Variant *v, int x0, int y0, int x1, int y1)
{
    int i;

    for (i = 0; i < v->ntiles; i++) {
        Tile *t = &v->tiles[i];

        if (t->x < x1 && x0 < t->x + t->w && t->y < y1 && y0 < t->y + t->h) {
            t->fresh = 0;
        }
    }
}

static void frames_lose(GpuImage *im);

static void image_free(GpuImage *im)
{
    int i;

    if (im == NULL) {
        return;
    }
    frames_lose(im);
    for (i = 0; i < nwins; i++) {
        if (wins[i] == im) {
            wins[i] = wins[--nwins];
            free(im->kept.v);
            free(im->kept.x);
            free(im->kept.d);
            free(im->kept.p);
            free(im->kept.t);
            free(im->kept.pal);
            break;
        }
    }
    if (win_holds == im) {
        win_holds = NULL;
    }
    if (win_shown == im) {
        win_shown = NULL;
    }
    if (win_z == im) {
        win_z = NULL;
    }
    for (i = 0; i < nfbos; i++) { /* its framebuffers */
        if (fbos[i].colour == im || fbos[i].depth == im) {
            if (cur.fbo == fbos[i].fbo) {
                bind_fbo(0);
            }
            gl.DeleteFramebuffers(1, &fbos[i].fbo);
            fbos[i--] = fbos[--nfbos];
        }
    }
    if (im->rb != 0) {
        gl.DeleteRenderbuffers(1, &im->rb);
    }
    if (im->tex != 0) {
        if (cur.bound == im->tex) {
            cur.bound = 0;
        }
        gl.DeleteTextures(1, &im->tex);
        stat_tex_live--;
    }
    for (i = 0; i < im->nvar; i++) {
        if (cur.bound == im->var[i].tex) {
            cur.bound = 0;
        }
        gl.DeleteTextures(1, &im->var[i].tex);
        stat_tex_live--;
        drop_tiles(&im->var[i]);
    }
    indices_free(im->indices, (size_t)im->tw * (size_t)im->th);
    free(im);
}

/* pixels written over a drawn image by drawing them: the scratch texture made of them, drawn into its framebuffer */
static void copy_in(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    int sw = pow2(w), sh = pow2(h), j;
    size_t need = (size_t)sw * (size_t)sh * 4;

    stat_copies++;
    if (need > expand_room) {
        free(expand_buf);
        expand_buf = malloc(need);
        expand_room = expand_buf != NULL ? need : 0;
        if (expand_buf == NULL) {
            host_fatal("gpu: no room for a %d by %d copy", w, h);
        }
    }
    for (j = 0; j < h; j++) {
        memcpy(expand_buf + (size_t)j * (size_t)sw, (const uint8_t *)pixels + (size_t)j * (size_t)stride, (size_t)w * 4);
    }
    bind_texture(scratch);
    gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, sw, sh, 0, GL_RGBA, GL_UNSIGNED_BYTE, expand_buf);
    scratch_w = sw;
    scratch_h = sh;
    bind_fbo(fbo_of(im));
    view(im->tw, im->th, 0, 0, 0);
    plain_state();
    quad((float)x, (float)y, (float)(x + w), (float)(y + h), 0.0f, 0.0f, (float)w / (float)sw, (float)h / (float)sh);
}

static void image_upload(GpuImage *im, int x, int y, int w, int h, const void *pixels, int stride)
{
    uint64_t t0 = host_clock_ns();

    if (x + w > im->tw) {
        w = im->tw - x;
    }
    if (y + h > im->th) {
        h = im->th - y;
    }
    if (w <= 0 || h <= 0 || im->kind == GPU_DEPTH) {
        return;
    }
    if (im->window) {
        demote(im);
    }
    stat_uploads++;
    prof_in(PROF_SUBMIT);
    prof_count(PROF_UPLOADS, 1);
    prof_count(PROF_UP_BYTES, (uint64_t)w * (uint64_t)h * (im->kind == GPU_R8 ? 1u : 4u));
    if (im->drawn) {
        im->ver++;
        copy_in(im, x, y, w, h, pixels, stride);
    } else if (im->indices != NULL) {
        int j, x0 = w, x1 = 0, y0 = h, y1 = 0;

        /* only the indices that change, their box (x0, y0)-(x1, y1) in the rectangle's: a picture sent again whole
           with a few of its cells changed (after a load) is those cells' write */
        for (j = 0; j < h; j++) {
            uint8_t *o = im->indices + (size_t)(y + j) * (size_t)im->tw + x;
            const uint8_t *in = (const uint8_t *)pixels + (size_t)j * (size_t)stride;
            int a = 0, b = w;

            if (memcmp(o, in, (size_t)w) == 0) {
                continue;
            }
            while (o[a] == in[a]) {
                a++;
            }
            while (o[b - 1] == in[b - 1]) {
                b--;
            }
            memcpy(o + a, in + a, (size_t)(b - a));
            x0 = a < x0 ? a : x0;
            x1 = b > x1 ? b : x1;
            y0 = j < y0 ? j : y0;
            y1 = j + 1;
        }
        if (x0 >= x1) {
            stat_uploads_same++;
            goto done;
        }
        im->ver++;
        x += x0, y += y0, w = x1 - x0, h = y1 - y0;
        if (im->nvar != 0 && paletted && whole_indices && 2 * w * h >= im->w * im->h) {
            /* half of it or more changed: each variant made whole again, as indices again (the driver making the
               colours on its own thread, the game's copying a quarter of the bytes and expanding none) */
            im->colours = 0;
            im->parted = 0;
            for (j = 0; j < im->nvar; j++) {
                im->var[j].whole = 1;
            }
            stat_clut_whole++;
        } else if (im->nvar != 0) {
            im->parted = 1;
            /* the driver makes a paletted texture's whole image again through the palette for any indices written
               into it (the MiSTer's, about a millisecond for 256 by 256), but takes a box of colours into a texture
               of colours as that box: the image's variants hold colours from then on */
            if (paletted && !im->colours && !keep_indices) {
                im->colours = 1;
                stat_clut_colours++;
            }
        }
        for (j = 0; j < im->nvar; j++) {
            Variant *v = &im->var[j];

            tiles_written(v, x, y, x + w, y + h);
            if (v->nx0 >= v->nx1) {
                v->nx0 = x, v->ny0 = y, v->nx1 = x + w, v->ny1 = y + h;
            } else {
                v->nx0 = x < v->nx0 ? x : v->nx0;
                v->ny0 = y < v->ny0 ? y : v->ny0;
                v->nx1 = x + w > v->nx1 ? x + w : v->nx1;
                v->ny1 = y + h > v->ny1 ? y + h : v->ny1;
            }
        }
    } else {
        int bpp = im->kind == GPU_R8 ? 1 : 4;

        im->ver++;
        bind_texture(im->tex);
        gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl.PixelStorei(GL_UNPACK_ROW_LENGTH, stride / bpp);
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, bpp == 1 ? GL_COLOR_INDEX : GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    }
done:
    ns_upload += host_clock_ns() - t0;
    up_last_n++;
    up_last_bytes += (uint64_t)w * (uint64_t)h * (im->kind == GPU_R8 ? 1u : 4u);
    prof_out(PROF_SUBMIT);
}

static void image_download(GpuImage *im, int x, int y, int w, int h, uint32_t *rgba)
{
    uint64_t t0 = host_clock_ns();

    stat_downloads++;
    if (im->window && win_holds != im && im->kept.whole && frame_good(&im->kept)) {
        frame_again(im); /* (the window has another's frame or none) */
    }
    if (im->window && win_holds == im) { /* (a shot: the frame drawn, before its present) */
        window_read(im, x, y, w, h, rgba);
        ns_download += host_clock_ns() - t0;
        return;
    }
    if (im->window) {
        demote(im);
    }
    bind_fbo(fbo_of(im));
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl.ReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    ns_download += host_clock_ns() - t0;
}

static void palettes(const uint32_t (*p)[256], int n)
{
    pal_rows = p;
    pal_n = n;
}

/* the indices of im in the box x0, y0 to x1, y1 (ends excluded) given to its texture for palette row: bound,
   as indices (paletted textures) or as their colours; the whole texture made again when new */
/* n indices' colours from pal into o, four at a time (their loads side by side: the MiSTer's CPU waits on each) */
static uint32_t *expand_run(uint32_t *o, const uint8_t *s, int n, const uint32_t *pal)
{
    int x;

    for (x = 0; x + 4 <= n; x += 4) {
        uint32_t a = pal[s[x]], b = pal[s[x + 1]], c = pal[s[x + 2]], d = pal[s[x + 3]];

        o[0] = a;
        o[1] = b;
        o[2] = c;
        o[3] = d;
        o += 4;
    }
    for (; x < n; x++) {
        *o++ = pal[s[x]];
    }
    return o;
}

static void give_indices(GpuImage *im, const uint32_t *row, int x0, int y0, int x1, int y1, int made)
{
    size_t n = (size_t)(x1 - x0) * (size_t)(y1 - y0);
    int y;
    uint64_t t0 = up_clock(), t1;

    if (!made) {
        up_boxes++;
    }
    if (paletted && !im->colours) {
        up_whole_ix += made;
        gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (made) {
            gl.TexImage2D(GL_TEXTURE_2D, 0, GL_COLOR_INDEX8_EXT, im->tw, im->th, 0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE,
                          im->indices);
        } else {
            gl.PixelStorei(GL_UNPACK_ROW_LENGTH, im->tw);
            gl.TexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x1 - x0, y1 - y0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE,
                             im->indices + (size_t)y0 * (size_t)im->tw + x0);
            gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        }
    } else {
        uint32_t *o;

        if (n * 4 > expand_room) {
            free(expand_buf);
            expand_buf = malloc(n * 4);
            expand_room = expand_buf != NULL ? n * 4 : 0;
            if (expand_buf == NULL) {
                host_fatal("gpu: no room for a %d by %d texture", im->tw, im->th);
            }
        }
        o = expand_buf;
        for (y = y0; y < y1; y++) {
            o = expand_run(o, im->indices + (size_t)y * (size_t)im->tw + (size_t)x0, x1 - x0, row);
        }
        t1 = up_clock();
        up_expand_ns += t1 - t0;
        t0 = t1;
        up_whole_rgba += made;
        gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        if (made) {
            gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, im->tw, im->th, 0, GL_RGBA, GL_UNSIGNED_BYTE, expand_buf);
        } else {
            gl.TexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x1 - x0, y1 - y0, GL_RGBA, GL_UNSIGNED_BYTE, expand_buf);
        }
    }
    up_calls_ns += up_clock() - t0;
    if (made) {
        stat_expanded++;
    } else {
        stat_expanded_part++;
        stat_expanded_texels += n;
    }
}

/* CLUT image im's texture for palette row, bound, given the indices written since: the one it has for those colours,
   or one made for them (another's, the least recently drawn with, when it has VARIANTS), its palette set on it once
   with paletted textures */
/* CLUT image im's variant for palette row: the one it has for those colours, or one made for them (another's, the
   least recently drawn with, when it has VARIANTS), its texture to be made whole */
static Variant *variant_of(GpuImage *im, const uint32_t *row)
{
    Variant *v = NULL;
    int i;

    for (i = 0; i < im->nvar; i++) {
        if (memcmp(im->var[i].pal, row, sizeof im->var[i].pal) == 0) {
            v = &im->var[i];
            break;
        }
    }
    if (v == NULL) {
        if (im->nvar < VARIANTS) {
            v = &im->var[im->nvar++];
            v->tex = new_texture(&v->smp);
            v->colours = im->colours || !paletted;
            stat_variants++;
        } else {
            v = &im->var[0];
            for (i = 1; i < im->nvar; i++) {
                if (im->var[i].used < v->used) {
                    v = &im->var[i];
                }
            }
            stat_variants_reused++;
            tiles_written(v, 0, 0, im->tw, im->th);
        }
        memcpy(v->pal, row, sizeof v->pal);
        v->whole = 1;
    }
    v->used = ++var_clock;
    return v;
}

static Variant *variant_now(GpuImage *im, const uint32_t *row)
{
    Variant *v = variant_of(im, row);
    int made = v->whole;

    if (im->colours && !v->colours) {
        made = 1; /* (made again, as colours) */
    }
    if (made && v->colours != (im->colours || !paletted)) {
        if (cur.bound == v->tex) {
            cur.bound = 0;
        }
        gl.DeleteTextures(1, &v->tex); /* (another kind of texture: a new one) */
        stat_tex_live--;
        v->tex = new_texture(&v->smp);
    }
    v->colours = im->colours || !paletted;
    bind_texture(v->tex);
    if (made) {
        if (!v->colours) { /* (before the indices, so the driver makes the image once) */
            stat_palettes++;
            gl.ColorTableEXT(GL_TEXTURE_2D, GL_RGBA, 256, GL_RGBA, GL_UNSIGNED_BYTE, row);
        }
        give_indices(im, row, 0, 0, im->tw, im->th, 1);
        v->nx0 = v->nx1 = 0;
        v->whole = 0;
    } else if (v->nx0 < v->nx1) {
        give_indices(im, row, v->nx0, v->ny0, v->nx1, v->ny1, 0);
        v->nx0 = v->nx1 = 0;
    }
    return v;
}

/* the first pixel's centre a top or left edge at e takes, off_centres moving it an EDGE_OFF back */
static float first_centre(float e)
{
    float c = (float)(int)(e - EDGE_OFF + 8192.5f) - 8192.0f + 0.5f; /* (the centre at e - EDGE_OFF, or past it) */

    return c - 1.0f >= e - EDGE_OFF ? c - 1.0f : c;
}

/* whether the largest texture coordinate of draw d, s (in *top_s) and t (*top_t) as the box takes them, is never
   sampled: each triangle's edges along the axes, off_centres moving them off the pixels' centres (a pixel on a top
   or left edge drawn, on a bottom or right one not). A triangle's largest at a bottom or right edge or corner isn't
   (a sprite's that grows rightwards or down); at a top or left one, only where the first pixels' centres take it
   TOP_DROP or more below (a sprite's turned over, scaled so its edge is off the centres) */
#define TOP_DROP (1.0f / 64.0f)

static void tops_unsampled(const GpuPass *p, const GpuDraw *d, int fst, float ss, float st, int *top_s, int *top_t)
{
    int i, j, k;

    *top_s = *top_t = 1;
    for (i = 0; i + 2 < (d->nx > 0 ? d->nx : d->count); i += 3) {
        const uint16_t *x = &p->x[d->x0 + i];
        const GpuVertex u[3] = { p->v[d->nx > 0 ? x[0] : d->first + i], p->v[d->nx > 0 ? x[1] : d->first + i + 1],
                                 p->v[d->nx > 0 ? x[2] : d->first + i + 2] };
        float x0, y0, val[2][3], x1, y1, x2, y2, den;

        if (!((u[0].x == u[1].x || u[0].x == u[2].x || u[1].x == u[2].x) &&
              (u[0].y == u[1].y || u[0].y == u[2].y || u[1].y == u[2].y))) {
            *top_s = *top_t = 0;
            return;
        }
        x0 = u[0].x < u[1].x ? u[0].x : u[1].x;
        x0 = u[2].x < x0 ? u[2].x : x0;
        y0 = u[0].y < u[1].y ? u[0].y : u[1].y;
        y0 = u[2].y < y0 ? u[2].y : y0;
        x1 = u[1].x - u[0].x, y1 = u[1].y - u[0].y, x2 = u[2].x - u[0].x, y2 = u[2].y - u[0].y;
        den = x1 * y2 - x2 * y1;
        for (j = 0; j < 3; j++) {
            float q = fst ? 1.0f : (u[j].q > 1e-20f ? u[j].q : 1e-20f);

            val[0][j] = u[j].s / q * ss;
            val[1][j] = u[j].t / q * st;
        }
        for (k = 0; k < 2; k++) {
            float top = val[k][0] > val[k][1] ? val[k][0] : val[k][1];
            int n = 0, left = 0, up = 0, corner = 0;

            top = val[k][2] > top ? val[k][2] : top;
            for (j = 0; j < 3; j++) {
                if (val[k][j] == top) {
                    n++;
                    left += u[j].x == x0;
                    up += u[j].y == y0;
                    corner += u[j].x == x0 && u[j].y == y0;
                }
            }
            if (n == 3 || (n == 2 && (left == 2 || up == 2)) || (n == 1 && corner == 1)) {
                float v1 = val[k][1] - val[k][0], v2 = val[k][2] - val[k][0], drop = 0.0f;

                if (den > 1e-6f || den < -1e-6f) { /* (the coordinate's gradient, along x and y) */
                    drop = -((v1 * y2 - v2 * y1) / den * (first_centre(x0) - x0) +
                             (x1 * v2 - x2 * v1) / den * (first_centre(y0) - y0));
                }
                if (!(drop >= TOP_DROP)) {
                    *(k == 0 ? top_s : top_t) = 0;
                }
            }
        }
    }
}

/* the GS's wrap modes' (regions repeating and clamping by the edges) */
static const GLint wrap_mode[4] = { GL_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_REPEAT };

/* one side of a tile holding texels lo to hi of a side of n (hi up to past beyond the tile): its first texel in *o
   and its size; 0 for the whole side, where the box wraps or no smaller tile holds it */
static int tile_side(float lo, float hi, float past, int n, int *o)
{
    int a, m;

    if (lo < 0.0f || hi > (float)n + past) {
        return 0;
    }
    a = (int)lo & ~(TILE_MIN - 1);
    for (m = TILE_MIN; m < n && hi > (float)(a + m) + past; m *= 2) {
    }
    if (m >= n) {
        return 0;
    }
    *o = a + m > n ? n - m : a;
    return m;
}

/* the tile of draw d's CLUT image that holds all the texels d takes, its filter's reach too, bound, sampled and made
   whole if written since: for a draw of a variant of colours, not a region's. A texture coordinate inside a triangle
   lies between its vertices', so their box bounds the texels; the nudge may take a coordinate past the box's last
   edge by itself, which is sampled only where a pixel's centre is on that edge. NULL where its tile would be the
   whole image */
static Tile *tile_texture_now(const GpuPass *p, const GpuDraw *d, int fst)
{
    GpuImage *im = d->texture;
    const GpuConsts *c = &d->c;
    int f = c->tex[0] / GPU_FILTER & 3, linear = f == 1 || (f == 2 && (c->fog[3] & 1));
    float ss = fst ? 1.0f : (float)(1 << c->tex[1]), st = fst ? 1.0f : (float)(1 << c->tex[2]);
    float s0 = 1e30f, s1 = -1e30f, t0 = 1e30f, t1 = -1e30f, reach = linear ? 0.5f : 0.0f;
    int i, y, x0 = 0, y0 = 0, w, h, top_s, top_t;
    Variant *v;
    Tile *t = NULL;

    if (!im->parted || (paletted && !im->colours) || c->wrap[0] >= 2 || c->wrap[1] >= 2 || d->count == 0) {
        return NULL;
    }
    for (i = 0; i < d->count; i++) {
        const GpuVertex *u = &p->v[d->first + i];
        float q = fst ? 1.0f : (u->q > 1e-20f ? u->q : 1e-20f);
        float s = u->s / q * ss + TEXEL_NUDGE, tt = u->t / q * st + TEXEL_NUDGE;

        s0 = s < s0 ? s : s0;
        s1 = s > s1 ? s : s1;
        t0 = tt < t0 ? tt : t0;
        t1 = tt > t1 ? tt : t1;
    }
    tops_unsampled(p, d, fst, ss, st, &top_s, &top_t);
    w = tile_side(s0 - reach, s1 + reach, top_s ? TEXEL_NUDGE * 2 : 0.0f, im->tw, &x0);
    h = tile_side(t0 - reach, t1 + reach, top_t ? TEXEL_NUDGE * 2 : 0.0f, im->th, &y0);
    if (w == 0 && h == 0) {
        return NULL;
    }
    stat_tiles_wrapped += w == 0 || h == 0;
    w = w != 0 ? w : im->tw;
    h = h != 0 ? h : im->th;
    v = variant_of(im, c->test[3] < pal_n ? pal_rows[c->test[3]] : pal_rows[0]);
    if (v->tiles == NULL) {
        v->tiles = calloc(TILES, sizeof *v->tiles);
        if (v->tiles == NULL) {
            return NULL;
        }
    }
    for (i = 0; i < v->ntiles; i++) {
        if (v->tiles[i].x == x0 && v->tiles[i].y == y0 && v->tiles[i].w == w && v->tiles[i].h == h) {
            t = &v->tiles[i];
            bind_texture(t->tex);
            break;
        }
    }
    if (t == NULL && v->ntiles < TILES) {
        t = &v->tiles[v->ntiles++];
        t->tex = new_texture(&t->smp); /* (its filter set before its image: the driver's short way) */
    } else if (t == NULL) {
        t = &v->tiles[0];
        for (i = 1; i < v->ntiles; i++) {
            if (v->tiles[i].used < t->used) {
                t = &v->tiles[i];
            }
        }
        bind_texture(t->tex);
    }
    if (t->x != x0 || t->y != y0 || t->w != w || t->h != h) {
        t->x = x0, t->y = y0, t->w = w, t->h = h;
        t->fresh = 0;
    }
    t->used = ++var_clock;
    if (!t->fresh && paletted) {
        uint64_t u0 = up_clock();

        /* the tile's indices and its palette, the driver making the colours on its own thread (straight into the
           core's memory) and the game's copying a quarter of the bytes; the palette first, so it makes them once */
        gl.ColorTableEXT(GL_TEXTURE_2D, GL_RGBA, 256, GL_RGBA, GL_UNSIGNED_BYTE, v->pal);
        gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl.PixelStorei(GL_UNPACK_ROW_LENGTH, im->tw);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_COLOR_INDEX8_EXT, w, h, 0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE,
                      im->indices + (size_t)y0 * (size_t)im->tw + (size_t)x0);
        gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        up_tiles_ix++;
        up_calls_ns += up_clock() - u0;
    } else if (!t->fresh) {
        size_t need = (size_t)w * (size_t)h * 4;
        uint32_t *o;
        uint64_t u0 = up_clock(), u1;

        if (need > expand_room) {
            free(expand_buf);
            expand_buf = malloc(need);
            expand_room = expand_buf != NULL ? need : 0;
            if (expand_buf == NULL) {
                host_fatal("gpu: no room for a tile");
            }
        }
        o = expand_buf;
        for (y = y0; y < y0 + h; y++) {
            o = expand_run(o, im->indices + (size_t)y * (size_t)im->tw + (size_t)x0, w, v->pal);
        }
        u1 = up_clock();
        up_expand_ns += u1 - u0;
        gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, expand_buf);
        up_tiles_rgba++;
        up_calls_ns += up_clock() - u1;
    }
    if (!t->fresh) {
        t->fresh = 1;
        stat_tiles_made++;
        stat_tile_texels += (uint64_t)w * (uint64_t)h;
    }
    sample(&t->smp, linear ? GL_LINEAR : GL_NEAREST, w < im->tw ? GL_CLAMP_TO_EDGE : wrap_mode[c->wrap[0] & 3],
           h < im->th ? GL_CLAMP_TO_EDGE : wrap_mode[c->wrap[1] & 3]);
    stat_tile_draws++;
    return t;
}

/* ---- the draws ---- */

/* (CFJ_GL1_UPTIME's: the textures made from indices at a draw, timed) */
static Variant *variant(GpuImage *im, const uint32_t *row)
{
    uint64_t t0;
    Variant *v;

    if (uptime_to < 0) {
        return variant_now(im, row);
    }
    t0 = host_clock_ns();
    v = variant_now(im, row);
    up_made_ns += host_clock_ns() - t0;
    return v;
}

static Tile *tile_texture(const GpuPass *p, const GpuDraw *d, int fst)
{
    uint64_t t0;
    Tile *r;

    if (uptime_to < 0) {
        return tile_texture_now(p, d, fst);
    }
    t0 = host_clock_ns();
    r = tile_texture_now(p, d, fst);
    up_made_ns += host_clock_ns() - t0;
    return r;
}

static void texture(GpuImage *im, const GpuConsts *c)
{
    const GLint *wrap = wrap_mode;
    int f = c->tex[0] / GPU_FILTER & 3, linear = f == 1 || (f == 2 && (c->fog[3] & 1));

    if (c->wrap[0] >= 2 || c->wrap[1] >= 2) {
        int n = 1 << c->tex[1], m = 1 << c->tex[2];

        if (!((c->wrap[0] == 2 && (c->wrap[2] & 0xFFFF) == 0 && c->wrap[2] >> 16 == n - 1) || c->wrap[0] < 2) ||
            !((c->wrap[1] == 2 && (c->wrap[3] & 0xFFFF) == 0 && c->wrap[3] >> 16 == m - 1) || c->wrap[1] < 2)) {
            odd[ODD_REGION]++;
        }
    }
    if (im->window) {
        demote(im);
    }
    if (im->indices != NULL) {
        Variant *v = variant(im, c->test[3] < pal_n ? pal_rows[c->test[3]] : pal_rows[0]);

        sample(&v->smp, linear ? GL_LINEAR : GL_NEAREST, wrap[c->wrap[0] & 3], wrap[c->wrap[1] & 3]);
    } else {
        bind_texture(im->tex);
        sample(&im->smp, linear ? GL_LINEAR : GL_NEAREST, wrap[c->wrap[0] & 3], wrap[c->wrap[1] & 3]);
    }
}

/* where the pass's draws that test Z (greater or equal, or greater) may reach Z the pass hasn't set: their
   vertices' box in their scissors, in *box (x0, y0, x1, y1, ends excluded), but not a draw inside a Z clear before
   it (the game's own clear of the frame's Z, at its start); 0 if none */
static int z_box(const GpuPass *p, int *box)
{
    int k, i, any = 0, set = 0, set_box[4] = { 0, 0, 0, 0 };

    for (k = 0; k < p->nd; k++) {
        const GpuDraw *d = &p->d[k];
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        int bx0, by0, bx1, by1;

        if (d->kind == GPU_DRAW_CLEAR && (d->clear & GPU_CLEAR_Z) &&
            (!set || (d->sx1 - d->sx0) * (d->sy1 - d->sy0) > (set_box[2] - set_box[0]) * (set_box[3] - set_box[1]))) {
            set = 1; /* (the largest so far) */
            set_box[0] = d->sx0;
            set_box[1] = d->sy0;
            set_box[2] = d->sx1;
            set_box[3] = d->sy1;
            continue;
        }
        if (GPU_KEY_ZTST(d->key) < 2 || d->count == 0) {
            continue;
        }
#if defined(__ARM_NEON)
        { /* (x and y side by side, without the VFP's compare and flag move for each) */
            float32x2_t lo = vdup_n_f32(1e9f), hi = vdup_n_f32(-1e9f);

            for (i = 0; i < d->count; i++) {
                float32x2_t xy = vld1_f32(&p->v[d->first + i].x);

                lo = vmin_f32(lo, xy);
                hi = vmax_f32(hi, xy);
            }
            x0 = vget_lane_f32(lo, 0);
            y0 = vget_lane_f32(lo, 1);
            x1 = vget_lane_f32(hi, 0);
            y1 = vget_lane_f32(hi, 1);
        }
#else
        for (i = 0; i < d->count; i++) {
            const GpuVertex *v = &p->v[d->first + i];

            x0 = v->x < x0 ? v->x : x0;
            y0 = v->y < y0 ? v->y : y0;
            x1 = v->x > x1 ? v->x : x1;
            y1 = v->y > y1 ? v->y : y1;
        }
#endif
        /* a pixel wider each way, then in the scissor */
        bx0 = (int)x0 - 1;
        by0 = (int)y0 - 1;
        bx1 = (int)x1 + 2;
        by1 = (int)y1 + 2;
        bx0 = bx0 < d->sx0 ? d->sx0 : bx0;
        by0 = by0 < d->sy0 ? d->sy0 : by0;
        bx1 = bx1 > d->sx1 ? d->sx1 : bx1;
        by1 = by1 > d->sy1 ? d->sy1 : by1;
        if (bx0 >= bx1 || by0 >= by1 ||
            (set && bx0 >= set_box[0] && by0 >= set_box[1] && bx1 <= set_box[2] && by1 <= set_box[3])) {
            continue;
        }
        if (!any) {
            box[0] = bx0;
            box[1] = by0;
            box[2] = bx1;
            box[3] = by1;
            any = 1;
        } else {
            box[0] = bx0 < box[0] ? bx0 : box[0];
            box[1] = by0 < box[1] ? by0 : box[1];
            box[2] = bx1 > box[2] ? bx1 : box[2];
            box[3] = by1 > box[3] ? by1 : box[3];
        }
    }
    return any;
}

/* the Z buffer at 0 (as the GS's memory starts), in box or (NULL) all of it */
static void clear_z(const int *box)
{
    if (box != NULL) {
        scissor(1, box[0], box[1], box[2], box[3]);
    } else {
        scissor(0, 0, 0, 0, 0);
    }
    if (!cur.valid || !cur.zwrite) {
        cur.zwrite = 1;
        gl.DepthMask(1);
    }
    gl.ClearDepth(0.0);
    gl.Clear(GL_DEPTH_BUFFER_BIT);
}

/* (z_lost_test) the Z the box holds, before it's cleared: the pixels not 0 counted */
static void z_held(const int *box)
{
    size_t n = (size_t)(box[2] - box[0]) * (size_t)(box[3] - box[1]), i, held = 0;

    if (n > z_read_room) {
        free(z_read);
        z_read_room = n;
        z_read = malloc(n * sizeof *z_read);
        if (z_read == NULL) {
            host_fatal("gpu: no room for a Z box");
        }
    }
    gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
    gl.ReadPixels(box[0], box[1], box[2] - box[0], box[3] - box[1], GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, z_read);
    for (i = 0; i < n; i++) {
        held += z_read[i] != 0;
    }
    if (held != 0) {
        stat_z_held++;
        stat_z_held_pixels += held;
        if (sums_test) {
            host_log("gpu: vsync %u: Z held over %lu pixels cleared", host_vsyncs, (unsigned long)held);
        }
    }
}

/* (alpha a against ref as the alpha test does) */
static int alpha_passes(int atst, int a, int ref)
{
    switch (atst & 7) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return a < ref;
    case 3:
        return a <= ref;
    case 4:
        return a == ref;
    case 5:
        return a >= ref;
    case 6:
        return a > ref;
    default:
        return a != ref;
    }
}

/* an untextured draw whose vertices' alpha is the same and settles its alpha test the way that draws nothing (the
   game's Z clears are each two: the pixels that pass, with alpha 0 against "not 0", and the Z of those that fail);
   an alpha other than 0 or 255 decides it only if the alphas next to it, which the GPU's interpolation may give,
   decide it the same way */
static int draws_nothing(const GpuPass *p, const GpuDraw *d, int tme)
{
    const GpuConsts *c = &d->c;
    int i, a, ref, lo, hi, which;

    if (tme || c->test[2] == GPU_PASS_ALL || d->count == 0) {
        return 0;
    }
    a = (int)(p->v[d->first].rgba >> 24);
    for (i = 1; i < d->count; i++) {
        if ((int)(p->v[d->first + i].rgba >> 24) != a) {
            return 0;
        }
    }
    a = a >= 128 ? 255 : a * 2; /* (as the vertices give it, and the reference as alpha_state sets it) */
    ref = c->test[1] * 2 > 255 ? 255 : c->test[1] * 2;
    lo = a == 0 || a == 255 ? a : a - 1;
    hi = a == 0 || a == 255 ? a : a + 1;
    which = c->test[2] == GPU_PASS_PASSING;
    for (a = lo; a <= hi; a++) {
        if (alpha_passes(c->test[0], a, ref) == which) {
            return 0;
        }
    }
    return 1;
}

/* a clear op, draw k: the colour (all its channels) and Z in box, in one glClear (a clear on the MiSTer's core is a
   fill; gpu_draw.c leaves out the Z clears cleared again before a Z test) */
static void clear_op(const GpuPass *p, GpuImage *depth, int k, const int *box)
{
    const GpuDraw *d = &p->d[k];
    GLbitfield bits = 0;

    if (d->clear & GPU_CLEAR_COLOUR) {
        uint32_t c = d->clear_rgba, a = c >> 24;

        if (!cur.valid || cur.mask != 15) {
            cur.mask = 15;
            gl.ColorMask(1, 1, 1, 1);
        }
        gl.ClearColor((float)(c & 255) / 255.0f, (float)(c >> 8 & 255) / 255.0f, (float)(c >> 16 & 255) / 255.0f,
                      (float)(a >= 128 ? 255 : a * 2) / 255.0f);
        bits |= GL_COLOR_BUFFER_BIT;
        stat_clears++;
    }
    if ((d->clear & GPU_CLEAR_Z) && depth != NULL) {
        if (!cur.valid || !cur.zwrite) {
            cur.zwrite = 1;
            gl.DepthMask(1);
        }
        gl.ClearDepth(d->clear_z);
        bits |= GL_DEPTH_BUFFER_BIT;
        depth->z_written = 1;
        stat_z_clears++;
    }
    if (bits != 0) {
        scissor(1, box[0], box[1], box[2], box[3]);
        gl.Clear(bits);
        cur.valid = 1;
    }
}

static void pass_draw(const GpuPass *p)
{
    GpuImage *colour = p->colour, *depth = p->depth;
    GLuint fbo;
    int k, i, lost, to_window = colour->window;
    float ox = 0.0f, oy = 0.0f;
    uint64_t t0 = host_clock_ns();

    stat_passes++;
    prof_in(PROF_SUBMIT);
    prof_count(PROF_PASSES, 1);
    prof_count(PROF_DRAWS, (uint64_t)p->nd);
    if (depth != NULL && (depth->tw != colour->tw || depth->th != colour->th)) {
        odd[ODD_DEPTH_SIZE]++;
        depth = NULL;
    }
    if (p->nv > verts_room) {
        free(verts);
        verts_room = p->nv + 1024;
        verts = malloc(sizeof(Vert) * (size_t)verts_room);
        if (verts == NULL) {
            host_fatal("gpu: no room for %d vertices", p->nv);
        }
    }
    if (to_window) {
        /* the window's Z holds the Z buffer's values only as this frame's passes into it left them */
        fbo = win_fbo;
        lost = depth != NULL && depth->z_written && (fbo != cur.fbo || win_z != depth);
        win_z = depth;
        win_holds = colour;
        stat_direct_passes++;
        map_on = 1;
        map_ox = colour->ox;
        map_oy = colour->oy;
        map_x0 = colour->px0 + colour->ox;
        map_y0 = colour->py0 + colour->oy;
        map_x1 = colour->px1 + colour->ox;
        map_y1 = colour->py1 + colour->oy;
        if (window_vertices) { /* (the driver's window vertices take no viewport: placed here) */
            ox = (float)colour->ox;
            oy = (float)colour->oy;
        }
    } else {
        fbo = fbo_for(colour, depth);
        lost = depth != NULL && fbo != cur.fbo && depth->z_written;
        stat_z_split += depth != NULL && depth == win_z;
        map_on = 0;
    }
    bind_fbo(fbo);
    if (!to_window) {
        view(colour->tw, colour->th, 0, 0, 0);
    } else if (window_vertices) {
        view(win_w, win_h, win_up, 0, 0);
    } else { /* (the image's viewport placed in the window, its vertices as they are) */
        view(colour->tw, colour->th, win_up, colour->ox, win_up ? win_h - colour->oy - colour->th : colour->oy);
    }
    colour->drawn = 1;
    if (depth != NULL && !depth->cleared) { /* a new Z buffer at 0, as the GS's memory starts */
        depth->cleared = 1;
        depth->z_written = 0;
        clear_z(NULL);
    } else if (lost) {
        int box[4];

        /* back into a target whose Z was written: a GPU that lost it (the self-test's) has its far plane there,
           which every GS test fails, so it's 0 again, but only where this pass's draws that test Z reach before the
           pass clears Z there itself (a clear of the whole buffer is a whole frame's fill on the MiSTer's core); left
           written, for the next time */
        stat_z_lost++;
        if (z_box(p, box)) {
            stat_z_boxes++;
            stat_z_box_pixels += (uint64_t)(box[2] - box[0]) * (uint64_t)(box[3] - box[1]);
            if (z_lost_test && !to_window) {
                z_held(box);
            }
            if (z_lost || to_window) {
                clear_z(box);
            }
        }
    }
    arrays(verts);
    for (k = 0; k < p->nd; k++) {
        const GpuDraw *d = &p->d[k];
        const GpuConsts *c = &d->c;
        int tme = (c->tex[0] & GPU_TME) != 0 && d->texture != NULL, fst = (c->tex[0] & GPU_FST) != 0;
        int quads, n;
        Tile *tiled;
        float su = 1.0f, sv = 1.0f, nudge_s = 0.0f, nudge_t = 0.0f, off_s = 0.0f, off_t = 0.0f;
        Vert *o = verts + d->first;

        if (d->kind == GPU_DRAW_CLEAR) {
            int box[4] = { d->sx0, d->sy0, d->sx1, d->sy1 };

            clear_op(p, depth, k, box);
            continue;
        }
        stat_draws++;
        if (depth != NULL && (d->key & GPU_KEY_ZWRITE)) {
            depth->z_written = 1;
        }
        if (draws_nothing(p, d, tme)) {
            stat_unlit++;
            stat_unlit_pixels += (uint64_t)(d->sx1 - d->sx0) * (uint64_t)(d->sy1 - d->sy0);
            continue;
        }
        blend_state(d->key, d->blend_const, depth != NULL);
        stat_dst_alpha += to_window && !win_alpha && (d->key & GPU_KEY_BLEND) &&
                          (GPU_KEY_SRC(d->key) == 4 || GPU_KEY_SRC(d->key) == 5 || GPU_KEY_DST(d->key) == 4 ||
                           GPU_KEY_DST(d->key) == 5);
        alpha_state(c);
        odd[ODD_FOG] += (c->tex[0] & GPU_FGE) != 0;
        odd[ODD_FBA] += (c->tex[0] & GPU_FBA) != 0;
        scissor(1, d->sx0, d->sy0, d->sx1, d->sy1);
        if (tme) {
            tiled = d->texture->indices != NULL ? tile_texture(p, d, fst) : NULL;
            if (tiled == NULL) {
                texture(d->texture, c);
            }
            if (fst) {
                su = 1.0f / (float)d->texture->tw;
                sv = 1.0f / (float)d->texture->th;
                nudge_s = nudge_t = TEXEL_NUDGE; /* (in texels) */
            } else {
                nudge_s = TEXEL_NUDGE / (float)(1 << c->tex[1]);
                nudge_t = TEXEL_NUDGE / (float)(1 << c->tex[2]);
                su = (float)(1 << c->tex[1]) / (float)d->texture->tw;
                sv = (float)(1 << c->tex[2]) / (float)d->texture->th;
            }
            if (tiled != NULL) { /* (the tile's coordinates: its texels from its corner) */
                su *= (float)d->texture->tw / (float)tiled->w;
                sv *= (float)d->texture->th / (float)tiled->h;
                off_s = (float)tiled->x / (float)tiled->w;
                off_t = (float)tiled->y / (float)tiled->h;
            }
        }
        combine(tme ? (uint32_t)(1 | ((c->tex[0] & GPU_TCC) != 0) << 1 | (c->tex[0] / GPU_TFX & 3) << 2) : 0);
        cur.valid = 1;
        /* in the window's coordinates first; Q is 1 but for a textured draw without FST, which alone divides (the
           MiSTer's divides are slow) */
        quads = shared_corners(p, d) ? d->count / 6 : 0;
        n = quads ? quads * 4 : d->count;
        if (tme && !fst) {
            for (i = 0; i < n; i++) {
                const GpuVertex *v = &p->v[d->first + (quads ? (i >> 2) * 6 + corner[i & 3] : i)];
                float q = v->q > 1e-20f ? v->q : 1e-20f;

                o[i].x = v->x + ox;
                o[i].y = v->y + oy;
                o[i].z = v->z;
                o[i].w = q;
                o[i].s = (v->s / q + nudge_s) * su - off_s;
                o[i].t = (v->t / q + nudge_t) * sv - off_t;
                o[i].rgba = v->rgba;
            }
        } else {
            for (i = 0; i < n; i++) {
                const GpuVertex *v = &p->v[d->first + (quads ? (i >> 2) * 6 + corner[i & 3] : i)];
                uint32_t a = v->rgba >> 24;

                o[i].x = v->x + ox;
                o[i].y = v->y + oy;
                o[i].z = v->z;
                o[i].w = 1.0f;
                o[i].s = (v->s + nudge_s) * su - off_s;
                o[i].t = (v->t + nudge_t) * sv - off_t;
                /* the GS's alpha 128 OpenGL's 1 where no texture gives it */
                o[i].rgba = tme ? v->rgba : (v->rgba & 0xFFFFFFu) | (a >= 128 ? 255u : a * 2) << 24;
            }
        }
        if (quads) {
            off_centres_quads(o, quads, tme);
        } else if (d->flags & GPU_DRAW_MESH) { /* (its edges as they are: no sprite's) */
            stat_corners += (unsigned)d->nx;
            stat_corners_shared += (unsigned)(d->nx - d->count);
        } else if (d->nx > 0) { /* (the triangles it moves have their three vertices to themselves, in a row) */
            const uint16_t *x = p->x + d->x0;

            for (i = 0; i < d->nx; i += 3, x += 3) {
                if (x[1] == x[0] + 1 && x[2] == x[0] + 2 && off_centre(&p->v[x[0]])) {
                    off_centres(verts + x[0], 3, tme);
                }
            }
            stat_corners += (unsigned)d->nx;
            stat_corners_shared += (unsigned)(d->nx - d->count);
        } else {
            off_centres(o, n, tme);
        }
        if (!window_vertices) {
            for (i = 0; i < n; i++) {
                place(&o[i], o[i].x, o[i].y, o[i].z, o[i].w);
            }
        }
        if (quads) { /* (the driver makes each corner once, its triangles' as before) */
            uint16_t *x;

            corners_fit(quads * 6);
            for (i = 0, x = corners_index; i < quads; i++, x += 6) {
                uint16_t b = (uint16_t)(d->first + i * 4);

                x[0] = b;
                x[1] = (uint16_t)(b + 1);
                x[2] = (uint16_t)(b + 2);
                x[3] = (uint16_t)(b + 1);
                x[4] = (uint16_t)(b + 2);
                x[5] = (uint16_t)(b + 3);
            }
            stat_quads += (unsigned)quads;
        }
        if (quads || d->nx > 0) {
            const uint16_t *x = quads ? corners_index : p->x + d->x0;
            int nx = quads ? d->count : d->nx;

            if (gl.DrawRangeElements != NULL) {
                gl.DrawRangeElements(GL_TRIANGLES, (GLuint)d->first, (GLuint)(d->first + n - 1), nx,
                                     GL_UNSIGNED_SHORT, x);
            } else {
                gl.DrawElements(GL_TRIANGLES, nx, GL_UNSIGNED_SHORT, x);
            }
        } else {
            gl.DrawArrays(GL_TRIANGLES, d->first, d->count);
        }
    }
    ns_pass += host_clock_ns() - t0;
    prof_out(PROF_SUBMIT);
}

/* ---- the window images' frames, kept (direct) ---- */

static void *room_for(void *p, int *room, int want, size_t size)
{
    void *q;

    if (want <= *room) {
        return p;
    }
    q = realloc(p, (size_t)(want + want / 2 + 16) * size);
    if (q == NULL) {
        host_fatal("gpu: no room to keep a frame");
    }
    *room = want + want / 2 + 16;
    return q;
}

/* f to hold a new frame */
static void frame_begin(Frame *f)
{
    f->nv = f->nx = f->nd = f->np = f->nt = f->npal = 0;
    f->serial = ++frame_serial;
    f->ok = 1;
    f->whole = 0;
}

/* texture im's version for f: a texture read at two versions in one frame can't be read so again */
static void kept_tex(Frame *f, GpuImage *im, unsigned ver)
{
    int i;

    if (im->kept_mark == f->serial) {
        for (i = 0; i < f->nt; i++) {
            if (f->t[i].im == im) {
                f->ok &= f->t[i].ver == ver;
                return;
            }
        }
    }
    im->kept_mark = f->serial;
    f->t = room_for(f->t, &f->room_t, f->nt + 1, sizeof *f->t);
    f->t[f->nt].im = im;
    f->t[f->nt++].ver = ver;
}

/* pass p kept in f, and the palette rows its draws read */
static void frame_keep(Frame *f, const GpuPass *p)
{
    int k;

    f->v = room_for(f->v, &f->room_v, f->nv + p->nv, sizeof *f->v);
    f->d = room_for(f->d, &f->room_d, f->nd + p->nd, sizeof *f->d);
    f->p = room_for(f->p, &f->room_p, f->np + 1, sizeof *f->p);
    memcpy(f->v + f->nv, p->v, sizeof *p->v * (size_t)p->nv);
    if (p->nx > 0) {
        f->x = room_for(f->x, &f->room_x, f->nx + p->nx, sizeof *f->x);
        memcpy(f->x + f->nx, p->x, sizeof *p->x * (size_t)p->nx);
    }
    memcpy(f->d + f->nd, p->d, sizeof *p->d * (size_t)p->nd);
    stat_kept_bytes += sizeof *p->v * (size_t)p->nv + sizeof *p->d * (size_t)p->nd;
    f->p[f->np].depth = p->depth;
    f->p[f->np].v0 = f->nv;
    f->p[f->np].nv = p->nv;
    f->p[f->np].x0 = f->nx;
    f->p[f->np].nx = p->nx;
    f->p[f->np].d0 = f->nd;
    f->p[f->np].nd = p->nd;
    f->np++;
    f->nv += p->nv;
    f->nx += p->nx;
    f->nd += p->nd;
    if (p->depth != NULL) {
        kept_tex(f, p->depth, 0);
    }
    if (pal_n > row_room) { /* (each pass's rows: the batch's palettes) */
        row_at = room_for(row_at, &row_room, pal_n, sizeof *row_at);
        row_pass = realloc(row_pass, sizeof *row_pass * (size_t)row_room);
        if (row_pass == NULL) {
            host_fatal("gpu: no room to keep a frame");
        }
        memset(row_pass, 0, sizeof *row_pass * (size_t)row_room);
    }
    keep_serial++;
    for (k = f->nd - p->nd; k < f->nd; k++) {
        GpuDraw *d = &f->d[k];
        int row = d->c.test[3] < pal_n ? d->c.test[3] : 0;

        if (d->kind == GPU_DRAW_CLEAR || d->texture == NULL) {
            continue;
        }
        kept_tex(f, d->texture, d->texture->ver);
        if (d->texture->indices == NULL || pal_n == 0) {
            continue;
        }
        if (row_pass[row] != keep_serial) { /* the row kept, once a pass, its draws' index into the frame's rows */
            row_pass[row] = keep_serial;
            f->pal = room_for(f->pal, &f->room_pal, f->npal + 1, sizeof *f->pal);
            memcpy(f->pal[f->npal], pal_rows[row], sizeof f->pal[0]);
            stat_kept_bytes += sizeof f->pal[0];
            row_at[row] = f->npal++;
        }
        d->c.test[3] = row_at[row];
    }
}

/* f can be drawn again as it was: its textures there and as they were */
static int frame_good(const Frame *f)
{
    int i;

    if (!f->ok || f->np == 0) {
        return 0;
    }
    for (i = 0; i < f->nt; i++) {
        if (f->t[i].im->kind != GPU_DEPTH && f->t[i].im->ver != f->t[i].ver) {
            return 0;
        }
    }
    return 1;
}

/* window image im's kept frame drawn into the window again */
static void frame_again(GpuImage *im)
{
    const Frame *f = &im->kept;
    const uint32_t (*rows)[256] = pal_rows;
    int n = pal_n, i;

    pal_rows = (const uint32_t(*)[256])f->pal;
    pal_n = f->npal;
    for (i = 0; i < f->np; i++) {
        GpuPass q;

        q.colour = im;
        q.depth = f->p[i].depth;
        q.w = im->w;
        q.h = im->h;
        q.v = f->v + f->p[i].v0;
        q.nv = f->p[i].nv;
        q.x = f->x + f->p[i].x0;
        q.nx = f->p[i].nx;
        q.d = f->d + f->p[i].d0;
        q.nd = f->p[i].nd;
        pass_draw(&q);
    }
    pal_rows = rows;
    pal_n = n;
}

/* the kept frames that read image im, which is going: not to be drawn again */
static void frames_lose(GpuImage *im)
{
    int i, j;

    for (i = 0; i < nwins; i++) {
        Frame *f = &wins[i]->kept;

        for (j = 0; j < f->nt; j++) {
            if (f->t[j].im == im) {
                f->ok = 0;
                break;
            }
        }
    }
}

/* the pass's first draw clears the whole picture's colour */
static int whole_clear(const GpuImage *im, const GpuPass *p)
{
    const GpuDraw *d = &p->d[0];

    return p->nd > 0 && d->kind == GPU_DRAW_CLEAR && (d->clear & GPU_CLEAR_COLOUR) && d->sx0 <= im->px0 &&
           d->sy0 <= im->py0 && d->sx1 >= im->px1 && d->sy1 >= im->py1;
}

static void pass(const GpuPass *p)
{
    GpuImage *im = p->colour;

    if (im->window) {
        Frame *f = &im->kept;

        if (whole_clear(im, p)) { /* (all before it covered) */
            frame_begin(f);
            f->whole = 1;
        } else if (win_holds != im) { /* the window has another's frame or none: im's drawn again first */
            if (f->whole && frame_good(f)) {
                stat_replayed++;
                frame_again(im);
            } else {
                stat_unkept++;
                frame_begin(f);
            }
            if (sums_test) {
                host_log("gpu: vsync %u: a buffer drawn over: its frame %sdrawn again first", host_vsyncs,
                         win_holds == im ? "" : "NOT ");
            }
        }
        if (keep_frames) {
            frame_keep(f, p);
        }
    }
    im->ver++;
    pass_draw(p);
}

static void flush(void)
{
}

static GpuApi gl1_api = { .image_new = image_new, .image_free = image_free, .image_upload = image_upload,
                          .image_download = image_download, .palettes = palettes, .pass = pass, .flush = flush,
                          .corners = 1 };

/* ---- the start, the picture ---- */

/* a rectangle of the self-test's: two triangles, rows y0 to y1 - 1 and columns x0 to x1 - 1, its texels 0 to 8 */
static void test_rect(GpuVertex *v, GpuDraw *d, int first, int x0, int y0, int x1, int y1, float z, uint32_t rgba,
                      uint32_t key)
{
    static const int cx[6] = { 0, 1, 0, 1, 0, 1 }, cy[6] = { 0, 0, 1, 0, 1, 1 };
    int k;

    for (k = 0; k < 6; k++) {
        GpuVertex *o = &v[first + k];

        memset(o, 0, sizeof *o);
        o->x = (float)(cx[k] ? x1 : x0) + 0.5f;
        o->y = (float)(cy[k] ? y1 : y0) + 0.5f;
        o->z = z;
        o->s = cx[k] ? 8.0f : 0.0f;
        o->t = cy[k] ? 8.0f : 0.0f;
        o->q = 1.0f;
        o->rgba = rgba;
    }
    memset(d, 0, sizeof *d);
    d->first = first;
    d->count = 6;
    d->key = (uint32_t)15 << 12 | key;
    d->sx1 = 64;
    d->sy1 = GPU_TARGET_H;
}

static uint32_t test_pixel(GpuImage *im, int x, int y)
{
    uint32_t px;

    image_download(im, x, y, 1, 1, &px);
    return px & 0xFFFFFF;
}

/* For the log: where a draw's rows and a texture's rows land, the scissor, and what a target keeps when another
   has been drawn meanwhile (its pixels, its Z buffer's written and cleared parts), and pixels written over it */
static void self_test(void)
{
    enum { RED = 0xFF, GREEN = 0xFF00, BLUE = 0xFF0000 };
    static uint32_t texels[64], blue[64];
    GpuImage *target = image_new(64, GPU_TARGET_H, GPU_RGBA8), *other = image_new(64, GPU_TARGET_H, GPU_RGBA8);
    GpuImage *z = image_new(64, GPU_TARGET_H, GPU_DEPTH), *tex = image_new(8, 8, GPU_RGBA8);
    const uint32_t always = 1u << 9, gequal = 2u << 9, red = 0x800000FFu, green = 0x8000FF00u;
    GpuVertex v[36];
    GpuDraw d[6];
    GpuPass p;
    uint32_t px[10], alpha;
    int i, scissored = 0;

    for (i = 0; i < 64; i++) {
        texels[i] = i < 8 ? 0xFF00FF00u : 0xFFFF0000u; /* row 0 green, the rest blue */
        blue[i] = 0xFFFF0000u;
    }
    image_upload(tex, 0, 0, 8, 8, texels, 32);
    /* red rows 0 to 3; the texture over rows 8 to 15; red over rows 0 to 15 at columns 8 to 15, scissored to rows 4
       and 5; rows 32 to 39 red with Z 0.5 written; green over rows 40 to 47 at Z 0.75, where Z is as cleared (0) */
    test_rect(v, &d[0], 0, 0, 0, 8, 4, 0.5f, red, always);
    test_rect(v, &d[1], 6, 0, 8, 8, 16, 0.5f, red, always);
    d[1].texture = tex;
    d[1].c.tex[0] = GPU_TME | GPU_FST | GPU_TFX; /* DECAL */
    d[1].c.tex[1] = d[1].c.tex[2] = 3;
    d[1].c.tex[3] = 8;
    d[1].c.wrap[0] = d[1].c.wrap[1] = 1;
    test_rect(v, &d[2], 12, 8, 0, 16, 16, 0.5f, red, always);
    d[2].sy0 = 4;
    d[2].sy1 = 6;
    test_rect(v, &d[3], 18, 0, 32, 8, 40, 0.5f, red, always | GPU_KEY_ZWRITE);
    test_rect(v, &d[4], 24, 0, 40, 8, 48, 0.75f, green, gequal);
    memset(&p, 0, sizeof p);
    p.colour = target;
    p.depth = z;
    p.w = 64;
    p.h = GPU_TARGET_H;
    p.v = v;
    p.nv = 30;
    p.d = d;
    p.nd = 5;
    pass(&p);
    /* another target drawn, then the first again: green over rows 32 to 39 at Z 0.25 (behind the 0.5 written) and
       over rows 48 to 55 at 0.75 (in front of the cleared Z); blue written over rows 20 to 23 */
    p.colour = other;
    p.depth = NULL;
    p.nd = 1;
    pass(&p);
    test_rect(v, &d[0], 0, 0, 32, 8, 40, 0.25f, green, gequal);
    test_rect(v, &d[1], 6, 0, 48, 8, 56, 0.75f, green, gequal);
    p.colour = target;
    p.depth = z;
    p.nv = 12;
    p.nd = 2;
    pass(&p);
    image_upload(target, 0, 20, 8, 4, blue, 32);
    for (i = 0; i < 8; i++) {
        scissored |= (test_pixel(target, 8, i) == RED) << i;
    }
    px[0] = test_pixel(target, 0, 0);
    px[1] = test_pixel(target, 0, 3);
    px[2] = test_pixel(target, 0, 4);
    px[3] = test_pixel(target, 0, 8);
    px[4] = test_pixel(target, 0, 9);
    px[5] = test_pixel(target, 0, 20);
    px[6] = test_pixel(target, 0, 32);
    px[7] = test_pixel(target, 0, 40);
    px[8] = test_pixel(target, 0, 48);
    px[9] = test_pixel(target, 7, 3);
    host_log("gpu: the GS's row 0 drawn %s; a texture's rows sampled %s; rows 4 and 5 scissored %s",
             px[0] == RED && px[1] == RED && px[2] == 0 && px[9] == RED ? "at the image's start" : "elsewhere",
             px[3] == GREEN && px[4] == BLUE ? "in order" : "otherwise", scissored == 0x30 ? "right" : "wrong");
    host_log("gpu: a target drawn again keeps its pixels: %s; its Z cleared: %s, written: %s, kept: %s; pixels "
             "written over it: %s",
             px[0] == RED ? "yes" : "no", px[7] == GREEN ? "yes" : "no", px[6] == RED ? "yes" : "no",
             px[8] == GREEN ? "yes" : "no", px[5] == BLUE ? "yes" : "no");
    z_lost = px[8] != GREEN;
    z_lost_test = getenv("CFJ_GL1_Z_LOST") != NULL;
    sums_test = getenv("CFJ_GL1_SUMS") != NULL;
    if (getenv("CFJ_GL1_UPTIME") != NULL) {
        sscanf(getenv("CFJ_GL1_UPTIME"), "%d,%d", &uptime_from, &uptime_to);
    }
    if (z_lost_test) {
        z_lost = 1;
    }
    host_log("gpu: test %06lX %06lX %06lX %06lX %06lX %06lX %06lX %06lX %06lX %06lX %02X", (unsigned long)px[0],
             (unsigned long)px[1], (unsigned long)px[2], (unsigned long)px[3], (unsigned long)px[4],
             (unsigned long)px[5], (unsigned long)px[6], (unsigned long)px[7], (unsigned long)px[8],
             (unsigned long)px[9], scissored);
    /* the blend's alpha: red at alpha 128 (OpenGL's 1) blended over by alpha 32 (its 64/255) with SRC_ALPHA and
       INV_SRC_ALPHA writes 64 where the alpha's factors are apart (ONE, ZERO), about 207 where they're the colour's */
    test_rect(v, &d[0], 0, 0, 56, 8, 64, 0.5f, red, always);
    test_rect(v, &d[1], 6, 0, 56, 8, 64, 0.5f, 0x2000FF00u, always | GPU_KEY(GPU_F_SRC_A, GPU_F_INV_SRC_A, GPU_OP_ADD));
    p.depth = NULL;
    pass(&p);
    image_download(target, 0, 56, 1, 1, &alpha);
    alpha_apart = alpha >> 24 < 128;
    host_log("gpu: a blend's alpha %s (%lu)", alpha_apart ? "written as the source's" : "blended as the colour",
             (unsigned long)(alpha >> 24));
    image_free(tex);
    image_free(z);
    image_free(other);
    image_free(target);
    stat_passes = stat_draws = stat_uploads = stat_copies = stat_downloads = stat_z_lost = stat_z_boxes = 0;
    stat_z_box_pixels = 0;
    stat_unlit = 0;
    stat_unlit_pixels = 0;
    stat_clears = stat_z_clears = 0;
    ns_pass = ns_upload = ns_download = 0;
}

int gpu_gl1_start(void *(*proc)(const char *name))
{
    const char *ext, *version;
    static const uint32_t one = 0xFFFFFFFFu;

#define GL1_FIND(ret, name, args) gl.name = (ret(GL1_CALL *) args)proc("gl" #name);
#define GL1_FIND_EXT(ret, name, args)                                                                                  \
    gl.name = (ret(GL1_CALL *) args)proc("gl" #name "EXT");                                                         \
    if (gl.name == NULL) {                                                                                             \
        gl.name = (ret(GL1_CALL *) args)proc("gl" #name);                                                           \
    }
    GL1_NEEDED(GL1_FIND)
    driver_stats = (const DriverStats *(*)(void))proc("pnd_gl_get_stats");
    GL1_FBO(GL1_FIND_EXT)
    GL1_OPTIONAL(GL1_FIND)
#undef GL1_FIND
#undef GL1_FIND_EXT
#define GL1_CHECK(ret, name, args)                                                                                     \
    if (gl.name == NULL) {                                                                                             \
        host_log("gpu: OpenGL has no gl" #name);                                                                     \
        return 0;                                                                                                      \
    }
    GL1_NEEDED(GL1_CHECK)
    GL1_FBO(GL1_CHECK)
#undef GL1_CHECK
    version = (const char *)gl.GetString(GL_VERSION);
    ext = (const char *)gl.GetString(GL_EXTENSIONS);
    if (ext == NULL) {
        ext = "";
    }
    host_log("gpu: OpenGL %s, %s, %s", version != NULL ? version : "?", (const char *)gl.GetString(GL_RENDERER),
             (const char *)gl.GetString(GL_VENDOR));
    if (gl.GetString(GL_VENDOR) == NULL || strcmp((const char *)gl.GetString(GL_VENDOR), "Pinedra") != 0) {
        driver_stats = NULL; /* (another GL's GetProcAddress may give a pointer for any name) */
    }
    paletted = strstr(ext, "GL_EXT_paletted_texture") != NULL && gl.ColorTableEXT != NULL;
    keep_indices = getenv("CFJ_GL1_KEEP_INDICES") != NULL;
    whole_indices = getenv("CFJ_GL1_WHOLE_INDICES") == NULL || atoi(getenv("CFJ_GL1_WHOLE_INDICES")) != 0;
    spare_on = getenv("CFJ_GL1_SPARE") == NULL || atoi(getenv("CFJ_GL1_SPARE")) != 0;
    if (reserve == NULL) {
        int kb = getenv("CFJ_GL1_RESERVE") != NULL ? atoi(getenv("CFJ_GL1_RESERVE")) : RESERVE_KB; /* (a test's) */

        reserve_size = kb > 0 ? (size_t)kb << 10 : 0;
        reserve = reserve_size != 0 ? malloc(reserve_size) : NULL;
        if (reserve != NULL) {
            volatile uint8_t *page = reserve;
            size_t k;

            /* each page written now, through a volatile pointer: malloc and memset of 0 make calloc, which leaves
               fresh pages untouched */
            for (k = 0; k < reserve_size; k += 4096) {
                page[k] = 0;
            }
            memset(reserve, 0, reserve_size);
        } else {
            reserve_size = 0;
        }
    }
    if (getenv("CFJ_OFF_ALL") != NULL) {
        sprites_only = 0;
    }
    /* (CFJ_GL1_SHARE=0, a test's: each triangle's own; and CFJ_OFF_ALL's move, which each needs them for) */
    gl1_api.corners = sprites_only && (getenv("CFJ_GL1_SHARE") == NULL || atoi(getenv("CFJ_GL1_SHARE")) != 0);
    window_vertices = strstr(ext, "GL_PND_window_vertices") != NULL && gl.WindowOriginPND != NULL;
    direct = window_vertices; /* (the MiSTer's: its driver's fast path) */
    if (getenv("CFJ_GL1_DIRECT") != NULL) {
        const char *d = getenv("CFJ_GL1_DIRECT");

        direct = strcmp(d, "test") == 0 ? 2 : strcmp(d, "testup") == 0 ? 3 : atoi(d) != 0;
        if (getenv("CFJ_GL1_DIRECT_OY") != NULL) {
            test_oy = atoi(getenv("CFJ_GL1_DIRECT_OY"));
        }
    }
    if (gl.GetIntegerv != NULL) { /* (the window's, bound now) */
        GLint bits = 0;

        gl.GetIntegerv(GL_ALPHA_BITS, &bits);
        win_alpha = bits > 0;
    }
    host_log("gpu: %s, %s", paletted ? "paletted textures" : "palettes looked up here",
             window_vertices ? "window vertices" : "vertices through a projection");
    gl.Disable(GL_DITHER);
    gl.Disable(GL_MULTISAMPLE);
    gl.Disable(GL_CULL_FACE);
    gl.Disable(GL_LIGHTING);
    gl.Disable(GL_FOG);
    gl.MatrixMode(GL_MODELVIEW);
    gl.LoadIdentity();
    gl.MatrixMode(GL_TEXTURE);
    gl.LoadIdentity();
    gl.MatrixMode(GL_PROJECTION);
    gl.LoadIdentity();
    gl.MatrixMode(GL_MODELVIEW);
    if (window_vertices) {
        gl.Enable(GL_WINDOW_VERTICES_PND);
        gl.WindowOriginPND(GL_LOWER_LEFT);
    }
    gl.EnableClientState(GL_VERTEX_ARRAY);
    gl.EnableClientState(GL_COLOR_ARRAY);
    gl.ClientActiveTexture(GL_TEXTURE0);
    gl.EnableClientState(GL_TEXTURE_COORD_ARRAY);
    gl.ActiveTexture(GL_TEXTURE1);
    gl.GenTextures(1, &white);
    gl.BindTexture(GL_TEXTURE_2D, white);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &one);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.GenTextures(1, &scratch);
    gl.BindTexture(GL_TEXTURE_2D, scratch);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    memset(&cur, 0, sizeof cur);
    self_test();
    keep_frames = sums_test || driver_stats == NULL; /* (sums_test: the self-test's) */
    if (getenv("CFJ_GL1_KEEP") != NULL) {
        keep_frames = atoi(getenv("CFJ_GL1_KEEP")) != 0;
    }
    started = 1;
    gpu_gs_start(&gl1_api);
    return 1;
}

/* the frame shown in the picture's place (gpu_gl1_frame), and its texture, 1024 by 512 */
static const uint32_t *frame_argb;
static int frame_w, frame_h;
static GLuint frame_tex;
static uint8_t *frame_rgba;
static int frame_sent; /* the texture has it */

void gpu_gl1_frame(const uint32_t *argb, int w, int h)
{
    frame_argb = w <= 1024 && h <= 512 ? argb : NULL;
    frame_w = w;
    frame_h = h;
    frame_sent = 0;
}

void gpu_gl1_frame_again(void)
{
    frame_sent = frame_argb != NULL && frame_tex != 0;
}

/* the strip over the picture (gpu_gl1_over), its texture 512 by 32 */
enum { OVER_W = 512, OVER_H = 32 };
static uint8_t over_rgba[OVER_W * OVER_H * 4];
static GLuint over_tex;
static int over_on, over_new, over_x, over_y, over_w, over_h;

void gpu_gl1_over(const uint32_t *argb, int x, int y, int w, int h)
{
    int i;

    over_on = argb != NULL && w <= OVER_W && h <= OVER_H;
    if (!over_on) {
        return;
    }
    over_x = x;
    over_y = y;
    over_w = w;
    over_h = h;
    over_new = 1;
    for (i = 0; i < w * h; i++) {
        uint8_t *to = over_rgba + (i / w * OVER_W + i % w) * 4;
        uint32_t c = argb[i];

        to[0] = (uint8_t)(c >> 16);
        to[1] = (uint8_t)(c >> 8);
        to[2] = (uint8_t)c;
        to[3] = (uint8_t)(c >> 24);
    }
}

/* drawn over the picture at (dx, dy), dw by dh, with the window's state set */
static void present_over(int window_h, int dx, int dy, int dw, int dh)
{
    float x0, y0, x1, y1;

    if (!over_on) {
        return;
    }
    if (over_tex == 0) {
        gl.GenTextures(1, &over_tex);
        bind_texture(over_tex);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, OVER_W, OVER_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    bind_texture(over_tex);
    if (over_new) {
        over_new = 0;
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OVER_W, over_h, GL_RGBA, GL_UNSIGNED_BYTE, over_rgba);
    }
    plain_state();
    blend_state(GPU_KEY_BLEND | GPU_KEY(GPU_F_SRC_A, GPU_F_INV_SRC_A, GPU_OP_ADD) | 15u << 12, 0.0f, 0);
    x0 = (float)(dx + over_x * dw / 640);
    x1 = (float)(dx + (over_x + over_w) * dw / 640);
    y0 = (float)(window_h - dy - over_y * dh / 448);
    y1 = (float)(window_h - dy - (over_y + over_h) * dh / 448);
    quad(x0, y0, x1, y1, 0.0f, 0.0f, (float)over_w / OVER_W, (float)over_h / OVER_H);
    plain_state();
}

/* the frame into its texture (as bytes R, G, B, A) and drawn at (dx, dy), dw by dh */
static int present_frame(int window_h, int dx, int dy, int dw, int dh)
{
    int i, n = frame_w * frame_h;

    if (frame_rgba == NULL && (frame_rgba = malloc(1024 * 512 * 4)) == NULL) {
        return 0;
    }
    if (frame_tex == 0) {
        gl.GenTextures(1, &frame_tex);
        bind_texture(frame_tex);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    for (i = 0; i < n && !frame_sent; i++) {
        uint32_t c = frame_argb[i];

        frame_rgba[i * 4] = (uint8_t)(c >> 16);
        frame_rgba[i * 4 + 1] = (uint8_t)(c >> 8);
        frame_rgba[i * 4 + 2] = (uint8_t)c;
        frame_rgba[i * 4 + 3] = 255;
    }
    bind_texture(frame_tex);
    if (!frame_sent) {
        gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, frame_w, frame_h, GL_RGBA, GL_UNSIGNED_BYTE, frame_rgba);
        frame_sent = 1;
    }
    quad((float)dx, (float)(window_h - dy), (float)(dx + dw), (float)(window_h - dy - dh), 0.0f, 0.0f,
         (float)frame_w / 1024.0f, (float)frame_h / 512.0f);
    return 1;
}

int gpu_gl1_read_window(int w, int h, uint32_t *argb)
{
    int x, y;

    if (!started) {
        return 0;
    }
    bind_fbo(0);
    window_read_ready();
    gl.ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, argb);
    window_read_done();
    /* bytes R, G, B, A from the bottom row up, as 0xAARRGGBB from the top */
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            uint32_t c = argb[(size_t)y * w + x];

            argb[(size_t)y * w + x] = 0xFF000000u | (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
        }
    }
    for (y = 0; y < h / 2; y++) {
        uint32_t *a = argb + (size_t)y * w, *b = argb + (size_t)(h - 1 - y) * w;

        for (x = 0; x < w; x++) {
            uint32_t t = a[x];

            a[x] = b[x];
            b[x] = t;
        }
    }
    return 1;
}

/* the test's window (CFJ_GL1_DIRECT=test), w by h: a framebuffer of its own, made again at another size */
static void test_window(int w, int h)
{
    if (win_fbo != 0 && win_w == w && win_h == h) {
        return;
    }
    if (win_fbo != 0) {
        if (cur.fbo == win_fbo) {
            bind_fbo(0);
        }
        gl.DeleteFramebuffers(1, &win_fbo);
        gl.DeleteTextures(1, &win_tex);
        gl.DeleteRenderbuffers(1, &win_rb);
        cur.bound = 0;
    }
    gl.GenTextures(1, &win_tex);
    bind_texture(win_tex);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    gl.GenRenderbuffers(1, &win_rb);
    gl.BindRenderbuffer(GL_RENDERBUFFER, win_rb);
    gl.RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    gl.GenFramebuffers(1, &win_fbo);
    gl.BindFramebuffer(GL_FRAMEBUFFER, win_fbo);
    cur.fbo = win_fbo;
    gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, win_tex, 0);
    gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, win_rb);
    if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        host_fatal("gpu: OpenGL won't draw into a %d by %d window of the test's", w, h);
    }
    win_w = w;
    win_h = h;
    win_alpha = 1;
}

/* the picture's sum (CFJ_GL1_SUMS, a test's: to compare runs frame by frame), its alpha left out (a window may have
   none) */
static void picture_sum(GpuImage *im, int x, int y, int w, int h)
{
    uint32_t *px = malloc((size_t)w * (size_t)h * 4), sum = 2166136261u;
    size_t i;

    if (px == NULL) {
        return;
    }
    if (im->window) {
        window_read(im, x, y, w, h, px);
    } else {
        bind_fbo(fbo_of(im));
        gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
        gl.ReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    }
    for (i = 0; i < (size_t)w * (size_t)h; i++) {
        sum = (sum ^ (px[i] | 0xFF000000u)) * 16777619u;
    }
    free(px);
    last_sum = sum;
    host_log("gpu: vsync %u: picture %08lX", host_vsyncs, (unsigned long)sum);
}

/* the window's framebuffer drawn into as present draws: the picture in GL's rows, from the bottom */
static void window_state(int window_w, int window_h)
{
    map_on = 0;
    bind_fbo(0);
    cur.valid = 0; /* (the window's framebuffer has state of its own on some drivers) */
    view(window_w, window_h, 0, 0, 0);
    plain_state();
    gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    cur.valid = 1;
}

/* the window black outside the picture (dx, dy, dw, dh) */
static void borders(int window_w, int window_h, int dx, int dy, int dw, int dh)
{
    int y0 = window_h - dy - dh, y1 = window_h - dy;

    if (y0 > 0) {
        scissor(1, 0, 0, window_w, y0);
        gl.Clear(GL_COLOR_BUFFER_BIT);
    }
    if (y1 < window_h) {
        scissor(1, 0, y1, window_w, window_h);
        gl.Clear(GL_COLOR_BUFFER_BIT);
    }
    if (dx > 0) {
        scissor(1, 0, y0, dx, y1);
        gl.Clear(GL_COLOR_BUFFER_BIT);
    }
    if (dx + dw < window_w) {
        scissor(1, dx + dw, y0, window_w, y1);
        gl.Clear(GL_COLOR_BUFFER_BIT);
    }
    scissor(0, 0, 0, 0, 0);
}

/* the window swapped: it starts the next frame black, with no Z (the MiSTer's does; the test's is cleared) */
static void window_frame_end(void)
{
    win_holds = NULL;
    win_z = NULL;
    if (direct >= 2 && win_fbo != 0) {
        bind_fbo(win_fbo);
        scissor(0, 0, 0, 0, 0);
        if (!cur.zwrite) {
            cur.zwrite = 1;
            gl.DepthMask(1);
        }
        if (cur.mask != 15) {
            cur.mask = 15;
            gl.ColorMask(1, 1, 1, 1);
        }
        gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl.ClearDepth(1.0);
        gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        bind_fbo(0);
    }
}

static void driver_line(void)
{
    if (driver_stats != NULL && host_vsyncs % 600 == 0) {
        const DriverStats *ds = driver_stats();

        host_log("gpu: vsync %u: the driver's %lu frames, %llu draws, %llu texture uploads of %llu KB, %llu binds, "
                 "%llu clears", host_vsyncs, (unsigned long)ds->frame, (unsigned long long)ds->draws,
                 (unsigned long long)ds->tex_uploads, (unsigned long long)(ds->tex_upload_bytes >> 10),
                 (unsigned long long)ds->tex_binds, (unsigned long long)ds->clears);
    }
}

/* (CFJ_GL1_UPTIME) the vsync's uploads: given (image_upload: CLUT images' indices kept, others to the driver) and
   textures made from indices at draws */
static void uptime_line(void)
{
    if ((int)host_vsyncs >= uptime_from && (int)host_vsyncs <= uptime_to) {
        host_log("gpu: vsync %u: %llu uploads of %llu KB in %.2f ms; textures made at draws %.2f ms (expanding "
                 "%.2f, the driver's calls %.2f): whole %u as indices, %u as colours, %u boxes, tiles %u as indices, "
                 "%u as colours",
                 host_vsyncs, (unsigned long long)up_last_n, (unsigned long long)(up_last_bytes >> 10),
                 (ns_upload - up_last_ns) / 1e6, up_made_ns / 1e6, up_expand_ns / 1e6, up_calls_ns / 1e6,
                 up_whole_ix, up_whole_rgba, up_boxes, up_tiles_ix, up_tiles_rgba);
    }
    up_last_ns = ns_upload;
    up_last_n = up_last_bytes = up_made_ns = up_expand_ns = up_calls_ns = 0;
    up_whole_ix = up_whole_rgba = up_boxes = up_tiles_ix = up_tiles_rgba = 0;
}

void gpu_gl1_want_picture(void)
{
    want_picture = 1;
}

int gpu_gl1_present(int window_w, int window_h, int dx, int dy, int dw, int dh, int linear)
{
    GpuImage *im = NULL;
    int x, y, w, h, shown, fits, ox, oy, r = 1, i, want;
    uint32_t cleared;

    map_on = 0;
    if (uptime_to >= 0) {
        uptime_line();
    }
    want = want_picture;
    want_picture = 0;
    if (!started || frame_argb != NULL) {
        window_state(window_w, window_h);
        gl.Clear(GL_COLOR_BUFFER_BIT);
        r = started && present_frame(window_h, dx, dy, dw, dh);
        window_frame_end();
        return r;
    }
    shown = gpu_gs_picture(&im, &x, &y, &w, &h, &cleared);
    /* one to one: the shown frame buffer's pixels the window's (the test's window: the picture 16 lines down) */
    fits = shown && direct && (direct >= 2 || (w == dw && h == dh));
    ox = direct >= 2 ? -x : dx - x;
    oy = direct >= 2 ? test_oy - y : dy - y;
    if (shown && im->window && (!fits || im->ox != ox || im->oy != oy || im->px0 != x || im->py0 != y ||
                                im->px1 != x + w || im->py1 != y + h)) {
        demote(im);
        im->no_window = 0; /* (the window's size or the picture's place changed: drawn into the window again) */
    }
    if (shown && im->window) {
        if (win_holds != im && win_shown == im && win_shown_ver == im->ver && !want) {
            /* undrawn since its frame was swapped in: that picture left up, not swapped (2) */
            stat_reshown++;
            r = 2;
            if (sums_test) {
                host_log("gpu: vsync %u: picture %08lX, left up", host_vsyncs, (unsigned long)last_sum);
            }
        } else {
            if (win_holds != im) { /* the window has another's frame or none: im's drawn again */
                if (im->kept.whole && frame_good(&im->kept)) {
                    stat_replay_shown++;
                    frame_again(im);
                } else {
                    stat_unkept_shown++;
                }
                if (sums_test) {
                    host_log("gpu: vsync %u: the shown buffer's frame %sdrawn again", host_vsyncs,
                             win_holds == im ? "" : "NOT ");
                }
            }
            stat_direct_frames++;
            win_shown = im;
            win_shown_ver = im->ver;
            if (sums_test) {
                picture_sum(im, im->px0, im->py0, im->px1 - im->px0, im->py1 - im->py0);
            }
        }
        driver_line();
        window_state(window_w, window_h);
        if (direct >= 2) {
            gl.Clear(GL_COLOR_BUFFER_BIT);
            if (r == 1) {
                bind_texture(win_tex);
                gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
                gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
                if (win_up) { /* (its rows from the bottom, as the window's) */
                    quad((float)dx, (float)(window_h - dy - dh), (float)(dx + dw), (float)(window_h - dy), 0.0f,
                         (float)(win_h - test_oy - h) / (float)win_h, (float)w / (float)win_w,
                         (float)(win_h - test_oy) / (float)win_h);
                } else { /* (the picture's row 0 its texture's row 16, as a target's) */
                    quad((float)dx, (float)(window_h - dy), (float)(dx + dw), (float)(window_h - dy - dh), 0.0f,
                         (float)test_oy / (float)win_h, (float)w / (float)win_w, (float)(test_oy + h) / (float)win_h);
                }
            }
        } else if (r == 1) {
            borders(window_w, window_h, dx, dy, dw, dh);
        }
        if (r == 1) {
            present_over(window_h, dx, dy, dw, dh);
            window_frame_end();
        }
        return r;
    }
    window_state(window_w, window_h);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    if (!shown) {
        window_frame_end();
        return 0;
    }
    if (sums_test) {
        picture_sum(im, x, y, w, h);
        window_state(window_w, window_h);
    }
    driver_line();
    bind_texture(im->tex);
    sample(&im->smp, linear ? GL_LINEAR : GL_NEAREST, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
    /* the GS's row y at the window's top: OpenGL's window rows count up from the bottom */
    quad((float)dx, (float)(window_h - dy), (float)(dx + dw), (float)(window_h - dy - dh), (float)x / (float)im->tw,
         (float)y / (float)im->th, (float)(x + w) / (float)im->tw, (float)(y + h) / (float)im->th);
    present_over(window_h, dx, dy, dw, dh);
    window_frame_end();
    if (fits && !im->no_window && im->kind != GPU_DEPTH && im->tex != 0 &&
        nwins < (int)(sizeof wins / sizeof wins[0])) {
        /* drawn straight into the window from its next pass */
        win_up = direct != 2; /* (testup: the test's window drawn as the real one is) */
        if (direct >= 2) {
            test_window(w, h + 2 * test_oy);
        } else {
            win_fbo = 0;
            win_w = window_w;
            win_h = window_h;
        }
        im->window = 1;
        frame_begin(&im->kept); /* (whole 0: its frame drawn before isn't in the window) */
        for (i = 0; i < nwins && wins[i] != im; i++) {
        }
        if (i == nwins) {
            wins[nwins++] = im;
        }
        im->ox = ox;
        im->oy = oy;
        im->px0 = x;
        im->py0 = y;
        im->px1 = x + w;
        im->py1 = y + h;
        if (!direct_said) {
            direct_said = 1;
            host_log("gpu: the shown frame buffers drawn straight into the %s (%dx%d, the picture at %d,%d)%s",
                     direct >= 2 ? "test's window" : "window", win_w, win_h, x + ox, y + oy,
                     win_alpha ? "" : "; it keeps no alpha");
        }
    }
    return r;
}

int gpu_gl1_driver_uploads(uint64_t *uploads, uint64_t *bytes)
{
    const DriverStats *ds = driver_stats != NULL ? driver_stats() : NULL;

    if (ds == NULL) {
        return 0;
    }
    *uploads = ds->tex_uploads;
    *bytes = ds->tex_upload_bytes;
    return 1;
}

int gpu_gl1_driver_frames(uint32_t *frames)
{
    const DriverStats *ds = driver_stats != NULL ? driver_stats() : NULL;

    if (ds == NULL) {
        return 0;
    }
    *frames = ds->frame;
    return 1;
}

void gpu_gl1_report(void)
{
    int i;

    if (!started) {
        return;
    }
    gpu_gs_report();
    if (direct_said) {
        host_log("gpu: %u frames drawn straight into the window (%u passes); %u pictures left up for a buffer shown "
                 "again undrawn; %u buffers taken off the window; %u draws blending by the window's alpha, which it "
                 "hasn't; %u passes with the window's Z buffer off it",
                 stat_direct_frames, stat_direct_passes, stat_reshown, stat_demoted, stat_dst_alpha, stat_z_split);
        host_log("gpu: frames drawn into the window holding another's or none, not clearing it first: %u over their "
                 "own drawn again, %u not (inexact); shown so: %u drawn again, %u not (inexact); %.1f KB a frame "
                 "kept", stat_replayed, stat_unkept, stat_replay_shown, stat_unkept_shown,
                 stat_direct_frames ? (double)stat_kept_bytes / 1024.0 / stat_direct_frames : 0.0);
    }
    host_log("gpu: %u passes, %u draws; %u uploads (%u drawn over), %u downloads; %u palettes set, %u textures made "
             "of their palette's colours",
             stat_passes, stat_draws, stat_uploads, stat_copies, stat_downloads, stat_palettes, stat_expanded);
    host_log("gpu: %u GL textures made, %u there at the end, %u at most", stat_tex_made, stat_tex_live, stat_tex_most);
    host_log("gpu: %u CLUT textures made for a palette (%u over another's); %u given only the indices written "
             "since, %.0f texels each",
             stat_variants + stat_variants_reused, stat_variants_reused, stat_expanded_part,
             stat_expanded_part ? (double)stat_expanded_texels / stat_expanded_part : 0.0);
    host_log("gpu: %u draws from a CLUT image's tiles (%u a whole side of it); %u tiles made, %.0f texels each; %u "
             "uploads into CLUT images changing no index",
             stat_tile_draws, stat_tiles_wrapped, stat_tiles_made,
             stat_tiles_made ? (double)stat_tile_texels / stat_tiles_made : 0.0, stat_uploads_same);
    host_log("gpu: %u sprites drawn by their four corners; %llu of the strips' %llu corners shared", stat_quads,
             (unsigned long long)stat_corners_shared, (unsigned long long)stat_corners);
    if (stat_clut_colours != 0) {
        host_log("gpu: %u CLUT images given colours, not indices, once indices were written into part of them",
                 stat_clut_colours);
    }
    if (stat_clut_whole != 0) {
        host_log("gpu: %u times a CLUT image given indices again, its indices written whole", stat_clut_whole);
    }
    host_log("gpu: %u CLUT images' indices from those given up, %u new: %u from the %u KB kept from the start "
             "(%u KB of it used), %u beyond it", stat_spare_used, stat_spare_new, stat_reserve_n,
             (unsigned)(reserve_size >> 10), (unsigned)(reserve_used >> 10), stat_beyond_n);
    host_log("gpu: %.1f ms in passes, %.1f ms uploading, %.1f ms downloading", ns_pass / 1e6, ns_upload / 1e6,
             ns_download / 1e6);
    if (stat_z_lost != 0) {
        host_log("gpu: %u passes back into a target whose Z buffer was written, after another's (%s); %u with draws "
                 "that test Z it hasn't cleared, over %.0f pixels each",
                 stat_z_lost, z_lost ? "the GPU lost it: cleared to 0 there" : "kept", stat_z_boxes,
                 stat_z_boxes != 0 ? (double)stat_z_box_pixels / stat_z_boxes : 0.0);
        if (z_lost_test) {
            host_log("gpu: (Z treated as lost) %u of those boxes held Z other than 0 where they were cleared, %.0f "
                     "pixels each", stat_z_held, stat_z_held ? (double)stat_z_held_pixels / stat_z_held : 0.0);
        }
    }
    if (stat_clears + stat_z_clears != 0) {
        host_log("gpu: %u clears of colour, %u of Z", stat_clears, stat_z_clears);
    }
    if (stat_unlit != 0) {
        host_log("gpu: %u draws the alpha test let no pixel of through, not drawn (scissors of %.0f pixels each)",
                 stat_unlit, (double)stat_unlit_pixels / stat_unlit);
    }
    for (i = 0; i < ODD_N; i++) {
        if (odd[i] != 0) {
            host_log("gpu: drawn otherwise in OpenGL 1: %s, %u", odd_names[i], odd[i]);
        }
    }
}
