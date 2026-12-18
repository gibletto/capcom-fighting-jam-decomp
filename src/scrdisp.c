/* The stage's scenery: four layers of map tiles behind the fight (stg_scr), and the animated sprites placed on them
   (stg_set). Each layer and sprite is a work that scrolls at a fraction of the scroll's speed. */
#include "adxsub.h"
#include "flps2math.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "loader.h"
#include "o_sub0.h"
#include "plsub1.h"
#include "scrdisp.h"
#include "scroll.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

#pragma inline_depth(4)

/* the depth of layer n of 4, from the back */
#define LAYER_Z0   0.9f
#define LAYER_STEP -0.25f
#define LAYER_Z(n) (LAYER_Z0 + (n) * LAYER_STEP)

/* a frame's rectangle in a texture */
typedef struct {
    short u; /* 0x0 */
    short v; /* 0x2 */
    short w; /* 0x4 */
    short h; /* 0x6 */
} STG_RECT;

/* a frame's offset from its sprite's place */
typedef struct {
    unsigned short x; /* 0x0 */
    unsigned short y; /* 0x2 */
} STG_POS;

/* a sprite as a stage lists it: its place and layer, its frames, and the frames each lasts */
typedef struct {
    Vec3 base;            /* 0x00 */
    STG_POS *xyps;        /* 0x0C */
    STG_RECT *tbl;        /* 0x10 */
    unsigned short tmax;  /* 0x14 */
    unsigned short cmax;  /* 0x16 */
} STG_SET_DATA;

/* a sprite in play */
typedef struct {
    Vec3 base;            /* 0x00 */
    unsigned int thd;     /* 0x0C the texture */
    STG_RECT trs;         /* 0x10 the frame of a sprite that does not animate */
    STG_RECT *tbl;        /* 0x18 */
    STG_POS *xyps;        /* 0x1C */
    unsigned short tps;   /* 0x20 the frame */
    unsigned short cnt;   /* 0x22 frames shown of it */
    unsigned short tmax;  /* 0x24 */
    unsigned short cmax;  /* 0x26 */
    float swt;            /* 0x28 the texture's size */
    float twt;            /* 0x2C */
} STG_SET;

/* a stage's sprites */
typedef struct {
    void (*mov)(WORK *);  /* 0x0 */
    STG_SET_DATA *data;   /* 0x4 */
    short max;            /* 0x8 */
    short size;           /* 0xA the texture's size */
} STG_SET_TBL;

/* a layer of map tiles in play */
typedef struct {
    short thd;            /* 0x0 the first tile in stg_map_tex */
    short dmy;            /* 0x2 */
    unsigned short xps;   /* 0x4 tiles across */
    unsigned short yps;   /* 0x6 tiles down */
    float xwt;            /* 0x8 a tile's size */
    float ywt;            /* 0xC */
} STG_SCR;

/* a stage's layers, a first tile, tiles across and down for each until -1, and the layers' routine */
typedef struct {
    short *tbl;
    void (*move)(WORK *);
} STG_TBL;

static void stg00_move(WORK *w);
static void stg01_move(WORK *w);
static void stg02_move(WORK *w);
static void stg03_move(WORK *w);
static void stg04_move(WORK *w);
static void stg05_move(WORK *w);
static void stg06_move(WORK *w);
static void stg07_move(WORK *w);
static void stg08_move(WORK *w);
static void stg09_move(WORK *w);
static void set00_move(WORK *w);
static void set01_move(WORK *w);
static void set03_move(WORK *w);
static void set04_move(WORK *w);
static void set05_move(WORK *w);
static void set06_move(WORK *w);
static void set07_move(WORK *w);
static void set09_move(WORK *w);
static void stg_set_init(float z);
static void stg01_m(WORK *w);
static void stg02_m(WORK *w);
static void stg02_m03(WORK *w);
static void stg03_m(WORK *w);
static void stg04_m01(WORK *w);
static void stg07_m02(WORK *w);
static void set00_m(WORK *w);
static void set01_m(WORK *w);
static void set03_m01(WORK *w);
static void set03_m02(WORK *w);
static void set05_m(WORK *w);
static void set06_m(WORK *w);
static void set07_m(WORK *w);
static void set07_m01(WORK *w);
static void set09_m(WORK *w);
static void draw_stg_sub(WORK *wk);
static void draw_stg_set(WORK *wk);
static void draw_stg_set2(WORK *wk);

/* each stage's background texture list */
#ifdef TARGET_OVERSEAS
int stex_tbl[10] = { 53, 54, 55, 56, 57, 58, 59, 60, 61, 62 };
#else
int stex_tbl[10] = { 51, 52, 53, 54, 55, 56, 57, 58, 59, 60 };
#endif
/* each stage's tiles, layer after layer and row after row: a texture in the list after its first ten, -1 none */
static char stgmap00[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, -1, -1, -1 };
static char stgmap01[24] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -1, -1, 10, 11, 12, -1, 13, 14, 15, -1, 16, 17, 18, -1 };
static char stgmap02[32] = {
    0, -1, 1, 2, 3, 4, 5, 6, 7, 8, -1, -1, 9, 10, -1, -1, 11, 12, 13, 14, 15, 16, 17, 18, -1, 19, 20, -1, -1, 21, 22,
    -1
};
static char stgmap03[24] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1, -1, -1, -1, 16, 17, 18, 19 };
static char stgmap04[24] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1, -1, -1, -1, -1, -1, 16, 17 };
static char stgmap05[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
static char stgmap06[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
static char stgmap07[24] = { 0, 1, 2, 3, 4, 5, 6, 7, -1, 8, 9, -1, 10, 11, 12, 13, -1, 14, 15, -1, -1, 16, 17, -1 };
static char stgmap08[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
static char stgmap09[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
static char *stgmaptbl[10] = {
    stgmap00, stgmap01, stgmap02, stgmap03, stgmap04, stgmap05, stgmap06, stgmap07, stgmap08, stgmap09
};
/* each stage's layers, from the back: the first tile, tiles across and down, until -1 */
static short stg_tbl00[7] = { 8, 4, 2, 0, 4, 2, -1 };
static short stg_tbl01[10] = { 16, 4, 2, 8, 4, 2, 0, 4, 2, -1 };
static short stg_tbl02[12] = { 16, 4, 2, 8, 4, 2, 0, 4, 2, 24, 4, 2 };
static short stg_tbl03[10] = { 8, 4, 2, 0, 4, 2, 16, 4, 2, -1 };
static short stg_tbl04[10] = { 8, 4, 2, 16, 4, 2, 0, 4, 2, -1 };
static short stg_tbl05[7] = { 8, 4, 2, 0, 4, 2, -1 };
static short stg_tbl06[7] = { 8, 4, 2, 0, 4, 2, -1 };
static short stg_tbl07[10] = { 8, 4, 2, 0, 4, 2, 16, 4, 2, -1 };
static short stg_tbl08[4] = { 0, 4, 2, -1 };
static short stg_tbl09[7] = { 8, 4, 2, 0, 4, 2, -1 };
static STG_TBL stg_tbl[10] = {
    { stg_tbl00, stg00_move },
    { stg_tbl01, stg01_move },
    { stg_tbl02, stg02_move },
    { stg_tbl03, stg03_move },
    { stg_tbl04, stg04_move },
    { stg_tbl05, stg05_move },
    { stg_tbl06, stg06_move },
    { stg_tbl07, stg07_move },
    { stg_tbl08, stg08_move },
    { stg_tbl09, stg09_move }
};
/* the sprites' frames */
STG_RECT stg00_tbl00[6] = {
    { 0, 0, 64, 160 },
    { 64, 0, 64, 160 },
    { 128, 0, 64, 160 },
    { 192, 0, 64, 160 },
    { 128, 0, 64, 160 },
    { 64, 0, 64, 160 }
};
STG_RECT stg00_tbl01[6] = {
    { 0, 160, 48, 80 },
    { 48, 160, 48, 80 },
    { 96, 160, 48, 80 },
    { 144, 160, 48, 80 },
    { 96, 160, 48, 80 },
    { 48, 160, 48, 80 }
};
STG_RECT stg00_tbl02[2] = {
    { 192, 160, 32, 80 },
    { 224, 160, 32, 80 }
};
STG_RECT stg01_tbl00[9] = {
    { 0, 0, 32, 32 },
    { 32, 0, 32, 32 },
    { 64, 0, 32, 32 },
    { 96, 0, 32, 32 },
    { 128, 0, 32, 32 },
    { 160, 0, 32, 32 },
    { 128, 0, 32, 32 },
    { 96, 0, 32, 32 },
    { 0, 0, 32, 32 }
};
STG_RECT stg01_tbl01[13] = {
    { 0, 32, 64, 96 },
    { 64, 32, 64, 96 },
    { 128, 32, 64, 96 },
    { 192, 32, 64, 96 },
    { 128, 32, 64, 96 },
    { 192, 32, 64, 96 },
    { 128, 32, 64, 96 },
    { 192, 32, 64, 96 },
    { 128, 32, 64, 96 },
    { 192, 32, 64, 96 },
    { 128, 32, 64, 96 },
    { 192, 32, 64, 96 },
    { 64, 32, 64, 96 }
};
STG_RECT stg01_tbl02[6] = {
    { 0, 128, 48, 32 },
    { 48, 128, 48, 32 },
    { 96, 128, 48, 32 },
    { 144, 128, 48, 32 },
    { 96, 128, 48, 32 },
    { 48, 128, 48, 32 }
};
STG_RECT stg01_tbl03[4] = {
    { 0, 160, 96, 48 },
    { 96, 160, 96, 48 },
    { 0, 208, 96, 48 },
    { 96, 208, 96, 48 }
};
STG_RECT stg03_tbl00[9] = {
    { 0, 0, 48, 96 },
    { 48, 0, 48, 128 },
    { 96, 0, 56, 64 },
    { 152, 0, 40, 80 },
    { 192, 0, 40, 72 },
    { 128, 80, 64, 64 },
    { 192, 72, 64, 56 },
    { 192, 128, 64, 32 },
    { 192, 128, 64, 32 }
};
STG_RECT stg03_tbl01[2] = {
    { 96, 64, 32, 16 },
    { 96, 80, 32, 16 }
};
STG_RECT stg03_tbl02[8] = {
    { 0, 96, 40, 80 },
    { 0, 176, 40, 80 },
    { 40, 176, 32, 80 },
    { 72, 176, 32, 80 },
    { 104, 176, 40, 80 },
    { 72, 176, 32, 80 },
    { 40, 176, 32, 80 },
    { 0, 176, 40, 80 }
};
STG_RECT stg03_tbl03[4] = {
    { 144, 176, 32, 80 },
    { 176, 176, 32, 80 },
    { 208, 176, 32, 80 },
    { 96, 96, 32, 80 }
};
STG_POS stg03_pos00[9] = {
    { 0, 96 }, { 0, 32 }, { 16, 0 }, { 64, 16 }, { 64, 96 }, { 48, 176 }, { 48, 160 }, { 48, 224 }, { 48, 224 }
};
STG_POS stg03_pos02[8] = { { 0, 0 }, { 0, 0 }, { 16, 0 }, { 32, 0 }, { 32, 0 }, { 32, 0 }, { 16, 0 }, { 0, 0 } };
STG_RECT stg04_tbl00[2] = {
    { 0, 0, 32, 64 },
    { 32, 0, 32, 64 }
};
STG_RECT stg05_tbl00[2] = {
    { 0, 0, 32, 88 },
    { 32, 0, 32, 88 }
};
STG_RECT stg05_tbl01[2] = {
    { 64, 0, 32, 64 },
    { 96, 0, 32, 64 }
};
STG_RECT stg06_tbl00[7] = {
    { 0, 0, 48, 104 },
    { 48, 0, 48, 104 },
    { 0, 0, 48, 104 },
    { 96, 0, 48, 104 },
    { 144, 0, 48, 104 },
    { 96, 0, 48, 104 },
    { 0, 0, 48, 104 }
};
STG_RECT stg06_tbl01[4] = {
    { 0, 104, 40, 80 },
    { 40, 104, 40, 80 },
    { 80, 104, 40, 80 },
    { 40, 104, 40, 80 }
};
STG_RECT stg06_tbl02[7] = {
    { 0, 192, 32, 64 },
    { 32, 192, 32, 64 },
    { 0, 192, 32, 64 },
    { 32, 192, 32, 64 },
    { 64, 192, 56, 64 },
    { 32, 192, 32, 64 },
    { 136, 192, 56, 64 }
};
STG_POS stg06_pos02[7] = { { 64, 0 }, { 64, 0 }, { 64, 0 }, { 64, 0 }, { 32, 0 }, { 64, 0 }, { 16, 0 } };
STG_RECT stg07_tbl00[59] = {
    { 0, 0, 16, 16 },
    { 16, 0, 16, 16 },
    { 32, 0, 24, 16 },
    { 56, 0, 24, 16 },
    { 80, 0, 24, 24 },
    { 104, 0, 24, 24 },
    { 128, 0, 32, 24 },
    { 160, 0, 32, 24 },
    { 192, 8, 32, 24 },
    { 224, 0, 32, 32 },
    { 0, 16, 32, 24 },
    { 32, 16, 40, 24 },
    { 72, 32, 40, 24 },
    { 112, 24, 40, 32 },
    { 152, 24, 40, 32 },
    { 192, 32, 40, 32 },
    { 0, 48, 40, 32 },
    { 40, 56, 40, 40 },
    { 88, 56, 48, 40 },
    { 136, 56, 48, 40 },
    { 184, 72, 40, 40 },
    { 0, 80, 40, 48 },
    { 40, 96, 40, 48 },
    { 88, 96, 40, 48 },
    { 128, 96, 40, 48 },
    { 168, 112, 40, 40 },
    { 208, 112, 32, 40 },
    { 0, 128, 40, 40 },
    { 40, 144, 40, 32 },
    { 80, 144, 40, 32 },
    { 120, 144, 48, 32 },
    { 168, 152, 40, 24 },
    { 208, 152, 40, 32 },
    { 0, 168, 40, 32 },
    { 40, 176, 40, 24 },
    { 80, 176, 32, 24 },
    { 112, 176, 32, 32 },
    { 144, 177, 24, 23 },
    { 168, 184, 32, 24 },
    { 200, 184, 24, 24 },
    { 224, 192, 24, 16 },
    { 0, 208, 24, 16 },
    { 24, 200, 24, 16 },
    { 48, 200, 24, 16 },
    { 72, 200, 24, 16 },
    { 96, 200, 16, 16 },
    { 112, 208, 24, 16 },
    { 136, 208, 16, 16 },
    { 152, 208, 24, 16 },
    { 176, 208, 16, 16 },
    { 192, 208, 16, 16 },
    { -1, -1, -1, -1 },
    { -1, -1, -1, -1 },
    { -1, -1, -1, -1 },
    { -1, -1, -1, -1 },
    { -1, -1, -1, -1 },
    { -1, -1, -1, -1 },
    { 208, 208, 16, 16 },
    { 224, 208, 16, 16 }
};
STG_POS stg07_pos00[59] = {
    { 240, 128 }, { 256, 128 }, { 256, 128 }, { 272, 128 }, { 272, 112 }, { 288, 112 }, { 288, 112 }, { 288, 112 },
    { 304, 112 }, { 304, 96 }, { 304, 96 }, { 304, 96 }, { 304, 96 }, { 304, 80 }, { 304, 80 }, { 304, 64 },
    { 288, 64 }, { 272, 48 }, { 256, 48 }, { 240, 48 }, { 224, 48 }, { 208, 32 }, { 176, 32 }, { 160, 32 },
    { 128, 32 }, { 96, 48 }, { 80, 48 }, { 48, 48 }, { 32, 64 }, { 16, 64 }, { 0, 64 }, { 0, 80 }, { 0, 80 },
    { 0, 80 }, { 0, 96 }, { 16, 96 }, { 16, 96 }, { 32, 112 }, { 32, 112 }, { 48, 112 }, { 48, 128 }, { 64, 128 },
    { 64, 128 }, { 80, 128 }, { 80, 128 }, { 96, 128 }, { 96, 128 }, { 112, 128 }, { 112, 128 }, { 128, 128 },
    { 128, 128 }, { 0xFFFF, 0xFFFF }, { 0xFFFF, 0xFFFF }, { 0xFFFF, 0xFFFF }, { 0xFFFF, 0xFFFF }, { 0xFFFF, 0xFFFF },
    { 0xFFFF, 0xFFFF }, { 224, 128 }, { 240, 128 }
};
STG_RECT stg07_tbl01[4] = {
    { 8, 0, 96, 32 },
    { 8, 32, 104, 32 },
    { 8, 64, 104, 32 },
    { 8, 96, 104, 32 }
};
STG_RECT stg09_tbl00[4] = {
    { 0, 0, 64, 64 },
    { 64, 0, 64, 64 },
    { 128, 0, 64, 64 },
    { 192, 0, 64, 64 }
};
STG_RECT stg09_tbl01[4] = {
    { 0, 64, 64, 64 },
    { 64, 64, 64, 64 },
    { 128, 64, 64, 64 },
    { 192, 64, 64, 64 }
};
STG_RECT stg09_tbl02[4] = {
    { 0, 128, 64, 64 },
    { 64, 128, 64, 64 },
    { 128, 128, 64, 64 },
    { 192, 128, 64, 64 }
};
STG_RECT stg09_tbl03[4] = {
    { 0, 192, 64, 64 },
    { 64, 192, 64, 64 },
    { 128, 192, 64, 64 },
    { 192, 192, 64, 64 }
};
/* each stage's sprites */
static STG_SET_DATA stgset00[3] = {
    { { 576.0f, 136.0f, LAYER_Z(3) }, 0, stg00_tbl00, 6, 8 },
    { { 640.0f, 96.0f, LAYER_Z(3) }, 0, stg00_tbl01, 6, 8 },
    { { 424.0f, 190.0f, LAYER_Z(3) }, 0, stg00_tbl02, 2, 16 }
};
static STG_SET_DATA stgset01[4] = {
    { { 608.0f, 288.0f, LAYER_Z(3) }, 0, stg01_tbl00, 9, 16 },
    { { 64.0f, 64.0f, LAYER_Z(3) }, 0, stg01_tbl01, 13, 7 },
    { { 736.0f, 192.0f, LAYER_Z(3) }, 0, stg01_tbl02, 6, 10 },
    { { 672.0f, 256.0f, LAYER_Z(0) }, 0, stg01_tbl03, 4, 8 }
};
static STG_SET_DATA stgset03[4] = {
    { { 448.0f, 192.0f, LAYER_Z(0) }, 0, stg03_tbl03, 4, 10 },
    { { 384.0f, 112.0f, LAYER_Z(0) }, stg03_pos00, stg03_tbl00, 9, 7 },
    { { 848.0f, 368.0f, LAYER_Z(0) }, 0, stg03_tbl01, 2, 16 },
    { { 768.0f, 144.0f, LAYER_Z(3) }, stg03_pos02, stg03_tbl02, 8, 16 }
};
static STG_SET_DATA stgset04[1] = {
    { { 320.0f, 288.0f, LAYER_Z(3) }, 0, stg04_tbl00, 2, 16 }
};
static STG_SET_DATA stgset05[2] = {
    { { 512.0f, 256.0f, LAYER_Z(3) }, 0, stg05_tbl00, 2, 16 },
    { { 432.0f, 272.0f, LAYER_Z(3) }, 0, stg05_tbl01, 2, 16 }
};
static STG_SET_DATA stgset06[3] = {
    { { 624.0f, 208.0f, LAYER_Z(3) }, 0, stg06_tbl00, 7, 16 },
    { { 832.0f, 224.0f, LAYER_Z(3) }, 0, stg06_tbl01, 4, 16 },
    { { 352.0f, 288.0f, LAYER_Z(3) }, stg06_pos02, stg06_tbl02, 7, 16 }
};
static STG_SET_DATA stgset07[7] = {
    { { 624.0f, 352.0f, LAYER_Z(3) }, 0, stg07_tbl01, 4, 10 },
    { { 320.0f, 228.0f, LAYER_Z(3) }, stg07_pos00, stg07_tbl00, 59, 4 },
    { { 320.0f, 188.0f, LAYER_Z(3) }, stg07_pos00, stg07_tbl00, 59, 8 },
    { { 320.0f, 140.0f, LAYER_Z(3) }, stg07_pos00, stg07_tbl00, 59, 12 },
    { { 320.0f, 212.0f, LAYER_Z(3) }, stg07_pos00, stg07_tbl00, 59, 14 },
    { { 320.0f, 164.0f, LAYER_Z(3) }, stg07_pos00, stg07_tbl00, 59, 10 },
    { { 320.0f, 116.0f, LAYER_Z(3) }, stg07_pos00, stg07_tbl00, 59, 6 }
};
static STG_SET_DATA stgset09[16] = {
    { { 32.0f, 176.0f, LAYER_Z(3) }, 0, stg09_tbl00, 4, 8 },
    { { 92.0f, 320.0f, LAYER_Z(3) }, 0, stg09_tbl01, 4, 8 },
    { { 152.0f, 128.0f, LAYER_Z(3) }, 0, stg09_tbl00, 4, 8 },
    { { 212.0f, 256.0f, LAYER_Z(3) }, 0, stg09_tbl03, 4, 8 },
    { { 272.0f, 256.0f, LAYER_Z(3) }, 0, stg09_tbl02, 4, 8 },
    { { 332.0f, 320.0f, LAYER_Z(3) }, 0, stg09_tbl02, 4, 8 },
    { { 392.0f, 128.0f, LAYER_Z(3) }, 0, stg09_tbl03, 4, 8 },
    { { 452.0f, 192.0f, LAYER_Z(3) }, 0, stg09_tbl02, 4, 8 },
    { { 512.0f, 128.0f, LAYER_Z(3) }, 0, stg09_tbl02, 4, 8 },
    { { 572.0f, 288.0f, LAYER_Z(3) }, 0, stg09_tbl01, 4, 8 },
    { { 632.0f, 156.0f, LAYER_Z(3) }, 0, stg09_tbl00, 4, 8 },
    { { 692.0f, 192.0f, LAYER_Z(3) }, 0, stg09_tbl03, 4, 8 },
    { { 752.0f, 336.0f, LAYER_Z(3) }, 0, stg09_tbl01, 4, 8 },
    { { 812.0f, 192.0f, LAYER_Z(3) }, 0, stg09_tbl03, 4, 8 },
    { { 872.0f, 296.0f, LAYER_Z(3) }, 0, stg09_tbl00, 4, 8 },
    { { 932.0f, 128.0f, LAYER_Z(3) }, 0, stg09_tbl02, 4, 8 }
};
static STG_SET_TBL stgsettbl[10] = {
    { set00_move, stgset00, 3, 256 },
    { set01_move, stgset01, 4, 256 },
    { 0, 0, 0, 0 },
    { set03_move, stgset03, 4, 256 },
    { set04_move, stgset04, 1, 64 },
    { set05_move, stgset05, 2, 128 },
    { set06_move, stgset06, 3, 256 },
    { set07_move, stgset07, 7, 256 },
    { 0, 0, 0, 0 },
    { set09_move, stgset09, 16, 256 }
};
/* the layer below which each stage fills the screen red in shake type 6 */
static int stg_shake_type[10] = { 1, 2, 1, 1, 2, 1, 1, 1, 0, 1 };


STG_SCR stg_scr[4];
STG_SET stg_set[16];
char *stg_map_tex;          /* the stage's tiles */
unsigned int stg_set_tex;   /* the sprites' texture */
unsigned int stg_set_tex2;  /* stage 7's first sprite's texture */

/* the scroll's place, its height shaken (twice as far in shake type 6) */
#define SCROLL_XY(x, y)                          \
    x = scroll_work.pos.xx.w.h;                  \
    y = scroll_work.pos.yy.w.h;                  \
    if (scroll_work.shake_type == 6) {           \
        y += scroll_work.shake_y * 2;            \
    } else {                                     \
        y += scroll_work.shake_y;                \
    }

/* places a layer, moving it at 1 / rate of the scroll's speed */
static inline void stg_pos_set(WORK *w, float rate)
{
    float x, y;

    SCROLL_XY(x, y);
    w->pos.x = -((x + 192.0f) / rate);
    w->pos.y = (y - 64.0f) / rate;
}

/* places a sprite from its place on its layer, moving it at 1 / rate of the scroll's speed */
static inline void set_pos_set(WORK *w, float rate)
{
    float x, y;

    SCROLL_XY(x, y);
    w->pos.x = stg_set[w->type].base.x - (x + 192.0f) / rate;
    w->pos.y = stg_set[w->type].base.y + (y - 64.0f) / rate;
}

/* the depth on screen of something z in front of the camera */
static inline float stg_screen_z(float z)
{
    MTX mat;
    Vec3 vin;
    Vec4 vout;

    flmatInit(&mat);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&mat);
    vin.x = 0.0f;
    vin.y = 0.0f;
    vin.z = -z;
    flvecrRotTransPers(&vout, &vin);
    return vout.z;
}

void stg_scr_load(void)
{
    unsigned short num;

    if (Sys->stg_load_flag) {
        load_busy_ck();
    }
    num = load_texlist2(stex_tbl[stage_type], 10, Sys->stg_load_flag);
    Sys->stg_load_flag = 0;
    if (stage_type != 7) {
        stg_set_tex = mem_tex[num + 9];
    } else {
        stg_set_tex = mem_tex[num + 8];
        stg_set_tex2 = mem_tex[num + 9];
    }
}

/* starts the stage's four scroll layers from its table, a work for each layer in use */
void stg_scr_init(void)
{
    unsigned char i;
    short *stgtbl;
    WORK *w;
    float z;

    memset(stg_scr, 0, sizeof(stg_scr));
    memset(stg_set, 0, sizeof(stg_set));
    stgtbl = stg_tbl[stage_type].tbl;
    z = LAYER_Z0;
    for (i = 0; i < 4; z += LAYER_STEP, i++) {
        if (*stgtbl > -1) {
            if (stage_type == 3 && i == 2) {
                if (!(w = Pull_work(0, 8, 1))) {
                    return;
                }
            } else {
                if (!(w = Pull_work(0, 7, 1))) {
                    return;
                }
            }
            w->jmp_addr = stg_tbl[stage_type].move;
            w->draw_type = 1;
            w->pos.x = 0.0f;
            w->pos.y = 0.0f;
            w->pos.z = z;
            w->type = i;
            stg_scr[i].thd = stgtbl[0];
            stg_scr[i].xps = stgtbl[1];
            stgtbl = (short *)((int *)stgtbl + 1);
            stg_scr[i].yps = *stgtbl++;
            stg_scr[i].xwt = 256.0f;
            stg_scr[i].ywt = 256.0f;
        }
        stg_set_init(z);
    }
    stg_map_tex = stgmaptbl[stage_type];
}

/* puts up the stage's sprites on the layer at z */
static void stg_set_init(float z)
{
    unsigned char i;
    STG_SET_DATA *settbl;
    short size;
    WORK *w;
    short max;

    max = stgsettbl[stage_type].max;
    settbl = stgsettbl[stage_type].data;
    size = stgsettbl[stage_type].size;
    for (i = 0; i < max; settbl++, i++) {
        if (z != settbl->base.z) {
            continue;
        }
        if (!(w = Pull_work(0, 7, 1))) {
            return;
        }
        w->type = i;
        w->draw_type = 2;
        if (stage_type != 9) {
            w->scale.x = 2.0f;
            w->scale.y = 2.0f;
            w->scale.z = 2.0f;
        } else {
            w->scale.x = 1.0f;
            w->scale.y = 1.0f;
            w->scale.z = 1.0f;
        }
        w->jmp_addr = stgsettbl[stage_type].mov;
        w->pos.z = z;
        stg_set[i].base = settbl->base;
        stg_set[i].xyps = settbl->xyps;
        stg_set[i].tbl = settbl->tbl;
        stg_set[i].tmax = settbl->tmax;
        stg_set[i].cmax = settbl->cmax;
        stg_set[i].swt = size;
        stg_set[i].twt = size;
        if (stage_type != 7) {
            stg_set[i].thd = stg_set_tex;
        } else {
            if (i != 0) {
                stg_set[i].thd = stg_set_tex;
            } else {
                stg_set[i].thd = stg_set_tex2;
                stg_set[i].swt = 128.0f;
                stg_set[i].twt = 128.0f;
            }
            if (i < 4) {
                stg_set[i].tps = (i - 1) * 18;
            } else {
                stg_set[i].tps = (i - 4) * 18 + 9;
            }
        }
    }
}

static inline void stg00_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 2.0f);
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
    case 3:
        break;
    }
}

static void stg00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg00_m(w);
        break;
    }
}

static void stg01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg01_m(w);
        break;
    }
}

static void stg01_m(WORK *w)
{
    float x, y;

    switch (w->type) {
    case 0:
        SCROLL_XY(x, y);
        w->pos.x = -40.0f - (x + 192.0f) / 12.0f;
        w->pos.y = y / 4.0f - 64.0f;
        break;
    case 1:
        SCROLL_XY(x, y);
        w->pos.x = 96.0f - (x + 192.0f) / 6.0f;
        w->pos.y = y / 2.0f - 64.0f;
        break;
    case 2:
        stg_pos_set(w, 1.0f);
        break;
    case 3:
        break;
    }
}

static void stg02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg02_m(w);
        break;
    }
}

static void stg02_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 2.0f);
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
        stg_pos_set(w, 1.0f);
        break;
    case 3:
        stg02_m03(w);
        break;
    }
}

/* the front layer fades in as the scroll goes left */
static void stg02_m03(WORK *w)
{
    float xx;

    stg_pos_set(w, 2.0f);
    switch (w->routine_1) {
    case 0:
        w->draw_type |= 0x420;
        w->argb.a = 1.0f;
        w->argb.r = 1.0f;
        w->argb.g = 1.0f;
        w->argb.b = 1.0f;
        w->routine_1++;
        break;
    case 1:
        xx = scroll_work.pos.xx.w.h;
        if (xx > 80.0f) {
            w->argb.a = 0.0f;
        } else if (xx > 60.0f) {
            w->argb.a = 0.5f;
        } else if (xx > 40.0f) {
            w->argb.a = 0.6f;
        } else if (xx > 20.0f) {
            w->argb.a = 0.7f;
        } else if (xx > 0.0f) {
            w->argb.a = 0.8f;
        } else if (xx > -20.0f) {
            w->argb.a = 0.9f;
        } else if (xx > -40.0f) {
            w->argb.a = 0.95f;
        } else {
            w->argb.a = 1.0f;
        }
        break;
    }
    w->argb.r = w->argb.a;
    w->argb.g = w->argb.a;
    w->argb.b = w->argb.a;
}

static void stg03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        if (w->type == 2) {
            w->pos.z = -0.85f;
        }
        break;
    case 1:
        stg03_m(w);
        break;
    }
}

static void stg03_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 1.5f);
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
        stg_pos_set(w, 1.0f);
        break;
    case 3:
        break;
    }
}

static inline void stg04_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 2.0f);
        w->pos.x -= 80.0f;
        break;
    case 1:
        stg04_m01(w);
        break;
    case 2:
        stg_pos_set(w, 1.0f);
        break;
    case 3:
        break;
    }
}

static void stg04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg04_m(w);
        break;
    }
}

/* the layer bobs up and down, ang.y its offset and speed.y its speed */
static void stg04_m01(WORK *w)
{
    stg_pos_set(w, 1.0f);
    switch (w->routine_1) {
    case 0:
        if (++w->timer0 == 129) {
            w->routine_1++;
            w->timer0 = 0;
        } else {
            w->speed.y += 0.002f;
            w->ang.y += w->speed.y;
        }
        break;
    case 1:
        if (++w->timer0 == 65) {
            w->routine_1++;
            w->timer0 = 0;
        } else {
            w->speed.y -= 0.004f;
            w->ang.y += w->speed.y;
        }
        break;
    case 2:
        if (++w->timer0 == 65) {
            w->routine_1++;
            w->timer0 = 0;
        } else {
            w->speed.y += 0.004f;
            w->ang.y -= w->speed.y;
        }
        break;
    case 3:
        if (++w->timer0 == 129) {
            w->routine_1 = 0;
            w->timer0 = 0;
            w->speed.y = 0.0f;
            w->ang.y = 0.0f;
        } else {
            w->speed.y -= 0.002f;
            w->ang.y -= w->speed.y;
        }
        break;
    }
    w->pos.y += w->ang.y;
}

static inline void stg05_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 1.5f);
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
    case 3:
        break;
    }
}

static void stg05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg05_m(w);
        break;
    }
}

static inline void stg06_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 2.0f);
        w->pos.x -= 80.0f;
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
    case 3:
        break;
    }
}

static void stg06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg06_m(w);
        break;
    }
}

static inline void stg07_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 1.5f);
        w->pos.x -= 80.0f;
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
        stg07_m02(w);
        break;
    case 3:
        break;
    }
}

static void stg07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg07_m(w);
        break;
    }
}

/* the layer flickers: it brightens and dims at a random rate, ang.x the step and speed.x its change, then waits */
static void stg07_m02(WORK *w)
{
    stg_pos_set(w, 1.0f);
    switch (w->routine_1) {
    case 0:
        w->draw_type |= 0x420;
        w->argb.a = 0.1f;
        w->argb.r = 0.1f;
        w->argb.g = 0.1f;
        w->argb.b = 0.1f;
        w->routine_1++;
        w->src_mode = 1;
        w->dst_mode = 1;
        w->timer0 = 180;
        break;
    case 1:
        if (--w->timer0 == 0) {
            w->speed.x = 0.0002f + 0.0002f * (Rnd() & 7);
            w->ang.x = 0.0f;
            w->routine_1++;
        }
        break;
    case 2:
        w->ang.x += w->speed.x;
        w->argb.a += w->ang.x;
        if (w->argb.a > 0.9f) {
            w->argb.a = 0.9f;
            w->routine_1 = 3;
        }
        break;
    case 3:
        w->ang.x -= w->speed.x;
        w->argb.a -= w->ang.x;
        if (w->argb.a < 0.1f || w->ang.x < 0.0f) {
            w->argb.a = 0.1f;
            w->routine_1 = 1;
            w->timer0 = (Rnd() & 7) * 60 + 180;
        }
        break;
    }
    w->argb.r = w->argb.a;
    w->argb.g = w->argb.a;
    w->argb.b = w->argb.a;
}

static inline void stg08_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 1.0f);
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
    case 3:
        break;
    }
}

static void stg08_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg08_m(w);
        break;
    }
}

static inline void stg09_m(WORK *w)
{
    switch (w->type) {
    case 0:
        stg_pos_set(w, 2.0f);
        break;
    case 1:
        stg_pos_set(w, 1.0f);
        break;
    case 2:
    case 3:
        break;
    }
}

static void stg09_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        stg09_m(w);
        break;
    }
}

static void set00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        set00_m(w);
        break;
    }
}

static void set00_m(WORK *w)
{
    switch (w->type) {
    case 0:
        set_pos_set(w, 1.0f);
        break;
    case 1:
        set_pos_set(w, 1.0f);
        break;
    case 2:
        set_pos_set(w, 1.0f);
        break;
    }
}

static void set01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        set01_m(w);
        break;
    }
}

/* sprites 0 and 1 play their animation once, then wait a random time with it held */
static void set01_m(WORK *w)
{
    switch (w->type) {
    case 0:
        set_pos_set(w, 1.0f);
        switch (w->routine_1) {
        case 0:
            if ((stg_set[w->type].cnt | stg_set[w->type].tps) == 0) {
                w->routine_1++;
                w->timer0 = (Rnd() & 7) * 60 + 120;
                w->in_screen = 0;
            }
            break;
        case 1:
            if (--w->timer0) {
                stg_set[w->type].cnt = 0;
            } else {
                w->routine_1 = 0;
                w->in_screen = 1;
            }
            break;
        }
        break;
    case 1:
        set_pos_set(w, 1.0f);
        switch (w->routine_1) {
        case 0:
            if ((stg_set[w->type].cnt | stg_set[w->type].tps) == 0) {
                w->timer0 = (Rnd() & 7) * 60 + 60;
                w->routine_1++;
            }
            break;
        case 1:
            if (--w->timer0) {
                stg_set[w->type].cnt = 0;
            } else {
                w->routine_1 = 0;
            }
            break;
        }
        break;
    case 2:
        set_pos_set(w, 1.0f);
        break;
    case 3:
        set_pos_set(w, 1.0f);
        break;
    }
}

static inline void set03_m(WORK *w)
{
    switch (w->type) {
    case 0:
        set_pos_set(w, 1.5f);
        break;
    case 1:
        set03_m01(w);
        break;
    case 2:
        set03_m02(w);
        break;
    case 3:
        set_pos_set(w, 1.0f);
        break;
    }
}

static void set03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        set03_m(w);
        break;
    }
}

/* the sprite plays its animation to frame 8, hides a random time, and comes back on its last frame */
static void set03_m01(WORK *w)
{
    set_pos_set(w, 1.0f);
    switch (w->routine_1) {
    case 0:
        if (stg_set[w->type].cnt == 0 && stg_set[w->type].tps == 8) {
            w->timer0 = (Rnd() & 7) * 180 + 240;
            w->routine_1++;
            w->in_screen = 0;
        }
        break;
    case 1:
        if (--w->timer0) {
            stg_set[w->type].cnt = 0;
        } else {
            w->routine_1 = 0;
            w->in_screen = 1;
            stg_set[w->type].cnt = stg_set[w->type].cmax - 1;
        }
        break;
    }
}

/* the sprite swings left and right, facing the way it goes, ang.x its offset */
static void set03_m02(WORK *w)
{
    set_pos_set(w, 1.0f);
    switch (w->routine_1) {
    case 0:
        if (++w->timer0 == 256) {
            w->routine_1++;
            w->timer0 = 0;
            w->chr_dir = 1;
        } else {
            w->ang.x -= 2.0f;
        }
        break;
    case 1:
        if (++w->timer0 == 256) {
            w->routine_1 = 0;
            w->timer0 = 0;
            w->chr_dir = 0;
        } else {
            w->ang.x += 2.0f;
        }
        break;
    case 2:
    case 3:
        break;
    }
    w->pos.x += w->ang.x;
}

static inline void set04_m(WORK *w)
{
    switch (w->type) {
    case 0:
        set_pos_set(w, 1.0f);
        switch (w->routine_1) {
        case 0:
            w->timer0 = (Rnd() & 7) * 60 + 120;
            w->routine_1++;
            break;
        case 1:
            if (--w->timer0) {
                stg_set[w->type].cnt = 0;
            } else {
                stg_set[w->type].tps ^= 1;
                w->routine_1 = 0;
            }
            break;
        }
        break;
    }
}

static void set04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        set04_m(w);
        break;
    }
}

static void set05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        set05_m(w);
        break;
    }
}

/* sprite 0 holds each of its two frames a random time */
static void set05_m(WORK *w)
{
    switch (w->type) {
    case 0:
        set_pos_set(w, 1.0f);
        switch (w->routine_1) {
        case 0:
            w->timer0 = (Rnd() & 7) * 60 + 120;
            w->routine_1++;
            break;
        case 1:
            if (--w->timer0) {
                stg_set[w->type].cnt = 0;
            } else {
                stg_set[w->type].tps ^= 1;
                w->routine_1 = 0;
            }
            break;
        }
        break;
    case 1:
        set_pos_set(w, 1.0f);
        break;
    }
}

static void set06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        set06_m(w);
        break;
    }
}

/* sprite 0 goes back to its first frame from its third, one time in eight */
static void set06_m(WORK *w)
{
    switch (w->type) {
    case 0:
        set_pos_set(w, 1.0f);
        switch (w->routine_1) {
        case 0:
            if (stg_set[w->type].cnt == 0 && stg_set[w->type].tps == 2 && (Rnd() & 7) == 3) {
                stg_set[w->type].tps = 0;
            }
            break;
        case 1:
            break;
        }
        break;
    case 1:
        set_pos_set(w, 1.0f);
        break;
    case 2:
        set_pos_set(w, 1.0f);
        break;
    }
}

static void set07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        set07_m(w);
        break;
    }
}

static void set07_m(WORK *w)
{
    switch (w->type) {
    case 0:
        set_pos_set(w, 1.0f);
        break;
    case 1:
        set07_m01(w);
        break;
    case 2:
        set07_m01(w);
        break;
    case 3:
        set07_m01(w);
        break;
    case 4:
        set07_m01(w);
        break;
    case 5:
        set07_m01(w);
        break;
    case 6:
        set07_m01(w);
        break;
    }
}

/* the sprite drifts and bobs, ang its offset and speed its speed, for a random time */
static void set07_m01(WORK *w)
{
    set_pos_set(w, 1.0f);
    switch (w->routine_1) {
    case 0:
        w->timer0 = (Rnd() & 7) * 30 + 60;
        w->speed.x = 0.04f + 0.04f * (Rnd() & 3);
        w->speed.y = 0.02f + 0.02f * (Rnd() & 3);
        w->routine_1++;
        break;
    case 1:
        if (--w->timer0 == 0) {
            w->routine_0 = 0;
            break;
        }
        if ((w->ang.y -= w->speed.y) > 0.0f) {
            w->speed.y *= -1.0f;
        }
        if (w->ang.y < -48.0f) {
            w->speed.y *= -1.0f;
        }
        break;
    }
    w->pos.x += w->ang.x;
    w->pos.y += w->ang.y;
}

static void set09_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->speed.x = stg_set[w->type].base.x;
        w->speed.y = 2.0f + 0.5f * (Rnd() & 7);
        break;
    case 1:
        set09_m(w);
        break;
    }
}

/* the sprite rises at a random speed past the top, waits, and starts again from the bottom near where it began */
static void set09_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        stg_set[w->type].base.y -= w->speed.y;
        if (stg_set[w->type].base.y < -128.0f) {
            w->routine_1++;
            w->timer0 = (Rnd() & 7) * 60 + 60;
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            w->speed.y = 2.0f + 0.5f * (Rnd() & 7);
            stg_set[w->type].base.y = 256.0f;
            if (Rnd() & 1) {
                stg_set[w->type].base.x = w->speed.x + (Rnd() & 7) * 16;
            } else {
                stg_set[w->type].base.x = w->speed.x - (Rnd() & 7) * 16;
            }
            w->routine_1 = 0;
        }
        break;
    case 2:
        break;
    }
    set_pos_set(w, 1.0f);
}

void draw_work_stage(unsigned char chain)
{
    WORK *wk;

    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    for (wk = Work_chain_top[chain]; wk; wk = wk->work_next) {
        if (wk->in_screen) {
            if (wk->draw_type & 1) {
                draw_stg_sub(wk);
            } else if (wk->draw_type & 2) {
                draw_stg_set(wk);
            } else {
                draw_stg_set2(wk);
            }
        }
    }
}

/* draws a layer's tiles, and in shake type 6 the red below the stage's last layer */
static void draw_stg_sub(WORK *wk)
{
    FLSprite vtx;
    float z;
    unsigned int col;
    unsigned short w;
    unsigned short h;
    short th;
    int xp;
    int yp;
    float xwt;
    float ywt;
    FLFillRect strip;

    if (wk->src_mode | wk->dst_mode) {
        SetTrnslMode(wk->src_mode, wk->dst_mode);
    }
    if (wk->draw_type & 0x8000) {
        flSetRenderState(FLRENDER_BLENDOPE, 0x400);
    }
    z = stg_screen_z(wk->pos.z);
    th = stg_scr[wk->type].thd;
    xwt = stg_scr[wk->type].xwt;
    ywt = stg_scr[wk->type].ywt;
    col = 0xFFFFFFFF;
    if ((wk->draw_type & 0x20) && wk->argb.a < 1.0f) {
        col = (unsigned char)(127.0f * wk->argb.a) << 24;
    }
    if (wk->draw_type & 0x400) {
        col |= (unsigned char)(255.0f * wk->argb.r) << 16;
        col |= (unsigned char)(255.0f * wk->argb.g) << 8;
        col |= (unsigned char)(255.0f * wk->argb.b);
    }
    yp = wk->pos.y;
    for (h = 0; h < stg_scr[wk->type].yps; h++) {
        xp = wk->pos.x;
        for (w = 0; w < stg_scr[wk->type].xps; w++) {
            if (stg_map_tex[th] != -1) {
                flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[stg_map_tex[th] + 10]);
                vtx.v1.x = xp;
                vtx.v1.y = yp;
                vtx.v2.x = xp + xwt;
                vtx.v2.y = yp + ywt;
                vtx.v1.z = vtx.v2.z = z;
                vtx.v1.w = vtx.v2.w = 1.0f;
                vtx.c = col;
                vtx.t1.s = 0.0f / xwt;
                vtx.t1.t = 0.0f / ywt;
                vtx.t2.s = xwt / xwt;
                vtx.t2.t = ywt / ywt;
                flps0F00(&vtx);
            }
            th++;
            xp = xp + xwt;
        }
        yp = yp + ywt;
    }
    if (scroll_work.shake_type == 6 && wk->type == stg_shake_type[stage_type]) {
        strip.v1.x = 0.0f;
        strip.v2.x = 640.0f;
        strip.v1.y = yp;
        strip.v2.y = 448.0f;
        strip.v1.z = strip.v2.z = z;
        strip.v1.w = strip.v2.w = 1.0f;
        strip.c = 0xFF840031;
        flps0D00(&strip);
    }
    if (wk->src_mode | wk->dst_mode) {
        SetTrnslMode(4, 5);
    }
    if (wk->draw_type & 0x8000) {
        flSetRenderState(FLRENDER_BLENDOPE, 0);
    }
}

/* the frames the stage's animation holds still: the akebono finish's, and a super move's stop */
static inline char stg_stop_ck(void)
{
    char stop;

    if (Sys->akebono_timer) {
        return 1;
    }
    stop = 0;
    if (Sys->akebono_type == 0) {
        if (special_req_ck() == 1) {
            stop++;
        }
    }
    return stop;
}

/* draws a sprite on its frame, playing its animation */
static void draw_stg_set(WORK *wk)
{
    FLSprite vtx;
    int xp;
    int yp;
    unsigned short mov;
    STG_POS *xyps;
    float w;
    float h;
    float u1;
    float v1;
    float u2;
    float v2;
    float z;

    if (stg_set[wk->type].thd == 0) {
        return;
    }
    flSetRenderState(FLRENDER_TEXSTAGE0, stg_set[wk->type].thd);
    if (stg_stop_ck() == 0 && Sys->stop_flag == 0 && CS_Pause_Work.pause_flag == 0) {
        if (++stg_set[wk->type].cnt >= stg_set[wk->type].cmax) {
            stg_set[wk->type].cnt = 0;
            if (++stg_set[wk->type].tps >= stg_set[wk->type].tmax) {
                stg_set[wk->type].tps = 0;
            }
        }
    }
    xp = wk->pos.x;
    yp = wk->pos.y;
    if (stage_type == 7 && wk->type > 3) {
        mov = stg_set[wk->type].tmax - 1 - stg_set[wk->type].tps;
    } else {
        mov = stg_set[wk->type].tps;
    }
    if (stg_set[wk->type].tbl[mov].u < 0) {
        return;
    }
    xyps = stg_set[wk->type].xyps;
    if (xyps) {
        xp += xyps[mov].x;
        yp += xyps[mov].y;
    }
    z = stg_screen_z(wk->pos.z);
    u1 = stg_set[wk->type].tbl[mov].u;
    v1 = stg_set[wk->type].tbl[mov].v;
    w = stg_set[wk->type].tbl[mov].w;
    h = stg_set[wk->type].tbl[mov].h;
    if (wk->chr_dir) {
        u2 = u1;
        v2 = v1 + h;
        u1 = u1 + w;
    } else {
        u2 = u1 + w;
        v2 = v1 + h;
    }
    vtx.v1.x = xp;
    vtx.v1.y = yp;
    vtx.v2.x = xp + w * wk->scale.x;
    vtx.v2.y = yp + h * wk->scale.y;
    vtx.v1.z = vtx.v2.z = z;
    vtx.v1.w = vtx.v2.w = 1.0f;
    vtx.c = 0xFFFFFFFF;
    vtx.t1.s = u1 / stg_set[wk->type].swt;
    vtx.t1.t = v1 / stg_set[wk->type].twt;
    vtx.t2.s = u2 / stg_set[wk->type].swt;
    vtx.t2.t = v2 / stg_set[wk->type].twt;
    flps0F00(&vtx);
}

/* draws a sprite that keeps one frame, moving by its frames' offsets */
static void draw_stg_set2(WORK *wk)
{
    FLSprite vtx;
    int xp;
    int yp;
    STG_POS *xyps;
    float w;
    float h;
    float u1;
    float v1;
    float u2;
    float v2;
    float z;

    if (stg_set[wk->type].thd == 0) {
        return;
    }
    flSetRenderState(FLRENDER_TEXSTAGE0, stg_set[wk->type].thd);
    if (stg_stop_ck() == 0 && Sys->stop_flag == 0 && CS_Pause_Work.pause_flag == 0) {
        if (++stg_set[wk->type].cnt >= stg_set[wk->type].cmax) {
            stg_set[wk->type].cnt = 0;
            if (++stg_set[wk->type].tps >= stg_set[wk->type].tmax) {
                stg_set[wk->type].tps = 0;
            }
        }
    }
    xp = wk->pos.x;
    yp = wk->pos.y;
    xyps = stg_set[wk->type].xyps;
    if (xyps) {
        xp += xyps[stg_set[wk->type].tps].x;
        yp += xyps[stg_set[wk->type].tps].y;
    }
    z = stg_screen_z(wk->pos.z);
    u1 = stg_set[wk->type].trs.u;
    v1 = stg_set[wk->type].trs.v;
    w = stg_set[wk->type].trs.w;
    h = stg_set[wk->type].trs.h;
    if (wk->chr_dir) {
        u2 = u1;
        v2 = v1 + h;
        u1 = u1 + w;
    } else {
        u2 = u1 + w;
        v2 = v1 + h;
    }
    vtx.v1.x = xp;
    vtx.v1.y = yp;
    vtx.v2.x = xp + w;
    vtx.v2.y = yp + h;
    vtx.v1.z = vtx.v2.z = z;
    vtx.v1.w = vtx.v2.w = 1.0f;
    vtx.c = 0xFFFFFFFF;
    vtx.t1.s = u1 / stg_set[wk->type].swt;
    vtx.t1.t = v1 / stg_set[wk->type].twt;
    vtx.t2.s = u2 / stg_set[wk->type].swt;
    vtx.t2.t = v2 / stg_set[wk->type].twt;
    flps0F00(&vtx);
}
