/* The menus' controller checks; the console's main menu and its pages, and the arcade's title in their place. */
#include "adxsub.h"
#ifndef TARGET_PS2
#include "arcade.h"
#endif
#include "cs_menu.h"
#include "draw.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "key.h"
#include "loader.h"
#include "main.h"
#include "q_sound.h"
#include "screen.h"
#include "sel.h"
#include "sound.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"
#ifdef TARGET_PS2
#include "camera.h"
#include "clear.h"
#include "continue.h"
#include "cs_mode3.h"
#include "flps2necfont.h"
#include "game.h"
#include "light.h"
#include "o_sub0.h"
#include "op_mode.h"
#include "op_mode2.h"
#include "op_mode3.h"
#include "pause.h"
#include "string.h"
#endif

#pragma inline_depth(2) /* cs16_m inlines inside the inlined cs16_init */

static void cs_main_menu00(void);
static void cs_main_menu01(void);
static void cs_main_menu02(void);
static void cs_main_menu03(void);
#ifdef TARGET_PS2
static void cs_main_menu04(void);
static void cs_main_menu05(void);
static void cs_main_menu06(void);
#else
static void cs_draw_title(void);
#endif

#ifdef TARGET_PS2
/* a page's run of menu models: their move routine, how many, and the first model */
typedef struct {
    void (*mov)(WORK *w); /* 0x0 */
    short max;            /* 0x4 */
    short mdl;            /* 0x6 */
} CS_TBL;

static void cs00_move(WORK *w);
static void cs01_move(WORK *w);
static void cs02_move(WORK *w);
static void cs03_move(WORK *w);
static void cs04_move(WORK *w);
static void cs05_move(WORK *w);
static void cs06_move(WORK *w);
static void cs07_move(WORK *w);
static void cs08_move(WORK *w);
static void cs09_move(WORK *w);
static void cs10_move(WORK *w);
static void cs11_move(WORK *w);
static void cs12_move(WORK *w);
static void cs13_move(WORK *w);
static void cs14_move(WORK *w);
static void cs15_move(WORK *w);
static void cs16_move(WORK *w);
static void cs17_move(WORK *w);
static void cs18_move(WORK *w);
static void cs19_move(WORK *w);
static void cs20_move(WORK *w);
static void cs21_move(WORK *w);
static void cs22_move(WORK *w);
static void cs23_move(WORK *w);
static void cs24_move(WORK *w);
static void cs25_move(WORK *w);
static void cs26_move(WORK *w);
static void cs27_move(WORK *w);
static char mode_enable_sub(char type, char mode_no);

/* the modes the main menu skips over unless they are open */
static const char enable_mode_tbl[3] = { HOME_SURVIVAL, HOME_REPLAY, -1 };
static const char mode_nml_tbl[6] = { 0, 1, 2, 3, 4, 5 };
static const char mode_sec_tbl[6] = { 0, 1, 2, 3, 4, 5 };
unsigned char se_vol_tbl[8] = { 0, 32, 48, 64, 80, 96, 112, 127 };

short lever;
char cursor;          /* the main menu's mode */
char modemax;         /* how many modes the main menu has */
const char *modetbl;  /* the main menu's modes */

/* The main menu, until a mode starts. */
void MainMenu(void)
{
    static void (*cs_main_menu_jmp[7])(void) = { cs_main_menu00, cs_main_menu01, cs_main_menu02, cs_main_menu03,
                                             cs_main_menu04, cs_main_menu05, cs_main_menu06 };

    if (CS_SoftResetCheck(1)) {
        return;
    }
    cs_main_menu_jmp[Sys->r_no_1]();
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

static void cs_main_menu00(void)
{
    Sys->r_no_1 = 1;
    Sys->cs_mode_flag = HOME_ARCADE;
    Sys->cnt_7 = 1;
}

/* Sets the main menu up, on the last mode played. */
static void cs_main_menu01(void)
{
    int i;

    Sys->r_no_1 = 2;
    Sys->cnt_0 = 40;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->cnt_1 = 0;
    Sys->cnt_2 = 0;
    Sys->cnt_3 = 0;
    Sys->cnt_4 = 0;
    result_flag = 0;
    lever = 0;
    cursor = 0;
    if (CS_Option_Work.secret_flag) {
        modemax = 6;
        modetbl = mode_sec_tbl;
    } else {
        modemax = 6;
        modetbl = mode_nml_tbl;
    }
    for (i = 0; i < modemax; i++) {
        if (Sys->cs_mode_flag == modetbl[i]) {
            break;
        }
        cursor++;
    }
    mode_enable_sub(0, cursor);
    load_req_kill();
    Texture_Init();
    Work_init_all();
    bak_load_model();
    back_mdl_init(0);
    opt_load_model(0);
    cs_mdl_init(0);
    Replay_stop();
    CS_ConfigSet();
    CS_PauseInit();
    flfntInit();
    camera_init(4);
    bg_set(0);
    light_set(0);
    screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_IN);
    sdVolumeSet(se_vol_tbl[Sys->se_volume]);
    str_master_vol(1);
}

static void cs_main_menu02(void)
{
    if (--Sys->cnt_0 == 0) {
        if (Sys->cnt_7) {
            sdStreamStopN();
            CpSnd_stream_play(26);
        }
        Sys->r_no_1 = 3;
        Sys->r_no_2 = 0;
    }
}

static char menu_up_tbl[6] = { 5, 0, 0, 2, 3, 3 };
static char menu_down_tbl[6] = { 2, 2, 3, 5, 5, 0 };
static char *mode_udlr_tbl[2] = { menu_up_tbl, menu_down_tbl };

/* whether either player has just pressed the menus' cancel button */
static inline int joy_cancel_ck(void)
{
    if (!joy_cancel_ck_each(0) && !joy_cancel_ck_each(1)) {
        return 0;
    }
    return 1;
}

/* The main menu: the lever picks a mode, OK or start begins it, cancel goes back to the title. */
static void cs_main_menu03(void)
{
    unsigned short sw;

    Rnd();
    gcgrv_init();
    if (Sys->cs_mode_flag == HOME_VERSUS && (!CS_PadInfo[0].connect || !CS_PadInfo[1].connect)) {
        cursor = Sys->cs_mode_flag = HOME_TRAINING;
        Sys->cnt_1 = 0;
    }
    Sys->r_no_4 = 0;
    if (Sys->cnt_3) {
        Sys->cnt_3--;
        return;
    }
    Sys->cnt_4 = 0;
    if ((sw = (Psw[0].repeat | Psw[1].repeat | Psw[0].on | Psw[1].on) & (KEY_UP | KEY_DOWN))) {
        Sys->cnt_3 = 8;
        CpSnd_cm_sd_Req(0xA8, 8);
        if (sw & KEY_UP) {
            cursor = menu_up_tbl[cursor];
            Sys->r_no_4 = mode_enable_sub(0, cursor);
        }
        if (sw & KEY_DOWN) {
            cursor = menu_down_tbl[cursor];
            Sys->r_no_4 = mode_enable_sub(1, cursor);
        }
    }
    if (joy_cancel_ck()) {
        Sys->r_no_1 = 4;
        Sys->cnt_0 = 60;
        CpSnd_cm_sd_Req(0xBB, 8);
        return;
    }
    {
        char pl_bit = 0;

        if (joy_ok_ck_each(0) || (Psw[0].on & KEY_START)) {
            pl_bit += 1;
        } else if (joy_ok_ck_each(1) || (Psw[1].on & KEY_START)) {
            pl_bit += 2;
        }
        if (pl_bit) {
            if (Sys->r_no_4) {
                CpSnd_cm_sd_Req(0x77, 8);
                return;
            }
            switch (Sys->cs_mode_flag) {
            case HOME_ARCADE:
            case HOME_SURVIVAL:
            case HOME_VERSUS:
                CpSnd_cm_sd_Req(0xA9, 8);
                Sys->r_no_1 = 5;
                Sys->battle_type = 0;
                Sys->cnt_0 = 90;
                Sys->cs_player_flag = pl_bit;
                break;
            case HOME_REPLAY:
                break;
            case HOME_TRAINING:
            case HOME_OPTION:
            default:
                CpSnd_cm_sd_Req(0xA9, 8);
                Sys->r_no_1 = 5;
                Sys->cnt_0 = 90;
                Sys->cs_player_flag = pl_bit;
                break;
            }
        }
    }
}

/* Back to the title: fades out, then starts the attract. */
static void cs_main_menu04(void)
{
    if (Sys->cnt_0 == 60) {
        sdStreamFadeOutN(60);
    } else if (Sys->cnt_0 == 32) {
        screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
    }
    if (--Sys->cnt_0 == 0) {
        Sys->game_status = PLAY_DEMO;
        Sys->r_no_0 = 1;
        Sys->r_no_1 = Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
        Sys->cnt_0 = Sys->cnt_1 = Sys->cnt_2 = Sys->cnt_3 = Sys->cnt_4 = Sys->cnt_5 = Sys->cnt_6 = Sys->cnt_7 = 0;
        Sys->next_demo_no = 5;
    }
}

/* The chosen mode: fades out, then starts it. */
static void cs_main_menu05(void)
{
    if (Sys->cnt_0 == 60) {
        if (Sys->cs_mode_flag <= 2U || Sys->cs_mode_flag == HOME_TRAINING) {
            sdStreamFadeOutN(60);
        }
    } else if (Sys->cnt_0 == 32) {
        screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
    }
    if (--Sys->cnt_0 == 0) {
        Sys->r_no_1 = 6;
        Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
        Sys->cnt_7 = 0;
        Sys->player_flag = Sys->cs_player_flag;
        memset(&SystemWork.stage, 0, 0x100);
        switch (Sys->cs_mode_flag) {
        case HOME_ARCADE:
            GameEntrance(Sys->cs_player_flag);
            break;
        case HOME_SURVIVAL:
            Sys->here_disable = 1;
            Sys->continue_on = 0;
            GameEntrance(Sys->cs_player_flag);
            break;
        case HOME_VERSUS:
            Sys->here_disable = 1;
            Sys->event_flag = 1;
            Sys->continue_on = 0;
            sdStreamStopN();
            GameEntrance(3);
            break;
        case HOME_TRAINING:
            TrainingInit();
            Sys->here_disable = 1;
            Sys->continue_on = 0;
            Sys->timer_type = 3;
            Sys->battle_type = 0;
            GameEntrance(Sys->cs_player_flag);
            break;
        case HOME_REPLAY:
        case HOME_OPTION:
            break;
        }
    }
}

static void cs_main_menu06(void)
{
    switch (Sys->cs_mode_flag) {
    case HOME_ARCADE:
    case HOME_SURVIVAL:
    case HOME_VERSUS:
    case HOME_TRAINING:
    case HOME_REPLAY:
        break;
    case HOME_OPTION:
        OptionModeMain();
        break;
    }
}

/* Moves the cursor (type 0 up, 1 down) to mode_no or on to the next open mode; returns 0. */
static char mode_enable_sub(char type, char mode_no)
{
    char i;
    char j;
    char k;
    char save_mode;

    if (mode_no == HOME_VERSUS && (!CS_PadInfo[0].connect || !CS_PadInfo[1].connect)) {
        if (type) {
            mode_no = HOME_TRAINING;
        } else {
            mode_no = HOME_ARCADE;
        }
    }
    save_mode = mode_no;
    for (i = 0; i < modemax; i++) {
        if (mode_no == modetbl[i]) {
            goto set;
        }
    }
    j = k = 0;
    while (enable_mode_tbl[j] != -1) {
        if (enable_mode_tbl[j] == mode_no) {
            mode_no = mode_udlr_tbl[type][mode_no];
            k++;
            j = 0;
            if (k >= 3) {
                mode_no = save_mode;
                break;
            }
        } else {
            j++;
        }
    }
    for (k = 0; k < 3; k++) {
        for (i = 0; i < modemax; i++) {
            if (mode_no == modetbl[i]) {
                goto set;
            }
        }
        mode_no = mode_udlr_tbl[type][mode_no];
    }
    mode_no = modetbl[0];
set:
    cursor = Sys->cs_mode_flag = mode_no;
    return 0;
}

/* Leaves the attract for the title. */
void demo_exit_sub(void)
{
    Sys->game_status = PLAY_MENU;
    Sys->r_no_0 = 3;
    Sys->r_no_1 = 1;
    Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    Sys->cnt_0 = Sys->cnt_1 = Sys->cnt_2 = Sys->cnt_3 = Sys->cnt_4 = Sys->cnt_5 = Sys->cnt_6 = Sys->cnt_7 = 0;
}

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };

/* each page's runs of models: the main menu, then the option pages */
static CS_TBL cs_tbl00[6] = {
    { cs00_move, 1, 0 }, { cs00_move, 1, 4 }, { cs01_move, 1, 2 },
    { cs01_move, 1, 1 }, { cs00_move, 1, 3 }, { cs27_move, 4, 5 },
};
static CS_TBL cs_tbl01[7] = {
    { cs00_move, 1, 5 }, { cs00_move, 1, 0 }, { cs00_move, 1, 4 }, { cs02_move, 1, 2 },
    { cs02_move, 1, 1 }, { cs00_move, 1, 3 }, { cs00_move, 7, 6 },
};
static CS_TBL cs_tbl02[18] = {
    { cs00_move, 1, 5 },  { cs00_move, 1, 0 },  { cs00_move, 1, 4 },  { cs03_move, 1, 2 },
    { cs03_move, 1, 1 },  { cs00_move, 1, 3 },  { cs00_move, 1, 6 },  { cs00_move, 1, 43 },
    { cs17_move, 8, 7 },  { cs17_move, 4, 15 }, { cs17_move, 3, 19 }, { cs17_move, 3, 22 },
    { cs17_move, 4, 25 }, { cs17_move, 5, 29 }, { cs17_move, 2, 37 }, { cs17_move, 2, 39 },
    { cs17_move, 2, 41 }, { cs17_move, 2, 44 },
};
static CS_TBL cs_tbl03[26] = {
    { cs00_move, 1, 5 },  { cs00_move, 1, 0 },  { cs00_move, 1, 4 },  { cs04_move, 1, 2 },
    { cs04_move, 1, 1 },  { cs04_move, 1, 7 },  { cs04_move, 1, 6 },  { cs00_move, 1, 3 },
    { cs00_move, 4, 8 },  { cs05_move, 1, 11 }, { cs05_move, 1, 11 }, { cs06_move, 2, 26 },
    { cs06_move, 2, 26 }, { cs07_move, 1, 28 }, { cs07_move, 1, 28 }, { cs07_move, 2, 31 },
    { cs07_move, 2, 31 }, { cs08_move, 2, 12 }, { cs08_move, 2, 12 }, { cs08_move, 2, 12 },
    { cs08_move, 2, 12 }, { cs08_move, 2, 12 }, { cs08_move, 2, 12 }, { cs08_move, 2, 12 },
    { cs08_move, 2, 12 }, { cs08_move, 2, 29 },
};
static CS_TBL cs_tbl04[13] = {
    { cs00_move, 1, 5 },  { cs00_move, 1, 0 },  { cs00_move, 1, 4 },  { cs23_move, 1, 2 },
    { cs23_move, 1, 1 },  { cs00_move, 1, 18 }, { cs00_move, 1, 17 }, { cs00_move, 1, 3 },
    { cs00_move, 1, 6 },  { cs24_move, 2, 7 },  { cs25_move, 4, 9 },  { cs25_move, 4, 13 },
    { cs26_move, 2, 19 },
};
static CS_TBL cs_tbl05[10] = {
    { cs00_move, 1, 4 }, { cs00_move, 1, 5 }, { cs00_move, 1, 0 }, { cs09_move, 1, 2 }, { cs09_move, 1, 1 },
    { cs00_move, 1, 3 }, { cs00_move, 2, 6 }, { cs10_move, 3, 8 }, { cs10_move, 3, 8 }, { cs00_move, 5, 20 },
};
static CS_TBL cs_tbl06[9] = {
    { cs00_move, 1, 4 }, { cs00_move, 1, 5 }, { cs00_move, 1, 0 }, { cs11_move, 1, 2 }, { cs11_move, 1, 1 },
    { cs00_move, 1, 3 }, { cs00_move, 1, 6 }, { cs12_move, 1, 7 }, { cs13_move, 2, 9 },
};
static CS_TBL cs_tbl07[8] = {
    { cs00_move, 1, 4 }, { cs00_move, 1, 12 }, { cs15_move, 1, 5 }, { cs15_move, 1, 0 },
    { cs14_move, 1, 2 }, { cs14_move, 1, 1 },  { cs00_move, 1, 3 }, { cs00_move, 4, 8 },
};
static CS_TBL cs_tbl08[9] = {
    { cs00_move, 1, 4 }, { cs00_move, 1, 5 }, { cs00_move, 1, 0 }, { cs16_move, 1, 2 }, { cs16_move, 1, 1 },
    { cs00_move, 1, 3 }, { cs00_move, 1, 6 }, { cs16_move, 1, 7 }, { cs16_move, 1, 8 },
};
static CS_TBL cs_tbl09[9] = {
    { cs00_move, 1, 5 },   { cs00_move, 1, 4 },   { cs18_move, 2, 0 },   { cs19_move, 4, 6 },  { cs20_move, 13, 10 },
    { cs20_move, 13, 10 }, { cs20_move, 13, 10 }, { cs20_move, 13, 10 }, { cs20_move, 13, 10 },
};
static CS_TBL cs_tbl10[2] = {
    { cs00_move, 1, 14 }, { cs00_move, 1, 13 },
};
static CS_TBL cs_tbl11[4] = {
    { cs00_move, 1, 1 }, { cs21_move, 1, 5 }, { cs00_move, 1, 0 }, { cs22_move, 2, 2 },
};
static CS_TBL *cs_tbl[12] = { cs_tbl00, cs_tbl01, cs_tbl02, cs_tbl03, cs_tbl04, cs_tbl05,
                              cs_tbl06, cs_tbl07, cs_tbl08, cs_tbl09, cs_tbl10, cs_tbl11 };
static short cs_max[12] = { 6, 7, 18, 26, 13, 10, 9, 8, 9, 9, 2, 4 };

/* Sets up page no's menu models. */
void cs_mdl_init(unsigned char no)
{
    WORK *w;
    CS_TBL *tbl;
    short i;
    short j;

    tbl = cs_tbl[no];
    for (i = 0; i < cs_max[no]; tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 5, 1))) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = i;
            w->type0 = j;
            w->model_id = tbl->mdl + j;
            w->draw_type = 0x10;
            if (no == 7 || no == 9 || no == 10) {
                w->obj = opt_mdlw_ptr[1];
            } else {
                w->obj = opt_mdlw_ptr[0];
            }
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
}

static void cs00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        break;
    }
}

static void cs01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 98.0f;
        break;
    case 1: {
        float pos_tblyy[7] = { 98.0f, 0.0f, 47.0f, -4.0f, 0.0f, -55.0f, -106.0f };

        w->pos.y = pos_tblyy[cursor];
        break;
    }
    }
}

static void cs02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 103.0f;
        break;
    case 1: {
        float pos_tblyy[7] = { 103.0f, 62.0f, 21.0f, -20.0f, -61.0f, -102.0f, -145.0f };

        w->pos.y = pos_tblyy[Sys->r_no_5];
        break;
    }
    }
}

static void cs03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 103.0f;
        break;
    case 1: {
        float pos_tblyy[12] = { 142.0f, 113.0f, 83.0f, 55.0f, 26.0f, -3.0f,
                                -32.0f, -61.0f, -90.0f, -119.0f, -148.0f, -177.0f };

        w->pos.y = pos_tblyy[Sys->r_no_7];
        break;
    }
    }
}

static void cs04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 103.0f;
        break;
    case 1: {
        float pos_tblyy[11] = { 139.0f, 110.0f, 81.0f, 52.0f, 23.0f, -6.0f, -35.0f, -64.0f, -93.0f, -122.0f, -161.0f };
        short *cur_pos;

        cur_pos = w->model_id < 6 ? &Sys->cnt_0 : &Sys->cnt_1;
        w->pos.y = pos_tblyy[*cur_pos];
        break;
    }
    }
}

static void cs05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tblyy[9] = { 0.0f, 139.0f, 110.0f, 81.0f, 52.0f, 23.0f, -6.0f, -35.0f, -64.0f };

        w->routine_0++;
        w->in_screen = 1;
        if (w->type == 9) {
            w->pos.x = 0.0f;
        } else {
            w->pos.x = 295.0f;
        }
        w->pos.y = pos_tblyy[w->type0];
        break;
    }
    case 1:
        break;
    }
}

static void cs06_m(WORK *w);

static void cs06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x4000;
        w->u = 0.0f;
        w->pos.y = 139.0f;
        break;
    case 1:
        cs06_m(w);
        break;
    }
}

static void cs06_m(WORK *w)
{
    float pos_tblyy[9] = { 139.0f, 110.0f, 81.0f, 52.0f, 23.0f, -6.0f, -35.0f, -64.0f, -93.0f };
    float pos_tblxx[4][2] = { { -198.0f, -58.0f }, { 97.0f, 237.0f }, { -122.0f, -77.0f }, { 173.0f, 218.0f } };
    short *cur_pos;

    cur_pos = w->type == 11 ? &Sys->cnt_0 : &Sys->cnt_1;
    if (*cur_pos > 8) {
        w->in_screen = 0;
        return;
    }
    w->in_screen = 1;
    w->pos.y = pos_tblyy[*cur_pos];
    if (*cur_pos == 8) {
        if (w->model_id == 26) {
            w->pos.x = pos_tblxx[w->type - 9][0];
        } else {
            w->pos.x = pos_tblxx[w->type - 9][1];
        }
    } else {
        if (w->model_id == 26) {
            w->pos.x = pos_tblxx[w->type - 11][0];
        } else {
            w->pos.x = pos_tblxx[w->type - 11][1];
        }
    }
}

static void cs07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        if (w->type & 1) {
            w->pos.x = 0.0f;
        } else {
            w->pos.x = 295.0f;
        }
        break;
    case 1:
        break;
    }
}

static void cs08_m(WORK *w);

static void cs08_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tblyy[9] = { 139.0f, 110.0f, 81.0f, 52.0f, 23.0f, -6.0f, -35.0f, -64.0f, 0.0f };

        w->routine_0++;
        w->in_screen = 1;
        if (w->type0 & 1) {
            w->pos.x = 295.0f;
        } else {
            w->pos.x = 0.0f;
        }
        w->pos.y = pos_tblyy[w->type - 17];
        break;
    }
    case 1:
        cs08_m(w);
        break;
    }
}

/* each action's button in side p's configuration */
static void cs08_m(WORK *w)
{
    char p;

    p = w->type0 & 1;
    switch (w->type) {
    case 17:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 18:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 19:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 20:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 21:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 22:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 23:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 24:
        w->model_id = button_config_buff[p][w->type - 17] + 12;
        break;
    case 25:
        if (button_config_buff[p][8]) {
            w->model_id = 30;
        } else {
            w->model_id = 29;
        }
        break;
    }
}

static void cs09_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 119.0f;
        break;
    case 1: {
        float pos_tblyy[4] = { 119.0f, 119.0f, -71.0f, -115.0f };

        w->pos.y = pos_tblyy[Sys->r_no_7];
        break;
    }
    }
}

static void cs10_m(WORK *w);

static void cs10_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tblxx[2][3] = { { -66.0f, -43.5f, -23.0f }, { 63.0f, 85.5f, 106.0f } };

        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x20;
        w->argb.a = 0.3f;
        w->pos.x = pos_tblxx[w->type - 7][w->type0];
        break;
    }
    case 1:
        cs10_m(w);
        break;
    }
}

/* the screen position's sign and two digits */
static void cs10_m(WORK *w)
{
    char disp_pos;

    disp_pos = display_adjust_buff[w->type - 7];
    if (disp_pos < 0) {
        disp_pos *= -1;
    }
    switch (w->type0) {
    case 0:
        if (display_adjust_buff[w->type - 7] < 0) {
            w->model_id = 9;
        } else {
            w->model_id = 8;
        }
        break;
    case 1:
        w->model_id = disp_pos / 10 % 10 + 10;
        break;
    case 2:
        w->model_id = disp_pos % 10 + 10;
        break;
    }
    if (Sys->r_no_7 == 1) {
        w->argb.a = 1.0f;
    } else {
        w->argb.a = 0.3f;
    }
}

static void cs11_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 107.0f;
        break;
    case 1: {
        float pos_tblyy[4] = { 107.0f, 49.0f, -9.0f, -78.0f };

        w->pos.y = pos_tblyy[Sys->r_no_7];
        break;
    }
    }
}

static void cs12_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        if (CS_Option_Work.auto_save_flag) {
            w->model_id = 8;
        } else {
            w->model_id = 7;
        }
        break;
    }
}

static void cs13_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        break;
    case 1:
        if (Sys->r_no_7 == 2) {
            w->in_screen = 1;
        } else {
            w->in_screen = 0;
        }
        break;
    }
}

static void cs14_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 107.0f;
        break;
    case 1: {
        float pos_tblyy[3] = { 129.0f, 95.0f, 55.0f };

        w->pos.y = pos_tblyy[Sys->cnt_2];
        break;
    }
    }
}

static void cs15_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        short mdl_tbl[2][2] = { { 5, 0 }, { 7, 6 } };

        w->routine_0++;
        w->in_screen = 1;
        w->model_id = mdl_tbl[Sys->r_no_7 & 1][w->type & 1];
        break;
    }
    case 1:
        break;
    }
}

/* places the row on the cursor's line, or shows it on the pages it belongs to */
static inline void cs16_m(WORK *w)
{
    float pos_tblyy[4] = { 110.0f, 75.0f, 20.0f, -25.0f };

    if (w->type < 7) {
        w->pos.y = pos_tblyy[Sys->r_no_7];
    } else if ((Sys->r_no_6 == 8 && Sys->r_no_7 == 2) || Sys->r_no_6 == 9) {
        w->in_screen = 1;
    } else {
        w->in_screen = 0;
    }
}

/* shows the row, then places it */
static inline void cs16_init(WORK *w)
{
    w->routine_0++;
    w->in_screen = 1;
    cs16_m(w);
}

static void cs16_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        cs16_init(w);
        break;
    case 1:
        cs16_m(w);
        break;
    }
}

static void cs17_m(WORK *w);

static void cs17_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x20;
        w->argb.a = 0.3f;
        break;
    case 1:
        cs17_m(w);
        break;
    }
}

/* lights each game option's setting */
static void cs17_m(WORK *w)
{
    switch (w->type) {
    case 8:
        if (w->type0 < (char)(game_option_buff[0] + 1)) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 9:
        if (w->type0 == game_option_buff[1]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 10:
        if (w->type0 == game_option_buff[2]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 11:
        if (w->type0 == game_option_buff[3]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 12:
        if (w->type0 < (char)(game_option_buff[4] + 1)) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 13:
        if (w->type0 < (char)(game_option_buff[5] + 1)) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.5f;
        }
        break;
    case 14:
        if (w->type0 == game_option_buff[6]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 15:
        if (w->type0 == game_option_buff[7]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 16:
        if (w->type0 == game_option_buff[8]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    case 17:
        if (w->type0 == game_option_buff[9]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    }
}

static void cs18_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        short mdl_tbl[2][2] = { { 1, 0 }, { 3, 2 } };

        w->routine_0++;
        w->in_screen = 1;
        w->model_id = mdl_tbl[Sys->r_no_7][w->type0];
        break;
    }
    case 1:
        break;
    }
}

static void cs19_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        break;
    case 1:
        if (w->type0 < 2) {
            if (Sys->cnt_4) {
                w->in_screen = 1;
            } else {
                w->in_screen = 0;
            }
        } else if (Sys->cnt_4 < 5) {
            w->in_screen = 1;
        } else {
            w->in_screen = 0;
        }
        break;
    }
}

static void cs20_m(WORK *w);

static void cs20_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (w->timer0 != Sys->cnt_4 + 1) {
            w->routine_0++;
            w->timer0 = Sys->cnt_4 + 1;
        }
        break;
    case 1:
        cs20_m(w);
        break;
    }
}

/* a ranking row: its place, fighters, name, then the score (or the survival wins) */
static void cs20_m(WORK *w)
{
    float pos_tbl[5] = { 126.0f, 61.0f, -4.0f, -69.0f, -134.0f };
    float rnk0_tblxx[13] = { 0.0f,   -150.5f, -86.0f, -20.0f, 17.0f,  54.0f, 110.0f,
                             130.0f, 150.0f,  170.0f, 190.0f, 210.0f, 230.0f };
    float rnk1_tblxx[10] = { 0.0f, -150.5f, -86.0f, -20.0f, 17.0f, 54.0f, 110.0f, 130.0f, 150.0f, 0.0f };
    unsigned int score_tbl[7] = { 1000000, 100000, 10000, 1000, 100, 10, 1 };
    unsigned char win_tbl[3] = { 100, 10, 1 };
    unsigned char i;

    w->routine_0 = 0;
    w->in_screen = 1;
    w->pos.y = pos_tbl[w->type - 4];
    if (Sys->r_no_7) {
        w->pos.x = rnk1_tblxx[w->type0];
        switch (w->type0) {
        case 0:
            w->model_id = Sys->cnt_4 + (w->type + 17);
            break;
        case 1:
        case 2:
            w->model_id = pl_new_id_tbl[(unsigned char)RankingWork[1][w->type - 4 + Sys->cnt_4].pl_type[w->type0 - 1]] + 102;
            break;
        case 3:
        case 4:
        case 5:
            w->model_id = name_cnv_tbl[(unsigned char)RankingWork[1][w->type - 4 + Sys->cnt_4].name[w->type0 - 3]] - 10;
            if (w->model_id == 93) {
                w->in_screen = 0;
            } else {
                w->in_screen = 1;
            }
            break;
        case 6:
        case 7:
        case 8:
            w->model_id = RankingWork[1][w->type - 4 + Sys->cnt_4].wins / win_tbl[w->type0 - 6] % 10 + 10;
            for (i = 0; i < 2; i++) {
                if (RankingWork[1][w->type - 4 + Sys->cnt_4].wins / win_tbl[i]) {
                    break;
                }
            }
            if (w->type0 - 6 < i) {
                w->in_screen = 0;
            } else {
                w->in_screen = 1;
            }
            break;
        case 9:
            if (RankingWork[1][w->type - 4 + Sys->cnt_4].wins == 1) {
                w->model_id = 31;
            } else {
                w->model_id = 32;
            }
            break;
        default:
            Push_work(w);
            break;
        }
    } else {
        w->pos.x = rnk0_tblxx[w->type0];
        switch (w->type0) {
        case 0:
            w->model_id = Sys->cnt_4 + (w->type + 17);
            break;
        case 1:
        case 2:
            w->model_id = pl_new_id_tbl[(unsigned char)RankingWork[0][w->type - 4 + Sys->cnt_4].pl_type[w->type0 - 1]] + 102;
            break;
        case 3:
        case 4:
        case 5:
            w->model_id = name_cnv_tbl[(unsigned char)RankingWork[0][w->type - 4 + Sys->cnt_4].name[w->type0 - 3]] - 10;
            if (w->model_id == 93) {
                w->in_screen = 0;
            } else {
                w->in_screen = 1;
            }
            break;
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
            w->model_id = RankingWork[0][w->type - 4 + Sys->cnt_4].score / score_tbl[w->type0 - 6] % 10 + 10;
            for (i = 0; i < 6; i++) {
                if (RankingWork[0][w->type - 4 + Sys->cnt_4].score / score_tbl[i]) {
                    break;
                }
            }
            if (w->type0 - 6 < i) {
                w->in_screen = 0;
            } else {
                w->in_screen = 1;
            }
            break;
        }
    }
}

static void cs21_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = -93.0f;
        break;
    case 1: {
        float pos_tblyy[2] = { -93.0f, -125.0f };

        w->pos.y = pos_tblyy[sel_mode];
        break;
    }
    }
}

static void cs22_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        if (w->type0) {
            w->pos.x = 268.0f;
        } else {
            w->pos.x = 0.0f;
        }
        break;
    case 1:
        if (Sys->entry_flag) {
            if (w->type0) {
                if (Sys->entry_flag == 2) {
                    w->model_id = 2;
                } else {
                    w->model_id = 3;
                }
            } else if (Sys->entry_flag == 1) {
                w->model_id = 2;
            } else {
                w->model_id = 3;
            }
        } else {
            w->model_id = 4;
        }
        break;
    }
}

static void cs23_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 126.0f;
        break;
    case 1: {
        float pos_tblyy[6] = { 126.0f, 86.0f, 46.0f, 6.0f, -116.0f, -163.0f };

        w->pos.y = pos_tblyy[Sys->r_no_7];
        break;
    }
    }
}

static void cs24_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x20;
        w->argb.a = 0.3f;
        break;
    case 1:
        if (w->type0 == op_sound_buff[0]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    }
}

static void cs25_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x20;
        w->argb.a = 0.3f;
        break;
    case 1:
        if (w->type0 < op_sound_buff[w->type - 9]) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.3f;
        }
        break;
    }
}

static void cs26_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        if (Sys->r_no_6 == 5) {
            w->in_screen = 1;
        } else {
            w->in_screen = 0;
        }
        break;
    }
}

static void cs27_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x20;
        w->argb.a = 1.0f;
        break;
    case 1:
        if (w->type0 == 1) {
            if (CS_PadInfo[0].connect && CS_PadInfo[1].connect) {
                w->argb.a = 1.0f;
            } else {
                w->argb.a = 0.3f;
            }
        }
        break;
    }
}
#endif

#ifdef TARGET_PS2
#pragma auto_inline on /* both are inlined in cs_main_menu03 */
#endif

/* whether player id has just pressed the menus' OK button */
int joy_ok_ck_each(char id)
{
    if (Psw[id].on & KEY_OK) {
        return 1;
    }
    return 0;
}

/* whether player id has just pressed the menus' cancel button */
int joy_cancel_ck_each(char id)
{
    if (Psw[id].on & KEY_CANCEL) {
        return 1;
    }
    return 0;
}
#ifdef TARGET_PS2
#pragma auto_inline reset
#endif

#ifndef TARGET_PS2
/* The title until a player starts, then the game. */
void MainMenu(void)
{
    static void (*cs_main_menu_jmp[4])(void) = {cs_main_menu00, cs_main_menu01, cs_main_menu02, cs_main_menu03};

    cs_main_menu_jmp[Sys->r_no_1]();
    coin_ck();
}

static void cs_main_menu00(void)
{
    Sys->r_no_1 = 1;
    load_req_kill();
    Texture_Init();
    Work_init_all();
    mkTexture(1, 1, 0);
    bak_load_model();
    sdStreamStopN();
    sdAllSeOffN();
    sdVolumePause(0x7F);
    str_master_vol(1);
    title_cnt = 60;
    back_mdl_init(0);
    bg_set(0);
    screen_fade_set(0xFF000000, 0, SCREEN_FADE_IN);
}

/* The title, waiting for a player to start; a start pressed in the attract starts the game at once. */
static void cs_main_menu01(void)
{
    char pl_bit = 0;

    if (start_pl_bit) {
        Sys->player_flag = start_pl_bit;
        CreditSd(1);
        Sys->r_no_1 = 3;
        return;
    }
    credit_num_disp();
    if ((Psw[0].on & KEY_START) && start_credit_ck(0) == 1) {
        pl_bit = 1;
    }
    /* with challengers off, or in an event, the second side can't join a start the first made */
    if (!(Sys->here_disable && pl_bit != 0) && !(Sys->event_flag && pl_bit != 0) && (Psw[1].on & KEY_START) &&
        start_credit_ck(1) == 1) {
        pl_bit += 2;
    }
    if (pl_bit != 0) {
        Sys->player_flag = pl_bit;
        Sys->r_no_1 = 2;
        CreditSd(1);
        Sys->cnt_1 = 1;
    }
    if (title_cnt && --title_cnt == 0) {
        CpSnd_na_vo_Req(0x9E, 8);
    }
    Work_move(6);
    GameTransSet(draw_dm00);
    GameTransSet(cs_draw_title);
    copyright_disp();
}

static void cs_draw_title(void)
{
    FLStrip strip;

    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    flReloadTexture(1, &mem_tex[1]);
    flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[1]);
    strip.x = 64;
    strip.w = 512;
    strip.y = 0;
    strip.h = 512;
    strip.c = 0xFFFFFFFF;
    strip.t1.v = 0;
    strip.t1.u = 0;
    strip.t2.u = 512;
    strip.t2.v = 512;
    flps0008(&strip);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0);
}

static void cs_main_menu02(void)
{
    Sys->cnt_1--;
    if (Sys->cnt_1 <= 0) {
        Sys->r_no_1 = 3;
    }
}

static void cs_main_menu03(void)
{
    GameEntrance(Sys->player_flag);
}
#endif
