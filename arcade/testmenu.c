/* The SYSTEM246 TEST MODE menu: the display, input and sound tests, the I/O board's status, the game and coin
   options, the bookkeeping and the data clear. It draws and plays sounds only through the routines testmenu_init
   is given. */
#include "arcade.h"
#include "boot.h"
#include "eekernel.h"
#include "libgraph.h"
#include "n246jvio.h"
#include "stdio.h"
#include "string.h"
#include "sysdata.h"
#include "testmenu.h"

/* a line of the menu's text: centred across the screen when x is TM_CENTRE */
typedef struct {
    char *str; /* 0x00 */
    int x;     /* 0x04 */
    int y;     /* 0x08 */
    int pri;   /* 0x0C */
    int pal;   /* 0x10 */
} TM_TEXT;

#define TM_CENTRE -1

/* some lines of text */
typedef struct {
    TM_TEXT *text; /* 0x0 */
    int num;       /* 0x4 */
} TM_TEXT_LIST;

/* the test menu's state */
typedef struct {
    int r_no[4];                 /* 0x00: the page, then the page's own steps */
    int r_sub[4];                /* 0x10: more of the page's steps */
    int active;                  /* 0x20: 1 while the menu is open */
    int item;                    /* 0x24: the main menu's cursor */
    int width;                   /* 0x28: the screen's size */
    int height;                  /* 0x2C */
    float scale_x;               /* 0x30: from the menu's 640x448 to the screen's */
    float scale_y;               /* 0x34 */
    int font_w;                  /* 0x38: a character's size on the screen */
    int font_h;                  /* 0x3C */
    void (*print)(TM_PRINT *);   /* 0x40 */
    void (*line)(TM_LINE *);     /* 0x44 */
    void (*box)(TM_BOX *);       /* 0x48 */
    void (*sound)(unsigned int); /* 0x4C */
    unsigned int sw[2];          /* 0x50: each side's switches */
    unsigned int sw_old[2];      /* 0x58: the frame before's */
    unsigned int sw_trg[2];      /* 0x60: those just pressed */
    unsigned int sw_rpt[2];      /* 0x68: those held long enough to repeat */
    int rpt_timer[2];            /* 0x70 */
    int coin_base[2];            /* 0x78: each side's coins when the input test opened */
} TM_WORK;

/* the main menu's items */
enum {
    TM_DISPLAY_TEST,
    TM_INPUT_TEST,
    TM_SOUND_TEST,
    TM_JVS_STATUS,
    TM_GAME_OPTIONS,
    TM_COIN_OPTIONS,
    TM_BOOKKEEPING,
    TM_DATA_CLEAR,
    TM_EXIT_SAVE,
    TM_ITEM_MAX
};

/* the menu's pages, page_tbl's order */
enum { TM_PAGE_MENU, TM_PAGE_ITEM, TM_PAGE_EXIT };

/* the data clear's choices */
#define TM_CLEAR_BOOKKEEPING 1
#define TM_CLEAR_RANKING 2
#define TM_CLEAR_OPTIONS 4
#define TM_CLEAR_ALL (TM_CLEAR_BOOKKEEPING | TM_CLEAR_RANKING | TM_CLEAR_OPTIONS)

#define TM_SW(n) sw_bit[n]

static int tm_menu(void);
static int tm_item(void);
static void tm_item_enter(void);
static int tm_exit(void);
static void tm_display_test(void);
static void tm_input_test(void);
static void tm_sound_test(void);
static void tm_jvs_status(void);
static void tm_game_options(void);
static void tm_coin_options(void);
static void tm_bookkeeping(void);
static void tm_data_clear(void);
static void tm_sw_read(void);
static void tm_text(TM_TEXT *text, int num);
static void tm_box(int x, int y, int pri, int w, int h, unsigned int c0, unsigned int c1, int across);

static TM_TEXT error_text[] = { { "BACKUP RAM ERROR", TM_CENTRE, 224, 0, 1 } };
static TM_TEXT_LIST error_list[] = { { error_text, 1 } };
static int (*page_tbl[])(void) = { tm_menu, tm_item, tm_exit };
static void (*item_tbl[])(void) = {
    tm_display_test, tm_input_test, tm_sound_test, tm_jvs_status, tm_game_options, tm_coin_options, tm_bookkeeping,
    tm_data_clear,
};
/* the colour bars: white, red, green and blue */
static int bar_col[12] = { 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255 };
/* the input test's buttons from the switches' x */
static int button_dx[6] = { -88, 0, 88, -88, 0, 88 };
static int dip_bit[4] = { SYS_SW_DIP1, SYS_SW_DIP2, SYS_SW_DIP3, SYS_SW_DIP4 };
static char *sound_type_str[2] = { "stereo", "monaural" };
static char *speaker_str[4] = { "Off", "Left", "     Right", "Left Right" };
static int speaker_req[4] = { 0, 1, 2, 3 };
static char *demo_sound_str[3] = { "ON", "HALF", "OFF" };
static char *continue_str[2] = { "ON", "OFF" };
static char *difficulty_str[8] = {
    "EASY[1*******]HARD", "EASY[*2******]HARD", "EASY[**3*****]HARD", "EASY[***4****]HARD",
    "EASY[****5***]HARD", "EASY[*****6**]HARD", "EASY[******7*]HARD", "EASY[*******8]HARD",
};
static char *damage_str[4] = { "LOW[1***]HIGH", "LOW[*2**]HIGH", "LOW[**3*]HIGH", "LOW[***4]HIGH" };
static char *timer_str[4] = { "SLOW[1***]HIGH", "SLOW[*2**]HIGH", "SLOW[**3*]HIGH", "SLOW[***4]HIGH" };
static char *speed_str[4] = { "SLOW[1***]HIGH", "SLOW[*2**]HIGH", "SLOW[**3*]HIGH", "SLOW[***4]HIGH" };
static char *round_1p_str[3] = { "ROUND[1**]", "ROUND[*3*]", "ROUND[**5]" };
static char *round_vs_str[3] = { "ROUND[1**]", "ROUND[*3*]", "ROUND[**5]" };
static char *event_str[2] = { "ON", "OFF" };
static char *join_str[2] = { "ON", "OFF" };
static char *free_play_str[2] = { "OFF", "ON" };
static char *counter_str[2] = { "1 counter", "2 counters" };
static char *coin_str[9] = {
    "1 COIN", "2 COINS", "3 COINS", "4 COINS", "5 COINS", "6 COINS", "7 COINS", "8 COINS", "9 COINS",
};
static char *credit_mode_str[2] = { "COMMON", "EACH ONE" };
static TM_TEXT menu_head_text[] = {
    { "SYSTEM246 TEST MODE", 16, 16, 0, 0 },
    { "SELECT   : P1-UP/DOWN", TM_CENTRE, 388, 0, 0 },
    { "ENTER    : P1-BUTTON1", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT menu_text[TM_ITEM_MAX] = {
    { "DISPLAY TEST", TM_CENTRE, 86, 0, 0 },  { "INPUT TEST", TM_CENTRE, 116, 0, 0 },
    { "SOUND TEST", TM_CENTRE, 146, 0, 0 },   { "JVS STATUS", TM_CENTRE, 176, 0, 0 },
    { "GAME OPTIONS", TM_CENTRE, 206, 0, 0 }, { "COIN OPTIONS", TM_CENTRE, 236, 0, 0 },
    { "BOOKKEEPING", TM_CENTRE, 266, 0, 0 },  { "DATA CLEAR", TM_CENTRE, 296, 0, 0 },
    { "EXIT & SAVE", TM_CENTRE, 326, 0, 0 },
};
static TM_TEXT display_head_text[] = { { "DISPLAY TEST", TM_CENTRE, 16, 0, 0 } };
static TM_TEXT display_edit_head_text[] = {
    { "DISPLAY TEST", 100, 60, 0, 0 },
    { "Previous setting : P1-Button4", TM_CENTRE, 344, 0, 0 },
};
static TM_TEXT display_help_text[] = {
    { "Next             : P1-Button1", TM_CENTRE, 388, 0, 0 },
    { "Exit             : P1-Start  ", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT display_edit_text[] = {
    { "Enter color edit : P1-Button3", TM_CENTRE, 366, 0, 0 },
    { "Exit color edit  : P1-Button3", TM_CENTRE, 366, 0, 0 },
};
static TM_TEXT monitor_text[5] = {
    { 0, 372, 20, 0, 0 }, { 0, 372, 42, 0, 0 }, { 0, 372, 64, 0, 0 }, { 0, 372, 86, 0, 0 }, { 0, 372, 108, 0, 0 },
};
static TM_TEXT pattern_text[] = { { "Color bar", TM_CENTRE, 60, 0, 0 }, { "Convergence", TM_CENTRE, 60, 0, 0 } };
static TM_TEXT pattern_edit_text[] = { { "Color bar", 100, 104, 0, 0 }, { "Convergence", 100, 104, 0, 0 } };
static TM_TEXT input_head_text[] = {
    { "INPUT TEST", TM_CENTRE, 16, 0, 0 },
    { "Exit     : P1-Button 1 & 2", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT switch_text[12] = {
    { "Start", 0, 88, 0, 0 },    { "Service", 0, 110, 0, 0 }, { "Up", 0, 132, 0, 0 },
    { "Down", 0, 154, 0, 0 },    { "Left", 0, 176, 0, 0 },    { "Right", 0, 198, 0, 0 },
    { "Button1", 0, 242, 0, 0 }, { "Button2", 0, 242, 0, 0 }, { "Button3", 0, 242, 0, 0 },
    { "Button4", 0, 264, 0, 0 }, { "Button5", 0, 264, 0, 0 }, { "Button6", 0, 264, 0, 0 },
};
static TM_TEXT side_text[1] = { { 0, 0, 66, 0, 0 } };
static TM_TEXT coin_text[2] = { { 0, 100, 366, 0, 0 }, { 0, 380, 366, 0, 0 } };
static TM_TEXT dip_head_text[1] = { { "DIPsw", 100, 322, 0, 0 } };
static TM_TEXT dip_text[4] = { { 0, 210, 322, 0, 0 }, { 0, 309, 322, 0, 0 }, { 0, 408, 322, 0, 0 }, { 0, 507, 322, 0, 0 } };
static TM_TEXT sound_head_text[] = {
    { "SOUND TEST", TM_CENTRE, 16, 0, 0 },
    { "Defaults in      ", TM_CENTRE, 38, 0, 0 },
    { "            Green", TM_CENTRE, 38, 0, 3 },
    { "Sound check       : P1-Button1   ", TM_CENTRE, 366, 0, 0 },
    { "Select sound mode : P1-Left/Right", TM_CENTRE, 388, 0, 0 },
    { "Exit              : P1-Start     ", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT sound_label_text[2] = { { "POSITION:", 150, 166, 0, 0 }, { "SOUND:", 150, 226, 0, 0 } };
static TM_TEXT sound_text[2] = { { 0, 282, 166, 0, 0 }, { 0, 282, 226, 0, 0 } };
static TM_TEXT jvs_head_text[] = {
    { "JVS STATUS", TM_CENTRE, 16, 0, 0 },
    { "JAMMA VIDEO STANDARD", TM_CENTRE, 60, 0, 0 },
    { "[STEP 2]", TM_CENTRE, 82, 0, 0 },
    { "Exit : P1-Start", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT jvs_text[8] = {
    { 0, 16, 104, 0, 0 }, { 0, 34, 130, 0, 0 }, { 0, 16, 182, 0, 0 }, { 0, 34, 208, 0, 0 },
    { 0, 34, 234, 0, 0 }, { 0, 16, 286, 0, 0 }, { 0, 34, 312, 0, 0 }, { 0, 34, 338, 0, 0 },
};
static TM_TEXT game_head_text[] = {
    { "GAME OPTIONS", TM_CENTRE, 16, 0, 0 },
    { "Defaults in      ", TM_CENTRE, 38, 0, 0 },
    { "            Green", TM_CENTRE, 38, 0, 3 },
    { "Modify : P1-Left/Right", TM_CENTRE, 388, 0, 0 },
    { "Exit   : P1-Start     ", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT game_label_text[10] = {
    { "DEMO SOUND:", 111, 66, 0, 0 },   { "CONTINUE:", 111, 92, 0, 0 },     { "DIFFICULTY:", 111, 118, 0, 0 },
    { "DAMAGE LEVEL:", 111, 144, 0, 0 }, { "TIMER SPEED:", 111, 170, 0, 0 }, { "GAME SPEED:", 111, 196, 0, 0 },
    { "ROUNDS(1P):", 111, 222, 0, 0 },  { "ROUNDS(VS):", 111, 248, 0, 0 },  { "EVENT:", 111, 274, 0, 0 },
    { "JOIN-IN:", 111, 300, 0, 0 },
};
static TM_TEXT game_text[10] = {
    { 0, 276, 66, 0, 0 },  { 0, 276, 92, 0, 0 },  { 0, 276, 118, 0, 0 }, { 0, 276, 144, 0, 0 },
    { 0, 276, 170, 0, 0 }, { 0, 276, 196, 0, 0 }, { 0, 276, 222, 0, 0 }, { 0, 276, 248, 0, 0 },
    { 0, 276, 274, 0, 0 }, { 0, 276, 300, 0, 0 },
};
static TM_TEXT coin_head_text[] = {
    { "COIN OPTIONS", TM_CENTRE, 16, 0, 0 },
    { "Defaults in      ", TM_CENTRE, 38, 0, 0 },
    { "            Green", TM_CENTRE, 38, 0, 3 },
    { "Modify : P1-Left/Right", TM_CENTRE, 388, 0, 0 },
    { "Exit   : P1-Start     ", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT coin_label_text[7] = {
    { "Start Cost:", 111, 66, 0, 0 },
    { "Continue Cost:", 111, 92, 0, 0 },
    { "Coin chute1 mechanical value:", 111, 144, 0, 0 },
    { "Coin chute2 mechanical value:", 111, 196, 0, 0 },
    { "Credit mode:", 111, 274, 0, 0 },
    { "Coin counter:", 111, 300, 0, 0 },
    { "Free play:", 111, 326, 0, 0 },
};
static TM_TEXT coin_opt_text[7] = {
    { 0, 276, 66, 0, 0 },  { 0, 276, 92, 0, 0 },  { 0, 276, 170, 0, 0 }, { 0, 276, 222, 0, 0 },
    { 0, 276, 274, 0, 0 }, { 0, 276, 300, 0, 0 }, { 0, 276, 326, 0, 0 },
};
static TM_TEXT book_head_text[] = {
    { "BOOKKEEPING", TM_CENTRE, 16, 0, 0 },
    { "Exit   : P1-Start", TM_CENTRE, 410, 0, 0 },
};
static TM_TEXT book_label_text[] = { { "ACCUMLATED DATA", 66, 66, 0, 0 }, { "RESETABLE DATA", 66, 186, 0, 0 } };
static TM_TEXT book_text[6] = {
    { 0, 114, 90, 0, 0 },  { 0, 114, 114, 0, 0 }, { 0, 114, 138, 0, 0 },
    { 0, 114, 210, 0, 0 }, { 0, 114, 234, 0, 0 }, { 0, 114, 258, 0, 0 },
};
static TM_TEXT clear_head_text[] = {
    { "DATA CLEAR", TM_CENTRE, 16, 0, 0 },
    { "Clear : P1-Button1", 38, 388, 2, 0 },
    { "Exit  : P1-Start  ", 38, 410, 2, 0 },
};
static TM_TEXT clear_text[5] = {
    { "Exit", 38, 66, 2, 0 },
    { "Bookkeeping data clear", 38, 96, 2, 0 },
    { "Ranking data clear", 38, 126, 2, 0 },
    { "Set defaults all options", 38, 156, 2, 0 },
    { "All clear", 38, 186, 2, 0 },
};
static TM_TEXT sure_text[3] = { { "Sure?", 335, 253, 0, 0 }, { "YES", 335, 297, 0, 0 }, { "NO", 379, 297, 0, 0 } };
static TM_TEXT cleared_book_text[] = { { "Bookkeeping data was cleared.", 38, 366, 2, 1 } };
static TM_TEXT cleared_rank_text[] = { { "Ranking data was cleared.", 38, 366, 2, 1 } };
static TM_TEXT cleared_opt_text[] = { { "All options are initialized.", 38, 366, 2, 1 } };
static TM_TEXT cleared_all_text[] = { { "All data are initialized.", 38, 366, 2, 1 } };

static TM_WORK tm;
static SYS_SET sys_set_old; /* the system settings as the menu opened, for the display test's previous setting */
static int clear_done;      /* what the data clear has cleared */

/* r_no[0] set to page and the page's steps cleared */
static inline void tm_page_set(int page)
{
    int i;

    for (i = 0; i < 4; i++) {
        tm.r_no[i] = 0;
        tm.r_sub[i] = 0;
    }
    tm.r_no[0] = page;
}

/* v moved by side 1's switches dec and inc, kept from lo to hi by wrapping */
static inline int tm_sel(int v, int lo, int hi, int sw_no)
{
    unsigned int sw = tm.sw_trg[0] | tm.sw_rpt[0];
    int d = 0;
    int inc = TM_SW(sw_no + 1);

    if (sw & TM_SW(sw_no)) {
        d = -1;
    }
    if (sw & inc) {
        d = 1;
    }
    v += d;
    while (v < lo) {
        v += hi - lo + 1;
    }
    while (v > hi) {
        v -= hi - lo + 1;
    }
    return v;
}

/* *p moved by side 1's switches dec and inc, kept from lo to hi by wrapping */
static inline void tm_sel_set(int *p, int lo, int hi, int sw_no)
{
    unsigned int sw = tm.sw_trg[0] | tm.sw_rpt[0];
    int d = 0;
    int inc = TM_SW(sw_no + 1);
    int v = *p;

    if (sw & TM_SW(sw_no)) {
        d = -1;
    }
    if (sw & inc) {
        d = 1;
    }
    v += d;
    while (v < lo) {
        v += hi - lo + 1;
    }
    while (v > hi) {
        v -= hi - lo + 1;
    }
    *p = v;
}

/* v moved by side 1's switches dec and inc, kept from lo to hi */
static inline int tm_adj(int v, int lo, int hi, int sw_no)
{
    unsigned int sw = tm.sw_trg[0] | tm.sw_rpt[0];
    int d = 0;
    int inc = TM_SW(sw_no + 1);

    if (sw & TM_SW(sw_no)) {
        d = -1;
    }
    if (sw & inc) {
        d = 1;
    }
    v += d;
    if (v < lo) {
        v = lo;
    }
    if (v > hi) {
        v = hi;
    }
    return v;
}

/* a line from (x0, y0) to (x1, y1) */
static inline void tm_line(int x0, int y0, int x1, int y1, int pri, int col)
{
    TM_LINE ln;

    ln.p[0].x = x0 * tm.scale_x;
    ln.p[0].y = y0 * tm.scale_y;
    ln.p[1].x = x1 * tm.scale_x;
    ln.p[1].y = y1 * tm.scale_y;
    ln.pri = pri;
    ln.c[0].r = (col >> 16) & 0xFF;
    ln.c[0].g = (col >> 8) & 0xFF;
    ln.c[0].b = col & 0xFF;
    ln.c[0].a = (col >> 24) & 0xFF;
    ln.c[1].r = (col >> 16) & 0xFF;
    ln.c[1].g = (col >> 8) & 0xFF;
    ln.c[1].b = col & 0xFF;
    ln.c[1].a = (col >> 24) & 0xFF;
    tm.line(&ln);
}

#define TM_UD(v, lo, hi) tm_sel(v, lo, hi, SW_UP)
#define TM_LR(v, lo, hi) tm_sel(v, lo, hi, SW_LEFT)
#define TM_ADJ(v, lo, hi) tm_adj(v, lo, hi, SW_LEFT)

void jvio_recv(void)
{
    jvs_mem_read(n246JvioWork());
}

void jvio_send(void)
{
    jvs_mem_write(n246JvioWork());
}

void jvio_vsync(int mode)
{
    sceGsSyncV(mode);
}

void jvio_cache_sync(void *start, void *end)
{
    SyncDCache(start, end);
}

void testmenu_error(int no)
{
    tm_text(error_list[no].text, error_list[no].num);
}

void testmenu_init(int width, int height, void (*print)(TM_PRINT *), void (*line)(TM_LINE *), void (*box)(TM_BOX *),
                   void (*sound)(unsigned int))
{
    coin_clear();
    memset(&tm, 0, sizeof(tm));
    tm.print = print;
    tm.line = line;
    tm.box = box;
    tm.width = width;
    tm.sound = sound;
    tm.height = height;
    tm.item = 0;
    tm.scale_x = 640.0f / width;
    tm.scale_y = 448.0f / height;
    tm.font_w = 18.0f * tm.scale_x;
    tm.font_h = 22.0f * tm.scale_y;
    memcpy(&sys_set_old, &sys_set, sizeof(sys_set_old));
}

int testmenu_active(void)
{
    return tm.active;
}

int testmenu_main(void)
{
    tm.active = 1;
    tm_sw_read();
    return page_tbl[tm.r_no[0]]();
}

static int tm_menu(void)
{
    int i;
    TM_TEXT *text;

loop:
    tm.item = TM_UD(tm.item, 0, TM_ITEM_MAX - 1);
    if (tm.item == TM_JVS_STATUS && sys_set.monitor[0] == 0) {
        goto loop;
    }
    if (tm.sw_trg[0] & TM_SW(SW_B1)) {
        if (tm.item == TM_EXIT_SAVE) {
            tm_page_set(TM_PAGE_EXIT);
        } else {
            tm_item_enter();
        }
    } else if (tm.sw_trg[0] & TM_SW(SW_START)) {
        if (tm.item == TM_EXIT_SAVE) {
            tm_page_set(TM_PAGE_EXIT);
        } else {
            tm.item = TM_EXIT_SAVE;
        }
    }
    tm_text(menu_head_text, 3);
    for (i = 0, text = menu_text; i < TM_ITEM_MAX; i++, text++) {
        text->pal = 0;
        if (tm.item == i) {
            text->pal = 1;
        }
        if (i == TM_JVS_STATUS && sys_set.monitor[0] == 0) {
            text->pal = 4;
        }
    }
    tm_text(menu_text, TM_ITEM_MAX);
    return 1;
}

static int tm_item(void)
{
    item_tbl[tm.item]();
    return 1;
}

static void tm_item_enter(void)
{
    tm_page_set(TM_PAGE_ITEM);
    switch (tm.item) {
    case TM_DISPLAY_TEST:
    case TM_SOUND_TEST:
    case TM_JVS_STATUS:
    case TM_GAME_OPTIONS:
    case TM_COIN_OPTIONS:
    case TM_BOOKKEEPING:
        break;
    case TM_DATA_CLEAR:
        clear_done = 0;
        break;
    case TM_INPUT_TEST:
        tm.coin_base[0] = coin_work[0].count;
        tm.coin_base[1] = coin_work[1].count;
        break;
    }
}

static int tm_exit(void)
{
    coin_mech_set();
    sys_set_copy(1);
    bookkeep_copy(1);
    bookkeep_total_copy(1);
    game_set_copy(1);
    sys_data_write(0);
    tm.active = 0;
    return 0;
}

static void tm_display_test(void)
{
    int pos[5];
    char str[4][32]; /* a row short: the fifth line runs on into pos */
    int i;
    int j;
    int k;
    int x;
    int y;
    int n;
    char c;
    TM_TEXT *text;
    int col;
    unsigned char old;

    if (tm.sw_trg[0] & TM_SW(SW_B3)) {
        tm.r_no[1] ^= 1;
    }
    if (tm.sw_trg[0] & TM_SW(SW_B1)) {
        tm.r_no[2] ^= 1;
    }
    if (tm.r_no[2] == 0) {
        /* pos holds a bar's colour, darkened step by step */
        for (i = 0, y = 141, n = 0; i < 4; i++, y += 70, n += 3) {
            x = 64;
            for (c = 0; c < 3; c++) {
                pos[c] = bar_col[n + c];
            }
            for (j = 0; j < 16; j++, x += 30) {
                tm_box(x, y, 2, 30, 50, 0xFF000000 | pos[0] << 16 | pos[1] << 8 | pos[2],
                       0xFF000000 | pos[0] << 16 | pos[1] << 8 | pos[2], 1);
                for (k = 0; k < 3; k++) {
                    if (pos[k] != 0) {
                        pos[k] -= 16;
                        if (pos[k] < 0) {
                            pos[k] = 0;
                        }
                    }
                }
            }
        }
    } else {
        for (i = 0; i < 2; i++) {
            if (i & 1) {
                pos[0] = 0;
                pos[1] = 0;
                pos[2] = 640;
                pos[3] = 0;
                pos[4] = 448;
            } else {
                pos[0] = 0;
                pos[1] = 0;
                pos[2] = 0;
                pos[3] = 448;
                pos[4] = 640;
            }
            col = 0xFFFF0000;
            do {
                tm_line(pos[0], pos[1], pos[2], pos[3], 2, col);
                pos[i] += 32;
                if (pos[i] + 32 > pos[4]) {
                    pos[i] -= 1;
                    col = 0xFFFF0000;
                } else {
                    col = 0xFFFFFFFF;
                }
                pos[i + 2] = pos[i];
            } while (pos[i] <= pos[4]);
        }
    }
    if (tm.r_no[1] != 0) {
        tm.r_sub[1] = TM_UD(tm.r_sub[1], 0, 4);
        switch (tm.r_sub[1]) {
        case 0:
            old = sys_set.monitor[1];
            sys_set.monitor[1] = TM_ADJ(sys_set.monitor[1], 0, 255);
            if (old != sys_set.monitor[1]) {
                tm.r_no[3] = 1;
            }
            break;
        case 1:
            old = sys_set.monitor[2];
            sys_set.monitor[2] = TM_ADJ(sys_set.monitor[2], 0, 255);
            if (old != sys_set.monitor[2]) {
                tm.r_no[3] = 1;
            }
            break;
        case 2:
            old = sys_set.monitor[5];
            sys_set.monitor[5] = TM_ADJ(sys_set.monitor[5], 0, 255);
            if (old != sys_set.monitor[5]) {
                tm.r_no[3] = 1;
            }
            break;
        case 3:
            old = sys_set.monitor[6];
            sys_set.monitor[6] = TM_ADJ(sys_set.monitor[6], 0, 255);
            if (old != sys_set.monitor[6]) {
                tm.r_no[3] = 1;
            }
            break;
        case 4:
            old = sys_set.monitor[7];
            sys_set.monitor[7] = TM_ADJ(sys_set.monitor[7], 0, 255);
            if (old != sys_set.monitor[7]) {
                tm.r_no[3] = 1;
            }
            break;
        }
        tm_box(356, 16, 1, 236, 116, 0x600000FF, 0x600000FF, 0);
        if (tm.sw_trg[0] & TM_SW(SW_B4)) {
            tm.r_no[3] = 1;
            sys_set.monitor[1] = sys_set_old.monitor[1];
            sys_set.monitor[2] = sys_set_old.monitor[2];
            sys_set.monitor[3] = sys_set_old.monitor[3];
            sys_set.monitor[4] = sys_set_old.monitor[4];
            sys_set.monitor[5] = sys_set_old.monitor[5];
            sys_set.monitor[6] = sys_set_old.monitor[6];
            sys_set.monitor[7] = sys_set_old.monitor[7];
        }
        sprintf(str[0], "CONTRAST          :%3d", sys_set.monitor[1]);
        sprintf(str[1], "BRIGHTNESS        :%3d", sys_set.monitor[2]);
        sprintf(str[2], "SUB CONTRAST RED  :%3d", sys_set.monitor[5]);
        sprintf(str[3], "SUB CONTRAST GREEN:%3d", sys_set.monitor[6]);
        sprintf(str[4], "SUB CONTRAST BLUE :%3d", sys_set.monitor[7]);
        for (text = monitor_text, i = 0; i < 5; text++, i++) {
            if (i == tm.r_sub[1]) {
                text->pal = 1;
            } else {
                text->pal = 0;
            }
            monitor_text[i].str = str[i];
        }
        tm_text(monitor_text, 5);
    }
    if (tm.r_no[1] != 0) {
        tm_text(display_edit_head_text, 2);
        tm_text(&pattern_edit_text[tm.r_no[2]], 1);
    } else {
        tm_text(display_head_text, 1);
        tm_text(&pattern_text[tm.r_no[2]], 1);
    }
    tm_text(display_help_text, 2);
    tm_text(&display_edit_text[tm.r_no[1]], 1);
    if (tm.r_no[3] != 0 && n246JvioReady(0) != 0) {
        monitor_set(sys_set.monitor[0], sys_set.monitor[1], sys_set.monitor[2], sys_set.monitor[2],
                      sys_set.monitor[2], sys_set.monitor[5], sys_set.monitor[6], sys_set.monitor[7]);
        tm.r_no[3] = 0;
    }
    if (tm.sw_trg[0] & TM_SW(SW_START)) {
        tm_page_set(TM_PAGE_MENU);
    }
}

static void tm_input_test(void)
{
    char side[128];
    char dip[4][32];
    char coin[2][32];
    int pl;
    int x;
    int i;
    TM_TEXT *text;

    for (pl = 0; pl < 2; pl++) {
        x = (pl & 1) ? 440 : 160;
        sprintf(side, "%1dP", pl + 1);
        side_text[0].x = x;
        side_text[0].str = side;
        tm_text(side_text, 1);
        sprintf(side, "-------");
        for (text = switch_text, i = 0; i < 12; text++, i++) {
            if (tm.sw[pl] & TM_SW(i)) {
                text->pal = 1;
            } else {
                text->pal = 0;
            }
            if (i >= 12) { /* never: the switches' names stay */
                text->str = side;
            }
            if (i < 6) {
                text->x = x;
            } else {
                text->x = x + button_dx[i - 6];
            }
        }
        tm_text(switch_text, 12);
        sprintf(coin[pl], "COIN%1d = %03d", pl + 1, (coin_work[pl].count - tm.coin_base[pl]) % 1000);
        coin_text[pl].str = coin[pl];
    }
    tm_text(coin_text, 2);
    for (i = 0; i < 4; i++) {
        if (sys_sw & dip_bit[i]) {
            sprintf(dip[i], "%1d:ON", i + 1);
            dip_text[i].pal = 1;
        } else {
            sprintf(dip[i], "%1d:OFF", i + 1);
            dip_text[i].pal = 0;
        }
        dip_text[i].str = dip[i];
    }
    tm_text(dip_head_text, 1);
    tm_text(dip_text, 4);
    if ((tm.sw[0] & TM_SW(SW_B1)) && (tm.sw[0] & TM_SW(SW_B2))) {
        tm_page_set(TM_PAGE_MENU);
    }
    tm_text(input_head_text, 2);
}

static void tm_sound_test(void)
{
    tm.r_no[1] = TM_UD(tm.r_no[1], 0, 1);
    if (tm.r_no[1] == 0) {
        tm.r_no[2] = TM_LR(tm.r_no[2], 0, 3);
    } else {
        sys_set.sound_type = TM_LR(sys_set.sound_type, 0, 1);
    }
    if (tm.r_no[1] == 0 && (tm.sw_trg[0] & TM_SW(SW_B1))) {
        if (sys_set.sound_type != 0) {
            tm.sound(speaker_req[tm.r_no[2]] | TM_SOUND_MONO);
        } else {
            tm.sound(speaker_req[tm.r_no[2]]);
        }
    }
    if (tm.sw_trg[0] & TM_SW(SW_START)) {
        tm.sound(0);
        tm_page_set(TM_PAGE_MENU);
    }
    sound_text[0].str = speaker_str[tm.r_no[2]];
    sound_text[1].str = sound_type_str[sys_set.sound_type];
    if (sys_set.sound_type == 0) {
        sound_text[1].pal = 3;
    } else {
        sound_text[1].pal = 2;
    }
    if (tm.r_no[1] == 0) {
        sound_label_text[0].pal = 1;
        sound_label_text[1].pal = 0;
    } else {
        sound_label_text[0].pal = 0;
        sound_label_text[1].pal = 1;
    }
    tm_text(sound_text, 2);
    tm_text(sound_label_text, 2);
    tm_text(sound_head_text, 6);
}

static void tm_jvs_status(void)
{
    if (tm.sw_trg[0] & TM_SW(SW_START)) {
        tm_page_set(TM_PAGE_MENU);
    }
    testmenu_jvs_disp();
    tm_text(jvs_head_text, 4);
}

/* the I/O boards' identities, versions and specifications */
void testmenu_jvs_disp(void)
{
    char io2_spec[256];
    char io2_ver[256];
    char io2[256];
    char io1_spec[256];
    char io1_ver[256];
    char io1[256];
    char lib_ver[256];
    char lib[256];
    char work[256];

    sprintf(lib, "%s", n246JvioNodeInfo(0, 0, work));
    sprintf(lib_ver, "%s", n246JvioNodeInfo(0, 1, work));
    sprintf(io1, "%s", n246JvioNodeInfo(1, 0, work));
    sprintf(io1_ver, "%s", n246JvioNodeInfo(1, 1, work));
    sprintf(io1_spec, "%s", n246JvioNodeInfo(1, 2, work));
    sprintf(io2, "%s", n246JvioNodeInfo(2, 0, work));
    sprintf(io2_ver, "%s", n246JvioNodeInfo(2, 1, work));
    sprintf(io2_spec, "%s", n246JvioNodeInfo(2, 2, work));
    jvs_text[0].str = lib;
    jvs_text[1].str = lib_ver;
    jvs_text[2].str = io1;
    jvs_text[3].str = io1_ver;
    jvs_text[4].str = io1_spec;
    jvs_text[5].str = io2;
    jvs_text[6].str = io2_ver;
    jvs_text[7].str = io2_spec;
    tm_text(jvs_text, 8);
}

static void tm_game_options(void)
{
    int val[16];
    int def[16];
    char str[16][32];
    int i;

    tm.r_no[1] = TM_UD(tm.r_no[1], 0, 9);
    switch (tm.r_no[1]) {
    case 0:
        game_set.demo_sound = TM_LR(game_set.demo_sound, 0, 2);
        break;
    case 1:
        game_set.continue_off = TM_LR(game_set.continue_off, 0, 1);
        break;
    case 2:
        game_set.nando = TM_LR(game_set.nando, 0, 7);
        break;
    case 3:
        game_set.damage_level = TM_LR(game_set.damage_level, 0, 3);
        break;
    case 4:
        game_set.timer_level = TM_LR(game_set.timer_level, 0, 3);
        break;
    case 5:
        game_set.turbo_mode = TM_LR(game_set.turbo_mode, 0, 3);
        break;
    case 6:
        game_set.round_1p = TM_LR(game_set.round_1p, 0, 2);
        break;
    case 7:
        game_set.round_vs = TM_LR(game_set.round_vs, 0, 2);
        break;
    case 8:
        game_set.event_off = TM_LR(game_set.event_off, 0, 1);
        break;
    case 9:
        game_set.here_disable = TM_LR(game_set.here_disable, 0, 1);
        break;
    }
    if (tm.sw_trg[0] & TM_SW(SW_START)) {
        tm_page_set(TM_PAGE_MENU);
    }
    val[0] = game_set.demo_sound;
    val[1] = game_set.continue_off;
    val[2] = game_set.nando;
    val[3] = game_set.damage_level;
    val[4] = game_set.timer_level;
    val[5] = game_set.turbo_mode;
    val[6] = game_set.round_1p;
    val[7] = game_set.round_vs;
    val[8] = game_set.event_off;
    val[9] = game_set.here_disable;
    def[0] = game_set_def.demo_sound;
    def[1] = game_set_def.continue_off;
    def[2] = game_set_def.nando;
    def[3] = game_set_def.damage_level;
    def[4] = game_set_def.timer_level;
    def[5] = game_set_def.turbo_mode;
    def[6] = game_set_def.round_1p;
    def[7] = game_set_def.round_vs;
    def[8] = game_set_def.event_off;
    def[9] = game_set_def.here_disable;
    sprintf(str[0], "%s", demo_sound_str[game_set.demo_sound]);
    sprintf(str[1], "%s", continue_str[game_set.continue_off]);
    sprintf(str[2], "%s", difficulty_str[game_set.nando]);
    sprintf(str[3], "%s", damage_str[game_set.damage_level]);
    sprintf(str[4], "%s", timer_str[game_set.timer_level]);
    sprintf(str[5], "%s", speed_str[game_set.turbo_mode]);
    sprintf(str[6], "%s", round_1p_str[game_set.round_1p]);
    sprintf(str[7], "%s", round_vs_str[game_set.round_vs]);
    sprintf(str[8], "%s", event_str[game_set.event_off]);
    sprintf(str[9], "%s", join_str[game_set.here_disable]);
    for (i = 0; i < 10; i++) {
        game_text[i].str = str[i];
        if (def[i] == val[i]) {
            game_text[i].pal = 3;
        } else {
            game_text[i].pal = 2;
        }
        if (i == tm.r_no[1]) {
            game_label_text[i].pal = 1;
        } else {
            game_label_text[i].pal = 0;
        }
    }
    tm_text(game_text, 10);
    tm_text(game_label_text, 10);
    tm_text(game_head_text, 5);
}

static void tm_coin_options(void)
{
    int val[7];
    int def[7];
    char str[7][32];
    int i;

    if (sys_set.free_play == 1) {
        tm.r_no[1] = 6;
    } else {
        tm.r_no[1] = TM_UD(tm.r_no[1], 0, 6);
    }
    switch (tm.r_no[1]) {
    case 0:
        sys_set.coin_price = TM_LR(sys_set.coin_price, 1, 9);
        if (sys_set.coin_price < sys_set.cont_price) {
            sys_set.cont_price = sys_set.coin_price;
        }
        break;
    case 1:
        sys_set.cont_price = TM_LR(sys_set.cont_price, 1, sys_set.coin_price);
        break;
    case 2:
        sys_set.coin_mech[0] = TM_LR(sys_set.coin_mech[0], 1, 9);
        break;
    case 3:
        sys_set.coin_mech[1] = TM_LR(sys_set.coin_mech[1], 1, 9);
        break;
    case 4:
        if (n246JvioJammaMode() != 0 || io_board_num < 2) {
            sys_set.coin_chute_each = TM_LR(sys_set.coin_chute_each, 0, 1);
        }
        break;
    case 5:
        sys_set.coin_counter = TM_LR(sys_set.coin_counter, 0, 1);
        break;
    case 6:
        tm_sel_set(&sys_set.free_play, 0, 1, SW_LEFT);
        break;
    }
    if (tm.sw_trg[0] & TM_SW(SW_START)) {
        tm_page_set(TM_PAGE_MENU);
    }
    val[0] = sys_set.coin_price;
    val[1] = sys_set.cont_price;
    val[2] = sys_set.coin_mech[0];
    val[3] = sys_set.coin_mech[1];
    val[4] = sys_set.coin_chute_each;
    val[5] = sys_set.coin_counter;
    val[6] = sys_set.free_play;
    def[0] = sys_set_def.coin_price;
    def[1] = sys_set_def.cont_price;
    def[2] = sys_set_def.coin_mech[0];
    def[3] = sys_set_def.coin_mech[1];
    def[4] = sys_set_def.coin_chute_each;
    def[5] = sys_set_def.coin_counter;
    def[6] = sys_set_def.free_play;
    sprintf(str[0], "%s TO START", coin_str[val[0] - 1]);
    sprintf(str[1], "%s TO CONTINUE", coin_str[val[1] - 1]);
    sprintf(str[2], "1 coin count as %s", coin_str[val[2] - 1]);
    sprintf(str[3], "1 coin count as %s", coin_str[val[3] - 1]);
    if (n246JvioJammaMode() == 0 && io_board_num >= 2) {
        sprintf(str[4], "%s", credit_mode_str[1]);
    } else {
        sprintf(str[4], "%s", credit_mode_str[val[4]]);
    }
    sprintf(str[5], "%s", counter_str[val[5]]);
    sprintf(str[6], "%s", free_play_str[val[6]]);
    for (i = 0; i < 7; i++) {
        coin_opt_text[i].str = str[i];
        if (def[i] == val[i]) {
            coin_opt_text[i].pal = 3;
        } else {
            coin_opt_text[i].pal = 2;
        }
        if (tm.r_no[1] == i) {
            coin_label_text[i].pal = 1;
        } else {
            coin_label_text[i].pal = 0;
        }
    }
    tm_text(coin_opt_text, 7);
    if (sys_set.free_play != 0) {
        unsigned int j;

        for (j = 0; j < 6; j++) {
            coin_label_text[j].pal = 4;
        }
    }
    tm_text(coin_label_text, 7);
    tm_text(coin_head_text, 5);
}

static void tm_bookkeeping(void)
{
    char free_play[128];
    char service[128];
    char coin[128];
    char total_free_play[128];
    char total_service[128];
    char total_coin[128];

    if (tm.sw_trg[0] & TM_SW(SW_START)) {
        tm_page_set(TM_PAGE_MENU);
    }
    sprintf(total_coin, "COIN COUNTER      %d", bookkeep_total.coin);
    sprintf(total_service, "SERVICE COUNTER   %d", bookkeep_total.credit);
    sprintf(total_free_play, "FREEPLAY COUNTER  %d", bookkeep_total.free);
    sprintf(coin, "COIN COUNTER      %d", bookkeep.coin);
    sprintf(service, "SERVICE COUNTER   %d", bookkeep.credit);
    sprintf(free_play, "FREEPLAY COUNTER  %d", bookkeep.free);
    book_text[0].str = total_coin;
    book_text[1].str = total_service;
    book_text[2].str = total_free_play;
    book_text[3].str = coin;
    book_text[4].str = service;
    book_text[5].str = free_play;
    tm_text(book_label_text, 2);
    tm_text(book_text, 6);
    tm_text(book_head_text, 2);
}

static void tm_data_clear(void)
{
    int clear = 0;
    int i;

    if (tm.r_no[1] == 0) {
        tm.r_no[2] = TM_UD(tm.r_no[2], 0, 4);
        if (tm.sw_trg[0] & TM_SW(SW_B1)) {
            switch (tm.r_no[2]) {
            case 0:
                tm_page_set(TM_PAGE_MENU);
                break;
            case 1:
            case 2:
            case 3:
            case 4:
                tm.r_no[1]++;
                tm.r_no[3] = 1;
                break;
            }
        }
    } else {
        tm.r_no[3] = TM_LR(tm.r_no[3], 0, 1);
        if (tm.sw_trg[0] & TM_SW(SW_B1)) {
            tm.r_no[1] = 0;
            if (tm.r_no[3] == 0) {
                switch (tm.r_no[2]) {
                case 0:
                    break;
                case 1:
                    clear |= TM_CLEAR_BOOKKEEPING;
                    clear_done = clear;
                    break;
                case 2:
                    clear |= TM_CLEAR_RANKING;
                    clear_done = clear;
                    break;
                case 3:
                    clear |= TM_CLEAR_OPTIONS;
                    clear_done = clear;
                    break;
                case 4:
                    clear |= TM_CLEAR_ALL;
                    clear_done = clear;
                    break;
                }
            }
        }
    }
    if (clear & TM_CLEAR_BOOKKEEPING) {
        bookkeep_clear();
    }
    if (clear & TM_CLEAR_RANKING) {
        ranking_init();
    }
    if (clear & TM_CLEAR_OPTIONS) {
        sys_set_default();
        sys_set_apply();
    }
    for (i = 0; i < 5; i++) {
        if (tm.r_no[2] == i) {
            clear_text[i].pal = 1;
        } else {
            clear_text[i].pal = 0;
        }
    }
    tm_text(clear_text, 5);
    if (tm.sw_trg[0] & TM_SW(SW_START)) {
        tm_page_set(TM_PAGE_MENU);
    }
    tm_text(clear_head_text, 3);
    if (tm.r_no[1] == 1) {
        tm_box(280, 220, 1, 176, 132, 0x600000FF, 0x600000FF, 0);
        for (i = 0; i < 2; i++) {
            if (tm.r_no[3] == i) {
                sure_text[i + 1].pal = 1;
            } else {
                sure_text[i + 1].pal = 0;
            }
        }
        tm_text(sure_text, 3);
    }
    switch (clear_done) {
    case TM_CLEAR_BOOKKEEPING:
        tm_text(cleared_book_text, 1);
        break;
    case TM_CLEAR_RANKING:
        tm_text(cleared_rank_text, 1);
        break;
    case TM_CLEAR_OPTIONS:
        tm_text(cleared_opt_text, 1);
        break;
    case TM_CLEAR_ALL:
        tm_text(cleared_all_text, 1);
        break;
    }
}

static void tm_sw_read(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        tm.sw_old[i] = tm.sw[i];
        tm.sw[i] = pl_sw_get(i);
        tm.sw_trg[i] = tm.sw[i] & (tm.sw_old[i] ^ 0xFFFF);
        tm.sw_rpt[i] = 0;
        if (tm.sw[i] != 0 && tm.sw[i] == tm.sw_old[i]) {
            tm.rpt_timer[i]++;
            if (tm.rpt_timer[i] > 35) {
                tm.rpt_timer[i] = 30;
                tm.sw_rpt[i] = tm.sw[i];
            }
        } else {
            tm.rpt_timer[i] = 0;
        }
    }
}

/* num lines of text */
static void tm_text(TM_TEXT *text, int num)
{
    TM_PRINT pr;
    int i;
    int len;
    int pos;

    pr.size_x = tm.font_w;
    pr.size_y = tm.font_h;
    for (i = 0; i < num; i++, text++) {
        if (text->x != TM_CENTRE) {
            pr.x = text->x * tm.scale_x;
        } else {
            len = strlen(text->str);
            pos = tm.width / 2 - len * 22 / 2 / 2;
            pr.x = pos * tm.scale_x;
        }
        if (text->y != TM_CENTRE) {
            pr.y = text->y * tm.scale_y;
        } else {
            len = strlen(text->str);
            pos = tm.height / 2 - len * 22 / 2 / 2;
            pr.y = pos * tm.scale_y;
        }
        pr.pri = text->pri;
        pr.pal = text->pal;
        pr.str = text->str;
        tm.print(&pr);
    }
}

/* a box, shaded from c0 to c1 down it, or across it */
static void tm_box(int x, int y, int pri, int w, int h, unsigned int c0, unsigned int c1, int across)
{
    TM_BOX box;
    int *p1x = &box.p[1].x;
    int *p1y = &box.p[1].y;
    int *p2x = &box.p[2].x;
    int *p2y = &box.p[2].y;
    int x0;
    int y0;
    int x1;
    int y1;
    int tx;
    int ty;

    box.pri = pri;
    x0 = x * tm.scale_x;
    y0 = y * tm.scale_y;
    box.p[0].x = x0;
    box.p[0].y = y0;
    x1 = x0 + (int)(w * tm.scale_x);
    y1 = y0 + (int)(h * tm.scale_y);
    box.p[1].x = x1;
    box.p[1].y = y0;
    box.p[2].x = x0;
    box.p[2].y = y1;
    box.p[3].x = x1;
    box.p[3].y = y1;
    box.c[0].r = c0 >> 16;
    box.c[0].g = c0 >> 8;
    box.c[0].b = c0;
    box.c[0].a = c0 >> 24;
    box.c[1].r = c0 >> 16;
    box.c[1].g = c0 >> 8;
    box.c[1].b = c0;
    box.c[1].a = c0 >> 24;
    box.c[2].r = c1 >> 16;
    box.c[2].g = c1 >> 8;
    box.c[2].b = c1;
    box.c[2].a = c1 >> 24;
    box.c[3].r = c1 >> 16;
    box.c[3].g = c1 >> 8;
    box.c[3].b = c1;
    box.c[3].a = c1 >> 24;
    /* across: the top right and bottom left corners change places */
    if (across == 1) {
        tx = *p1x;
        ty = *p1y;
        *p1x = *p2x;
        *p1y = *p2y;
        *p2x = tx;
        *p2y = ty;
    }
    tm.box(&box);
}
