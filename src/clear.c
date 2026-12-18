/* After a one-player round: whether the winner goes on to the boss stage or the ending, and the challenger
   stage that can cut in at the third stage. */
#include "camera.h"
#include "clear.h"
#include "cs_menu.h"
#include "draw.h"
#include "game.h"
#include "key.h"
#include "light.h"
#include "loader.h"
#include "main.h"
#include "q_sound.h"
#include "screen.h"
#include "sel.h"
#include "sound.h"
#include "stdio.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

#ifdef TARGET_PS2
static char buff_1p[16];
static char buff_2p[16];
char sel_mode;
float cursor_h;
#endif

/* At plw's third stage of a one-player game, the challenger stage cuts in when plw has boss_ng_flag or a
   continue, or no more special-command counts than its round setting allows. */
void CpuHereCheck(PLW *plw)
{
    char sp_tbl[3] = {0, 1, 2};

    Sys->cpu_here_flag = 0;
    if (Sys->cs_mode_flag == HOME_ARCADE && Sys->entry_flag != 3 && Sys->vs_flag == 0 && plw->pl_enemy_flag == 0
        && plw->my_stage_num == 3 && Sys->loca_flag == 0) {
        if (plw->boss_ng_flag || plw->pl_continue || Sys->sp_com_cnt[plw->pl_id] <= sp_tbl[Sys->round_1p]) {
            plw->my_stage_num++;
            Sys->stage = 3;
        }
    }
}

/* The winner of the sixth stage, playing alone, meets the boss with fewer first hits taken and more perfect
   rounds than its round setting asks, and no round lost; otherwise, and after later stages, the ending follows. */
void BossBattleCheck(void)
{
    PLW *plw;
    char p_tbl[3] = {0, 2, 4};
    char f_tbl[3] = {3, 5, 7};

    Sys->boss_demo_flag = 0;
    plw = &player_work[Sys->win_player];
    if (Sys->r_no_2 == 2 && Sys->boss_mode_flag == 0 && Sys->cs_mode_flag == HOME_ARCADE && Sys->entry_flag
        && Sys->vs_flag == 0 && Sys->cpu_here_flag == 0 && plw->pl_enemy_flag == 0 && Sys->stage >= 6) {
        if (Sys->stage == 6) {
            if (plw->first_atck_cnt < f_tbl[Sys->round_1p] && plw->perfect_cnt > p_tbl[Sys->round_1p]
                && plw->pl_lose_cnt == 0) {
                Sys->boss_demo_flag = 1;
                plw->pl_demo_bit |= 2;
            } else {
                Sys->next_ending = 1;
                Sys->end_pl_id = Sys->win_player;
            }
        } else {
            Sys->next_ending = 1;
            Sys->end_pl_id = Sys->win_player;
        }
    }
}

#ifdef TARGET_PS2
/* The versus results: each side's wins and win rate, then continue or exit. */
void VersusResult(void)
{
    unsigned short sw;
    int total;
    int rate;

    sw = Psw[0].on | Psw[0].repeat | Psw[1].on | Psw[1].repeat;
    switch (Sys->r_no_4) {
    case 0:
        Texture_Init();
        Work_init_all();
        bak_load_model();
        back_mdl_init(0);
        opt_load_model(11);
        cs_mdl_init(11);
        Sys->r_no_4++;
        sel_mode = 0;
        cursor_h = -5.0f;
        screen_fade_set(0xFF000000, 32, SCREEN_FADE_IN);
        CpSnd_stream_play(8);
        break;
    case 1:
        if (!screen_fade_ck()) {
            Sys->r_no_4++;
        }
        break;
    case 2:
        if (joy_ok_ck_each(0) || joy_ok_ck_each(1)) {
            Sys->r_no_4++;
            if (sel_mode) {
                Sys->cnt_0 = 120;
                screen_fade_set(0xFF000000, 60, SCREEN_FADE_OUT);
            } else {
                Sys->cnt_0 = 32;
                screen_fade_set(0xFFFFFFFF, 30, SCREEN_FADE_OUT);
            }
            CpSnd_cm_sd_Req(0xA9, 8);
            sdStreamFadeOutN(Sys->cnt_0);
        } else if (sw & KEY_UP) {
            sel_mode--;
            sel_mode &= 1;
            CpSnd_cm_sd_Req(0xA8, 8);
        } else if (sw & KEY_DOWN) {
            sel_mode++;
            sel_mode &= 1;
            CpSnd_cm_sd_Req(0xA8, 8);
        }
        break;
    case 3:
        if (--Sys->cnt_0 <= 0) {
            Sys->r_no_4++;
        }
        break;
    case 4:
        switch (sel_mode) {
        case 0:
            ToSelect();
            break;
        case 1:
            CS_SoftReset(1);
            return;
        }
        break;
    }
    GTrPrint(120, 180, 16, "TOTAL WIN");
    GTrPrint(384, 180, 16, "TOTAL WIN");
    total = Sys->battle_cnt;
    sprintf(buff_1p, " %2d /  %2d", total, player_work[0].pl_win_cnt);
    sprintf(buff_2p, " %2d /  %2d", total, player_work[1].pl_win_cnt);
    GTrPrint(120, 204, 16, "%s", buff_1p);
    GTrPrint(384, 204, 16, "%s", buff_2p);
    GTrPrint(96, 240, 16, "WIN");
    GTrPrint(360, 240, 16, "WIN");
    GTrPrint(152, 240, 16, "RATE");
    GTrPrint(416, 240, 16, "RATE");
    if (player_work[0].pl_win_cnt) {
        rate = 100.0f * ((float)player_work[0].pl_win_cnt / total);
        sprintf(buff_1p, "%3d", rate);
    } else {
        rate = 0;
        sprintf(buff_1p, "%3d", rate);
    }
    if (player_work[1].pl_win_cnt) {
        /* the rates add up to 100 when every match had a winner */
        if (Sys->battle_cnt == player_work[0].pl_win_cnt + player_work[1].pl_win_cnt) {
            sprintf(buff_2p, "%3d", 100 - rate);
        } else {
            sprintf(buff_2p, "%3d", (int)(100.0f * ((float)player_work[1].pl_win_cnt / total)));
        }
    } else {
        sprintf(buff_2p, "%3d", 0);
    }
    GTrPrint(224, 240, 16, "%s%%", buff_1p);
    GTrPrint(488, 240, 16, "%s%%", buff_2p);
    GTrPrint(260, 309, 16, "CONTINUE");
    GTrPrint(288, 341, 16, "EXIT");
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

/* After a replay: restart, replay, resave, the file select or exit. */
void ReplayResult(void)
{
    unsigned short sw;
    unsigned short pl_bit;

    pl_bit = Sys->cs_player_flag;
    sw = 0;
    if (pl_bit & 1) {
        sw |= Psw[0].on | Psw[0].repeat;
    }
    if (pl_bit & 2) {
        sw |= Psw[1].on | Psw[1].repeat;
    }
    switch (Sys->r_no_4) {
    case 0:
        Texture_Init();
        Work_init_all();
        camera_init(0);
        bg_set(0);
        light_set(0);
        Sys->r_no_4++;
        sel_mode = 0;
        cursor_h = -3.8f;
        break;
    case 1:
        if (!screen_fade_ck()) {
            Sys->r_no_4++;
        }
        break;
    case 2:
        if ((pl_bit & 1 && joy_ok_ck_each(0)) || (pl_bit & 2 && joy_ok_ck_each(1))) {
            Sys->r_no_4++;
            if (sel_mode == 3) {
                screen_fade_set(0xFFFFFFFF, 60, SCREEN_FADE_OUT);
            } else {
                screen_fade_set(0xFFFFFFFF, 30, SCREEN_FADE_OUT);
            }
            CpSnd_cm_sd_Req(0xA9, 8);
            if (sel_mode == 0) {
                sdStreamFadeOutN(30);
            }
            if (sel_mode == 3) {
                sdStreamFadeOutN(30);
            }
        } else if ((pl_bit & 1 && joy_cancel_ck_each(0)) || (pl_bit & 2 && joy_cancel_ck_each(1))) {
            if (sel_mode != 3) {
                CpSnd_cm_sd_Req(0xBB, 8);
            }
            sel_mode = 3;
        } else if (sw & KEY_UP) {
            sel_mode--;
            if (sel_mode < 0) {
                sel_mode = 3;
            }
            CpSnd_cm_sd_Req(0xA8, 8);
        } else if (sw & KEY_DOWN) {
            sel_mode++;
            if (sel_mode > 3) {
                sel_mode = 0;
            }
            CpSnd_cm_sd_Req(0xA8, 8);
        }
        break;
    case 3:
        if (!screen_fade_ck()) {
            Sys->r_no_4++;
        }
        break;
    case 4:
        switch (sel_mode) {
        case 0:
            sdStreamStopN();
            ToSelect();
            break;
        case 1:
            break;
        case 2:
            ToFileSelect(1);
            break;
        case 3:
            CS_SoftReset(1);
            return;
        }
        break;
    case 5:
        Texture_Init();
        Work_init_all();
        camera_init(0);
        Sys->r_no_4 = 1;
        screen_fade_set(0xFFFFFFFF, 30, SCREEN_FADE_IN);
        break;
    }
    if (ReplayWork.hdr.entry_flag & 1) {
        GTrPrint(118, 184, 16, "HUMAN");
    } else {
        GTrPrint(118, 184, 16, "CPU");
    }
    if (ReplayWork.hdr.entry_flag & 2) {
        GTrPrint(372, 184, 16, "HUMAN");
    } else {
        GTrPrint(372, 184, 16, "CPU");
    }
    GTrPrint(272, 327, 16, "RESTART");
    GTrPrint(224, 351, 16, "REPLAY");
    GTrPrint(328, 351, 16, "RESAVE");
    GTrPrint(240, 375, 16, "FILE SELECT");
    GTrPrint(292, 399, 16, "EXIT");
    Work_move(5);
    GameTransSet(draw_dm00);
}
#else
/* Emptied in this build: the game's replay_save jumps here. */
void VersusResult(void)
{
}

/* Emptied in this build: the game's replay_resave jumps here. */
void ReplayResult(void)
{
}
#endif
