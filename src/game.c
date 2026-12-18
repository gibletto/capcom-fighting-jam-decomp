/* The fight scene: a stage's setup, each round's start, fight, score and the choice of fighter for the next,
   and where the game goes after a stage. */
#include "adxsub.h"
#include "camera.h"
#include "check.h"
#include "clear.h"
#include "cs_mode3.h"
#include "demo.h"
#include "draw.h"
#include "emsub1.h"
#include "flps2necfont.h"
#include "game.h"
#include "here.h"
#include "key.h"
#include "light.h"
#include "loader.h"
#include "main.h"
#include "mtrans.h"
#include "nando.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "pause.h"
#include "pit.h"
#include "player.h"
#include "q_sound.h"
#include "scrdisp.h"
#include "screen.h"
#include "scroll.h"
#include "sel.h"
#include "sign.h"
#include "sound.h"
#include "stdio.h"
#include "stg_tbl.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "win.h"
#include "work.h"

#pragma inline_depth(4)
static void stage_init(void);
static void start_demo(void);
static void game_body(void);
static void clear_demo(void);
static void boss_demo(void);
static void replay_save(void);
static void rival_demo(void);
static void replay_resave(void);
static void body_load(void);
static void body_init(void);
static void body_sync(void);
static void body_round(void);
static void body_main(void);
static void body_wait(void);
static void body_score(void);
static void body_select(void);
static void body_exit(void);
static void ending_set(void);
#ifndef TARGET_PS2
static void turbo_init(void);
#endif
static void game_move_sub(void);
static void game_round_end_ck(void);
static void game_round_next(void);
static void pl_hp_recover(void);
static short recover_hp_calc_s(PLW *plw);
static void stage_clr_check(PLW *p1, PLW *p2);
static void suv_disp_timer(void);
static void training_check(void);

/* the frames of the clock's count, by the time speed setting */
short round_timer_tbl[4] = {79, 59, 49, 39};
/* the round's time, by its setting; 3 has none */
static short round_timer_type_tbl[4] = {30, 60, 99, 99};
/* the rounds of a match, by the round setting */
static char round_cont_tbl[3] = {1, 3, 5};

ODER_WORK ow[2];
char oder_flag[2];
char pl_type_1p;
char pl_type_2p;
char pl_load_req[2];
#ifdef TARGET_PS2
char result_flag; /* what the file menu follows: ToFileSelect's flag */
#endif

void GameMainMove(void)
{
    static void (*game_main_jmp[8])(void) = {
        stage_init, start_demo, game_body, clear_demo, boss_demo, replay_save, rival_demo, replay_resave,
    };

    if (Sys->sanka_flag && Sys->r_no_3 != 3) HereDemoMain();
    game_main_jmp[Sys->r_no_3]();
    if (Sys->sanka_flag && Sys->r_no_3 != 3) {
        Work_move(9);
        GameTransSet(draw_here);
    }
}

static void rival_demo(void)
{
    Sys->r_no_3 = 1;
}

static void stage_init(void)
{
    char i;

    Sys->r_no_3++;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Replay_stop();
    Sys->no_attend_flag = 1;
    Sys->entry_buff = Sys->entry_flag;
    Sys->stage_clr_flag = 0;
    Sys->vs_flag = 0;
    Sys->round = 0;
    Sys->final_round_flag = 0;
    if (Sys->boss_mode_flag) Sys->nando1 = Sys->nando0;
    Sys->boss_mode_flag = 0;
    Sys->boss_set_flag = 0;
    Sys->turbo_speed = 0;
    if (Sys->turbo_mode == 1) Sys->turbo_speed = 3;
    if (Sys->turbo_mode == 2) Sys->turbo_speed = 5;
    if (Sys->turbo_mode == 3) Sys->turbo_speed = 6;
    if (Sys->turbo_mode == 4) Sys->turbo_speed = 7;
    Sys->win_player = -1;
    round_work_init();
    player_work[0].pl_enemy_flag = 1;
    player_work[1].pl_enemy_flag = 1;
    player_work[0].recover_damage = 0;
    player_work[1].recover_damage = 0;
    if (Sys->entry_flag == 3 || Sys->event_flag) {
        Sys->vs_flag = 1;
    } else if (Sys->cs_mode_flag == HOME_ARCADE) {
        i = Sys->entry_flag == 1 ? 0 : 1;
        Sys->stage = player_work[i].my_stage_num;
        if (player_work[i].pl_boss_mode) Sys->boss_mode_flag = 1;
    } else {
        i = Sys->entry_flag == 1 ? 0 : 1;
        Sys->stage = player_work[i].my_stage_num;
    }
    if (Sys->cs_mode_flag == HOME_VERSUS) {
        Sys->vs_flag = 1;
        Sys->entry_flag = Sys->player_flag;
    }
    if (Sys->cs_mode_flag == HOME_TRAINING) {
        Sys->vs_flag = 1;
        if (CS_Train_Work.dummy[1] != 3) {
            player_work[0].pl_enemy_flag = 0;
            player_work[1].pl_enemy_flag = 0;
        } else {
            Sys->entry_flag = Sys->player_flag;
        }
    }
    if (Sys->entry_flag & 1) player_work[0].pl_enemy_flag = 0;
    if (Sys->entry_flag & 2) player_work[1].pl_enemy_flag = 0;
    if (Sys->cs_mode_flag == HOME_VERSUS) {
        if (CS_Option_Work.vs_1p) player_work[0].pl_enemy_flag = 1;
        if (CS_Option_Work.vs_2p) player_work[1].pl_enemy_flag = 1;
    }
    if ((Sys->cs_mode_flag == HOME_ARCADE || Sys->cs_mode_flag == HOME_VERSUS) && Sys->battle_type == 1) {
        if (Sys->vs_flag == 0) {
            Sys->round_mode = CS_Option_Work.round_1p + 1;
        } else {
            Sys->round_mode = CS_Option_Work.round_2p + 1;
        }
    }
    player_work[0].score = player_work[0].total_score;
    player_work[1].score = player_work[1].total_score;
    stage_nando();
    bg_set(0);
    em_init_yu();
    if (Sys->boss_mode_flag) {
        Sys->nando1 = 7;
        nando_init();
    }
    for (i = 0; i < 2; i++) {
        player_work[i].now_pl_seq = 0;
        player_work[i].round_win_cnt = 0;
        memset(&ow[i], 0, sizeof(ODER_WORK));
        oder_flag[0] = 0;
        oder_flag[1] = 0;
        player_work[i].keep_pl_win[0] = 0;
        player_work[i].keep_pl_win[1] = 0;
        player_work[i].keep_pl_win[2] = 0;
        player_work[i].keep_sp_gauge = 0;
        player_work[i].keep_war_level[0] = 0;
        player_work[i].keep_war_level[1] = 0;
        player_work[i].war_level = 0;
        if (player_work[i].keep_pl_type[0] != player_work[i].pl_type_buff) ow[i].oder = 1;
    }
    if (Sys->vs_flag) {
        Sys->fix_mode = round_cont_tbl[Sys->round_vs];
    } else {
        Sys->fix_mode = round_cont_tbl[Sys->round_1p];
    }
    Sys->bonus_total = 0;
    Sys->bonus_timer = 0;
    Sys->bonus_vital = 0;
}

/* 0xff when the other side already has fighter chr in colour col */
static inline unsigned char pl_color_ck(int side, int chr, int col)
{
    int other = side ^ 1;
    int i;

    for (i = 0; i < 2; i++) {
        if (player_work[other].keep_pl_type[i] == chr && player_work[other].keep_pl_col[i] == col) return 0xFF;
    }
    return 0;
}

/* the colour of side's fighter no: the second when the other side has the same fighter in the first */
static inline unsigned char Pl_color_set(int side, int no)
{
    int chr;
    int col;

    if ((chr = player_work[side].keep_pl_type[no]) == -1) return 0;
    col = 0;
    if (pl_color_ck(side, chr, col)) col ^= 1;
    return col;
}

static void start_demo(void)
{
    PLW *plw;

    if (Sys->here_busy_flag && Sys->r_no_4) return;
    if (load_busy_ck()) return;
    if (!Sys->reload_flag) Texture_Init();
    Work_init_all();
    camera_init(0);
    bg_set(0);
    light_set(0);
    sdStVoiceLoadN();
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->cnt_3 = 0;
    Sys->cnt_4 = 0;
    Sys->cnt_5 = 0;
    Sys->cnt_6 = 0;
    Sys->cnt_7 = 0;
    Sys->no_attend_flag = 1;
    CpSnd_na_vo_Req(0x7B, 8);
    Sys->boss_demo_flag = 0;
    if (Sys->cs_mode_flag != HOME_TRAINING) {
        plw = &player_work[0];
        if (!(Sys->entry_flag & 1)) plw->keep_pl_col[ow[0].oder] = Pl_color_set(plw->pl_id, ow[0].oder);
        plw->pl_type_buff = plw->keep_pl_type[ow[0].oder];
        plw->pl_color_buff = plw->keep_pl_col[ow[0].oder];
        plw->pl_new_type = plw->pl_new_buff[ow[0].oder];
        memset(&ow[0], 0, sizeof(ODER_WORK));
        oder_flag[0] = 0;
        plw = &player_work[1];
        if (!(Sys->entry_flag & 2)) plw->keep_pl_col[ow[1].oder] = Pl_color_set(plw->pl_id, ow[1].oder);
        plw->pl_type_buff = plw->keep_pl_type[ow[1].oder];
        plw->pl_color_buff = plw->keep_pl_col[ow[1].oder];
        plw->pl_new_type = plw->pl_new_buff[ow[1].oder];
        memset(&ow[1], 0, sizeof(ODER_WORK));
        oder_flag[1] = 0;
    }
    Sys->r_no_3++;
    Sys->r_no_4 = 0;
}

static void game_body(void)
{
    static void (*game_body_jmp[9])(void) = {
        body_load, body_init, body_sync, body_round, body_main, body_wait, body_score, body_select, body_exit,
    };

    game_body_jmp[Sys->r_no_4]();
#ifdef TARGET_EU
    if (!Sys->slow_busy_flag && !Pal_turbo) plt_move(); /* not in PAL's second run */
#else
    if (!Sys->slow_busy_flag) plt_move();
#endif
}

static void body_load(void)
{
    int i;

    if (load_busy_ck()) return;
    if (screen_fade_ck()) return;
    Sys->r_no_4++;
    Sys->no_attend_flag = 1;
    Sys->game_demo_flag = 1;
    if (!Sys->reload_flag) Texture_Init();
    Work_init_all();
    camera_init(0);
    bg_set(0);
    light_set_stage();
    flfntInit();
    for (i = 0; i < 2; i++) {
        Player_work_init(i);
        if (Sys->back_load_flag) {
            load_tex_player(&player_work[i]);
        } else {
            load_player(&player_work[i]);
        }
        player_work[i].damage_new = player_work[i].damage_max;
        player_work[i].damage_old = player_work[i].damage_max;
    }
    if (Sys->cs_mode_flag == HOME_VERSUS) {
        Replay_record();
    } else if (Sys->cs_mode_flag == HOME_REPLAY) {
        Replay_play_start();
    }
    if (ScreenWork.type == SCREEN_FADE_OUT) {
        screen_fade_set(-1, 180, SCREEN_FADE_IN);
    } else if (ScreenWork.type == SCREEN_WIPE_OUT_B) {
        screen_fade_set(-1, 25, SCREEN_WIPE_IN_B);
    } else {
        screen_fade_set(0xFF000000, 30, SCREEN_WIPE_IN_A);
    }
    if (!Sys->round) {
        if (Sys->battle_type == 1) {
            if (player_work[0].round_win_cnt + player_work[1].round_win_cnt == Sys->round_mode * 2 - 2) {
                Sys->final_round_flag = 1;
            }
        } else if (Sys->round == Sys->fix_mode - 1) {
            Sys->final_round_flag = 1;
        }
    }
    if (!Sys->reload_flag) {
        stg_scr_load();
        if (Sys->cs_mode_flag == HOME_ARCADE) {
            eft_load_model2();
            pit_load_model3();
        } else {
            eft_load_model();
            pit_load_model();
        }
    } else {
        load_pit_face(3, player_work[0].pl_new_type);
        load_pit_face(4, player_work[1].pl_new_type);
    }
    pl_type_1p = player_work[0].pl_type_buff;
    pl_type_2p = player_work[1].pl_type_buff;
    pl_load_req[0] = 0;
    pl_load_req[1] = 0;
    sdPlVoiceLoadN();
}

static inline void round_timer_set(void)
{
    Sys->round_timer1 = round_timer_tbl[Sys->timer_level];
}

static inline void round_timer_type_set(void)
{
    Sys->round_timer0 = round_timer_type_tbl[Sys->timer_type];
}

static void body_init(void)
{
    Sys->r_no_4++;
    Sys->no_attend_flag = 1;
    Sys->game_demo_flag = 1;
    Sys->score_wait = 0;
    Sys->reload_flag = 0;
    round_work_init();
    plt_init();
    CS_PauseInit();
    round_timer_type_set();
    round_timer_set();
    if (Sys->timer_type < 2) Sys->round_timer1 = 0;
    Work_chain_init(0);
    Work_chain_init(1);
    Work_chain_init(2);
    Work_chain_init(3);
    Work_chain_init(4);
    Work_chain_init(5);
    Work_chain_init(6);
    Work_chain_init(9);
    Hitck_init();
    Player_work_init(0);
    Player_work_init(1);
    WorkStackClear();
    camera_init(1);
    light_set_stage();
    ScrollInit();
    stg_scr_init();
    PitInit();
    PullSign();
    round_nando();
    flfntInit();
}

static void body_sync(void)
{
    Sys->r_no_4++;
    Sys->r_no_5 = 0;
    Sys->no_attend_flag = 0;
    Sys->game_timer = 0;
    Sys->finish_status = 0;
    Sys->back_load_flag = 0;
#ifdef TARGET_PS2
    if (Sys->cs_mode_flag == HOME_TRAINING) {
        Sys->appear_skip = 1;
        TrainingWorkSet();
    }
#else
    if (Sys->cs_mode_flag == HOME_TRAINING) Sys->appear_skip = 1;
#endif
}

/* the work lists sorted for drawing */
static inline void game_sort_sub(void)
{
    WorkStackClear();
    Player_trans();
    Hitck_trans(0x80);
    Work_trans(0);
    Work_trans(1);
    Work_trans(2);
    Work_trans(3);
    Work_trans(4);
    WorkStackSort();
}

static void body_round(void)
{
    unsigned char pl;

    if (!Sys->here_busy_flag) {
#ifndef TARGET_PS2
        Sys->bgm_type_1p[0] = 0;
        Sys->bgm_type_1p[1] = 0;
        Sys->bgm_type_vs[0] = 0;
        Sys->bgm_type_vs[1] = 0;
#endif
        switch (Sys->r_no_5) {
        case 0:
            Sys->r_no_5++;
            player_work[0].in_screen = 1;
            player_work[1].in_screen = 1;
            player_work[0].appear_wait = 0;
            player_work[1].appear_wait = 0;
            if (Sys->cs_mode_flag == HOME_ARCADE && Sys->entry_flag && Sys->stage == 7 && !Sys->vs_flag && !Sys->round) {
                if (Sys->entry_flag & 1) {
                    player_work[1].appear_wait = 1;
                } else {
                    player_work[0].appear_wait = 1;
                }
            }
            sdRequestEnableN();
            if (Sys->cs_mode_flag == HOME_ARCADE) {
                if (Sys->entry_flag && !Sys->vs_flag) {
                    if (Sys->stage == 3) {
                        CpSnd_stream_play(0x19);
                    } else {
                        pl = !(Sys->entry_flag & 1);
                        if (Sys->bgm_type_1p[pl]) {
                            CpSnd_stream_play(player_work[pl ^ 1].pl_new_type + 0x1F);
                        } else if (Sys->stage == 7) {
                            CpSnd_stream_play(0x12);
                        } else {
                            CpSnd_stream_play(stage_type + 9);
                        }
                    }
                } else if (Sys->bgm_type_vs[0] || Sys->bgm_type_vs[1]) {
                    pl = !Sys->bgm_type_vs[0];
                    CpSnd_stream_play(player_work[pl].pl_new_type + 0x1F);
                } else {
                    CpSnd_stream_play(stage_type + 9);
                }
            } else {
                CpSnd_stream_play(stage_type + 9);
            }
            Sys->cnt_3 = 0;
            break;
        case 1:
            if (Sys->cs_mode_flag == HOME_ARCADE) {
                if (Sys->entry_flag && Sys->stage == 7 && !Sys->vs_flag) {
                    if (!screen_fade_ck()) {
                        player_work[0].appear_wait = 0;
                        player_work[1].appear_wait = 0;
                        Sys->r_no_5++;
                    }
                } else {
                    Sys->r_no_5++;
                }
            } else {
                Sys->r_no_5++;
            }
            break;
        case 2:
            if (!player_work[0].pl_appear_end && !player_work[1].pl_appear_end) {
                Sys->r_no_5++;
                Sys->cnt_3 = 120;
                round_set();
                Sys->cnt_3 = 120;
            }
            break;
        case 3:
            pl_hp_recover();
            if (--Sys->cnt_3) break;
            Sys->r_no_5++;
            Sys->cnt_3 = 30;
            /* fall through */
        case 4:
            pl_hp_recover();
            if (--Sys->cnt_3 == 0) {
                Sys->r_no_4++;
                Sys->r_no_5 = 0;
                Sys->game_demo_flag = 0;
            }
            break;
        }
        training_check();
        game_move_sub();
        game_sort_sub();
    }
    GameTransSet(draw_game);
}

/* turbo_flag asks for a second frame of the fight every turbo_cnt2 frames */
static inline void turbo_check(void)
{
    Sys->turbo_flag = 0;
    Sys->first_flag = 1;
    if (Sys->turbo_speed && --Sys->turbo_count == 0) {
        Sys->turbo_count = Sys->turbo_cnt2;
        Sys->turbo_flag = 1;
        Sys->first_flag = 0;
    }
}

static void body_main(void)
{
    if (!Sys->here_busy_flag) {
#ifdef TARGET_PS2
        if (!Sys->round_clr_flag) {
            CS_PauseCheck();
        }
#endif
        if (CS_Pause_Work.pause_flag) {
            CS_PauseMove();
            if (!CS_Pause_Work.pause_flag) {
                return;
            }
            if (SystemSleep) {
                return;
            }
            if (Sys->cs_mode_flag == HOME_SURVIVAL) {
                suv_disp_timer();
            }
            if (CS_Pause_Work.auto_save_flag) {
                GameTransSet(draw_dm00);
                return;
            }
            if (CS_Pause_Work.pause_flag || !Sys->r_no_4) {
                GameTransSet(draw_game);
                return;
            }
        }
        Sys->game_timer++;
        if (++Sys->stage_timer > 0xFFFFFFF0) {
            Sys->stage_timer = 0xFFFFFFF0;
        }
        turbo_check();
    /* turbo runs the frame's game moves twice */
    again:
        training_check();
        game_round_end_ck();
        if (Sys->round_clr_flag) {
            Sys->r_no_4++;
            Sys->r_no_5 = 0;
            Sys->r_no_6 = 0;
            Sys->r_no_7 = 0;
            Sys->cnt_4 = 300;
            Sys->cnt_5 = 1800;
            Sys->no_attend_flag = 1;
            Sys->game_demo_flag = 1;
            Sys->ko_na_request = 0;
            game_round_next();
            result_set(Sys->ko_status);
        }
        nando_move();
        game_move_sub();
        if (Sys->turbo_flag && !Sys->round_clr_flag) {
            Sys->turbo_flag = 0;
            Sys->first_flag = 1;
#ifdef TARGET_EU
            Pal_turbo = 0; /* turbo's second run is PAL's too */
#endif
            goto again;
        }
        game_sort_sub();
        akebono_pull();
    }
    GameTransSet(draw_game);
}

static void body_wait(void)
{
    PLW *pw;

    if (!akebono_move()) {
        if (!Sys->slow_busy_flag) {
            if (Sys->cnt_4) Sys->cnt_4--;
            if (Sys->cnt_5) Sys->cnt_5--;
            if (!Sys->slow_timer0 && !Sys->ko_na_request) Sys->ko_na_request = 1;
        }
        if (next_score_ck() || !Sys->cnt_5) {
            Sys->r_no_4++;
            Sys->r_no_5 = 0;
            Sys->cnt_7 = 1;
            if (!Sys->stage_clr_flag) {
                if (Sys->win_player == -1) {
                    Sys->cnt_4 = 160;
                } else {
                    pw = &player_work[Sys->win_player];
                    if (pw->damage_new != pw->damage_max) {
                        Sys->cnt_4 = 160;
                    } else {
                        Sys->cnt_4 = 220;
                    }
                }
            } else {
                Sys->cnt_4 = 300;
            }
            Sys->cnt_6 = 16;
            Sys->cnt_4 += Sys->cnt_6;
            if (Sys->stage_clr_flag) {
                if (Sys->cs_mode_flag == HOME_SURVIVAL) {
                    if (Sys->stage > 46 && !Sys->battle_type && Sys->entry_flag) {
                        Sys->next_ending = 1;
                        Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
                        Sys->end_pl_id = Sys->win_player;
                    }
                } else {
                    BossBattleCheck();
                }
            }
            Sys->boss_set_flag = 0;
        }
    }
    game_move_sub();
    game_sort_sub();
    GameTransSet(draw_game);
}

static inline void easy_boss_sel(void)
{
    Sys->boss_set_flag = 0;
}

static void body_score(void)
{
    PLW *pw;
    int ctr;

    switch (Sys->r_no_5) {
    case 0:
        Sys->r_no_5++;
        Sys->cnt_5 = 180;
        if (!Sys->vs_flag && Sys->win_player != -1) {
            pw = &player_work[Sys->win_player];
            if (!pw->pl_enemy_flag) {
                Sys->bonus_timer += Sys->round_timer0 * 300;
                Sys->bonus_vital += pw->damage_new * 100 / pw->damage_max * 100;
                if (pw->damage_new == pw->damage_max) Sys->bonus_vital += 20000;
                Sys->complete_cnt = pw->complete_cnt;
            }
        }
        if (Sys->cs_mode_flag == HOME_SURVIVAL) {
            for (ctr = 0; ctr < 2; ctr++) {
                player_work[ctr].keep_sp_gauge = player_work[ctr].sp_gauge;
                if (Sys->win_player == ctr) {
                    player_work[ctr].pl_demo_bit |= 16;
                    player_work[ctr].recover_damage = recover_hp_calc_s(&player_work[ctr]);
                    player_work[ctr].keep_damage_new = player_work[ctr].damage_new + player_work[ctr].recover_damage;
                    if (player_work[ctr].keep_damage_new > player_work[ctr].damage_max) {
                        player_work[ctr].recover_damage = player_work[ctr].damage_max - player_work[ctr].damage_new;
                        player_work[ctr].keep_damage_new = player_work[ctr].damage_max;
                    }
                } else {
                    player_work[ctr].pl_demo_bit &= ~16;
                    player_work[ctr].keep_damage_new = player_work[ctr].damage_max;
                    player_work[ctr].recover_damage = 0;
                    player_work[ctr].keep_sp_gauge = 0;
                }
            }
        }
        easy_boss_sel();
        break;
    case 1:
        Sys->cnt_4--;
        if (--Sys->cnt_6 <= 0) Sys->r_no_5++;
        easy_boss_sel();
        break;
    case 2:
        if (--Sys->cnt_4 == 150) {
            Sys->r_no_5++;
            if (Sys->win_player != -1) {
                pw = &player_work[Sys->win_player];
                if (pw->damage_new == pw->damage_max) {
                    demo_com_set(12);
                    if (!Sys->vs_flag && !pw->pl_enemy_flag) {
                        pw->perfect_cnt++;
                        if (pw->perfect_cnt > 99) pw->perfect_cnt = 99;
                    }
                }
            }
        }
        easy_boss_sel();
        break;
    case 3:
        if (Sys->cnt_4 == 140) Sys->r_no_5++;
        Sys->cnt_4--;
        easy_boss_sel();
        break;
    case 4:
        Sys->cnt_4 = 60;
        Sys->r_no_5++;
        easy_boss_sel();
        break;
    case 5:
        if (Sys->cs_mode_flag == HOME_SURVIVAL) pl_hp_recover();
        Sys->cnt_5--;
        if (Sys->score_wait == 3 || Sys->cnt_5 < 0) {
            Sys->r_no_5++;
            if (!Sys->vs_flag && Sys->stage_clr_flag && Sys->win_player != -1) {
                pw = &player_work[Sys->win_player];
                if (!pw->pl_enemy_flag) Sys->cnt_4 = 300;
            }
        }
        easy_boss_sel();
        break;
    case 6:
        if (Sys->cs_mode_flag == HOME_SURVIVAL) pl_hp_recover();
        if (Sys->cnt_4 == 180 && !Sys->vs_flag && Sys->stage_clr_flag && Sys->win_player != -1) {
            pw = &player_work[Sys->win_player];
            if (!pw->pl_enemy_flag) {
                bonus_set_init();
                pw->score += Sys->bonus_total;
            }
        }
        if (--Sys->cnt_4 < 0) {
            Sys->r_no_5++;
            if (!(!Sys->entry_flag && Sys->stage_clr_flag && Sys->win_player == -1) || Sys->cs_mode_flag == HOME_SURVIVAL) {
                if (Sys->next_ending || Sys->boss_demo_flag) {
                    if (Sys->next_ending) {
                        screen_fade_set(0xFF000000, 30, SCREEN_FADE_OUT);
                        sdStreamFadeOutN(30);
                    }
                }
            }
            if (Sys->stage_clr_flag) {
                sdStreamFadeOutN(32);
                if (Sys->cs_mode_flag) screen_fade_set(0xFF000000, 32, SCREEN_FADE_OUT);
            }
        }
        break;
    case 7:
        if (Sys->cs_mode_flag == HOME_SURVIVAL) pl_hp_recover();
        if (--Sys->cnt_4 < 0) {
            if (Sys->cs_mode_flag == HOME_VERSUS) {
                Replay_record_pause();
            } else if (Sys->cs_mode_flag == HOME_REPLAY) {
                Replay_play_pause();
            }
            Sys->r_no_4++;
        }
        break;
    }
    game_move_sub();
    game_sort_sub();
    GameTransSet(draw_game);
}

static void body_select(void)
{
    unsigned char i;
#ifdef TARGET_PS2
    unsigned char pl;
#endif
    PLW *pw;

    if (Sys->stage_clr_flag) {
        Sys->r_no_4++;
    } else {
        switch (Sys->cs_mode_flag) {
        case HOME_ARCADE:
        case HOME_VERSUS:
            for (i = 0; i < 2; i++) {
                pw = &player_work[i];
                switch (ow[i].r_no) {
                case 0:
                    ow[i].time = 360;
                    ow[i].r_no++;
                    break;
                case 1:
                    if (pw->pl_enemy_flag) {
                        ow[i].r_no++;
                        if (pw->keep_pl_type[1] < 0) {
                            ow[i].oder = 0;
                        } else if (!(Rnd() & 3)) {
                            ow[i].oder = Rnd() & 1;
                        } else if (pw->pl_new_type != pw->pl_new_buff[0]) {
                            ow[i].oder = 0;
                        } else {
                            ow[i].oder = 1;
                        }
                    } else if (--ow[i].time) {
                        if (ow[i].time < 300) {
                            if (sys_PP_check(pw)) {
                                ow[i].oder = 0;
                                ow[i].r_no++;
                                CpSnd_cm_sd_Req(0xA9, 8);
                            } else if (sys_KK_check(pw)) {
                                ow[i].oder = 1;
                                ow[i].r_no++;
                                CpSnd_cm_sd_Req(0xA9, 8);
                            }
                        }
                    } else {
                        ow[i].r_no++;
                        if (pw->pl_new_type != pw->pl_new_buff[0]) {
                            ow[i].oder = 0;
                        } else {
                            ow[i].oder = 1;
                        }
                    }
                    break;
                case 2:
                    oder_flag[i] = -1;
                    if (ow[0].r_no + ow[1].r_no == 4) {
                        ow[i].r_no = 3;
                        Sys->cnt_4 = 150;
                        load_req_player3(player_work[0].keep_pl_type[ow[0].oder],
                                         player_work[1].keep_pl_type[ow[1].oder]);
                    }
                    break;
                case 3:
                    if (--Sys->cnt_4 == 90) sel_move_spd = 0;
                    if (!Sys->cnt_4) {
                        Sys->r_no_4 = 8;
                        screen_fade_set(0xFF000000, 25, SCREEN_WIPE_OUT_B);
#ifdef TARGET_PS2
                        /* with the second BGM picked, the music fades unless it is the next fighter's already */
                        if (!Sys->cs_mode_flag) {
                            if (Sys->entry_flag && !Sys->vs_flag) {
                                if (Sys->stage != 3) {
                                    pl = Sys->entry_flag & 1 ? 0 : 1;
                                    if (Sys->bgm_type_1p[pl]) {
                                        if (Sys->now_bgm != player_work[pl ^ 1].pl_new_buff[ow[pl ^ 1].oder] + 31) {
                                            sdStreamFadeOutN(30);
                                        }
                                    }
                                }
                            } else if (Sys->bgm_type_vs[0] || Sys->bgm_type_vs[1]) {
                                pl = Sys->bgm_type_vs[0] ? 0 : 1;
                                if (Sys->now_bgm != player_work[pl].pl_new_buff[ow[pl].oder] + 31) {
                                    sdStreamFadeOutN(30);
                                }
                            }
                        }
#endif
                    }
                    break;
                }
            }
            break;
        default:
            Sys->r_no_4++;
            break;
        }
    }
    game_move_sub();
    game_sort_sub();
    GameTransSet(draw_game);
}

#pragma auto_inline on
/* Inlined in body_select. */
int sys_PP_check(PLW *pw)
{
    unsigned short sw = pw->sys_sw_buff->new & (KEY_PUNCH | KEY_KICK);

    if (sw == (KEY_LP | KEY_MP)) return 1;
    if (sw == (KEY_LP | KEY_HP)) return 1;
    if (sw == (KEY_MP | KEY_HP)) return 1;
    if (sw == KEY_PUNCH) return 1;
    return 0;
}

/* Inlined in body_select. */
int sys_KK_check(PLW *pw)
{
    unsigned short sw = pw->sys_sw_buff->new & (KEY_PUNCH | KEY_KICK);

    if (sw == (KEY_LK | KEY_MK)) return 1;
    if (sw == (KEY_LK | KEY_HK)) return 1;
    if (sw == (KEY_MK | KEY_HK)) return 1;
    if (sw == KEY_KICK) return 1;
    return 0;
}
#pragma auto_inline reset

/* each fighter's super gauge length, by fighter */
static unsigned short gauge_max[23] = {
    115, 200, 115, 115, 115, 170, 180, 180, 170, 170, 170, 240, 240, 240, 240, 240, 200, 200, 180, 180, 200, 115, 210,
};

static void body_exit(void)
{
    PLW *p1;
    PLW *p2;
    int ctr;

    if (screen_fade_ck()) {
        game_move_sub();
        game_sort_sub();
        GameTransSet(draw_game);
        return;
    }
    if (load_busy_ck()) return;
    if (Sys->cs_mode_flag == HOME_VERSUS) {
        Replay_record_continue();
    } else if (Sys->cs_mode_flag == HOME_REPLAY) {
        Replay_play_continue();
    }
    p1 = &player_work[0];
    p2 = &player_work[1];
    Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    Sys->cnt_7 = 0;
    Sys->score_wait = 0;
    if (Sys->stage_clr_flag) {
        switch (Sys->cs_mode_flag) {
        case HOME_ARCADE:
            player_work[0].total_score = player_work[0].score;
            player_work[1].total_score = player_work[1].score;
            if (Sys->entry_flag && !Sys->vs_flag) {
#ifdef TARGET_PS2
                if (Sys->stage == 3 && !(Sys->use_player[0] & (1 << pl_new_id_tbl[34]))) Sys->secret_open |= 1;
                if (Sys->stage == 6 && !(Sys->use_player[0] & (1 << pl_new_id_tbl[21]))) Sys->secret_open |= 2;
                if (Sys->stage == 7 && !(Sys->use_player[0] & (1 << pl_new_id_tbl[45]))) Sys->secret_open |= 4;
#else
                if (Sys->stage == 6 && !(Sys->use_player[0] & (1 << pl_new_id_tbl[21]))) Sys->secret_open |= 1;
                if (Sys->stage == 7 && !(Sys->use_player[0] & (1 << pl_new_id_tbl[45]))) Sys->secret_open |= 2;
#endif
            }
            break;
        case HOME_TRAINING:
            ToSelect();
            break;
        case HOME_SURVIVAL:
            if (Sys->next_ending || Sys->stage_clr_flag == 3) {
                Sys->r_no_3++;
                Sys->r_no_4 = 0;
                Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
                return;
            }
            break;
        case HOME_VERSUS:
            Sys->r_no_3 = 5;
            Sys->r_no_4 = 0;
            Sys->battle_cnt++;
            if (Sys->battle_cnt > 99) Sys->battle_cnt = 99;
            if (Sys->stage_clr_flag != 3) Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
            Replay_record_stop();
            return;
        case HOME_REPLAY:
            Sys->r_no_3 = 7;
            Sys->r_no_4 = 0;
            if (Sys->stage_clr_flag != 3) Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
            Replay_stop();
            return;
        case HOME_OPTION:
            break;
        }
        if (Sys->next_ending) {
            ending_set();
            Sys->r_no_2 = 4;
            Sys->r_no_3 = Sys->r_no_4 = 0;
            Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
            return;
        }
        if (Sys->stage_clr_flag == 3 || Sys->event_flag) {
            if (Sys->boss_mode_flag) {
                Sys->r_no_2 = 5;
                Sys->r_no_3 = 0;
            } else if (Sys->continue_on) {
                Sys->r_no_2 = 3;
                Sys->r_no_3 = 4;
            } else {
                Sys->r_no_2 = 5;
                Sys->r_no_3 = 0;
            }
            Sys->r_no_4 = 0;
            Sys->complete_cnt = 0;
            return;
        }
        Sys->r_no_3++;
        Sys->r_no_4 = 0;
        Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
        if (Sys->cpu_here_flag) {
            if (!Sys->vs_flag) {
                if (!Sys->win_player) {
                    p1->pl_demo_bit |= 32;
                } else {
                    p2->pl_demo_bit |= 32;
                }
                if (Sys->entry_flag) {
                    if (Sys->entry_flag == 1) {
                        player_work[0].pl_demo_bit |= 64;
                    } else {
                        player_work[1].pl_demo_bit |= 64;
                    }
                }
            }
        } else if (!Sys->vs_flag) {
            if (!Sys->win_player) {
                p1->my_stage_num++;
            } else {
                p2->my_stage_num++;
            }
        }
        if (Sys->vs_flag || player_work[Sys->win_player].pl_enemy_flag || !Sys->complete_flag) Sys->complete_cnt = 0;
        Sys->cpu_here_flag = 0;
        next_stage_set(&player_work[Sys->win_player]);
        if (Sys->entry_flag && !Sys->vs_flag) {
            if (Sys->stage == 5) stage_type = 7;
            if (Sys->stage == 6) stage_type = 9;
        }
        if (Sys->boss_demo_flag) {
            Sys->r_no_3 = 4;
            Sys->r_no_4 = 0;
            screen_fade_set(-1, 180, SCREEN_FADE_OUT);
            cam_shake_set(7);
            load_req_kill();
            Sys->stg_load_flag = 1;
            load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
        } else {
            if (Sys->cpu_here_flag) {
                Sys->r_no_4 = 5;
            } else {
                screen_fade_set(0xFF000000, 30, SCREEN_WIPE_OUT_A);
            }
            Sys->no_attend_flag = 1;
        }
        GameTransSet(draw_game);
        return;
    }
    Sys->r_no_3 = 1;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->round++;
    if (Sys->battle_type == 1) {
        if (p1->round_win_cnt + p2->round_win_cnt == Sys->round_mode * 2 - 2) Sys->final_round_flag = 1;
    } else if (Sys->round == Sys->fix_mode - 1) {
        Sys->final_round_flag = 1;
    }
    for (ctr = 0; ctr < 2; ctr++) {
        if (Sys->cs_mode_flag != HOME_SURVIVAL) {
            player_work[ctr].keep_damage_new = player_work[ctr].damage_max;
            player_work[ctr].recover_damage = 0;
            if (player_work[ctr].pl_new_type == player_work[ctr].pl_new_buff[ow[ctr].oder]) {
                player_work[ctr].keep_sp_gauge = player_work[ctr].sp_gauge;
            } else {
                player_work[ctr].keep_sp_gauge = (float)player_work[ctr].sp_gauge
                                                 / gauge_max[player_work[ctr].pl_new_type]
                                                 * gauge_max[player_work[ctr].pl_new_buff[ow[ctr].oder]];
                if (player_work[ctr].keep_sp_gauge > gauge_max[player_work[ctr].pl_new_buff[ow[ctr].oder]]) {
                    player_work[ctr].keep_sp_gauge = gauge_max[player_work[ctr].pl_new_buff[ow[ctr].oder]];
                }
            }
            if (player_work[ctr].keep_pl_type[0] == player_work[ctr].pl_type_buff) {
                player_work[ctr].keep_war_level[0] = player_work[ctr].war_level;
            } else {
                player_work[ctr].keep_war_level[1] = player_work[ctr].war_level;
            }
        }
        Player_work_init(ctr);
        player_work[ctr].war_level = player_work[ctr].keep_war_level[ow[ctr].oder];
    }
    Sys->back_load_flag = 1;
    Sys->reload_flag = 1;
    if (pl_mt[0].req_load) {
        load_cpy_player(&player_work[0], player_work[0].keep_pl_type[ow[0].oder]);
    } else {
        load_req_player(&player_work[0], player_work[0].keep_pl_type[ow[0].oder]);
    }
    if (pl_mt[1].req_load) {
        load_cpy_player(&player_work[1], player_work[1].keep_pl_type[ow[1].oder]);
    } else {
        load_req_player(&player_work[1], player_work[1].keep_pl_type[ow[1].oder]);
    }
    pl_mt[0].req_load = 0;
    pl_mt[1].req_load = 0;
    round_end_nando();
}

static void clear_demo(void)
{
    if (Sys->cs_mode_flag != HOME_SURVIVAL) win_demo();
}

static void boss_demo(void)
{
    if (!screen_fade_ck()) {
        Work_init_all();
        Sys->r_no_3 = 0;
        Sys->r_no_4 = 0;
        Sys->r_no_5 = 0;
        Sys->cnt_3 = 0;
        Sys->cnt_4 = 0;
        Sys->cnt_5 = 0;
        Sys->no_attend_flag = 1;
        ow[0].oder = 0;
        ow[1].oder = 0;
        player_work[0].pl_type_buff = player_work[0].keep_pl_type[0];
        player_work[1].pl_type_buff = player_work[1].keep_pl_type[0];
        Sys->back_load_flag = 1;
        load_req_player(&player_work[0], player_work[0].keep_pl_type[0]);
        load_req_player(&player_work[1], player_work[1].keep_pl_type[0]);
    }
    ScrollMainMove();
    camera_move(1);
    Work_move(7);
    GameTransSet(draw_game);
}

static void replay_save(void)
{
    VersusResult();
}

static void replay_resave(void)
{
    ReplayResult();
}

void round_work_init(void)
{
    Sys->akebono_timer = 0;
    Sys->akebono_type = 0;
    Sys->slow_busy_flag = 0;
    Sys->slow_timer0 = 0;
    Sys->slow_timer1 = 0;
    Sys->slow_timer2 = 0;
    Sys->first_attack = 0;
    Sys->round_clr_flag = 0;
    Sys->time_over_flag = 0;
    Sys->draw_game_flag = 0;
    Sys->appear_skip = 0;
    Sys->stage_timer = 0;
    Sys->special_req = 0;
    round_timer_set();
    round_timer_type_set();
    if (Sys->timer_type < 2) Sys->round_timer1 = 0;
    turbo_init();
    player_work[0].in_screen = 0;
    player_work[0].win_flag = 0;
    player_work[1].in_screen = 0;
    player_work[1].win_flag = 0;
    scroll_work.shake_type = 0xFF;
    scroll_work.shake_idx = 0;
    scroll_work.shake_x = 0;
    scroll_work.shake_y = 0;
}

static void game_move_sub(void)
{
    Sys->slow_busy_flag = 0;
    if (Sys->slow_timer0) {
        if (--Sys->slow_timer1 == 0) {
            Sys->slow_timer0--;
            Sys->slow_timer1 = Sys->slow_timer2;
        } else {
            Sys->slow_busy_flag = 1;
        }
#ifdef TARGET_EU
        Pal_turbo = 0; /* no PAL second run in slow motion */
#endif
    }
    player_move();
    if (!Sys->slow_busy_flag) {
        oshi_move();
        check();
        ScrollMainMove();
        camera_move(1);
        if (!(player_work[0].pl_special_req | player_work[1].pl_special_req)) {
            Hitck_move(0x80);
            Work_move(1);
            Work_move(4);
            Work_move(7);
            Work_move(8);
        }
        Work_move(0);
        Work_move(3);
    }
    Work_move(2);
    Work_move(5);
    Work_move(6);
    suv_disp_timer();
}

static void game_round_end_ck(void)
{
    if (player_work[0].damage_new < 0 || player_work[1].damage_new < 0) {
        Sys->round_clr_flag = 1;
        Sys->game_demo_flag = 1;
        return;
    }
    if (Sys->timer_type != 3 && !Sys->akebono_timer
        && !(player_work[0].pl_special_req | player_work[1].pl_special_req)) {
        if (--Sys->round_timer1 < 0) {
            round_timer_set();
            if (--Sys->round_timer0 < 0) {
                Sys->round_clr_flag = 1;
                Sys->time_over_flag = 1;
                Sys->round_timer0 = 0;
                Sys->round_timer1 = 0;
            }
        }
    }
    Sys->game_play_time++;
    if (Sys->game_play_time < 0) Sys->game_play_time = 0x7FFFFFFF;
}

/* the winner's round count, and the round it won recorded */
static inline void round_win_cnt_up(PLW *w)
{
    unsigned char i;

    if (Sys->battle_type == 1) {
        w->round_win_cnt++;
        if (w->round_win_cnt > Sys->round_mode) w->round_win_cnt = Sys->round_mode + 1;
    }
    for (i = 0; i < 3; i++) {
        if (!w->keep_pl_win[i]) {
            w->keep_pl_win[i] = w->win_flag;
            break;
        }
    }
}

static void game_round_next(void)
{
    PLW *p1;
    PLW *p2;
    int dm_p1;
    int dm_p2;

    p1 = &player_work[0];
    p2 = &player_work[1];
    dm_p1 = p1->damage_new * 100 / p1->damage_max;
    dm_p2 = p2->damage_new * 100 / p2->damage_max;
    if (p1->damage_new < 0) dm_p1 = -1;
    if (p2->damage_new < 0) dm_p2 = -1;
    if (p1->damage_new < 0 && p2->damage_new < 0) {
        p1->win_flag = -1;
        p2->win_flag = -1;
        Sys->win_player = -1;
        Sys->ko_status = 1;
    } else if (dm_p1 == dm_p2) {
        p1->win_flag = -1;
        p2->win_flag = -1;
        Sys->win_player = -1;
        Sys->ko_status = 2;
    } else {
        if (dm_p1 > dm_p2) {
            p1->win_flag = 1;
            p2->win_flag = 2;
            Sys->win_player = 0;
        } else {
            p1->win_flag = 2;
            p2->win_flag = 1;
            Sys->win_player = 1;
        }
        if (Sys->time_over_flag) {
            Sys->ko_status = 3;
        } else {
            Sys->ko_status = 0;
        }
    }
    Sys->complete_flag = 0;
    if (Sys->win_player) {
        round_win_cnt_up(p2);
        stage_clr_check(p1, p2);
    }
    if (Sys->win_player != 1) {
        round_win_cnt_up(p1);
        stage_clr_check(p2, p1);
    }
    switch (Sys->cs_mode_flag) {
    case HOME_ARCADE:
        if (Sys->vs_flag) {
            if (Sys->entry_flag == 1) {
                player_work[0].pl_win_cnt++;
                if (player_work[0].pl_win_cnt > 99) player_work[0].pl_win_cnt = 99;
            } else if (Sys->entry_flag == 2) {
                player_work[1].pl_win_cnt++;
                if (player_work[1].pl_win_cnt > 99) player_work[1].pl_win_cnt = 99;
            }
        } else if (Sys->win_player != -1 && player_work[Sys->win_player].pl_enemy_flag) {
            player_work[Sys->win_player ^ 1].pl_lose_cnt++;
            if (player_work[Sys->win_player ^ 1].pl_lose_cnt > 99) player_work[Sys->win_player ^ 1].pl_lose_cnt = 99;
        }
        break;
    case HOME_VERSUS:
        if (Sys->battle_cnt < 99) {
            if (Sys->entry_flag == 1) {
                player_work[0].pl_win_cnt++;
                if (player_work[0].pl_win_cnt > 99) player_work[0].pl_win_cnt = 99;
            } else if (Sys->entry_flag == 2) {
                player_work[1].pl_win_cnt++;
                if (player_work[1].pl_win_cnt > 99) player_work[1].pl_win_cnt = 99;
            }
        }
        break;
    case HOME_SURVIVAL:
        if (Sys->entry_flag == 1) {
            player_work[0].sv_win_cnt++;
            if (player_work[0].sv_win_cnt > 999) player_work[0].sv_win_cnt = 999;
        } else if (Sys->entry_flag == 2) {
            player_work[1].sv_win_cnt++;
            if (player_work[1].sv_win_cnt > 999) player_work[1].sv_win_cnt = 999;
        }
        break;
    }
    if (Sys->win_player != -1) round_end_nando();
}

static void pl_hp_recover(void)
{
    int i;
    int max_damage;
    PLW *w;

    for (i = 0; i < 2; i++) {
        w = &player_work[i];
        if (Sys->cs_mode_flag == HOME_SURVIVAL && w->pl_enemy_flag) continue;
        if (Sys->cs_mode_flag == HOME_VERSUS || Sys->cs_mode_flag == HOME_REPLAY) {
            max_damage = w->vs_damage_max;
        } else {
            max_damage = w->damage_max;
        }
        if (w->recover_damage) {
            if (w->damage_new != max_damage) {
                w->damage_new += 100;
                w->recover_damage -= 100;
                if (w->recover_damage < 0) w->recover_damage = 0;
                if (w->damage_new > max_damage) {
                    w->damage_new = max_damage;
                    w->recover_damage = 0;
                }
            } else {
                w->recover_damage = 0;
            }
        }
    }
}

/* the vitality the survival mode's winner gets back: more for time left and for few wins so far */
static short recover_hp_calc_s(PLW *plw)
{
    short ret_hp;
    short bonus_dm;
    static short bonus_pts_tbl[4] = {0, 1000, 2000, 3000};

    if (Sys->timer_type == 3) return 0;
    if (Sys->round_timer0 >= 0) {
        ret_hp = 10.0f * (2.0f * Sys->round_timer0 / round_timer_type_tbl[Sys->timer_type]);
    } else {
        ret_hp = 0;
    }
    bonus_dm = 100 - plw->sv_win_cnt * 5;
    if (bonus_dm < 10) bonus_dm = 10;
    ret_hp = (short)(ret_hp * 100) + (short)(bonus_dm * 100);
    ret_hp += bonus_pts_tbl[Sys->finish_status & 3];
    if (Sys->battle_type == 1) {
        if (!((plw->my_stage_num + 1) % 50)) {
            ret_hp += ret_hp / 2;
        } else if (!((plw->my_stage_num + 1) % 10)) {
            ret_hp += ret_hp / 5;
        }
    }
    return ret_hp;
}

/* p2 has beaten p1: the stage is cleared once the match is won */
static void stage_clr_check(PLW *p1, PLW *p2)
{
    char max;

    if (Sys->cs_mode_flag == HOME_SURVIVAL) {
        Sys->stage_clr_flag |= p2->pl_flag;
        Sys->entry_flag &= ~p1->pl_flag;
        return;
    }
    if (Sys->battle_type == 1) {
        if (p2->round_win_cnt == Sys->round_mode) {
            Sys->stage_clr_flag |= p2->pl_flag;
            Sys->entry_flag &= ~p1->pl_flag;
            if (!Sys->vs_flag && !p2->pl_enemy_flag) {
                Sys->complete_flag = 1;
                p2->complete_cnt++;
            }
        }
    } else {
        max = 1;
        if (Sys->fix_mode == 3) max = 2;
        if (Sys->fix_mode == 5) max = 3;
        p1->now_pl_seq++;
        if (p1->now_pl_seq == max) {
            Sys->stage_clr_flag |= p2->pl_flag;
            Sys->entry_flag &= ~p1->pl_flag;
            if (!Sys->vs_flag) {
                if (!p2->now_pl_seq) {
                    if (!Sys->vs_flag && !p2->pl_enemy_flag) {
                        Sys->complete_flag = 1;
                        p2->complete_cnt++;
                    }
                } else {
                    p2->complete_cnt = 0;
                }
            }
        }
    }
#ifndef TARGET_PS2
    if (Sys->stage_clr_flag) load_bin_req(9 | AFS_DATA, mdl_load_ptr);
#endif
}

#pragma auto_inline on
/* Inlined in body_exit. */
void ToSelect(void)
{
    Sys->r_no_2 = 0;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
    Sys->entry_flag = 0;
    Sys->player_flag = 3;
    Sys->sanka_flag = 3;
}
#pragma auto_inline reset

#ifdef TARGET_PS2
/* to the console's file menu, to save; flag tells it what it follows */
void ToFileSelect(char flag)
{
    result_flag = flag;
    Sys->game_status = PLAY_MENU;
    Sys->r_no_0 = 3;
    Sys->r_no_1 = 7;
    Sys->r_no_2 = 0;
    Sys->r_no_3 = 0;
    Sys->r_no_4 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_7 = 0;
}
#endif

#ifdef TARGET_PS2
/* round_work_init inlines it; the training mode calls it */
#pragma auto_inline on
void turbo_init(void)
#else
static inline void turbo_init(void)
#endif
{
    Sys->turbo_flag = 0;
    Sys->first_flag = 1;
    Sys->turbo_cnt2 = 0;
    if (Sys->turbo_speed) Sys->turbo_cnt2 = 9 - Sys->turbo_speed;
    Sys->turbo_count = Sys->turbo_cnt2;
}
#ifdef TARGET_PS2
#pragma auto_inline reset
#endif

/* the next stage of pl's one-player game, and its opponents */
void next_stage_set(PLW *pl)
{
    PLW *em;
    int i;
    int max;
    int pl_stage;

    if (Sys->cs_mode_flag == HOME_SURVIVAL) return;
    if (Sys->cs_mode_flag == HOME_TRAINING) {
        stage_type = 8;
        return;
    }
    if ((Sys->r_no_1 != 1 || Sys->r_no_2 != 1) && pl->pl_enemy_flag) return;
    em = pl->vs_player;
    max = 0;
    Rnd();
    CpuHereCheck(pl);
    pl_stage = pl->my_stage_num;
    stage_type = stage_seq_tbl[pl->stage_tbl_type * 8 + pl_stage];
    em->keep_pl_mode = 0;
    for (i = 0; i < 2; i++) {
        em->keep_pl_type[i] = Enemy_seq_work[pl->pl_id][pl_stage * 3 + i];
        if (em->keep_pl_type[i] != -1) {
            em->pl_new_buff[i] = pl_new_id_tbl[em->keep_pl_type[i]];
            em->keep_pl_col[i] = Pl_color_set(em->pl_id, i);
        } else {
            em->pl_new_buff[i] = 0;
            em->keep_pl_col[i] = 0;
        }
        max++;
    }
    em->keep_pl_num = max;
    for (i = 0; i < 2; i++) em->keep_pl_col[i] = Pl_color_set(em->pl_id, i);
}

void PlDemoMove(void)
{
    nando_move();
    game_move_sub();
    game_sort_sub();
#ifdef TARGET_EU
    if (!Sys->slow_busy_flag && !Pal_turbo) plt_move(); /* not in PAL's second run */
#else
    if (!Sys->slow_busy_flag) plt_move();
#endif
    GameTransSet(draw_game);
}

/* the ending: the console marks the winner's two characters' endings as seen */
#ifdef TARGET_PS2
static void ending_set(void)
#else
static inline void ending_set(void)
#endif
{
#ifdef TARGET_PS2
    int i;
    int type;
    PLW *pw;
#endif

    if (Sys->cs_mode_flag == HOME_SURVIVAL) {
        Sys->r_no_2 = 2;
        Sys->r_no_3 = 3;
        Sys->r_no_4 = 0;
        Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
        return;
    }
    Sys->r_no_2 = 4;
    Sys->r_no_3 = Sys->r_no_4 = 0;
    Sys->win_player = Sys->stage_clr_flag & 1 ? 0 : 1;
    Sys->end_pl_id = Sys->win_player;
#ifdef TARGET_PS2
    pw = &player_work[Sys->win_player];
    for (i = 0; i < 2; i++) {
        type = pw->pl_new_buff[i];
        if (type >= 0 && type < 23 && !(Sys->use_player[1] & (1 << type))) {
            Sys->secret_open |= 8 << type;
        }
    }
#endif
}

/* the survival mode's clock of the time played */
static void suv_disp_timer(void)
{
    int tm;
    int min;
    int sec;
    int usec;
    char buff[16];

    if (Sys->akebono_type == 3 && Sys->akebono_timer) return;
    if (Sys->cs_mode_flag != HOME_SURVIVAL) return;
    if (screen_fade_ck()) return;
    if (Sys->r_no_4 == 7 || (Sys->r_no_4 == 6 && Sys->r_no_5 == 7)) return;
    tm = Sys->game_play_time;
    min = tm / 3600;
    sec = (tm - min * 3600) / 60;
    usec = (tm - min * 3600 - sec * 60) / 60.0f * 100.0f;
    if (min > 99) {
        min = 99;
        sec = 59;
        usec = min;
    }
    sprintf(buff, "%02d'%02d\"%02d", min, sec, usec);
    if (Sys->player_flag == 1) {
        GTrPrint(440, 404, 9, "%s", buff);
    } else {
        GTrPrint(64, 404, 9, "%s", buff);
    }
}

/* the training mode's super gauge: refilled, or held full by the gauge setting */
static void training_check(void)
{
    int id;

    for (id = 0; id < 2; id++) {
        if (Sys->super_type[id] == 2 && !Sys->akebono_timer
            && !(player_work[0].pl_special_req | player_work[1].pl_special_req)) {
            if (player_work[id].super_rcv_time) {
                player_work[id].super_rcv_time--;
            } else {
                super_calc(&player_work[id], 1);
            }
        } else if (Sys->super_type[id] == 3) {
            switch (GAUGE(player_work[id].gauge_type)) {
            case GAUGE(-1):
                break;
            case GAUGE(0):
                super_calc(&player_work[id], 115);
                break;
            case GAUGE(1):
                if (player_work[id].routine_1 == 0 && player_work[id].routine_2 == 8) break;
                super_calc(&player_work[id], 170);
                if (player_work[id].oricom_flag > 1) {
                    player_work[id].oricom_flag = player_work[id].sp_gauge;
                    player_work[id].oricom_timer = 2;
                }
                break;
            case GAUGE(2):
                super_calc(&player_work[id], 200);
                break;
            case GAUGE(3):
                super_calc(&player_work[id], 240);
                break;
            case GAUGE(4):
                super_calc(&player_work[id], 180);
                break;
#ifdef TARGET_PS2
            case GAUGE(5):
                super_calc(&player_work[id], 210);
                break;
#endif
            }
            player_work[id].super_rcv_time = 0;
        } else {
            player_work[id].super_rcv_time = 0;
        }
    }
}
