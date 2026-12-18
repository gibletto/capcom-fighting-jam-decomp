/* The console's option menu: its list of pages, the game options page, and the shared sounds and pad checks. */
#include "adxsub.h"
#include "camera.h"
#include "cardinit.h"
#include "cs_menu.h"
#include "flps2necfont.h"
#include "key.h"
#include "light.h"
#include "loader.h"
#include "main.h"
#include "op_mode.h"
#include "op_mode2.h"
#include "op_mode3.h"
#include "op_mode4.h"
#include "op_mode5.h"
#include "op_mode6.h"
#include "q_sound.h"
#include "screen.h"
#include "sel.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

/* each game option's number of settings; the last two are the defaults and the exit */
static char game_option_max[12] = { 8, 4, 3, 3, 4, 5, 2, 2, 2, 2, 1, 1 };

char game_option_buff[11];
char op_his_clear;

static void cs_option_00(void);
static void cs_option_01(void);
static void cs_option_02(void);
static void cs_option_03(void);
static void cs_option_04(void);
static void cs_option_05(void);
static void game_option_move(void);

void OptionModeMain(void)
{
    static void (*cs_option_main_jmp[6])(void) = {
        cs_option_00, cs_option_01, cs_option_02, cs_option_03, cs_option_04, cs_option_05,
    };

    cs_option_main_jmp[Sys->r_no_3]();
}

/* Waits for the loads, then keeps the options to see if they change. */
static void cs_option_00(void)
{
    if (!load_busy_ck()) {
        Sys->r_no_3++;
        Sys->r_no_4 = 0;
        Sys->r_no_5 = 0;
        Sys->r_no_6 = 0;
        Sys->cnt_0 = 0;
        Sys->cnt_1 = 0;
        AutoSaveKeep();
    }
}

/* the menu's models, camera and font */
static inline void option_menu_init(void)
{
    load_req_kill();
    Texture_Init();
    Work_init_all();
    bak_load_model();
    back_mdl_init(0);
    opt_load_model(1);
    cs_mdl_init(1);
    camera_init(3);
    bg_set(0);
    light_set(0);
    flfntInit();
}

/* The list of pages: Sys->r_no_5 is the cursor, 6 the exit. */
static void cs_option_01(void)
{
    unsigned short sw;

    switch (Sys->r_no_4) {
    case 0:
        Sys->r_no_4++;
        Sys->cnt_5 = 0;
        option_menu_init();
        break;
    case 1:
        if (!load_busy_ck()) {
            Sys->r_no_4++;
            Sys->cnt_0 = 20;
            Sys->cnt_6 = 0;
            screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_IN);
        }
        break;
    case 2:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            Sys->r_no_4++;
        }
        break;
    case 3:
        if (shot_ok_ck_no_snd()) {
            if (Sys->r_no_5 == 6) {
                cs_snd_can(0);
            exit:
                if (AutoSaveCheck()) {
                    AutoSaveInit(0);
                    Sys->r_no_3 = 3;
                } else {
                    Sys->cnt_0 = 31;
                    Sys->r_no_3 = 4;
                }
                break;
            }
            cs_snd_ok(0);
            Sys->r_no_4++;
            break;
        }
        if (Sys->cnt_0 == 0) {
            if (shot_ng_ck_no_snd()) {
                cs_snd_can(0);
                Sys->r_no_5 = 6;
                goto exit;
            }
            sw = op_swdata();
            if (sw & (KEY_UP | KEY_DOWN)) {
                Sys->cnt_0 = 8;
                cs_snd_cur3(0);
                if (sw & KEY_UP) {
                    Sys->r_no_5--;
                }
                if (sw & KEY_DOWN) {
                    Sys->r_no_5++;
                }
                Sys->r_no_5 = (Sys->r_no_5 + 7) % 7;
            }
        } else {
            Sys->cnt_0--;
        }
        break;
    case 4:
        Sys->r_no_4++;
        Sys->cnt_0 = 21;
        screen_fade_set(0xFF000000, 20, SCREEN_FADE_OUT);
        break;
    case 5:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            Sys->r_no_3 = 2;
            Sys->r_no_6 = 0;
        }
        break;
    }
}

/* the page the cursor chose */
static void cs_option_02(void)
{
    static void (*cs_option_02_jp[6])(void) = {
        game_option_move, button_config_move, sound_option_move, display_adjust_move, memorycard_option_move,
        history_option_move,
    };

    cs_option_02_jp[Sys->r_no_5]();
}

#pragma auto_inline on /* inlined in game_option_move */
void option_menu_return(void)
{
    Sys->cnt_6 = 1;
    Sys->r_no_3 = 1;
    Sys->r_no_4 = 0;
    Sys->r_no_7 = 0;
}
#pragma auto_inline reset

/* the page's settings back into the options */
static inline void restore_game_option(void)
{
    CS_Option_Work.nando = game_option_buff[0];
    CS_Option_Work.timer_level = game_option_buff[1];
    CS_Option_Work.round_1p = game_option_buff[2];
    CS_Option_Work.round_2p = game_option_buff[3];
    CS_Option_Work.damage_level = game_option_buff[4];
    CS_Option_Work.turbo_mode = game_option_buff[5];
    CS_Option_Work.quick_continue = game_option_buff[6];
    CS_Option_Work.vs_1p = game_option_buff[7];
    CS_Option_Work.vs_2p = game_option_buff[8];
    CS_Option_Work.analog_stick = game_option_buff[9];
}

/* The game options page: Sys->r_no_7 is the cursor, 10 the defaults and 11 the exit. */
static void game_option_move(void)
{
    unsigned short sw;

    switch (Sys->r_no_6) {
    case 0:
        Sys->r_no_6++;
        load_req_kill();
        Texture_Init();
        Work_init_all();
        bak_load_model();
        back_mdl_init(0);
        opt_load_model(2);
        cs_mdl_init(2);
        game_option_buff[0] = CS_Option_Work.nando;
        game_option_buff[1] = CS_Option_Work.timer_level;
        game_option_buff[2] = CS_Option_Work.round_1p;
        game_option_buff[3] = CS_Option_Work.round_2p;
        game_option_buff[4] = CS_Option_Work.damage_level;
        game_option_buff[5] = CS_Option_Work.turbo_mode;
        game_option_buff[6] = CS_Option_Work.quick_continue;
        game_option_buff[7] = CS_Option_Work.vs_1p;
        game_option_buff[8] = CS_Option_Work.vs_2p;
        game_option_buff[9] = CS_Option_Work.analog_stick;
        break;
    case 1:
        if (!load_busy_ck()) {
            Sys->r_no_6++;
            Sys->cnt_6 = 0;
            Sys->cnt_0 = 20;
            screen_fade_set(0xFF000000, Sys->cnt_0, SCREEN_FADE_IN);
        }
        break;
    case 2:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            Sys->r_no_6++;
            Sys->r_no_7 = 0;
            Sys->cnt_0 = 0;
        }
        break;
    case 3:
        if (shot_ok_ck_no_snd()) {
            if (Sys->r_no_7 == 11) {
                cs_snd_can(0);
            exit:
                restore_game_option();
                Sys->r_no_6 = 4;
                break;
            }
            if (Sys->r_no_7 == 10) {
                cs_snd_ok(0);
                game_option_buff[0] = option_init_tbl.nando;
                game_option_buff[1] = option_init_tbl.timer_level;
                game_option_buff[2] = option_init_tbl.round_1p;
                game_option_buff[3] = option_init_tbl.round_2p;
                game_option_buff[4] = option_init_tbl.damage_level;
                game_option_buff[5] = option_init_tbl.turbo_mode;
                game_option_buff[6] = option_init_tbl.quick_continue;
                game_option_buff[7] = option_init_tbl.vs_1p;
                game_option_buff[8] = option_init_tbl.vs_2p;
                game_option_buff[9] = option_init_tbl.analog_stick;
                restore_game_option();
                break;
            }
        }
        if (Sys->cnt_0 == 0) {
            if (shot_ng_ck_no_snd()) {
                cs_snd_can(0);
                Sys->r_no_7 = 11;
                goto exit;
            }
            sw = op_swdata();
            if (sw & (KEY_UP | KEY_DOWN)) {
                Sys->cnt_0 = 8;
                cs_snd_cur3(0);
                if (sw & KEY_UP) {
                    Sys->r_no_7--;
                } else if (sw & KEY_DOWN) {
                    Sys->r_no_7++;
                }
                Sys->r_no_7 = (Sys->r_no_7 + 12) % 12;
            } else if (sw & (KEY_LEFT | KEY_RIGHT)) {
                if (Sys->r_no_7 < 10) {
                    cs_snd_cur4(0);
                }
                if (sw & KEY_LEFT) {
                    game_option_buff[Sys->r_no_7]--;
                }
                if (sw & KEY_RIGHT) {
                    game_option_buff[Sys->r_no_7]++;
                }
                game_option_buff[Sys->r_no_7] =
                    (game_option_buff[Sys->r_no_7] + game_option_max[Sys->r_no_7]) % game_option_max[Sys->r_no_7];
                restore_game_option();
            }
        } else {
            Sys->cnt_0--;
        }
        break;
    case 4:
        Sys->r_no_6++;
        Sys->cnt_0 = 21;
        screen_fade_set(0xFF000000, 20, SCREEN_FADE_OUT);
        restore_game_option();
        break;
    case 5:
        Sys->cnt_0--;
        if (Sys->cnt_0 <= 0) {
            option_menu_return();
        }
        break;
    }
}

/* Saves the options if they changed. */
static void cs_option_03(void)
{
    if (!AutoSave()) {
        Sys->cnt_0 = 0;
        Sys->r_no_3 += 2;
    }
}

static void cs_option_04(void)
{
    if (Sys->cnt_0 == 31) {
        screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
        Sys->r_no_3++;
    }
    Sys->cnt_0--;
}

/* back to the mode menu */
static void cs_option_05(void)
{
    Sys->cnt_0--;
    if (Sys->cnt_0 <= 0) {
        Sys->r_no_1 = 0;
        Work_chain_init(5);
        Work_chain_init(3);
        demo_exit_sub();
    }
}

#pragma auto_inline on /* the pad checks and sounds are inlined in cs_option_01 and game_option_move */
int shot_ok_ck(void)
{
    int work = 0;

    if (Sys->cs_player_flag & 1) {
        if (joy_ok_ck_each(0)) {
            cs_snd_ok(0);
            work = 1;
        }
    }
    if (Sys->cs_player_flag & 2) {
        if (joy_ok_ck_each(1)) {
            cs_snd_ok(1);
            work = 1;
        }
    }
    return work;
}

int shot_ok_ck_no_snd(void)
{
    int work = 0;

    if (Sys->cs_player_flag & 1) {
        if (joy_ok_ck_each(0)) {
            work = 1;
        }
    }
    if (Sys->cs_player_flag & 2) {
        if (joy_ok_ck_each(1)) {
            work = 1;
        }
    }
    return work;
}

int shot_ng_ck(void)
{
    int work = 0;

    if (Sys->cs_player_flag & 1) {
        if (joy_cancel_ck_each(0)) {
            cs_snd_can(0);
            work = 1;
        }
    }
    if (Sys->cs_player_flag & 2) {
        if (joy_cancel_ck_each(1)) {
            cs_snd_can(1);
            work = 1;
        }
    }
    return work;
}

int shot_ng_ck_no_snd(void)
{
    int work = 0;

    if (Sys->cs_player_flag & 1) {
        if (joy_cancel_ck_each(0)) {
            work = 1;
        }
    }
    if (Sys->cs_player_flag & 2) {
        if (joy_cancel_ck_each(1)) {
            work = 1;
        }
    }
    return work;
}

unsigned short op_swdata(void)
{
    unsigned short sw_w = 0;

    if (Sys->cs_player_flag & 1) {
        sw_w |= Psw[0].repeat | Psw[0].on;
    }
    if (Sys->cs_player_flag & 2) {
        sw_w |= Psw[1].repeat | Psw[1].on;
    }
    return sw_w;
}

void cs_snd_cur(int pl)
{
    CpSnd_cm_sd_Req(0xA8, 8);
}

void cs_snd_cur2(int pl)
{
    CpSnd_cm_sd_Req(0xA8, 8);
}

void cs_snd_cur3(int pl)
{
    CpSnd_cm_sd_Req(0xA8, 8);
}

void cs_snd_cur4(int pl)
{
    CpSnd_cm_sd_Req(0xA8, 8);
}

void cs_snd_ok(int pl)
{
    CpSnd_cm_sd_Req(0xA9, 8);
}

void cs_snd_can(int pl)
{
    CpSnd_cm_sd_Req(0xBB, 8);
}
#pragma auto_inline reset
