/* The pause menu held over a fight, and the training mode's menus under it. */
#include "cardinit.h"
#include "common.h"
#include "cs_menu.h"
#include "cs_mode3.h"
#include "drawsub.h"
#include "flpad.h"
#include "flps2math.h"
#include "flps2necfont.h"
#include "font.h"
#include "game.h"
#include "key.h"
#include "o_sub0.h"
#include "op_mode5.h"
#include "pause.h"
#include "player.h"
#include "q_sound.h"
#include "screen.h"
#include "sound.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

#pragma inline_depth(4)

#ifdef TARGET_PS2
#define FADE_WAIT 120 /* frames before leaving for the select or a restart */
#else
#define FADE_WAIT 31
#endif
#ifdef TARGET_OVERSEAS
#define TAUNT_STR "TAUNT"
#else
#define TAUNT_STR "CHOUHATSU"
#endif
#ifdef TARGET_EU
#define VIBRATION_STR "VIBRATION"
#else
#define VIBRATION_STR "VIBRATE"
#endif

static void pause_pr(int cx, int cy, int type, char *fmt, ...);
static void CS_PauseDraw09(void);
static void CS_PauseMove091(PAUSE_WORK *pp);
static void CS_PauseDraw08(void);
static void CS_PauseMove081(PAUSE_WORK *pp);
static void CS_PauseDraw07(void);
static void CS_PauseMove071(PAUSE_WORK *pp);
static int tr_item_ck(TRAIN_WORK *tp, int idx, int no, int id);
static void CS_PauseDraw03_sub2(PAUSE_WORK *pp, int id, int tx, int ty, int xs);
static void CS_PauseDraw03_sub(PAUSE_WORK *pp, int id, int tx, int ty, int xs);
static void CS_PauseDraw03(void);
static void CS_PauseMove031_sub(PAUSE_WORK *pp, int id);
static void key_cfg_ld(void);
static void CS_PauseMove03(PAUSE_WORK *pp);
static void CS_PauseDraw02(void);
static void CS_PauseMove021(PAUSE_WORK *pp);
static void CS_PauseMove010(PAUSE_WORK *pp);
static void CS_PauseDraw00(void);
static void CS_PauseMove001(PAUSE_WORK *pp);
static void CS_PauseDrawSaver(void);
#ifdef TARGET_PS2
static void CS_PauseCheckSub(PAUSE_WORK *ptr, int no);
static void CS_ShutSetSub(PAUSE_WORK *ptr, int flag);
static void CS_PauseSetSub(PAUSE_WORK *ptr);
#endif
static void CS_PauseDraw2(void);
static void CS_PauseDraw(void);
static void draw_mado(int x, int y, unsigned int w, unsigned int h);

/* each fighter's place in the command list, by fighter number */
static char cmd_order_tbl[48] = {
    0, 0, 2, 3, 4, 0, 0, 0, 0, 0, 10, 11, 0, 0, 0, 0,
    16, 17, 18, 19, 20, 21, 22, 0, 24, 25, 26, 27, 28, 29, 0, 31,
    0, 0, 34, 0, 0, 0, 0, 0, 0, 0, 0, 0, 44, 45, 0, 0,
};
static char turbo_tbl[5] = { 0, 3, 5, 6, 7 };
static char *pause_str[12] = {
    "CONTINUE",
    "EXIT",
    "CONTROLLER SETTINGS",
    "COMMAND LIST",
    "CHARACTER SELECT",
    "RESTART",
    "DUMMY SETTING",
    "PLAYER SETTING",
    "TRAINING OPTION",
    "FILE SELECT",
    "REPLAY RESULT",
    "WINDOW OFF",
};
/* each menu's length, then its items (pause_str numbers) */
static char pause_tbl[4][11] = {
    { 4, 0, 2, 11, 1 },
    { 9, 0, 5, 6, 7, 8, 2, 4, 11, 1 },
    { 4, 0, 10, 11, 1 },
    { 2, 10, 1 },
};
static char train_def_tbl[3][8] = {
    { 3 },
    { 3 },
    { 1, 1, 2, 1, 2 },
};
#ifdef TARGET_OVERSEAS
static char *nuke_msg[1] = {
    " A controller is removed.",
};
static char *apause_msg[1] = {
    "Now Auto Pausing...",
};
#else
/* "'s controller is unplugged" */
static char *nuke_msg[1] = {
    "\x91\xA4\x82\xCC\x83R\x83\x93\x83g\x83\x8D\x81[\x83\x89\x82\xAA\x94\xB2\x82\xAF\x82\xC4\x82\xA2\x82\xDC\x82\xB7",
};
/* "Paused after being left alone for a long time" */
static char *apause_msg[1] = {
    "\x92\xB7\x8E\x9E\x8A\xD4\x95\xFA\x92u\x82\xCC\x82\xBD\x82\xDF\x88\xEA\x8E\x9E\x92\xE2\x8E~\x82\xB5\x82\xC4\x82\xA2"
    "\x82\xDC\x82\xB7",
};
#endif
#ifdef TARGET_OVERSEAS
static char *exit_msg[2] = {
    "\xFFOK to quit the game and \xFF",
    "\xFFreturn back to the title?\xFF",
};
#else
/* "Return to the title. Is that all right?" */
static char *exit_msg[2] = {
    "\xFF\x83^\x83" "C\x83g\x83\x8B\x82\xC9\x96\xDF\x82\xE8\x82\xDC\x82\xB7\x82\xAA\x81" "A\x82\xE6\x82\xEB\x82\xB5\x82\xA2"
    "\x82\xC5\x82\xB7\x82\xA9\x81H\xFF",
};
#endif
#ifdef TARGET_PS2
static char p03_max[11] = { 13, 13, 13, 13, 13, 13, 13, 13, 2, 1, 1 };
#else
static char p03_max[11] = { 12, 12, 12, 12, 12, 12, 12, 12, 2, 1, 1 };
#endif
static char p03_top[11] = { 0, 0, 0, 0, 0, 0, 0, 0, 13, -1, -1 };
static char p03_psy[11] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11 };
static char p03_key[2][11] = {
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 },
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 },
};
static char *btn_str1[11] = {
    "\xF3", "\xF2", "R1", "\xF1", "\xF0", "R2", "L1", "L2", VIBRATION_STR, "DEFAULT SETTINGS", "RETURN",
};
static char *btn_str2[15] = {
    "L.PUNCH", "M.PUNCH", "H.PUNCH", "L.KICK", "M.KICK", "H.KICK", "PUNCHx3", "KICKx3",
#ifdef TARGET_PS2
    "L.P+L.K", "M.P+M.K", "H.P+H.K", TAUNT_STR, "---------", "OFF", "ON",
#else
    "L.P+L.K", "M.P+M.K", "H.P+H.K", "---------", "CHOUHATSU", "OFF", "ON",
#endif
};
static char p07_max[7] = { 4, 7, 7, 3, 9, 1, 1 };
static char p07_top[7] = { 11, 15, 22, 38, 41, -1, -1 };
static char p07_psy[7] = { 0, 1, 2, 3, 4, 6, 7 };
static char *p07_str[50] = {
    "SP GAUGE", "DUMMY ACTION", "GUARD", "COUNTER HIT", "STANDING", "DEFAULT SETTINGS", "RETURN", "", "",
    "MAX", "RED", "NORMAL", "MAX START", "RECOVER", "INFINITY",
    "STAND", "CROUCH", "JUMP", "CPU", "HUMAN", "REC", "PLAY",
#ifdef TARGET_OVERSEAS
    "NO GUARD", "AUTO GUARD", "ALL GUARD", "RANDOM GUARD", "ALL PARRYING", "RANDOM PARRYING", "ALL RANDOM",
#else
    "NO GUARD", "AUTO GUARD", "ALL GUARD", "RANDOM GUARD", "ALL BLOCKING", "RANDOM BLOCKING", "ALL RANDOM",
#endif
    "", "", "", "", "", "", "NORMAL", "MINIMUM", "NO DAMAGE",
    "OFF", "ON", "RANDOM",
    "NORMAL", "TACTICAL RECOVERY", "RANDOM TACTICAL RECOVERY", "SAFE FALL", "RANDOM SAFE FALL",
    "FRONT MOVE RISING", "BACK MOVE RISING", "RANDOM MOVE RISING", "ALL RANDOM",
};
static char p08_max[5] = { 4, 3, 7, 1, 1 };
static char p08_top[5] = { 8, 12, 15, -1, -1 };
static char p08_psy[5] = { 0, 1, 2, 4, 5 };
static char *p08_str[22] = {
    "SP GAUGE", "PLAYER ACTION", "GUARD", "DEFAULT SETTINGS", "RETURN", "",
    "MAX", "RED", "NORMAL", "MAX START", "RECOVER", "INFINITY",
    "STAND", "CROUCH", "JUMP",
#ifdef TARGET_OVERSEAS
    "NO GUARD", "AUTO GUARD", "ALL GUARD", "RANDOM GUARD", "ALL PARRYING", "RANDOM PARRYING", "RANDOM",
#else
    "NO GUARD", "AUTO GUARD", "ALL GUARD", "RANDOM GUARD", "ALL BLOCKING", "RANDOM BLOCKING", "RANDOM",
#endif
};
static char p09_max[7] = { 2, 2, 8, 4, 5, 1, 1 };
static char p09_top[7] = { 7, 7, 9, 17, 21, -1, -1 };
static char p09_psy[7] = { 0, 1, 2, 3, 4, 6, 7 };
static char *p09_str[26] = {
    "ATTACK DATA", "KEY DISPLAY", "DIFFICULTY", "DAMAGE LEVEL", "GAME SPEED", "DEFAULT SETTINGS", "RETURN",
    "ON", "OFF",
    "L\x7F-------H", "L\x7F\x7F------H", "L\x7F\x7F\x7F-----H", "L\x7F\x7F\x7F\x7F----H",
    "L\x7F\x7F\x7F\x7F\x7F---H", "L\x7F\x7F\x7F\x7F\x7F\x7F--H", "L\x7F\x7F\x7F\x7F\x7F\x7F\x7F-H",
    "L\x7F\x7F\x7F\x7F\x7F\x7F\x7F\x7FH",
    "L\x7F---H", "L\x7F\x7F--H", "L\x7F\x7F\x7F-H", "L\x7F\x7F\x7F\x7FH",
    "L\x7F----H", "L\x7F\x7F---H", "L\x7F\x7F\x7F--H", "L\x7F\x7F\x7F\x7F-H", "L\x7F\x7F\x7F\x7F\x7FH",
};
static char pause_pan[3] = { 8, 0, 15 };

char cmd_list[2];
char cmd_top[2];
char cmd_cur[2];
char btn_y[2];
char btn_w[2][9];
char m_ctr[2];
static FONT_PRINT print;
static unsigned int pause_timer;

#ifdef TARGET_PS2
/* the music and sound effects held, or let go */
#pragma auto_inline on
void CS_Music_Pause(int sw)
{
    if (Sys->sd_pause_flag != sw) {
        Sys->sd_pause_flag = sw;
        if (sw) {
            CpSnd_pause_on();
        } else {
            CpSnd_pause_off();
        }
    }
}
#pragma auto_inline reset

/* the console pauses by itself after 15 minutes with both pads let go, and while a pad is out */
void CS_PauseCheck(void)
{
    PAUSE_WORK *ptr = &CS_Pause_Work;

    if (ptr->timer0 > 0 && ptr->timer1 > 0) {
        ptr->timer1--;
        return;
    }
    if (!ptr->pause_flag) {
        if (!(flpad_adr[0][0].sw | flpad_adr[0][1].sw) && flpad_adr[0][0].stick[1].pow < 20
            && flpad_adr[0][1].stick[1].pow < 20) {
            if (pause_timer < 54000) {
                pause_timer++;
            }
        } else {
            pause_timer = 0;
        }
    }
    if (pause_timer >= 54000) {
        if (!ptr->pause_flag) {
            ptr->pause_flag |= 8;
            CS_ShutSetSub(ptr, 0);
        } else if (flpad_adr[0][0].sw | flpad_adr[0][1].sw || flpad_adr[0][0].stick[1].pow > 20
                   || flpad_adr[0][1].stick[1].pow > 20) {
            ptr->pause_flag &= 3;
            CS_ShutSetSub(ptr, 1);
            pause_timer = 0;
        }
    }
    CS_PauseCheckSub(ptr, 0);
    CS_PauseCheckSub(ptr, 1);
    if (!ptr->pause_flag) {
        if (ptr->info[0] == 1 || ptr->info[1] == 1) {
            ptr->pause_flag |= 4;
            CS_ShutSetSub(ptr, 0);
        } else {
            if (ptr->info[0] == 2) {
                ptr->pause_flag = 1;
                ptr->info[0] = 2;
                ptr->info[1] = 0;
                CS_PauseSetSub(ptr);
            }
            if (ptr->info[1] == 2) {
                ptr->pause_flag = 2;
                ptr->info[0] = 0;
                ptr->info[1] = 2;
                CS_PauseSetSub(ptr);
            }
        }
    } else if (ptr->pause_flag & 4) {
        if (ptr->info[0] != 1 && ptr->info[1] != 1) {
            ptr->pause_flag &= 3;
            CS_ShutSetSub(ptr, 1);
            pause_timer = 0;
        }
    } else if (ptr->info[0] == 1 || ptr->info[1] == 1) {
        ptr->pause_flag |= 4;
        CS_ShutSetSub(ptr, 0);
    } else if ((ptr->pause_flag == 1 && !ptr->info[0]) || (ptr->pause_flag == 2 && !ptr->info[1])) {
        ptr->pause_flag = 0;
        ptr->info[0] = 0;
        ptr->info[1] = 0;
        ptr->timer0 = 18000;
        ptr->timer1 = 10;
        if (Sys->sd_pause_flag) {
            CS_Music_Pause(0);
        }
    }
    ptr->pad[0] = CS_PadInfo[0].connect == 1;
    ptr->pad[1] = CS_PadInfo[1].connect == 1;
}

/* a player's request: 2 to pause, 1 for a pad pulled out */
static void CS_PauseCheckSub(PAUSE_WORK *ptr, int no)
{
    if (Sys->pause_disable) {
        return;
    }
    if (Sys->cs_mode_flag == HOME_TRAINING) {
        if (!(Sys->cs_player_flag & 1 << no) && Sys->act_type[no] == 4) {
            ptr->player |= 1 << no;
        } else {
            ptr->player = Sys->cs_player_flag;
        }
    }
    if (ptr->player & 1 << no) {
        if (CS_PadInfo[no].connect) {
            if (ptr->pause_flag & 4) {
                if (!ptr->pad[no]) {
                    ptr->info[no] = 2;
                }
            } else if ((Psw[no].new & (KEY_START | KEY_SELECT)) != (KEY_START | KEY_SELECT)) {
                if (Psw[no].on & KEY_START) {
                    if (!(ptr->pause_flag & no + 1) && ptr->info[1 - no] != 2 && !joy_ok_ck_each(no)) {
                        ptr->info[no] = 2;
                        ptr->screen_flag = 0;
                    }
                } else if (Sys->cs_mode_flag == HOME_REPLAY && Replay_status() && !no) {
                    ptr->info[no] = 2;
                    ptr->screen_flag = 1;
                }
            }
        } else if (!Sys->vm_busy_flag) {
            ptr->info[no] = 1;
        }
    }
}

/* the menu put away, or (flag 0) shut over the game */
static void CS_ShutSetSub(PAUSE_WORK *ptr, int flag)
{
    ptr->no_exit_flag = 0;
    ptr->erase_flag = 0;
    ptr->routine_0 = 0;
    ptr->routine_1 = 0;
    ptr->key_r_no = 0;
    ptr->cmd_r_no = 0;
    ptr->timer0 = 18000;
    ptr->timer1 = 10;
    if (flag) {
        ptr->win_x = 98.0f;
        ptr->win_y = 80.0f;
        if (ptr->key_config) {
            ptr->win_x = 200.0f;
            ptr->win_y = 100.0f;
        }
        if (ptr->cmd_list) {
            ptr->win_x = 240.0f;
            ptr->win_y = 140.0f;
        }
        if (Sys->sd_pause_flag && !ptr->pause_flag) {
            CS_Music_Pause(0);
        }
    } else {
        ptr->win_x = 192.0f;
        ptr->win_y = 32.0f;
        Vib_stop();
        if (!Sys->sd_pause_flag) {
            CS_Music_Pause(1);
        }
        CpSnd_pause_Req(0xA9, pause_pan[0]);
    }
}

/* the menu opened */
static void CS_PauseSetSub(PAUSE_WORK *ptr)
{
    ptr->erase_flag = 0;
    ptr->routine_0 = 0;
    ptr->routine_1 = 0;
    ptr->cursor = 0;
    ptr->cur_y = 0;
    ptr->no_exit_flag = 0;
    ptr->key_config = 0;
    ptr->key_r_no = 0;
    ptr->cmd_list = 0;
    ptr->cmd_r_no = 0;
    if (!Sys->sd_pause_flag) {
        CS_Music_Pause(1);
    }
    CpSnd_pause_Req(0xA9, pause_pan[0]);
    ptr->timer0 = 18000;
    ptr->timer1 = 10;
    ptr->win_x = 98.0f;
    ptr->win_y = 80.0f;
    Vib_stop();
}
#endif

void CS_PauseInit(void)
{
    int i, j;
    PAUSE_WORK *ptr = &CS_Pause_Work;

    CS_Pause_Work.pause_flag = 0;
    CS_Pause_Work.player = 0;
    CS_Pause_Work.screen_flag = 0;
    CS_Pause_Work.erase_flag = 0;
    CS_Pause_Work.routine_0 = 0;
    CS_Pause_Work.routine_1 = 0;
    CS_Pause_Work.cur_y = 0;
    CS_Pause_Work.cursor = 0;
    CS_Pause_Work.no_exit_flag = 0;
    CS_Pause_Work.key_config = 0;
    CS_Pause_Work.key_r_no = 0;
    CS_Pause_Work.cmd_list = 0;
    CS_Pause_Work.cmd_r_no = 0;
    if (Sys->sd_pause_flag) {
        Sys->sd_pause_flag = 0;
        CpSnd_pause_off();
    }
    ptr->timer0 = 18000;
    ptr->timer1 = 10;
    ptr->win_x = 98.0f;
    ptr->win_y = 80.0f;
    ptr->pad[0] = 0;
    ptr->pad[1] = 0;
    ptr->info[0] = 0;
    ptr->info[1] = 0;
    pause_timer = 0;
    if (Sys->game_status == PLAY_GAME) {
        switch (Sys->cs_mode_flag) {
        case HOME_ARCADE:
        case HOME_SURVIVAL:
        case HOME_VERSUS:
            ptr->player = Sys->entry_flag;
            break;
        case HOME_REPLAY:
            ptr->player = Sys->cs_player_flag;
            break;
        case HOME_TRAINING:
            ptr->player = Sys->cs_player_flag;
            break;
        case HOME_OPTION:
            ptr->player = 0;
            break;
        }
        if (ptr->player & 1) {
            ptr->pad[0] = 1;
        }
        if (ptr->player & 2) {
            ptr->pad[1] = 1;
        }
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 48; j++) {
                if (cmd_order_tbl[j] == player_work[i].pl_type) {
                    break;
                }
            }
            if (j >= 48) {
                j = 0;
            }
            cmd_list[i] = j;
            cmd_top[i] = 0;
            cmd_cur[i] = 0;
        }
        CS_Pause_Work.auto_save_flag = 0;
    }
}

/* the top menu */
static inline void CS_PauseMove00(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        pp->ctr[0] = 0;
        pp->erase_flag = 0;
        break;
    case 1:
        CS_PauseMove001(pp);
        break;
    case 2:
        break;
    }
    SysTransSet(CS_PauseDraw00);
}

/* CONTINUE */
static inline void CS_PauseMove01(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        CS_PauseMove010(pp);
        break;
    case 1:
        if (--pp->ctr[1] == 0) {
            pp->routine_1++;
        }
        SysTransSet(CS_PauseDraw00);
        break;
    case 2:
        pp->info[(unsigned short)!(pp->pause_flag & 1)] = 0;
#ifdef TARGET_PS2
        TrainingWorkSet();
#endif
        break;
    }
}

/* EXIT */
static inline void CS_PauseMove02(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        pp->cur_y = 1;
        break;
    case 1:
        CS_PauseMove021(pp);
        break;
#ifdef TARGET_PS2
    case 2:
        if (--pp->ctr[0] == 0) {
            if (AutoSaveCheck()) {
                pp->routine_1++;
                pp->auto_save_flag = 1;
                AutoSaveInit(2);
            } else {
                CS_SoftReset(1);
            }
        }
        return;
    case 3:
        if (AutoSave()) {
            Work_move(5);
            Work_move(6);
        } else {
            CS_SoftReset(1);
        }
        return;
#else
    case 2:
        if (--pp->ctr[0] == 0) {
            CS_SoftReset(1);
        }
        return;
    case 3:
        CS_SoftReset(1);
        return;
#endif
    }
    if (!SystemSleep) {
        SysTransSet(CS_PauseDraw02);
    }
}

/* CHARACTER SELECT */
static inline void CS_PauseMove05(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        pp->ctr[0] = 0;
        pp->ctr[1] = FADE_WAIT;
        screen_fade_set(0xFFFFFFFF, 30, 1);
        Sys->pause_disable = 1;
        break;
    case 1:
        if (--pp->ctr[1] == 0) {
            pp->routine_1++;
        }
        return;
    case 2:
        pp->routine_0 = 0;
        pp->routine_1 = 0;
        pp->no_exit_flag = 0;
        sdAllSoundOffN();
        sdStreamStopN();
        CS_Train_Work.record_flag = 0;
        ToSelect();
        return;
    }
    SysTransSet(CS_PauseDraw00);
}

/* RESTART */
static inline void CS_PauseMove06(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        pp->ctr[0] = 0;
        pp->ctr[1] = FADE_WAIT;
        screen_fade_set(0xFF000000, 30, 1);
        Sys->pause_disable = 1;
        break;
    case 1:
        if (--pp->ctr[1] == 0) {
            pp->routine_1++;
        }
        return;
    case 2:
        pp->routine_0 = 0;
        pp->routine_1 = 0;
        pp->no_exit_flag = 0;
        sdAllSoundOffN();
        sdStreamStopN();
#ifdef TARGET_PS2
        TrainingWorkSet();
#endif
        Sys->r_no_4 = 1;
        screen_fade_set(0xFF000000, 16, 0);
        Sys->pause_disable = 0;
        Work_init_all();
        return;
    }
    SysTransSet(CS_PauseDraw00);
}

/* puts each dummy setting that can't be used back to its default */
static inline void tr_dummy_ck(PAUSE_WORK *pp)
{
    TRAIN_WORK *tp = &CS_Train_Work;
    int i, id = (pp->pause_flag & 1) != 0;

    for (i = 0; i < 7; i++) {
        if (tr_item_ck(tp, i, tp->dummy[i], id)) {
            tp->dummy[i] = train_def_tbl[0][i];
        }
    }
}

/* DUMMY SETTING */
static inline void CS_PauseMove07(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        tr_dummy_ck(pp);
        break;
    case 1:
        CS_PauseMove071(pp);
        break;
    case 2:
        pp->routine_0 = 0;
        pp->routine_1 = 0;
        pp->no_exit_flag = 0;
        tr_dummy_ck(pp);
        break;
    }
    SysTransSet(CS_PauseDraw07);
}

/* puts each player setting that can't be used back to its default */
static inline void tr_player_ck(PAUSE_WORK *pp)
{
    TRAIN_WORK *tp = &CS_Train_Work;
    int i, id = !(pp->pause_flag & 1);

    for (i = 0; i < 5; i++) {
        if (tr_item_ck(tp, i, tp->player[i], id)) {
            tp->player[i] = train_def_tbl[1][i];
        }
    }
}

/* PLAYER SETTING */
static inline void CS_PauseMove08(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        tr_player_ck(pp);
        break;
    case 1:
        CS_PauseMove081(pp);
        break;
    case 2:
        pp->routine_0 = 0;
        pp->routine_1 = 0;
        pp->no_exit_flag = 0;
        tr_player_ck(pp);
        break;
    }
    SysTransSet(CS_PauseDraw08);
}

/* TRAINING OPTION */
static inline void CS_PauseMove09(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        break;
    case 1:
        CS_PauseMove091(pp);
        break;
    case 2:
        pp->routine_0 = 0;
        pp->routine_1 = 0;
        pp->no_exit_flag = 0;
        break;
    }
    SysTransSet(CS_PauseDraw09);
}

/* WINDOW OFF */
static inline void CS_PauseMove12(PAUSE_WORK *pp)
{
    if (pp->routine_1 == 0) {
        pp->routine_1++;
        pp->ctr[0] = 30;
    } else if (--pp->ctr[0] <= 0) {
        pp->erase_flag = 1;
        pp->routine_0 = 0;
        pp->routine_1 = 1;
        pp->no_exit_flag = 0;
    }
}

void CS_PauseMove(void)
{
    PAUSE_WORK *pp = &CS_Pause_Work;

    if (pp->pause_flag & 4) {
        pp->erase_flag = 0;
        SysTransSet(CS_PauseDraw);
    } else if (pp->pause_flag & 8) {
        pp->erase_flag = 0;
        SysTransSet(CS_PauseDraw2);
    } else {
        switch (pp->routine_0) {
        default:
            CS_PauseMove00(pp);
            break;
        case 1:
            CS_PauseMove01(pp);
            break;
        case 2:
            CS_PauseMove02(pp);
            break;
        case 3:
            CS_PauseMove03(pp);
            break;
        case 5:
            CS_PauseMove05(pp);
            break;
        case 6:
            CS_PauseMove06(pp);
            break;
        case 7:
            CS_PauseMove07(pp);
            break;
        case 8:
            CS_PauseMove08(pp);
            break;
        case 9:
            CS_PauseMove09(pp);
            break;
        case 12:
            CS_PauseMove12(pp);
            break;
        }
    }
    SysTransSet(CS_PauseDrawSaver);
}

/* a flat rectangle */
static inline void draw_rect(int x, int y, unsigned int w, unsigned int h, unsigned int col, float z)
{
    BETA_VTX spr[2];

    spr[0].pos.x = x;
    spr[0].pos.y = y;
    spr[1].pos.x = x + w;
    spr[1].pos.y = y + h;
    spr[0].pos.z = spr[1].pos.z = z;
    spr[0].col = spr[1].col = col;
    cpBeta(spr);
}

/* the menu cursor's bar, pulsing with the menu counter */
static inline void draw_cursor(int x, int y, unsigned int w, int ctr)
{
    float blink = 128.0f + 127.0f * flSin(DEG_RAD(ANG_DEG((ctr & 15) << 12)));

    draw_rect(x, y, w, 4, (int)blink << 7 | 0xFF0080FF, 1.0f);
}

/* a black window with a white frame */
static void draw_mado(int x, int y, unsigned int w, unsigned int h)
{
    draw_rect(x, y, w, h, 0xFF000000, 1.1f);
    draw_rect(x - 2, y, 2, h, 0xFFFFFFFF, 1.0f);
    draw_rect(x + w, y, 2, h, 0xFFFFFFFF, 1.0f);
    draw_rect(x - 1, y - 2, w + 2, 2, 0xFFFFFFFF, 1.0f);
    draw_rect(x - 1, y + h, w + 2, 2, 0xFFFFFFFF, 1.0f);
}

/* a controller is unplugged */
static void CS_PauseDraw(void)
{
    char tmp[64], tmp2[64];
    int ty, len;
    float scr_w = 640.0f, scr_h = 448.0f;
    PAUSE_WORK *pp = &CS_Pause_Work;

    ty = (scr_h - 38) / 2;
    draw_mado((scr_w - 418) / 2, ty, 418, 38);
    if (pp->info[0] == 1 && pp->info[1] == 1) {
#ifdef TARGET_OVERSEAS
        strcpy(tmp, "1P,2P");
#else
        strcpy(tmp, "\x97\xBC");
#endif
    } else if (pp->info[0] == 1) {
        strcpy(tmp, "\x82P\x82o");
    } else {
        strcpy(tmp, "\x82Q\x82o");
    }
    strcat(tmp, nuke_msg[0]);
    len = strlen(tmp);
    sprintf(tmp2, "\xFF%s\xFF", tmp);
    flfntSetSize(22, 22);
    pause_pr((scr_w - len * 22 / 2) / 2 - 4, ty + 8, 16, tmp2);
}

/* the game paused itself */
static void CS_PauseDraw2(void)
{
    char tmp[64], tmp2[64];
    int ty, len;
    float scr_w = 640.0f, scr_h = 448.0f;

    ty = (scr_h - 38) / 2;
    draw_mado((scr_w - 418) / 2, ty, 418, 38);
    strcpy(tmp, apause_msg[0]);
    len = strlen(tmp);
    sprintf(tmp2, "\xFF%s\xFF", tmp);
    flfntSetSize(22, 22);
    pause_pr((scr_w - len * 22 / 2) / 2 - 4, ty + 8, 16, tmp2);
}

/* dims the screen once the pause has gone untouched for five minutes */
static void CS_PauseDrawSaver(void)
{
    unsigned int a;
    BETA_VTX spr[2];
    PAUSE_WORK *pp = &CS_Pause_Work;

    if (Psw[0].new | Psw[1].new) {
        pp->timer0 = 18000;
    }
    if (flpad_adr[0][0].stick[1].pow > 20 || flpad_adr[0][1].stick[1].pow > 20) {
        pp->timer0 = 18000;
    }
    if (pp->timer0 > 0) {
        if (--pp->timer0 == 0) {
            pp->timer1 = 0;
        }
        return;
    }
    if (pp->timer1 < 10) {
        pp->timer1++;
    }
    a = pp->timer1 * 160 / 10;
    spr[0].pos.x = 0.0f;
    spr[0].pos.y = 0.0f;
    spr[1].pos.x = 640.0f;
    spr[1].pos.y = 448.0f;
    spr[0].pos.z = spr[1].pos.z = 0.5f;
    spr[0].col = spr[1].col = a << 24;
    cpBeta(spr);
}

/* which top menu: the fight's, training's, a replay's, or a finished replay's */
static inline int pause_menu_no(PAUSE_WORK *pp)
{
    switch (Sys->cs_mode_flag) {
    case HOME_TRAINING:
        return 1;
    case HOME_REPLAY:
        if (!pp->screen_flag) {
            return 2;
        }
        return 3;
    }
    return 0;
}

static void CS_PauseMove001(PAUSE_WORK *pp)
{
    int max;
    char *tbl;
    unsigned short id, sw, trg;

    if (++pp->ctr[0] > 15) {
        pp->ctr[0] = 0;
    }
    tbl = pause_tbl[pause_menu_no(pp)];
    id = !(pp->pause_flag & 1);
    max = tbl[0];
    trg = Psw[id].on;
    sw = trg | Psw[id].repeat;
    if (pp->erase_flag) {
        if (trg & KEY_ANY_BUTTON) {
            pp->erase_flag = 0;
            CpSnd_pause_Req(0xBB, pause_pan[0]);
        }
        return;
    }
    if (joy_ok_ck_each(id)) {
        pp->routine_0 = tbl[pp->cursor + 1] + 1;
        pp->routine_1 = 0;
        pp->no_exit_flag = 1;
        pp->cur_y = 0;
#ifdef TARGET_PS2
        if (pp->routine_0 == 1) {
            CpSnd_pause_Req(0xBB, pause_pan[0]);
        } else {
            CpSnd_pause_Req(0xA9, pause_pan[0]);
        }
    } else if (joy_cancel_ck_each(id) || trg & KEY_START) {
#else
        if (pp->routine_0 != 6 && pp->routine_0 != 11) {
            CpSnd_pause_Req(0xA9, pause_pan[0]);
        }
    } else if (trg & KEY_START) {
#endif
        pp->routine_0 = 1;
        pp->routine_1 = 0;
        CpSnd_pause_Req(0xBB, pause_pan[0]);
    } else if (sw & KEY_DOWN) {
        if (++pp->cursor > max - 1) {
            pp->cursor = 0;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    } else if (sw & KEY_UP) {
        if (--pp->cursor < 0) {
            pp->cursor = max - 1;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    }
}

/* The item loop is rotated by hand, with the loop optimisations off, so its address is i + tbl and y starts after
   the guard. */
#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
static void CS_PauseDraw00(void)
{
    int max, i, pl;
    char *tbl;
    char tmp[64];
    int ty, xs, y;
    float scr_w = 640.0f, scr_h = 448.0f;
    PAUSE_WORK *pp = &CS_Pause_Work;

    if (pp->erase_flag) {
        return;
    }
    tbl = pause_tbl[pause_menu_no(pp)];
    max = tbl[0];
    y = max * 20;
    pl = !(pp->pause_flag & 1);
    ty = (scr_h - (y + 44)) / 2;
    xs = scr_w / 2;
    draw_mado(160, ty, xs, 32);
    if (!pp->screen_flag) {
        sprintf(tmp, "%cP PAUSE MENU", '1' + pl);
    } else {
        sprintf(tmp, " REPLAY DATA FINISHED.");
    }
    pause_pr((scr_w - strlen(tmp) * 14) / 2, ty + 8, 16, tmp);
    draw_mado(160, ty + 48, xs, max * 20 + 12);
    y = ty + 56 + pp->cursor * 20;
    draw_cursor(164, y + 6, xs - 8, pp->ctr[0]);
    pause_pr(173, y, 8, ">");
    i = 0;
    if (i < max) {
        y = ty + 56;
        do {
            pause_pr(187, y, 16, pause_str[tbl[i + 1]]);
            y += 20;
        } while (++i < max);
    }
}
#pragma opt_loop_invariants reset
#pragma opt_strength_reduction reset

static void CS_PauseMove010(PAUSE_WORK *pp)
{
    unsigned short id = !(pp->pause_flag & 1);

    if ((Sys->cs_mode_flag == HOME_TRAINING && Sys->turbo_speed != turbo_tbl[CS_Train_Work.option[4]])
        || (Sys->cs_mode_flag == HOME_TRAINING && Sys->act_type[id ^ 1] != 3 && CS_Train_Work.dummy[1] == 3)) {
        pp->routine_0 = 6;
        pp->routine_1 = 0;
        SysTransSet(CS_PauseDraw00);
    } else {
        pp->routine_1++;
        pp->ctr[0] = 0;
        pp->ctr[1] = 10;
        SysTransSet(CS_PauseDraw00);
    }
}

static void CS_PauseMove021(PAUSE_WORK *pp)
{
    unsigned short sw;
    int id = !(pp->pause_flag & 1);

    sw = Psw[id].on | Psw[id].repeat;
    if (joy_ok_ck_each(id)) {
        if (pp->cur_y != 0) {
            goto cancel;
        }
        pp->routine_1++;
        pp->ctr[0] = 120;
        CpSnd_pause_Req(0xA9, pause_pan[0]);
        screen_fade_set(0xFF000000, 60, 1);
        Sys->pause_disable = 1;
    } else if (joy_cancel_ck_each(id)) {
    cancel:
        pp->routine_0 = 0;
        pp->routine_1 = 0;
        pp->no_exit_flag = 0;
        CpSnd_pause_Req(0xBB, pause_pan[0]);
    } else if (sw & (KEY_LEFT | KEY_RIGHT)) {
        pp->cur_y ^= 1;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    }
}

/* EXIT's question */
static void CS_PauseDraw02(void)
{
    int yc, nc;
    float scr_w = 640.0f;
    int w = scr_w - 92 * 2;

    draw_mado(92, 172, w, 101);
#ifdef TARGET_OVERSEAS
    pause_pr(108, 186, 16, exit_msg[0]);
    pause_pr(236, 208, 16, exit_msg[1]);
#else
    pause_pr(108, 196, 16, exit_msg[0]);
#endif
    if (!CS_Pause_Work.cur_y) {
        yc = 17;
        nc = 20;
    } else {
        yc = 20;
        nc = 17;
    }
    pause_pr(264, 242, yc, "YES");
    pause_pr(348, 242, nc, "NO");
    pause_pr(320, 242, 16, "/");
}

/* the button settings back to the options */
static inline void key_cfg_sv(void)
{
    int i;
    KEY_CONF *kp;

    for (i = 0; i < 2; i++) {
        kp = &CS_Option_Work.key_conf[i];
        kp->shot1 = btn_w[i][0];
        kp->shot2 = btn_w[i][1];
        kp->shot3 = btn_w[i][2];
        kp->shot4 = btn_w[i][3];
        kp->shot5 = btn_w[i][4];
        kp->shot6 = btn_w[i][5];
        kp->shot7 = btn_w[i][6];
        kp->shot8 = btn_w[i][7];
    }
    CS_Option_Work.purupuru = btn_w[0][8] | btn_w[1][8] << 1;
}

/* CONTROLLER SETTINGS */
static void CS_PauseMove03(PAUSE_WORK *pp)
{
    switch (pp->routine_1) {
    case 0:
    default:
        pp->routine_1++;
        btn_y[0] = 0;
        btn_y[1] = 0;
        pp->cmd_list = 0;
        key_cfg_ld();
        m_ctr[0] = 0;
        m_ctr[1] = 0;
        break;
    case 1:
        CS_PauseMove031_sub(pp, 0);
        CS_PauseMove031_sub(pp, 1);
        key_cfg_sv();
        break;
    case 2:
        pp->routine_0 = 0;
        pp->routine_1 = 0;
        pp->no_exit_flag = 0;
        break;
    }
    SysTransSet(CS_PauseDraw03);
}

/* the options' button settings into the menu's copy */
static void key_cfg_ld(void)
{
    int i;
    KEY_CONF *kp;

    for (i = 0; i < 2; i++) {
        kp = &CS_Option_Work.key_conf[i];
        btn_w[i][0] = kp->shot1;
        btn_w[i][1] = kp->shot2;
        btn_w[i][2] = kp->shot3;
        btn_w[i][3] = kp->shot4;
        btn_w[i][4] = kp->shot5;
        btn_w[i][5] = kp->shot6;
        btn_w[i][6] = kp->shot7;
        btn_w[i][7] = kp->shot8;
    }
    btn_w[0][8] = CS_Option_Work.purupuru & 1;
    btn_w[1][8] = CS_Option_Work.purupuru >> 1 & 1;
}

static void CS_PauseMove031_sub(PAUSE_WORK *pp, int id)
{
    unsigned short sw;
    char max, no, old, new;

    if (++pp->ctr[id] > 15) {
        pp->ctr[id] = 0;
    }
    if (m_ctr[id] > 0) {
        m_ctr[id]--;
        return;
    }
    sw = Psw[id].on | Psw[id].repeat;
    max = p03_max[btn_y[id]];
    no = p03_key[0][btn_y[id]];
    old = btn_w[id][no];
    if (joy_ok_ck_each(id)) {
        switch (btn_y[id]) {
#ifdef TARGET_PS2
        case 10:
            goto back;
#else
        case 10:
            pp->routine_1 = 2;
            break;
#endif
        case 9:
            btn_w[id][0] = option_init_tbl.key_conf[id].shot1;
            btn_w[id][1] = option_init_tbl.key_conf[id].shot2;
            btn_w[id][2] = option_init_tbl.key_conf[id].shot3;
            btn_w[id][3] = option_init_tbl.key_conf[id].shot4;
            btn_w[id][4] = option_init_tbl.key_conf[id].shot5;
            btn_w[id][5] = option_init_tbl.key_conf[id].shot6;
            btn_w[id][6] = option_init_tbl.key_conf[id].shot7;
            btn_w[id][7] = option_init_tbl.key_conf[id].shot8;
            btn_w[id][8] = option_init_tbl.purupuru >> id & 1;
            break;
        default:
            return;
        }
        CpSnd_pause_Req(0xA9, pause_pan[id + 1]);
    } else if (joy_cancel_ck_each(id)) {
#ifdef TARGET_PS2
    back:
#endif
        pp->routine_1++;
        CpSnd_pause_Req(0xBB, pause_pan[id + 1]);
    } else if (sw & KEY_DOWN) {
        if (++btn_y[id] > 10) {
            btn_y[id] = 0;
        }
        pp->ctr[id] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[id + 1]);
    } else if (sw & KEY_UP) {
        if (--btn_y[id] < 0) {
            btn_y[id] = 10;
        }
        pp->ctr[id] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[id + 1]);
    } else if (sw & KEY_RIGHT) {
        if (no < 9) {
            new = old + 1;
#ifdef TARGET_PS2
            /* the taunt (11) can't go on a button on the console */
            if (new == 11) {
                new = 12;
            }
#endif
            if (new > max - 1) {
                new = 0;
            }
        set:
            if (old != new) {
                btn_w[id][no] = new;
                CpSnd_pause_Req(0xA8, pause_pan[id + 1]);
                if (no == 8 && new == 1) {
                    CS_Option_Work.purupuru = btn_w[0][8] | btn_w[1][8] << 1;
                    Vib_req(id, 1);
                    m_ctr[id] = 60;
                }
            }
        }
    } else if (sw & KEY_LEFT) {
        if (no < 9) {
            new = old - 1;
#ifdef TARGET_PS2
            if (new == 11) {
                new = 10;
            }
#endif
            if (new < 0) {
                new = max - 1;
            }
            goto set;
        }
    }
}

static void CS_PauseDraw03(void)
{
    char *str;
    int i, xs;
    PAUSE_WORK *pp = &CS_Pause_Work;
    float scr_w = 640.0f;

    xs = scr_w - 32 * 2;
    draw_mado(32, 74, xs, 32);
    str = pause_str[2];
    pause_pr((scr_w - strlen(str) * 14) / 2, 82, 16, str);
    xs = (xs - 16) / 2;
    for (i = 0; i < 2; i++) {
        if (player_work[i].gc_grv_flag) {
            CS_PauseDraw03_sub2(pp, i, 32, 122, xs);
        } else {
            CS_PauseDraw03_sub(pp, i, 32, 122, xs);
        }
    }
}

static void CS_PauseDraw03_sub(PAUSE_WORK *pp, int id, int tx, int ty, int xs)
{
    char *str;
    char type, no2;
    int i, x, y, d, col;

    type = CS_PadInfo[id].type == 1;
    tx = id == 0 ? tx : 328;
    draw_mado(tx, ty, xs, 252);
    if (pp->pad[id]) {
        y = ty + 8 + p03_psy[btn_y[id]] * 20;
        draw_cursor(tx + 4, y + 6, xs - 8, pp->ctr[id]);
    }
    for (i = 0; i < 11; i++) {
        col = pp->pad[id] ? 16 : 19;
        no2 = p03_key[0][i];
        str = btn_str1[p03_key[type][i]];
        d = i < 9 ? xs / 2 : xs;
        y = ty + 8 + p03_psy[i] * 20;
        pause_pr(tx + (d - strlen(str) * 14) / 2, y, col, str);
        if (p03_top[i] >= 0) {
            str = btn_str2[p03_top[i] + btn_w[id][no2]];
            x = tx + xs / 2 + (xs / 2 - strlen(str) * 14) / 2;
            pause_pr(x - 8, y, col, str);
        }
    }
}

static void CS_PauseDraw03_sub2(PAUSE_WORK *pp, int id, int tx, int ty, int xs)
{
    char *str;
    char type, no2;
    int i, x, y, d, col;
    PLW *pw = &player_work[id];
    char tmp[64];

    type = CS_PadInfo[id].type == 1;
    tx = id == 0 ? tx : 328;
    draw_mado(tx, ty, xs, 252);
    if (pp->pad[id]) {
        y = ty + 8 + p03_psy[btn_y[id]] * 20;
        draw_cursor(tx + 4, y + 6, xs - 8, pp->ctr[id]);
    }
    for (i = 0; i < 11; i++) {
        switch (i) {
        case 3:
            col = 21;
            break;
        case 4:
            col = 22;
            break;
        case 6:
            col = 23;
            break;
        default:
            col = 16;
            break;
        }
        no2 = p03_key[0][i];
        str = btn_str1[p03_key[type][i]];
        d = i < 9 ? xs / 2 : xs;
        y = ty + 8 + p03_psy[i] * 20;
        if (i != 8) {
            pause_pr(tx + (d - strlen(str) * 14) / 2, y, col, str);
        } else {
            pause_pr(tx + (d - strlen(str) * 14) / 2, y, col, "----------------");
        }
        if (p03_top[i] >= 0) {
            switch (i) {
            case 0:
                if (pw->down_esc_flag) {
                    strcpy(tmp, "TACTICAL");
                } else if (pw->down_delay_flag) {
                    strcpy(tmp, "TACTICAL");
                } else {
                    strcpy(tmp, "---------");
                }
                break;
            case 1:
                strcpy(tmp, "---------");
                break;
            case 2:
                strcpy(tmp, "PUNCH");
                break;
            case 3:
                switch (pw->roll_flag) {
                case 0:
                    strcpy(tmp, "---------");
                    break;
                case 1:
                    strcpy(tmp, "ROLLING");
                    break;
                }
                break;
            case 4:
                switch (pw->gc_atck_flag) {
                case 0:
                    strcpy(tmp, "---------");
                    break;
                case 1:
                    strcpy(tmp, "COUNTER");
                    break;
                }
                break;
            case 5:
                strcpy(tmp, "KICK");
                break;
            case 6:
                strcpy(tmp, TAUNT_STR);
                break;
            case 7:
            case 9:
                strcpy(tmp, btn_str2[p03_top[i] + btn_w[id][no2]]);
                break;
            default:
                strcpy(tmp, " ");
                break;
            }
            x = tx + xs / 2 + (xs / 2 - strlen(tmp) * 14) / 2;
            pause_pr(x - 8, y, 16, tmp);
        }
    }
    draw_rect(tx, ty, xs, 164, 0x60000000, 0.9f);
}

/* whether training item idx may not take setting no for player id's side */
static int tr_item_ck(TRAIN_WORK *tp, int idx, int no, int id)
{
    PLW *pw = &player_work[id];

    switch (idx) {
    case 5:
        return 1;
    case 0:
        if (pw->gauge_type < 0) {
            return 1;
        }
        break;
    case 1:
        switch (no) {
        case 4:
            if (!CS_PadInfo[id].connect) {
                return 1;
            }
            break;
        case 6:
            if (!tp->record_flag) {
                return 1;
            }
            break;
        }
        break;
    case 2:
        switch (no) {
        case 4:
        case 5:
            if (pw->blocking_flag != 1) {
                return 1;
            }
            break;
        }
        break;
    case 4:
        switch (no) {
        case 3:
        case 4:
            if (pw->down_esc_flag != 1) {
                return 1;
            }
            break;
        case 1:
        case 2:
            if (pw->down_delay_flag != 1) {
                return 1;
            }
            break;
        case 5:
        case 6:
        case 7:
            if (pw->down_trans_flag != 1) {
                return 1;
            }
            break;
        case 8:
            if (pw->down_esc_flag != 1 && pw->down_delay_flag != 1 && pw->down_trans_flag != 1) {
                return 1;
            }
            break;
        }
        break;
    }
    return 0;
}

/* PLAYER ACTION is locked while the fighter's gauge type is negative */
static inline int tr_action_lock(int no, int id)
{
    PLW *pw = &player_work[id];

    if (no == 1 && pw->gauge_type < 0) {
        return 1;
    }
    return 0;
}

static void CS_PauseMove071(PAUSE_WORK *pp)
{
    int i;
    unsigned short id, sw;
    char old, new, max;
    TRAIN_WORK *tp = &CS_Train_Work;

    if (++pp->ctr[0] > 15) {
        pp->ctr[0] = 0;
    }
    id = !(pp->pause_flag & 1);
    sw = Psw[id].on | Psw[id].repeat;
    max = p07_max[pp->cur_y];
    if (joy_ok_ck_each(id)) {
        switch (pp->cur_y) {
#ifdef TARGET_PS2
        case 6:
            goto back;
#else
        case 6:
            pp->routine_1++;
            break;
#endif
        case 5:
            memcpy(CS_Train_Work.dummy, train_def_tbl[0], 8);
            break;
        default:
            return;
        }
        CpSnd_pause_Req(0xA9, pause_pan[0]);
    } else if (joy_cancel_ck_each(id)) {
#ifdef TARGET_PS2
    back:
#endif
        pp->routine_1++;
        CpSnd_pause_Req(0xBB, pause_pan[0]);
    } else if (sw & KEY_DOWN) {
        if (++pp->cur_y > 6) {
            pp->cur_y = 0;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    } else if (sw & KEY_UP) {
        if (--pp->cur_y < 0) {
            pp->cur_y = 6;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    } else if (sw & KEY_RIGHT) {
        if (!tr_action_lock(pp->cur_y, id ^ 1)) {
            old = tp->dummy[pp->cur_y];
            new = old + 1;
            if (new > max - 1) {
                new = 0;
            }
            if (old != new) {
                tp->dummy[pp->cur_y] = new;
                CpSnd_pause_Req(0xA8, pause_pan[0]);
            }
        }
    } else if (sw & KEY_LEFT) {
        if (!tr_action_lock(pp->cur_y, id ^ 1)) {
            old = tp->dummy[pp->cur_y];
            new = old - 1;
            if (new < 0) {
                new = max - 1;
            }
            if (old != new) {
                tp->dummy[pp->cur_y] = new;
                CpSnd_pause_Req(0xA8, pause_pan[0]);
            }
        }
    }
    for (i = 0; i < 7; i++) {
        if (i != pp->cur_y && tr_item_ck(tp, i, tp->dummy[i], id ^ 1)) {
            tp->dummy[i] = train_def_tbl[0][i];
        }
    }
}

static void CS_PauseDraw07(void)
{
    char *str;
    int i, xs, y, c;
    PAUSE_WORK *pp = &CS_Pause_Work;
    TRAIN_WORK *tp = &CS_Train_Work;
    int id;
    float scr_w = 640.0f;

    id = (pp->pause_flag & 1) ? 0 : 1;
    xs = scr_w - 32 * 2;
    draw_mado(32, 114, xs, 32);
    str = pause_str[6];
    pause_pr((scr_w - strlen(str) * 14) / 2, 122, 16, str);
    draw_mado(32, 162, xs, 172);
    y = 170 + p07_psy[pp->cur_y] * 20;
    draw_cursor(36, y + 6, xs - 8, pp->ctr[0]);
    pause_pr(46, y, 8, ">");
    for (i = 0; i < 7; i++) {
        str = p07_str[i];
        y = 170 + p07_psy[i] * 20;
        pause_pr(60, y, 16, str);
        if (p07_top[i] >= 0) {
            str = p07_str[p07_top[i] + tp->dummy[i]];
            if (tr_item_ck(tp, i, tp->dummy[i], id ^ 1) == 0) {
                c = 16;
            } else {
                c = 19;
            }
            pause_pr(xs + 4 - strlen(str) * 14, y, c, str);
        }
    }
}

static void CS_PauseMove081(PAUSE_WORK *pp)
{
    int i;
    char old, new, max;
    unsigned short id, sw;
    TRAIN_WORK *tp = &CS_Train_Work;

    if (++pp->ctr[0] > 15) {
        pp->ctr[0] = 0;
    }
    id = !(pp->pause_flag & 1);
    sw = Psw[id].on | Psw[id].repeat;
    max = p08_max[pp->cur_y];
    if (joy_ok_ck_each(id)) {
        switch (pp->cur_y) {
#ifdef TARGET_PS2
        case 4:
            goto back;
#else
        case 4:
            pp->routine_1++;
            break;
#endif
        case 3:
            memcpy(CS_Train_Work.player, train_def_tbl[1], 8);
            break;
        default:
            return;
        }
        CpSnd_pause_Req(0xA9, pause_pan[0]);
    } else if (joy_cancel_ck_each(id)) {
#ifdef TARGET_PS2
    back:
#endif
        pp->routine_1++;
        CpSnd_pause_Req(0xBB, pause_pan[0]);
    } else if (sw & KEY_DOWN) {
        if (++pp->cur_y > 4) {
            pp->cur_y = 0;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    } else if (sw & KEY_UP) {
        if (--pp->cur_y < 0) {
            pp->cur_y = 4;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    } else if (sw & KEY_RIGHT) {
        if (!tr_action_lock(pp->cur_y, id)) {
            old = tp->player[pp->cur_y];
            new = old + 1;
            if (new > max - 1) {
                new = 0;
            }
            if (old != new) {
                tp->player[pp->cur_y] = new;
                CpSnd_pause_Req(0xA8, pause_pan[0]);
            }
        }
    } else if (sw & KEY_LEFT) {
        if (!tr_action_lock(pp->cur_y, id)) {
            old = tp->player[pp->cur_y];
            new = old - 1;
            if (new < 0) {
                new = max - 1;
            }
            if (old != new) {
                tp->player[pp->cur_y] = new;
                CpSnd_pause_Req(0xA8, pause_pan[0]);
            }
        }
    }
    for (i = 0; i < 5; i++) {
        if (i != pp->cur_y && tr_item_ck(tp, i, tp->player[i], id)) {
            tp->player[i] = train_def_tbl[1][i];
        }
    }
}

static void CS_PauseDraw08(void)
{
    char *str;
    int i, id, xs, y, c;
    PAUSE_WORK *pp = &CS_Pause_Work;
    TRAIN_WORK *tp = &CS_Train_Work;
    float scr_w = 640.0f;

    id = (pp->pause_flag & 1) ? 0 : 1;
    xs = scr_w - 32 * 2;
    draw_mado(32, 134, xs, 32);
    str = pause_str[7];
    pause_pr((scr_w - strlen(str) * 14) / 2, 142, 16, str);
    draw_mado(32, 182, xs, 132);
    y = 190 + p08_psy[pp->cur_y] * 20;
    draw_cursor(36, y + 6, xs - 8, pp->ctr[0]);
    pause_pr(46, y, 8, ">");
    for (i = 0; i < 5; i++) {
        str = p08_str[i];
        y = 190 + p08_psy[i] * 20;
        pause_pr(60, y, 16, str);
        if (p08_top[i] >= 0) {
            str = p08_str[p08_top[i] + tp->player[i]];
            if (tr_item_ck(tp, i, tp->player[i], id) == 0) {
                c = 16;
            } else {
                c = 19;
            }
            pause_pr(xs + 4 - strlen(str) * 14, y, c, str);
        }
    }
}

static void CS_PauseMove091(PAUSE_WORK *pp)
{
    char old, new, max;
    unsigned short id, sw;
    TRAIN_WORK *tp = &CS_Train_Work;

    if (++pp->ctr[0] > 15) {
        pp->ctr[0] = 0;
    }
    id = !(pp->pause_flag & 1);
    sw = Psw[id].on | Psw[id].repeat;
    max = p09_max[pp->cur_y];
    if (joy_ok_ck_each(id)) {
        switch (pp->cur_y) {
#ifdef TARGET_PS2
        case 6:
            goto back;
#else
        case 6:
            pp->routine_1++;
            break;
#endif
        case 5:
            memcpy(CS_Train_Work.option, train_def_tbl[2], 8);
            break;
        default:
            return;
        }
        CpSnd_pause_Req(0xA9, pause_pan[0]);
    } else if (joy_cancel_ck_each(id)) {
#ifdef TARGET_PS2
    /* EXIT backs out like the cancel button */
    back:
#endif
        pp->routine_1++;
        CpSnd_pause_Req(0xBB, pause_pan[0]);
    } else if (sw & KEY_DOWN) {
        if (++pp->cur_y > 6) {
            pp->cur_y = 0;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    } else if (sw & KEY_UP) {
        if (--pp->cur_y < 0) {
            pp->cur_y = 6;
        }
        pp->ctr[0] = 0;
        CpSnd_pause_Req(0xA8, pause_pan[0]);
    } else if (sw & KEY_RIGHT) {
        old = tp->option[pp->cur_y];
        new = old + 1;
        if (new > max - 1) {
            new = 0;
        }
        if (old != new) {
            tp->option[pp->cur_y] = new;
            CpSnd_pause_Req(0xA8, pause_pan[0]);
        }
    } else if (sw & KEY_LEFT) {
        old = tp->option[pp->cur_y];
        new = old - 1;
        if (new < 0) {
            new = max - 1;
        }
        if (old != new) {
            tp->option[pp->cur_y] = new;
            CpSnd_pause_Req(0xA8, pause_pan[0]);
        }
    }
}

static void CS_PauseDraw09(void)
{
    char *str;
    int i, xs, y;
    TRAIN_WORK *tp = &CS_Train_Work;
    float scr_w = 640.0f;

    xs = scr_w - 96 * 2;
    draw_mado(96, 114, xs, 32);
    str = pause_str[8];
    pause_pr((scr_w - strlen(str) * 14) / 2, 122, 16, str);
    draw_mado(96, 162, xs, 172);
    y = 170 + p09_psy[CS_Pause_Work.cur_y] * 20;
    draw_cursor(100, y + 6, xs - 8, CS_Pause_Work.ctr[0]);
    pause_pr(110, y, 8, ">");
    for (i = 0; i < 7; i++) {
        str = p09_str[i];
        y = 170 + p09_psy[i] * 20;
        pause_pr(124, y, 16, str);
        if (p09_top[i] >= 0) {
            str = p09_str[p09_top[i] + tp->option[i]];
            pause_pr(xs + 68 - strlen(str) * 14, y, 16, str);
        }
    }
}

void CS_TrainInit(void)
{
    memset(&CS_Train_Work, 0, sizeof(TRAIN_WORK));
    memcpy(CS_Train_Work.dummy, train_def_tbl[0], 8);
    memcpy(CS_Train_Work.player, train_def_tbl[1], 8);
    memcpy(CS_Train_Work.option, train_def_tbl[2], 8);
}

/* prints at a character position with the debug font */
static void pause_pr(int cx, int cy, int type, char *fmt, ...)
{
    char *cptr;
    va_list ap;

    print.cx = cx;
    print.cy = cy;
    print.type = type;
    va_start(ap, fmt);
    cptr = print.str;
    cptr += vsprintf(cptr, fmt, ap);
    *cptr = 0;
    va_end(ap);
    FontPut(&print, 0.9f);
}

#ifdef TARGET_PS2
void gcgrv_init(void)
{
    memset(&gcgrv_work, 0, sizeof(gcgrv_work));
}
#endif
