/* The attract: the title, the ADX and Capcom logos, the opening movie, the ranking and computer-played fights in
   turn, until a player starts. */
#include "adxsub.h"
#include "arcade.h"
#include "camera.h"
#include "cs_menu.h"
#include "draw.h"
#include "flps2necfont.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "game.h"
#include "key.h"
#include "light.h"
#include "loader.h"
#include "main.h"
#include "movie.h"
#include "mtrans.h"
#include "nando.h"
#include "o_sub0.h"
#include "op_mode5.h"
#include "pause.h"
#include "player.h"
#include "q_sound.h"
#include "ranking.h"
#include "savesub.h"
#include "scrdisp.h"
#include "screen.h"
#include "sel.h"
#include "sound.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

char dm_insert_flag;      /* the coin message blinks: 1 shown */
char dm_insert_timer;     /* frames to the next blink of the coin message */
char title_cnt;           /* frames to the title's voice */
#ifndef TARGET_PS2
char start_pl_bit;        /* the player who pressed start in the attract: 1 the first, 2 the second */
#endif
static unsigned char movie_cnt;

static void demo_init(void);
static void demo_rank(void);
static void demo_demo(void);
static void demo_play(void);
static void demo_title(void);
static void demo_auto(void);
static void demo_adx(void);
static void demo_cap(void);
#ifndef TARGET_PS2
static void demo_wait(void);
#endif
static void demo_demo00(void);
static void demo_demo01(void);
static void demo_demo02(void);
static void demo_demo03(void);
static void demo_play00(void);
static void demo_play01(void);
static void demo_play02(void);
static void demo_cap00(void);
static void demo_cap01(void);
#ifdef TARGET_PS2
static void demo_cap02(void);
#endif
static void demo_adx00(void);
static void demo_adx01(void);
#ifdef TARGET_PS2
static void demo_adx02(void);
#endif
static void demo_title00(void);
static void demo_title01(void);
static void demo_title02(void);
#ifndef TARGET_PS2
static void demo_wait00(void);
static void demo_wait01(void);
static void demo_wait02(void);
#endif
static void draw_cap_logo(void);
static void draw_adx01(void);
static void draw_title(void);
static void draw_title2(void);
static void demo_insert_disp(void);
#ifdef TARGET_PS2
static void copyright_disp(void);
#endif

/* Leaves the attract for the game. */
static inline void demo_to_game(void)
{
    if (Sys->r_no_1 == 2) movie_exit();
    title_cnt = 60;
    Sys->game_status = PLAY_MENU;
    Sys->r_no_0 = 3;
    Sys->r_no_1 = Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = Sys->cnt_0 =
        Sys->cnt_1 = Sys->cnt_2 = Sys->cnt_3 = 0;
    sdAllSeOffN();
}

#ifdef TARGET_PS2
void MainDemo(void)
{
    static void (*main_demo_jmp[9])(void) = {
        demo_init, demo_rank, demo_demo, demo_rank, demo_play, demo_title, demo_auto, demo_adx, demo_cap,
    };

    main_demo_jmp[Sys->r_no_1]();
    Rnd();
    if (CS_SoftResetCheck(0)) {
        return;
    }
    if (Sys->game_status != PLAY_DEMO) {
        return;
    }
    /* start skips to the title, from all but the title itself and the logos */
    if ((Psw[0].on & KEY_START || Psw[1].on & KEY_START) && Sys->r_no_1 != 6 && Sys->r_no_1 != 7 &&
        Sys->r_no_1 != 5 && Sys->r_no_1 != 8) {
        if (Sys->r_no_1 == 2) {
            movie_exit();
        }
        if (Sys->r_no_1 == 7 || Sys->r_no_1 == 8) {
            if (load_busy_ck()) {
                return;
            }
        }
        sdAllSeOffN();
        CpSnd_pause_off();
        Sys->r_no_1 = 5;
        Sys->r_no_2 = 0;
        title_cnt = 60;
    }
}
#else
void MainDemo(void)
{
    static void (*main_demo_jmp[10])(void) = {
        demo_init, demo_rank, demo_demo, demo_rank, demo_play, demo_title, demo_auto, demo_adx, demo_cap, demo_wait,
    };

    main_demo_jmp[Sys->r_no_1]();
    Rnd();
    coin_ck();
    if (Sys->game_status != PLAY_DEMO) return;
    start_pl_bit = 0;
    if (credit_ck() == 1) demo_to_game();
    if (free_start_ck(0) == 1) start_pl_bit += 1;
    else if (free_start_ck(1) == 1) start_pl_bit += 2;
    if (start_pl_bit) demo_to_game();
}
#endif

static void demo_init(void)
{
    unsigned char vol;

    Sys->r_no_1++;
    Sys->r_no_2 = 0;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->game_status = PLAY_DEMO;
    Sys->slow_busy_flag = 0;
    Sys->no_attend_flag = 0;
    Sys->cs_mode_flag = HOME_ARCADE;
    Sys->demo_loop_cnt = 0;
    title_cnt = 0;
    if (!Sys->demo_init_load) Sys->demo_init_load = 1;
    if (Sys->next_demo_no) {
        Sys->r_no_1 = Sys->next_demo_no;
        if (Sys->next_demo_no == 3) Sys->demo_loop_cnt = 1;
        Sys->next_demo_no = 0;
    }
    memset(&SystemWork.stage, 0, 0x100);
    Work_init_all();
    CS_ResetStop = 0;
    CS_ConfigSet();
    dm_insert_flag = 1;
    dm_insert_timer = 20;
    camera_init(0);
    bg_set(0);
    light_set(0);
    Texture_Init();
    screen_init();
    load_req_kill();
    sdStreamStopN();
    switch (Sys->demo_sound) {
    case 0:
        vol = 127;
        break;
    case 1:
        vol = 64;
        break;
    case 2:
        vol = 0;
        break;
    }
#ifdef TARGET_PS2
    sdVolumeSet(vol);
#else
    sdVolumePause(vol);
#endif
    str_vol_demo();
    if (Sys->r_no_1 == 5) screen_fade_set(0xFF000000, 40, SCREEN_FADE_IN);
}

/* The opening movie. */
static void demo_demo(void)
{
    static void (*demo_demo_jmp[4])(void) = {demo_demo00, demo_demo01, demo_demo02, demo_demo03};

    demo_demo_jmp[Sys->r_no_2]();
    demo_insert_disp();
}

static void demo_demo00(void)
{
    if (screen_fade_ck()) return;
    Sys->r_no_2++;
    Work_init_all();
    Texture_Init();
    sdStreamStopN();
    sdAllSeOffN();
    Sys->cnt_0 = 600;
    movie_cnt = 0;
    movie_reset();
    movie_start(movie_cnt);
    movie_request(movie_cnt, 0);
    if (++movie_cnt == 16) movie_cnt = 0;
}

static void demo_demo01(void)
{
    if (movie_server()) {
        movie_draw();
        Sys->r_no_2++;
        screen_fade_set(0xFF000000, 20, SCREEN_FADE_IN);
    }
}

static void demo_demo02(void)
{
    if (movie_server()) movie_draw();
    if (movie_status_ck() == 3) {
        movie_exit();
        Sys->r_no_1 = 5;
        Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
        title_cnt = 60;
    }
}

static void demo_demo03(void)
{
    if (Sys->cnt_0 > 2) movie_draw2();
    if (Sys->cnt_0 == 2) movie_exit2(1);
    if (Sys->cnt_0 == 20) screen_fade_set(0xFF000000, 20, SCREEN_FADE_OUT);
    if (--Sys->cnt_0 == 0) {
        Sys->r_no_1 = 5;
        Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    }
}

/* A computer-played fight. */
static void demo_play(void)
{
    static void (*demo_play_jmp[3])(void) = {demo_play00, demo_play01, demo_play02};

    demo_play_jmp[Sys->r_no_2]();
    demo_insert_disp();
    GameTransSet(draw_title2);
}

static void demo_play00(void)
{
    int i;

    if (load_busy_ck()) return;
    CS_GameConfigSet();
    CS_PauseInit();
    Work_init_all();
    Texture_Init();
    camera_init(0);
    bg_set(0);
    sdStreamStopN();
    eft_load_model();
    pit_load_model2();
    logo_tex_set(2, 2);
    stg_scr_load();
    stg_scr_init();
    for (i = 0; i < 2; i++) {
        Player_work_init(i);
        player_work[i].now_pl_seq = 0;
        player_work[i].round_win_cnt = 0;
        player_work[i].keep_sp_gauge = 0;
        player_work[i].pl_id = i;
        player_work[i].pl_ism_flag = player_work[i].keep_pl_mode = Rnd() % 6;
        load_tex_player(&player_work[i]);
        flMeltTransInitialize(&pl_mt[player_work[i].pl_id]);
    }
    player_work[0].pl_flag = 1;
    player_work[1].pl_flag = 2;
    player_work[0].vs_player = &player_work[1];
    player_work[1].vs_player = &player_work[0];
    player_work[0].pl_enemy_flag = 1;
    player_work[1].pl_enemy_flag = 1;
    memset(&SystemWork.stage, 0, 0x100);
    round_work_init();
    Sys->pit_off_flag = 1;
    Sys->appear_skip = 1;
    Sys->nando1 = 7;
    Sys->round_timer0 = 0;
    Sys->win_player = -1;
    nando_init();
    sdStVoiceLoadN();
    sdPlVoiceLoadN();
    camera_init(1);
    light_set_stage();
    Sys->r_no_2++;
    Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    Sys->cnt_0 = 1800;
    PlDemoMove();
    screen_fade_set(0xFF000000, 30, SCREEN_FADE_IN);
}

static void demo_play01(void)
{
    PlDemoMove();
    if (--Sys->cnt_0 == 0) {
        Sys->r_no_2++;
        screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
        sdStreamFadeOutN(30);
    }
}

static void demo_play02(void)
{
    PlDemoMove();
    if (screen_fade_ck()) return;
    Sys->r_no_1 = Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    sdStreamStopN();
    sdAllSeOffN();
}

static void demo_rank(void)
{
    demo_insert_disp();
    Ranking_demo();
}

#ifdef TARGET_PS2
/* Sets up the menu background and starts loading the save. */
static inline void demo_auto00(void)
{
    load_req_kill();
    Texture_Init();
    Work_init_all();
    bak_load_model();
    opt_load_model(6);
    camera_init(3);
    bg_set(0);
    light_set(0);
    flfntInit();
    SaveInit(0, 2);
    Sys->r_no_2++;
    Sys->r_no_3 = 0;
}

static inline void demo_auto01(void)
{
    switch (Sys->r_no_3) {
    case 0:
        if (load_busy_ck()) {
            break;
        }
        Sys->r_no_3++;
        screen_fade_set(0xFF000000, 32, SCREEN_FADE_IN);
        back_mdl_init(0);
        cs_mdl_init(10);
        /* fall through */
    case 1:
        if (screen_fade_ck()) {
            break;
        }
        Sys->r_no_3++;
        /* fall through */
    case 2:
        if (SaveMove() == 1) {
            break;
        }
        Sys->r_no_2++;
        Sys->r_no_3 = 0;
        break;
    }
}

static inline void demo_auto02(void)
{
    switch (Sys->r_no_3) {
    case 0:
        Sys->r_no_3++;
        screen_fade_set(0xFF000000, 32, SCREEN_FADE_OUT);
        /* fall through */
    case 1:
        if (screen_fade_ck()) {
            break;
        }
        Sys->r_no_3++;
        break;
    case 2:
        Sys->r_no_1 = 7;
        Sys->r_no_2 = 0;
        if (Sys->analog_disable) {
            CS_Option_Work.analog_stick = 1;
        }
        break;
    }
}

/* The automatic load of the memory card's save, then on to the ADX logo. */
static void demo_auto(void)
{
    switch (Sys->r_no_2) {
    case 0:
        demo_auto00();
        break;
    case 1:
        demo_auto01();
        break;
    case 2:
        demo_auto02();
        break;
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}
#else
/* Emptied in this build: on to the ADX logo. */
static void demo_auto(void)
{
    Sys->r_no_1 = 7;
    Sys->r_no_2 = 0;
}
#endif

/* The Capcom logo. */
static void demo_cap(void)
{
#ifdef TARGET_PS2
    static void (*demo_cap_jmp[3])(void) = {demo_cap00, demo_cap01, demo_cap02};
#else
    static void (*demo_cap_jmp[2])(void) = {demo_cap00, demo_cap01};
#endif

    demo_cap_jmp[Sys->r_no_2]();
}

static void demo_cap00(void)
{
    Sys->r_no_2++;
    Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    Sys->cnt_0 = 300;
    Texture_Init();
    Work_init_all();
    bg_set(1);
    screen_init();
    screen_fade_set(0xFF000000, 30, SCREEN_FADE_IN);
}

static void draw_cap_logo(void)
{
    FLStrip strip;

    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    flReloadTexture(1, &SysCAP);
    flSetRenderState(FLRENDER_TEXSTAGE0, SysCAP);
    strip.x = 64;
    strip.w = 256;
    strip.y = 175;
    strip.h = 96;
    strip.c = 0xFFFFFFFF;
    strip.t1.u = 0;
    strip.t1.v = 48;
    strip.t2.u = 256;
    strip.t2.v = 144;
    flps0008(&strip);
    strip.x += 256;
    strip.t1.v = 145;
    strip.t2.v = 241;
    flps0008(&strip);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0);
}

#ifdef TARGET_PS2
/* Shows the logo, then waits for the loads to finish. */
static void demo_cap01(void)
{
    GameTransSet(draw_cap_logo);
    if (Sys->cnt_0 == 41) {
        screen_fade_set(0xFF000000, 40, SCREEN_FADE_OUT);
    }
    if (Sys->cnt_0 >= 0) {
        Sys->cnt_0--;
        return;
    }
    if (load_busy_ck()) {
        return;
    }
    Sys->r_no_2++;
}

static void demo_cap02(void)
{
    Sys->r_no_1 = 0;
    Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    Sys->next_demo_no = 2;
    bg_set(0);
    flReleaseTextureHandle(SysCAP);
}
#else
static void demo_cap01(void)
{
    GameTransSet(draw_cap_logo);
    if (Sys->cnt_0 == 41) screen_fade_set(0xFF000000, 40, SCREEN_FADE_OUT);
    if (--Sys->cnt_0 == 0) {
        Sys->r_no_1 = 0;
        Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
        Sys->next_demo_no = 2;
        bg_set(0);
    }
}
#endif

/* The ADX logo. */
static void demo_adx(void)
{
#ifdef TARGET_PS2
    static void (*demo_adx_jmp[3])(void) = {demo_adx00, demo_adx01, demo_adx02};
#else
    static void (*demo_adx_jmp[2])(void) = {demo_adx00, demo_adx01};
#endif

    demo_adx_jmp[Sys->r_no_2]();
}

static void demo_adx00(void)
{
    Sys->r_no_2++;
    Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    Sys->cnt_0 = 300;
#ifdef TARGET_PS2
    CS_InitLoad2();
#endif
    Texture_Init();
    Work_init_all();
    bg_set(0);
    screen_init();
    screen_fade_set(0xFF000000, 30, SCREEN_FADE_IN);
}

static void draw_adx01(void)
{
    FLStrip strip;

    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    flReloadTexture(1, &SysADX);
    flSetRenderState(FLRENDER_TEXSTAGE0, SysADX);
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

#ifdef TARGET_PS2
static void demo_adx01(void)
{
    GameTransSet(draw_adx01);
    if (Sys->cnt_0 == 40) {
        screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
    }
    if (--Sys->cnt_0 == 0) {
        Sys->r_no_2++;
    }
}

static void demo_adx02(void)
{
    Sys->r_no_1 = 8;
    Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    bg_set(0);
    flReleaseTextureHandle(SysADX);
}
#else
static void demo_adx01(void)
{
    GameTransSet(draw_adx01);
    if (Sys->cnt_0 == 40) screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
    if (--Sys->cnt_0 == 0) {
        Sys->r_no_1 = 8;
        Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
        bg_set(0);
    }
}
#endif

/* The title. */
static void demo_title(void)
{
    static void (*demo_title_jmp[3])(void) = {demo_title00, demo_title01, demo_title02};

    demo_title_jmp[Sys->r_no_2]();
    demo_insert_disp();
}

static void demo_title00(void)
{
    Sys->r_no_2++;
    Sys->cnt_0 = 1800;
    Sys->cs_mode_flag = HOME_ARCADE;
    CS_ResetStop = 0;
    load_req_kill();
    Texture_Init();
    Work_init_all();
    mkTexture(1, 1, 0);
    bak_load_model();
    sdStreamStopN();
    sdAllSeOffN();
    back_mdl_init(0);
    bg_set(0);
    if (ScreenWork.type == SCREEN_FADE_OUT) screen_fade_set(0xFF000000, 40, SCREEN_FADE_IN);
}

static void demo_title01(void)
{
    if (--Sys->cnt_0 < 0) {
        Sys->r_no_1 = 3;
        Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
        Sys->demo_loop_cnt = 1;
        Sys->demo_rank_type = 0;
        Sys->demo_rank_cnt = 0;
        Work_init_all();
        return;
    }
#ifdef TARGET_PS2
    /* start leaves for the menus; with two buttons held the press is ignored */
    if (!screen_fade_ck() && !CS_SoftResetCheck(0)) {
        if ((Psw[0].new & (KEY_MP | KEY_LK)) == (KEY_MP | KEY_LK)) {
            Psw[0].on &= ~KEY_START;
        }
        if ((Psw[1].new & (KEY_MP | KEY_LK)) == (KEY_MP | KEY_LK)) {
            Psw[1].on &= ~KEY_START;
        }
        if ((Psw[0].on | Psw[1].on) & KEY_START) {
            Sys->r_no_2++;
            Sys->cnt_0 = 10;
            sdStreamStopN();
            sdAllSeOffN();
            CreditSd(1);
            screen_fade_set(0xFF000000, 10, SCREEN_FADE_OUT);
        }
    }
#endif
#ifdef TARGET_US
    if (title_cnt && --title_cnt == 0) CpSnd_na_vo_Req(0x9F, 8); /* the US title's voice */
#else
    if (title_cnt && --title_cnt == 0) CpSnd_na_vo_Req(0x9E, 8);
#endif
    Work_move(6);
    GameTransSet(draw_dm00);
    GameTransSet(draw_title);
    copyright_disp();
}

static void demo_title02(void)
{
    if (--Sys->cnt_0 < 0) {
        Sys->game_status = PLAY_MENU;
        Sys->r_no_0 = 3;
        Sys->r_no_1 = Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = Sys->cnt_0 =
            Sys->cnt_1 = Sys->cnt_2 = Sys->cnt_3 = 0;
    }
    Work_move(6);
    GameTransSet(draw_dm00);
    GameTransSet(draw_title);
    copyright_disp();
}

static void draw_title(void)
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

/* The logo in a corner of the computer-played fights. */
static void draw_title2(void)
{
    FLStrip strip;

    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0x10000);
    flReloadTexture(1, &mem_tex[2]);
    flSetRenderState(FLRENDER_TEXSTAGE0, mem_tex[2]);
    strip.x = 32;
    strip.w = 128;
    strip.y = 340;
    strip.h = 128;
    strip.c = 0xFFFFFFFF;
    strip.t1.v = 0;
    strip.t1.u = 0;
    strip.t2.u = 128;
    strip.t2.v = 128;
    flps0008(&strip);
    flSetRenderState(FLRENDER_TEXTUREFILTER, 0);
}

/* Inlined in demo_title01 and demo_title02. */
#pragma auto_inline on
#ifdef TARGET_PS2
static void copyright_disp(void)
{
    GTrPrint(48, 0x170, 5, "^JCAPCOM CO., LTD. 2004,");
    GTrPrint(48, 0x180, 5, "^JCAPCOM U.S.A.,INC. 2004 ALL RIGHTS RESERVED.");
}
#else
void copyright_disp(void)
{
    if (Sys->country_flag == 1) {
        GTrPrint(24, 0x170, 5, "^JCAPCOM CO., LTD. 2001,2002");
        GTrPrint(24, 0x180, 5, "^JCAPCOM U.S.A.,INC. 2001,2002 ALL RIGHTS RESERVED.");
    } else {
        GTrPrint(48, 0x180, 5, "^JCAPCOM CO., LTD. 2004 ALL RIGHTS RESERVED.");
    }
}
#endif

/* Blinks the coin message. */
static void demo_insert_disp(void)
{
    dm_insert_timer--;
    if (dm_insert_timer == 0) {
        dm_insert_flag = 1 - dm_insert_flag;
        if (dm_insert_flag == 0) dm_insert_timer = 15;
        else dm_insert_timer = 20;
    }
#ifdef TARGET_PS2
    if (dm_insert_flag == 1) {
        GTrPrint(194, 336, 9, "PRESS START BUTTON");
    }
#else
    if (dm_insert_flag == 1) insert_disp();
#endif
}
#pragma auto_inline reset

#ifndef TARGET_PS2
/* A coin in: the game starts. */
static void demo_wait(void)
{
    static void (*attract_coin_jmp[3])(void) = {demo_wait00, demo_wait01, demo_wait02};

    attract_coin_jmp[Sys->r_no_2]();
}

static void demo_wait00(void)
{
    Sys->r_no_2++;
    Sys->cs_mode_flag = HOME_ARCADE;
    CS_ResetStop = 0;
    load_req_kill();
    sdStreamStopN();
    sdAllSeOffN();
}

static void demo_wait01(void)
{
    Sys->r_no_2++;
    Sys->cnt_0 = 5;
    sdStreamStopN();
    sdAllSeOffN();
    CreditSd(1);
}

static void demo_wait02(void)
{
    if (--Sys->cnt_0 < 0) {
        Sys->game_status = PLAY_MENU;
        Sys->r_no_0 = 3;
        Sys->r_no_1 = Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = Sys->cnt_0 =
            Sys->cnt_1 = Sys->cnt_2 = Sys->cnt_3 = 0;
    }
}
#endif

void GameEntrance(int pl_bit)
{
    int ix;

    if (Sys->event_flag) pl_bit = 3;
    Sys->player_flag = pl_bit;
    Sys->sanka_flag = pl_bit;
    Sys->game_status = PLAY_GAME;
    for (ix = 0; ix < 2; ix++) Player_work_init_sys(ix);
    if (Sys->player_flag & 1) player_work[0].pl_r_no_0 = 1;
    if (Sys->player_flag & 2) player_work[1].pl_r_no_0 = 1;
    player_work[0].pl_flag = 1;
    player_work[1].pl_flag = 2;
    Sys->r_no_0 = 2;
    Sys->r_no_1 = Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = Sys->cnt_0 =
        Sys->cnt_1 = Sys->cnt_2 = Sys->cnt_3 = 0;
#ifdef TARGET_PS2
    AutoSaveKeep();
#endif
}

void play_demo_work_set(void)
{
    static unsigned char demo_1p_pl_type[10] = {0x00, 0x04, 0x1A, 0x2C, 0x1F, 0x19, 0x11, 0x1D, 0x12, 0x0B};
    static unsigned char demo_2p_pl_type[10] = {0x03, 0x0A, 0x02, 0x1B, 0x16, 0x18, 0x10, 0x1C, 0x14, 0x13};
    unsigned char pl_buff;
    int i;

    stage_type = Rnd() % 6;
    Player_work_init_sys(0);
    pl_buff = demo_1p_pl_type[Rnd() % 10];
    player_work[0].pl_type_buff = pl_buff;
    player_work[0].pl_color_buff = 0;
    Player_work_init_sys(1);
    pl_buff = demo_2p_pl_type[Rnd() % 10];
    player_work[1].pl_type_buff = pl_buff;
    player_work[1].pl_color_buff = 1;
    for (i = 0; i < 2; i++) {
        int j;

        player_work[i].keep_pl_num = 1;
        for (j = 0; j < 4; j++) player_work[i].keep_pl_col[j] = player_work[i].keep_pl_type[j] = -1;
        player_work[i].keep_pl_type[0] = player_work[i].pl_type_buff;
        player_work[i].keep_pl_col[0] = player_work[i].pl_color_buff;
    }
    plt_init();
}
