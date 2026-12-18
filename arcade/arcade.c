/* The arcade's own game routines: the coin and credit checks and messages, the test menu's start and end, the
   rankings' backup, the patch file, and the board's start-up. */
#include "adxsub.h"
#include "arcade.h"
#include "boot.h"
#include "cardinit.h"
#include "eekernel.h"
#include "flps2asm.h"
#include "flps2etc.h"
#include "flps2necfont.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "foundaps2.h"
#include "key.h"
#include "main.h"
#include "movie.h"
#include "player.h"
#include "q_sound.h"
#include "screen.h"
#include "sound.h"
#include "string.h"
#include "sub0.h"
#include "sysdata.h"
#include "sysdemo.h"
#include "system.h"
#include "testmenu.h"
#include "trans.h"

/* the rankings' backup: a header, then the rankings, scrambled and summed */
typedef struct {
    unsigned short version;   /* 0x000: BACKUP_VERSION */
    unsigned short key;       /* 0x002: the first scrambling key */
    unsigned short sum;       /* 0x004: the sum of the scrambled halfwords */
    unsigned short tag;       /* 0x006 */
    RANK_WORK ranking[3][11]; /* 0x008 */
} BACKUP;

#define BACKUP_VERSION 1
#define BACKUP_KEY 0x2265
#define BACKUP_TAG 0x5963
#define BACKUP_SUM_NUM 0x20C /* the halfwords scrambled and summed: all but the rankings' last 8 bytes */

/* \PATCH00.PCH: a count of patches, then the patches */
typedef struct {
    int num;              /* 0x0000 */
    unsigned char data[0x10000 - 4]; /* 0x0004 */
} PATCH_FILE;

/* a patch's head: where its bytes go, and how many. The bytes follow, padded to a word, or, with PATCH_SRC_PTR set
   in len, their address does */
typedef struct {
    unsigned char *dst; /* 0x0 */
    int len;            /* 0x4 */
} PATCH_HEAD;

#define PATCH_SRC_PTR 0x80000000
#define PATCH_VERSION 0x1000 /* the version that needs no patch */

/* the font palettes: the test menu's, and the game's put back when it closes */
static unsigned int test_font_pal[5][3] = {
    { 0xFFA1A1A1, 0xFFD3D3D3, 0xFFFFFFFF }, { 0xFFA13F3F, 0xFFD33131, 0xFFFF2222 },
    { 0xFF303084, 0xFF3131D3, 0xFF2222FF }, { 0xFF3FA13F, 0xFF31D331, 0xFF22FF22 },
    { 0xFF505050, 0xFF696969, 0xFF7F7F7F },
};
static unsigned int game_font_pal[5][3] = {
    { 0xFFA1A1A1, 0xFFD3D3D3, 0xFFFFFFFF }, { 0xFF3F3F3F, 0xFF313131, 0xFF222222 },
    { 0xFFA13F3F, 0xFFD33131, 0xFFFF2222 }, { 0xFFA1A13F, 0xFFD3D331, 0xFFFFFF22 },
    { 0xFF606060, 0xFF707070, 0xFF808080 },
};
/* the centres of the coin messages: the first player's, the second's, and the middle */
static int start_disp_x[3] = { 160, 512, 320 };
static int credit_num_x[3] = { 160, 512, 320 };
static int credit_disp_x[2] = { 160, 512 };

static int keep_coin[2];    /* credit_keep's counts */
static int keep_credit[2];
static int coin_old[2];     /* coin_ck's counts from the frame before */
static int credit_old[2];
static int version_dat[16]; /* \VERSION.DAT */
static PATCH_FILE patch_file __attribute__((aligned(128)));
int booted_before;
static int coin_blink;       /* whether the coin messages show */
static int coin_blink_timer; /* frames until they show or hide */
static BACKUP backup;

static void test_print(TM_PRINT *pr);
static void test_line(TM_LINE *ln);
static void test_box(TM_BOX *box);
static void test_sound(unsigned int req);
static void start_disp(unsigned int pl, int type);
static void credit_num_print(int pl, int i);
static void patch_apply(void);
static void patch_read(void);
static void backup_write(void);
static void backup_encode(void *data);
static int backup_decode(void *data);

/* sysdata's counts, inlined where they are read */
static inline int coin_price(void)
{
    return sys_coin_price();
}

static inline int coin_num(int pl)
{
    return sys_coin_num(pl);
}

static inline int credit_num(int pl)
{
    return sys_credit_num(pl);
}

/* a test menu colour as the foundation library takes it */
#define TM_ARGB(c) ((c).a << 24 | (c).r << 16 | (c).g << 8 | (c).b)
/* a test menu priority as a depth */
#define TM_DEPTH(pri) (-1.0f + 0.125f * (pri))

void arcade_init(void)
{
    int i;
    int done;

    testmenu_init(640, 448, test_print, test_line, test_box, test_sound);
    booted_before = 0;
    booted_before = boot_ck();
    if (boot_wait_ck()) {
        flPS2ChangeGraphicMode(4, 2, 2, 0, 0);
        flSetRenderState(FLRENDER_BACKCOLOR, 0xFF000000);
        for (i = 0; i < 120; i++) {
            flFlip(0);
        }
    }
    do {
        flBeginRender();
        flfntStackReset();
        flfntSetZ(0.0f);
        done = boot_main();
        flfntDrawAll();
        flEndRender();
        flFlip(0);
    } while (done == 0);
    coin_mech_set();
    arcade_config_set();
    CS_SoundDefault();
}

/* The test menu's text. */
static void test_print(TM_PRINT *pr)
{
    flfntLocate(pr->x, pr->y);
    flfntSetZ(13.0f);
    flfntSetPalette(pr->pal);
    flfntSetSize(pr->size_x, pr->size_y);
    flfntPrintf("%s", pr->str);
}

/* The test menu's lines. */
static void test_line(TM_LINE *ln)
{
    FLLine line;

    line.v1.x = ln->p[0].x;
    line.v1.y = ln->p[0].y;
    line.v2.x = ln->p[1].x;
    line.v2.y = ln->p[1].y;
    line.v1.z = line.v2.z = TM_DEPTH(ln->pri);
    line.c1 = TM_ARGB(ln->c[0]);
    line.c2 = TM_ARGB(ln->c[1]);
    flPS2DrawLine(&line);
}

/* The test menu's boxes, as two triangles. */
static void test_box(TM_BOX *box)
{
    FLTriangle tri;

    tri.v1.z = tri.v2.z = tri.v3.z = TM_DEPTH(box->pri);
    tri.v1.x = box->p[0].x;
    tri.v1.y = box->p[0].y;
    tri.v2.x = box->p[1].x;
    tri.v2.y = box->p[1].y;
    tri.v3.x = box->p[2].x;
    tri.v3.y = box->p[2].y;
    tri.c1 = TM_ARGB(box->c[0]);
    tri.c2 = TM_ARGB(box->c[1]);
    tri.c3 = TM_ARGB(box->c[2]);
    flPS2DrawTriangle(&tri);
    tri.v1.x = box->p[1].x;
    tri.v1.y = box->p[1].y;
    tri.v2.x = box->p[2].x;
    tri.v2.y = box->p[2].y;
    tri.v3.x = box->p[3].x;
    tri.v3.y = box->p[3].y;
    tri.c1 = TM_ARGB(box->c[1]);
    tri.c2 = TM_ARGB(box->c[2]);
    tri.c3 = TM_ARGB(box->c[3]);
    flPS2DrawTriangle(&tri);
}

/* The test menu's sound mode (monaural with TM_SOUND_MONO), and its speaker test: 1 the left, 2 the right, 3 both. */
static void test_sound(unsigned int req)
{
    if ((req & TM_SOUND_MONO) == TM_SOUND_MONO) {
        CS_Option_Work.sound_type = 1;
        Sys->sound_type = 1;
        CS_SoundDefault();
    } else {
        CS_Option_Work.sound_type = 0;
        Sys->sound_type = 0;
        CS_SoundDefault();
    }
    switch (req & ~TM_SOUND_MONO) {
    case 0:
        CpSnd_system_sd_Req(2);
        break;
    case 1:
        CpSnd_system_sd_Req(2);
        CpSnd_system_sd_Req(0);
        break;
    case 2:
        CpSnd_system_sd_Req(2);
        CpSnd_system_sd_Req(1);
        break;
    case 3:
        CpSnd_system_sd_Req(2);
        CpSnd_system_sd_Req(0);
        CpSnd_system_sd_Req(1);
        break;
    }
}

void test_mode_ck(void)
{
    unsigned int i;

    if (Debug_type & DEBUG_TEST) {
        return;
    }
    if (test_sw_ck() != 1) {
        return;
    }
    Debug_type ^= DEBUG_TEST;
    movie_exit();
    testmenu_init(640, 448, test_print, test_line, test_box, test_sound);
    load_req_kill();
    Texture_Init();
    memset(&SelectWork, 0, sizeof(SelectWork));
    bg_set(0);
    sdStreamStopN();
    sdAllSoundOffN();
    flfntInit();
    for (i = 0; i < 5; i++) {
        flfntSetPalData(i, 0, test_font_pal[i][0], test_font_pal[i][1], test_font_pal[i][2]);
    }
    GameTransReset();
    SysTransReset();
    screen_init();
}

void test_mode_main(void)
{
    unsigned int i;

    if (testmenu_main() != 0) {
        return;
    }
    Debug_type ^= DEBUG_TEST;
    System_Init();
    Sys->r_no_0 = 1;
    Sys->r_no_1 = 0;
    Sys->next_demo_no = 7;
    flfntInit();
    for (i = 0; i < 5; i++) {
        flfntSetPalData(i, 0, game_font_pal[i][0], game_font_pal[i][1], game_font_pal[i][2]);
    }
    coin_clear();
    coin_ck_init();
    arcade_config_set();
    ranking_load();
    CS_SoundDefault();
}

int start_credit_ck(int pl)
{
    if (credit_num(pl) > 0) {
        if (free_play_ck() == 1) {
            credit_use(pl);
        } else {
            credit_use(pl);
        }
        return 1;
    }
    return 0;
}

int cont_credit_ck(int pl)
{
    if (cont_credit_num(pl) > 0) {
        if (free_play_ck() == 1) {
            credit_use(pl);
            return 1;
        }
        cont_credit_use(pl);
        return 1;
    }
    return 0;
}

int credit_change_ck(int pl)
{
    if (keep_coin[pl] != coin_num(pl)) {
        return 1;
    }
    return keep_credit[pl] != credit_num(pl);
}

void credit_keep(int pl)
{
    keep_coin[pl] = coin_num(pl);
    keep_credit[pl] = credit_num(pl);
}

int credit_ck(void)
{
    if (free_play_ck() == 1) {
        return 0;
    }
    if (coin_num(0) != 0 || coin_num(1) != 0) {
        return 1;
    }
    if (credit_num(0) > 0 || credit_num(1) > 0) {
        return 1;
    }
    return 0;
}

int free_start_ck(int pl)
{
    if (free_play_ck() == 1 && (Psw[pl].on & KEY_START)) {
        credit_use(pl);
        return 1;
    }
    return 0;
}

/* Inlined in test_mode_main. */
#pragma auto_inline on
void coin_ck_init(void)
{
    coin_old[0] = coin_num(0);
    coin_old[1] = coin_num(1);
    credit_old[0] = credit_stock(0);
    credit_old[1] = credit_stock(1);
    coin_blink = 0;
    coin_blink_timer = 0;
}
#pragma auto_inline reset

void coin_ck(void)
{
    int coin0 = coin_num(0);
    int coin1 = coin_num(1);
    int credit0;
    int credit1;

    if (coin0 > coin_old[0] || coin1 > coin_old[1]) {
        CreditSd(0);
    }
    coin_old[0] = coin0;
    coin_old[1] = coin1;
    credit0 = credit_stock(0);
    credit1 = credit_stock(1);
    if (credit0 > credit_old[0] || credit1 > credit_old[1]) {
        CreditSd(0);
    }
    credit_old[0] = credit0;
    credit_old[1] = credit1;
    coin_blink_timer--;
    if (coin_blink_timer < 0) {
        coin_blink = 1 - coin_blink;
        if (coin_blink == 0) {
            coin_blink_timer = 15;
        } else {
            coin_blink_timer = 20;
        }
    }
}

void insert_disp(void)
{
    if (free_play_ck()) {
        GTrPrint(192, 224, 9, "    FREE PLAY     ");
    } else if (coin_price() == 1) {
        GTrPrint(184, 224, 9, "   INSERT COIN    ");
    } else {
        GTrPrint(184, 224, 9, "  INSERT %d COINS  ", coin_price());
    }
}

/* The credits under the screen: once in the middle, or for each side when each has its own chute. The first side's
   lines set the offset from the centre, and the second side's use it. */
void credit_num_disp(void)
{
    int num;
    int coin;
    int price;
    int ofs;

    if (free_play_ck()) {
        return;
    }
    if (coin_chute_each() == 0) {
        if (coin_blink) {
            start_disp(0, 2);
        }
        credit_num_print(0, 2);
    } else {
        if (coin_blink) {
            start_disp(0, 0);
            start_disp(1, 1);
        }
        if (coin_price() == 1) {
            num = credit_num(0);
            if (num > 9) {
                num = 9;
            }
            ofs = -104;
            GTrPrint(credit_num_x[0] + ofs, 428, 9, "CREDIT(S) %d ", num);
        } else if (credit_num(0) > 0) {
            num = credit_num(0);
            if (num > 9) {
                num = 9;
            }
            price = coin_price();
            coin = coin_num(0) % coin_price();
            ofs = -104;
            GTrPrint(credit_num_x[0] + ofs, 428, 9, "CREDIT(S) %d %d/%d ", num, coin, price);
        } else {
            price = coin_price();
            coin = coin_num(0) % coin_price();
            ofs = -104;
            GTrPrint(credit_num_x[0] + ofs, 428, 9, "CREDIT(S) %d/%d ", coin, price);
        }
        if (coin_price() == 1) {
            num = credit_num(1);
            if (num > 9) {
                num = 9;
            }
            GTrPrint(credit_num_x[1] + ofs, 428, 9, "CREDIT(S) %d ", num);
        } else if (credit_num(1) > 0) {
            num = credit_num(1);
            if (num > 9) {
                num = 9;
            }
            price = coin_price();
            coin = coin_num(1) % coin_price();
            GTrPrint(credit_num_x[1] + ofs, 428, 9, "CREDIT(S) %d %d/%d ", num, coin, price);
        } else {
            price = coin_price();
            coin = coin_num(1) % coin_price();
            GTrPrint(credit_num_x[1] + ofs, 428, 9, "CREDIT(S) %d/%d ", coin, price);
        }
    }
}

/* The message to start, under the screen: type 0 for the first player, 1 for the second, 2 for either. */
static void start_disp(unsigned int pl, int type)
{
    if (credit_num(pl) > 0) {
        switch (type) {
        case 0:
            GTrPrint(start_disp_x[type] - 112, 336, 9, "PRESS P1 START");
            break;
        case 1:
            GTrPrint(start_disp_x[type] - 112, 336, 9, "PRESS P2 START");
            break;
        case 2:
            GTrPrint(start_disp_x[type] - 152, 336, 9, "PRESS P1 or P2 START");
            break;
        }
    } else if (coin_price() == 1) {
        GTrPrint(start_disp_x[type] - 144, 336, 9, "INSERT COIN");
    } else {
        int need = coin_price() - coin_num(pl);

        if (need != 1) {
            if (coin_num(pl) == 0) {
                GTrPrint(start_disp_x[type] - 144, 336, 9, "INSERT %d COINS", need);
            } else {
                GTrPrint(start_disp_x[type] - 152, 336, 9, "INSERT %d MORE COINS", need);
            }
        } else {
            GTrPrint(start_disp_x[type] - 144, 336, 9, "INSERT 1 MORE COIN");
        }
    }
}

/* side pl's credits, and its coins toward the next, centred on credit_num_x[i]. Inlined in credit_num_disp. */
#pragma auto_inline on
static void credit_num_print(int pl, int i)
{
    int num;

    if (coin_price() == 1) {
        num = credit_num(pl);
        if (num > 9) {
            num = 9;
        }
        GTrPrint(credit_num_x[i] - 104, 428, 9, "CREDIT(S) %d ", num);
    } else if (credit_num(pl) > 0) {
        num = credit_num(pl);
        if (num > 9) {
            num = 9;
        }
        GTrPrint(credit_num_x[i] - 104, 428, 9, "CREDIT(S) %d %d/%d ", num, coin_num(pl) % coin_price(), coin_price());
    } else {
        GTrPrint(credit_num_x[i] - 104, 428, 9, "CREDIT(S) %d/%d ", coin_num(pl) % coin_price(), coin_price());
    }
}
#pragma auto_inline reset

void credit_disp(int pl)
{
    int need;

    if (coin_blink == 0) {
        return;
    }
    if (free_play_ck()) {
        GTrPrint(credit_disp_x[pl] - 72, 4, 9, "FREE PLAY");
    } else if (credit_num(pl) > 0) {
        GTrPrint(credit_disp_x[pl] - 88, 4, 9, "PRESS START");
    } else if (coin_price() == 1) {
        GTrPrint(credit_disp_x[pl] - 88, 4, 9, "INSERT COIN", 0);
    } else {
        need = coin_price() - coin_num(pl);
        if (need != 1) {
            if (coin_num(pl) == 0) {
                GTrPrint(credit_disp_x[pl] - 136, 4, 9, "INSERT %d COINS", need);
            } else {
                GTrPrint(credit_disp_x[pl] - 152, 4, 9, "INSERT %d MORE COINS", need);
            }
        } else {
            GTrPrint(credit_disp_x[pl] - 144, 4, 9, "INSERT 1 MORE COIN");
        }
    }
}

void patch_load(void)
{
    memset(&patch_file, 0, sizeof(patch_file));
    flFileRead("\\VERSION.DAT", version_dat, flFileSize("\\VERSION.DAT"));
    if (version_dat[0] != PATCH_VERSION) {
        patch_read();
    }
}

/* Inlined in patch_load. */
#pragma auto_inline on
static void patch_read(void)
{
    flFileRead("\\PATCH00.PCH", &patch_file, flFileSize("\\PATCH00.PCH"));
    patch_apply();
}
#pragma auto_inline reset

/* Applies \PATCH00.PCH: each patch's bytes, from the file or from the address it gives, go to its dst. */
static void patch_apply(void)
{
    unsigned char *p;
    unsigned char *dst;
    unsigned char *src;
    int len;
    int i;
    int j;
    int num;

    p = (unsigned char *)&patch_file;
    p += sizeof(patch_file.num);
    num = patch_file.num;
    for (i = 0; i < num; i++) {
        dst = ((PATCH_HEAD *)p)->dst;
        len = ((PATCH_HEAD *)p)->len;
        p += sizeof(PATCH_HEAD);
        if (len & PATCH_SRC_PTR) {
            src = *(unsigned char **)p;
            len &= ~PATCH_SRC_PTR;
            p += sizeof(unsigned char *);
            for (j = 0; j < len; j++) {
                *dst++ = *src++;
            }
        } else {
            for (j = 0; j < len; j++) {
                *dst++ = *p++;
            }
        }
        p = (unsigned char *)(((int)p + 3) / 4 * 4);
    }
    FlushCache(WRITEBACK_DCACHE);
}

void backup_load(void)
{
    char *data;
    BACKUP *bk;
    int i;

    sys_save_func_set(backup_write);
    bk = &backup;
    flPS2_Clear_Mem(bk, sizeof(backup) / 4);
    data = sys_data_adrs();
    data += backup_ofs();
    memcpy(bk, data, sizeof(backup));
    if (backup_decode(bk)) {
        flPS2_Clear_Mem(bk, sizeof(backup) / 4);
    }
    if (backup.version != BACKUP_VERSION) {
        backup.version = BACKUP_VERSION;
        for (i = 0; i < 3; i++) {
            memcpy(RankingWork[i], ranking_init_tbl[i], sizeof(RankingWork[i]));
        }
        ranking_save();
    }
    sys_save_req();
}

/* The backup scrambled into the system data, before it is saved. */
static void backup_write(void)
{
    char *data = sys_data_adrs() + backup_ofs();

    memcpy(data, &backup, sizeof(backup));
    backup_encode(data);
}

void ranking_init(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        memcpy(RankingWork[i], ranking_init_tbl[i], sizeof(RankingWork[i]));
    }
    for (i = 0; i < 3; i++) {
        memcpy(backup.ranking[i], RankingWork[i], sizeof(RankingWork[i]));
    }
    sys_save_req();
}

void ranking_load(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        memcpy(RankingWork[i], backup.ranking[i], sizeof(RankingWork[i]));
    }
}

/* Inlined in backup_load. */
#pragma auto_inline on
void ranking_save(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        memcpy(backup.ranking[i], RankingWork[i], sizeof(RankingWork[i]));
    }
    sys_save_req();
}
#pragma auto_inline reset

void arcade_config_set(void)
{
    Sys->demo_sound = game_set.demo_sound;
    Sys->continue_on = game_set.continue_off ^ 1;
    Sys->nando0 = game_set.nando;
    Sys->damage_level = game_set.damage_level;
    Sys->timer_level = game_set.timer_level;
    Sys->turbo_mode = game_set.turbo_mode;
    Sys->here_disable = game_set.here_disable;
    Sys->event_flag = game_set.event_off ^ 1;
    Sys->round_1p = game_set.round_1p;
    Sys->round_vs = game_set.round_vs;
    Sys->sound_type = sys_set.sound_type;
}

/* The backup's header, then its rankings scrambled and summed. */
static void backup_encode(void *data)
{
    unsigned short *p = data;
    int i;
    unsigned short key = BACKUP_KEY;
    unsigned short *sum;

    p[0] = BACKUP_VERSION;
    p[1] = BACKUP_KEY;
    *(p += 2) = 0;
    sum = p;
    p[1] = BACKUP_TAG;
    p += 2;
    for (i = 0; i < BACKUP_SUM_NUM; i++) {
        *sum += *p;
        *p++ ^= key;
        if (key == 0) {
            key = 1;
        }
        key = key * 176 % 0xFF53;
    }
}

/* The backup's rankings unscrambled: 1 is set in the result for a wrong version, 2 for a wrong sum. */
static int backup_decode(void *data)
{
    unsigned short *p = data;
    int err = 0;
    unsigned short key;
    int i;
    unsigned short sum;
    unsigned short total;

    if (p[0] != BACKUP_VERSION) {
        err |= 1;
    }
    key = p[1];
    total = 0;
    sum = *(p += 2);
    p += 2;
    for (i = 0; i < BACKUP_SUM_NUM; i++) {
        *p ^= key;
        total += *p++;
        if (key == 0) {
            key = 1;
        }
        key = key * 176 % 0xFF53;
    }
    if (sum != total) {
        err |= 2;
    }
    return err;
}
