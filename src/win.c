/* The winner's scene after a match: the winners' models fly in and a line from the winner is shown. With another
   match to come, the versus screen follows with both teams' faces. */
#include "adxsub.h"
#include "continue.h"
#include "draw.h"
#include "flps2necfont.h"
#include "here.h"
#include "key.h"
#include "loader.h"
#include "main.h"
#include "msg_tbl.h"
#include "o_sub0.h"
#include "player.h"
#include "q_sound.h"
#include "scrdisp.h"
#include "screen.h"
#include "sel.h"
#include "sound.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "win.h"
#include "work.h"

/* how far the messages' shadow sits right of and below them */
#ifdef TARGET_PS2
#define MES_SHADOW 2
#else
#define MES_SHADOW 1
#endif

/* one of the scene's pieces: each of its max works runs mov and shows model mdl + its number, or with mdl2 set,
   the first shows mdl and the rest mdl2 */
typedef struct {
    void *mov;
    unsigned char max;
    unsigned char mdl;
    unsigned char mdl2;
} WIN_TBL;

static void win_demo_init(void);
static void win_demo_wait(void);
static void win_demo_main(void);
static void win_demo_exit(void);
static void win_demo_ing(void);
static void versus_wait(void);
static void versus_move(void);
static void win01_move(WORK *w);
static void win01_i(WORK *w);
static void win02_move(WORK *w);
static void win02_i(WORK *w);
static void win03_move(WORK *w);
static void win04_move(WORK *w);
static void win05_move(WORK *w);
static void win06_move(WORK *w);
static void win06_m00(WORK *w);
static void win06_m01(WORK *w);
static void win07_move(WORK *w);
static void win07_i(WORK *w);
static void win08_move(WORK *w);
static void win09_move(WORK *w);
static void vs00_move(WORK *w);
static void vs00_i(WORK *w, unsigned char pl, unsigned char type);
static void vs00_m00(WORK *w, unsigned char pl, unsigned char type);
static void vs01_move(WORK *w);
static void vs02_move(WORK *w);
static void vs02_m00(WORK *w);
static void vs02_m01(WORK *w);
static void vs02_m03(WORK *w);
static void vs03_move(WORK *w);
static void vs04_move(WORK *w);
static void vs05_move(WORK *w);

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };
/* the winner's scene */
static WIN_TBL win_tbl00[10] = {
    { win03_move, 1, 3 }, { win03_move, 1, 2 }, { win03_move, 1, 6 }, { win04_move, 1, 8 },
    { win04_move, 1, 7 }, { win05_move, 1, 9 }, { win02_move, 1, 1 }, { win01_move, 1, 0 },
    { win03_move, 1, 5 }, { win03_move, 1, 4 },
};
/* the versus screen */
static WIN_TBL win_tbl01[6] = {
    { vs00_move, 4, 21 }, { vs01_move, 2, 25 }, { vs02_move, 2, 28, 30 },
    { vs03_move, 4, 33 }, { vs04_move, 1, 27 }, { vs05_move, 2, 39, 38 },
};
/* the scene before the final boss's stage */
static WIN_TBL win_tbl02[4] = {
    { win07_move, 5, 10 }, { win08_move, 1, 11 }, { win09_move, 1, 5 }, { win09_move, 1, 4 },
};
/* each character's lines to anyone, and to each opponent */
#ifdef TARGET_OVERSEAS
char ***mes_com_tbl[24] = {
    msg_com_adr00, msg_com_adr01, msg_com_adr02, msg_com_adr03, msg_com_adr04, msg_com_adr05,
    msg_com_adr06, msg_com_adr07, msg_com_adr08, msg_com_adr09, msg_com_adr10, msg_com_adr11,
    msg_com_adr12, msg_com_adr13, msg_com_adr14, msg_com_adr15, msg_com_adr16, msg_com_adr17,
    msg_com_adr18, msg_com_adr19, msg_com_adr20, msg_com_adr21, msg_com_adr22, msg_com_adr22,
};
char ***mes_vs_tbl[24] = {
    msg_vs_adr00, msg_vs_adr01, msg_vs_adr02, msg_vs_adr03, msg_vs_adr04, msg_vs_adr05,
    msg_vs_adr06, msg_vs_adr07, msg_vs_adr08, msg_vs_adr09, msg_vs_adr10, msg_vs_adr11,
    msg_vs_adr12, msg_vs_adr13, msg_vs_adr14, msg_vs_adr15, msg_vs_adr16, msg_vs_adr17,
    msg_vs_adr18, msg_vs_adr19, msg_vs_adr20, msg_vs_adr21, msg_vs_adr22, msg_vs_adr22,
};
#else
char ***mes_com_tbl[24] = {
    msg_com_adr00_j, msg_com_adr01_j, msg_com_adr02_j, msg_com_adr03_j, msg_com_adr04_j, msg_com_adr05_j,
    msg_com_adr06_j, msg_com_adr07_j, msg_com_adr08_j, msg_com_adr09_j, msg_com_adr10_j, msg_com_adr11_j,
    msg_com_adr12_j, msg_com_adr13_j, msg_com_adr14_j, msg_com_adr15_j, msg_com_adr16_j, msg_com_adr17_j,
    msg_com_adr18_j, msg_com_adr19_j, msg_com_adr20_j, msg_com_adr21_j, msg_com_adr22_j, msg_com_adr22_j,
};
char ***mes_vs_tbl[24] = {
    msg_vs_adr00_j, msg_vs_adr01_j, msg_vs_adr02_j, msg_vs_adr03_j, msg_vs_adr04_j, msg_vs_adr05_j,
    msg_vs_adr06_j, msg_vs_adr07_j, msg_vs_adr08_j, msg_vs_adr09_j, msg_vs_adr10_j, msg_vs_adr11_j,
    msg_vs_adr12_j, msg_vs_adr13_j, msg_vs_adr14_j, msg_vs_adr15_j, msg_vs_adr16_j, msg_vs_adr17_j,
    msg_vs_adr18_j, msg_vs_adr19_j, msg_vs_adr20_j, msg_vs_adr21_j, msg_vs_adr22_j, msg_vs_adr22_j,
};
#endif
short mes_disp_y = 352;
#ifdef TARGET_OVERSEAS
/* the final boss's lines before its stage */
static char *msg_vs_tbl22[3] = {
    "You young whippersnappers!",
    "I'll teach you get in my way!",
    0,
};
#else
/* the final boss's lines before its stage: "You pests are making a racket." "Well then, let me show you my true
   power!" */
static char *msg_vs_tbl22[3] = {
    "\x82\xA8\x8E\xD7\x96\x82\x92\x8E\x82\xAA\x91\x9B\x82\xAC\x82\xE6\x82\xE9\x82\xED",
    "\x82\xC7\x82\xEA\x81" "A\x82\xED\x82\xB5\x82\xCC\x96{\x8B" "C\x82\xF0\x8C\xA9\x82\xB9\x82\xC4\x82\xE2\x82\xEB"
    "\x82\xA4\x81I",
    0,
};
#endif

char win_msg_flag; /* nonzero shows the winner's line */
char win_msg_kind; /* which of the winner's lines */
char win_msg_type; /* nonzero for a line to the loser, zero for one to anyone */

void win_demo(void)
{
    if (Sys->here_busy_flag) {
        HereDemoMain2();
        Work_move(5);
        Work_move(6);
        GameTransSet(draw_dm00);
        return;
    }
    switch (Sys->r_no_4) {
    case 0:
        if (screen_fade_ck()) {
            GameTransSet(draw_game);
        } else if (!load_busy_ck()) {
            Texture_Init();
            Work_init_all();
            win_load_model();
            Sys->r_no_4++;
            Sys->cnt_3 = 0;
            Sys->cnt_4 = 0;
            Sys->no_attend_flag = 1;
            Sys->stg_load_flag = 1;
            load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
        }
        break;
    case 1:
        win_demo_init();
        break;
    case 2:
        win_demo_wait();
        break;
    case 3:
        win_demo_main();
        break;
    case 4:
        win_demo_exit();
        break;
    case 7:
        switch (Sys->r_no_5) {
        case 0:
            if (!screen_fade_ck()) {
                Work_chain_init(5);
                if (player_work[0].keep_pl_type[0] > -1) {
                    load_sel_face(0, player_work[0].pl_new_buff[0], 1);
                }
                if (player_work[0].keep_pl_type[1] > -1) {
                    load_sel_face(4, player_work[0].pl_new_buff[1], 1);
                }
                if (player_work[1].keep_pl_type[0] > -1) {
                    load_sel_face(1, player_work[1].pl_new_buff[0], 1);
                }
                if (player_work[1].keep_pl_type[1] > -1) {
                    load_sel_face(5, player_work[1].pl_new_buff[1], 1);
                }
                player_work[0].pl_oder = 0;
                player_work[1].pl_oder = 0;
                Sys->r_no_5++;
            }
            break;
        case 1:
            versus_wait();
            break;
        case 2:
            versus_move();
            break;
        case 3:
            if (--Sys->cnt_3 == 0) {
                Sys->r_no_4 = 4;
                Sys->r_no_5 = 0;
            }
            break;
        }
        Work_move(5);
        Work_move(6);
        GameTransSet(draw_dm00);
        break;
    case 8:
        win_demo_ing();
        break;
    }
}

static void win_demo_init(void)
{
    WORK *w;
    WIN_TBL *tbl = win_tbl00;
    short i, j;

    Sys->r_no_4++;
    back_mdl_init(0);
    for (i = 0; i < sizeof(win_tbl00) / sizeof(win_tbl00[0]); tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 5, 1))) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = j;
            w->model_id = tbl->mdl + j;
            w->draw_type = 16;
            w->obj = win_mdlw_ptr[1];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
    screen_fade_set(0xFF000000, 30, SCREEN_WIPE_IN_A);
    flfntInit();
    win_msg_flag = 0;
    Sys->no_attend_flag = 1;
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
    CpSnd_stream_play(8);
#ifdef TARGET_OVERSEAS
    win_msg_type = 0;
    win_msg_kind = Rnd() & 7;
#else
    win_msg_type = Rnd() & 1;
    if (win_msg_type) {
        win_msg_kind = player_work[Sys->win_player ^ 1].pl_new_type;
    } else {
        win_msg_kind = Rnd() & 7;
    }
#endif
}

static void win_demo_wait(void)
{
    PLW *plw = &player_work[Sys->win_player];
    int xx;

    Sys->no_attend_flag = 1;
    if (!screen_fade_ck()) {
        Sys->r_no_4++;
        Sys->cnt_4 = 900;
        if (!Sys->loca_flag) {
            Sys->no_attend_flag = 0;
        } else if (player_work[Sys->win_player].my_stage_num == 3) {
            Sys->no_attend_flag = 1;
        } else {
            Sys->no_attend_flag = 0;
        }
    }
    if (!win_msg_type && (xx = plw->sys_sw_buff->new & KEY_BUTTON)) {
        if (xx == KEY_LP) {
            win_msg_kind = 0;
        }
        if (xx == KEY_MP) {
            win_msg_kind = 1;
        }
        if (xx == KEY_HP) {
            win_msg_kind = 2;
        }
        if (xx == KEY_LK) {
            win_msg_kind = 3;
        }
        if (xx == KEY_MK) {
            win_msg_kind = 4;
        }
        if (xx == KEY_HK) {
            win_msg_kind = 5;
        }
        if (xx == (KEY_LP | KEY_MP)) {
            win_msg_kind = 6;
        }
        if (xx == (KEY_LK | KEY_MK)) {
            win_msg_kind = 7;
        }
        if (xx == (KEY_HP | KEY_HK)) {
            win_msg_kind = 0;
        }
    }
    GameTransSet(draw_dm00);
}

static void win_demo_main(void)
{
    char flag;
    WORK *w;

    if (--Sys->cnt_4 == 0) {
        flag = 1;
    } else if (Sys->cnt_4 > 780) {
        flag = 0;
    } else {
        flag = Clear_demo_cut();
        flag |= Sys->sanka_flag;
    }
    if (flag) {
        if (Sys->entry_flag) {
            if (player_work[Sys->win_player].my_stage_num == 3) {
                if (Sys->loca_flag) {
                    Sys->win_player = !(Sys->stage_clr_flag & 1);
                    Sys->end_pl_id = Sys->win_player;
                    Sys->r_no_2 = 5;
                    Sys->r_no_3 = 0;
                    Sys->r_no_4 = 0;
                    Sys->r_no_5 = 0;
                    Sys->r_no_6 = 0;
                    Sys->r_no_7 = 0;
                    Sys->entry_flag = 0;
                    Sys->no_attend_flag = 1;
                    Sys->name_entry_off = 1;
                    Sys->next_ending = 1;
                    name_flag = 0;
                    over_flag = 0;
                } else {
                    Sys->r_no_4 = 8;
                    Sys->r_no_5 = 0;
                    Sys->cnt_3 = 0;
                    Sys->cnt_4 = 0;
                    CpSnd_stream_play(21);
                    if ((w = Pull_work(0, 5, 1))) {
                        w->jmp_addr = win06_move;
                        w->type = 0;
                        w->model_id = 12;
                        w->draw_type = 0x430;
                        w->obj = win_mdlw_ptr[1];
                        w->pos = pos_tbl;
                        w->scale = scale_tbl;
                        w->timer0 = 0;
                    }
                }
            } else {
                Sys->r_no_4 = 7;
                Sys->r_no_5 = 0;
                Sys->cnt_3 = 0;
                Sys->cnt_4 = 0;
                screen_fade_set(0xFF000000, 30, SCREEN_WIPE_OUT_C);
                sdStreamFadeOutN(30);
            }
        } else {
            Sys->no_attend_flag = 1;
            if (Sys->boss_mode_flag) {
                Sys->r_no_2 = 5;
                Sys->r_no_3 = 0;
            } else if (Sys->sanka_flag) {
                Sys->r_no_2 = 0;
                Sys->r_no_3 = 0;
                Sys->r_no_4 = 0;
                Sys->r_no_3 = 0;
                Sys->r_no_5 = 0;
                Sys->r_no_6 = 0;
                Sys->r_no_7 = 0;
                Sys->name_entry_off = 0;
            } else {
                Sys->r_no_2 = 3;
                Sys->r_no_3 = 4;
            }
            Sys->r_no_4 = 0;
            Sys->complete_cnt = 0;
        }
    }
    if (win_msg_flag) {
        mes_write();
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

/* the winner's line, each row with its shadow */
void mes_write(void)
{
    char ***mes_tbl;
    short y;
    char *msg;
    int i;

    if (win_msg_type) {
        mes_tbl = mes_vs_tbl[player_work[Sys->win_player].pl_new_type];
    } else {
        mes_tbl = mes_com_tbl[player_work[Sys->win_player].pl_new_type];
    }
    for (i = 0; mes_tbl[win_msg_kind][i]; i++) {
        y = mes_disp_y + i * 24;
        msg = mes_tbl[win_msg_kind][i];
        flfntSetPalette(1);
        flfntLocate(112 + MES_SHADOW, y + MES_SHADOW);
        flfntPrintf(msg);
        flfntSetPalette(0);
        flfntLocate(112, y);
        flfntPrintf(msg);
    }
}

static void win_demo_exit(void)
{
    if (!Sys->r_no_5) {
        screen_fade_set(0xFF000000, 30, SCREEN_WIPE_OUT_A);
        Sys->r_no_5++;
        Sys->cnt_5 = 30;
        sdStreamFadeOutN(30);
    } else if (Sys->r_no_5 == 1) {
        if (--Sys->cnt_5 < 0) {
            Sys->r_no_5++;
        }
    } else {
        Work_init_all();
        Sys->r_no_3 = 0;
        Sys->r_no_4 = 0;
        Sys->r_no_5 = 0;
        Sys->cnt_3 = 0;
        Sys->cnt_4 = 0;
        Sys->cnt_5 = 0;
        Sys->no_attend_flag = 1;
        player_work[0].keep_pl_win[0] = 0;
        player_work[0].keep_pl_win[1] = 0;
        player_work[0].keep_pl_win[2] = 0;
        player_work[1].keep_pl_win[0] = 0;
        player_work[1].keep_pl_win[1] = 0;
        player_work[1].keep_pl_win[2] = 0;
        sdStreamStopN();
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

/* the scene before the final boss's stage, with the boss's lines */
static void win_demo_ing(void)
{
    short y;
    char *msg;
    int i;

    if (++Sys->cnt_3 == 660) {
        Sys->r_no_4 = 7;
        Sys->r_no_5 = 0;
        Sys->cnt_3 = 0;
        Sys->cnt_4 = 0;
        screen_fade_set(0xFF000000, 30, SCREEN_WIPE_OUT_C);
        sdStreamFadeOutN(30);
    }
    if (Sys->cnt_3 > 180) {
        for (i = 0; msg_vs_tbl22[i]; i++) {
            y = mes_disp_y + i * 24;
            msg = msg_vs_tbl22[i];
            flfntSetPalette(1);
            flfntLocate(112 + MES_SHADOW, y + MES_SHADOW);
            flfntPrintf(msg);
            flfntSetPalette(0);
            flfntLocate(112, y);
            flfntPrintf(msg);
        }
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

static void versus_wait(void)
{
    WORK *w;
    WIN_TBL *tbl = win_tbl01;
    short i, j;

    for (i = 0; i < sizeof(win_tbl01) / sizeof(win_tbl01[0]); tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 5, 1))) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = j;
            if (tbl->mdl2 == 0) {
                w->model_id = tbl->mdl + j;
            } else if (j == 0) {
                w->model_id = tbl->mdl;
            } else {
                w->model_id = tbl->mdl2;
            }
            w->draw_type = 16;
            w->obj = win_mdlw_ptr[1];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
    Sys->r_no_5++;
    Sys->cnt_3 = 180;
    screen_fade_set(0xFF000000, 30, SCREEN_WIPE_IN_C);
    CpSnd_stream_play(3);
}

/* the versus screen: in its last second each player can still pick which of the team fights first */
static void versus_move(void)
{
    PLW *pw;

    if (--Sys->cnt_3 == 0) {
        Sys->r_no_5++;
        Sys->cnt_3 = 240;
        pw = &player_work[0];
        if (pw->pl_oder) {
            pw->pl_oder--;
        }
        pw->pl_type_buff = pw->pl_type = pw->keep_pl_type[pw->pl_oder];
        pw = &player_work[1];
        if (pw->pl_oder) {
            pw->pl_oder--;
        }
        pw->pl_type_buff = pw->pl_type = pw->keep_pl_type[pw->pl_oder];
        Sys->back_load_flag = 1;
        load_req_player(&player_work[0], player_work[0].pl_type_buff);
        load_req_player(&player_work[1], player_work[1].pl_type_buff);
        Sys->no_attend_flag = 1;
    } else if (Sys->cnt_3 < 60) {
        if (!player_work[0].pl_oder && Sys->entry_flag & 1) {
            player_work[0].pl_oder = pl_sel_type(&player_work[0]);
        }
        if (!player_work[1].pl_oder && Sys->entry_flag & 2) {
            player_work[1].pl_oder = pl_sel_type(&player_work[1]);
        }
    }
}

static void win01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        win01_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
                w->pos.x = -125.0f;
            } else {
                w->pos.x -= w->speed.x;
                w->speed.x += 3.05f;
            }
            break;
        case 1:
            break;
        }
        break;
    }
}

static void win01_i(WORK *w)
{
    PLW *pw = &player_work[Sys->win_player];

    if (screen_fade_ck()) {
        return;
    }
    if (++w->timer0 == 50) {
        w->routine_0++;
        w->in_screen = 1;
        w->pos.x = 576.0f;
        w->pos.y = -224.0f;
        w->speed.x = 0.0f;
        w->timer0 = 22;
        if (pw->pl_type_buff == PL_HYDRON) {
            w->model_id = 13;
        }
        if (pw->pl_type_buff == PL_PYRON) {
            w->model_id = 15;
        }
        if (pw->pl_type_buff == PL_ANAKARIS) {
            w->model_id = 17;
        }
        if (pw->pl_type_buff == PL_URIEN) {
            w->model_id = 19;
        }
    }
}

static void win02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        win02_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
                w->pos.x = 150.0f;
            } else {
                w->pos.x += w->speed.x;
                w->speed.x += 1.0f;
            }
            break;
        case 1:
            break;
        }
        break;
    }
}

static void win02_i(WORK *w)
{
    PLW *pw = &player_work[Sys->win_player];
    int partner;

    if (screen_fade_ck()) {
        return;
    }
    if (player_work[Sys->win_player].keep_pl_type[1] < 0) {
        Push_work(w);
        return;
    }
    if (++w->timer0 == 50) {
        w->routine_0++;
        w->in_screen = 1;
        w->pos.x = -80.0f;
        w->pos.y = -224.0f;
        w->speed.x = 0.0f;
        w->timer0 = 22;
        partner = pw->pl_type_buff == pw->keep_pl_type[0];
        if (pw->keep_pl_type[partner] == 17) {
            w->model_id = 14;
        }
        if (pw->keep_pl_type[partner] == 21) {
            w->model_id = 16;
        }
        if (pw->keep_pl_type[partner] == 24) {
            w->model_id = 18;
        }
        if (pw->keep_pl_type[partner] == 27) {
            w->model_id = 20;
        }
    }
}

static void win03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[5][2] = {
            { 128.0f, 128.0f }, { 128.0f, 128.0f }, { -128.0f, -128.0f }, { -128.0f, -128.0f }, { 128.0f, 128.0f },
        };

        if (screen_fade_ck()) {
            break;
        }
        if (++w->timer0 == 50) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = pos_tbl[w->model_id - 2][0];
            w->pos.y = pos_tbl[w->model_id - 2][1];
            w->speed.x = 0.0f;
            w->speed.y = 0.0f;
            w->timer0 = 22;
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
                win_msg_flag = -1;
            } else {
                if (w->pos.x < 0.0f) {
                    w->pos.x += w->speed.x;
                    w->pos.y += w->speed.y;
                } else {
                    w->pos.x -= w->speed.x;
                    w->pos.y -= w->speed.y;
                }
                w->speed.x += 0.55f;
                w->speed.y += 0.55f;
            }
            break;
        case 1:
            break;
        }
        break;
    }
}

static void win04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned char tim_tbl[2] = { 30, 72 };

        if (screen_fade_ck()) {
            break;
        }
        if (++w->timer0 == tim_tbl[w->model_id - 7]) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
        }
        break;
    }
    case 1:
        break;
    }
}

static void win05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        if (++w->timer0 == 1) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = -337.0f;
            w->pos.y = 186.0f;
            w->timer0 = 50;
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        } else {
            w->pos.x += 20.96f;
        }
        break;
    }
}

static void win06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        w->routine_0++;
        w->in_screen = 1;
        w->timer0 = 0;
        w->draw_type = 0x430;
        w->argb.r = 0.0f;
        w->argb.g = 0.0f;
        w->argb.b = 0.0f;
        w->argb.a = 0.0f;
        w->src_mode = 4;
        w->dst_mode = 5;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            win06_m00(w);
            break;
        case 1:
            win06_m01(w);
            break;
        }
        break;
    }
}

/* fade the scene in, then clear the winner's scene */
static void win06_m00(WORK *w)
{
    WORK *work;

    if (++w->timer0 == 30) {
        w->routine_1++;
        w->argb.r = 1.0f;
        w->argb.g = 1.0f;
        w->argb.b = 1.0f;
        w->argb.a = 1.0f;
        for (work = Work_chain_top[5]; work; work = work->work_next) {
            if (w != work) {
                Push_work(work);
            }
        }
    } else {
        w->argb.r += 0.0334f;
        if (w->argb.r > 1.0f) {
            w->argb.r = 1.0f;
        }
        w->argb.g = w->argb.r;
        w->argb.b = w->argb.r;
        w->argb.a = w->argb.r;
    }
}

/* fade the scene out, then set up the boss's scene */
static void win06_m01(WORK *w)
{
    WORK *wk;
    WIN_TBL *tbl;
    short i, j;

    if (++w->timer0 <= 60) {
        return;
    }
    w->argb.r -= 0.0334f;
    if (w->argb.r < 0.0f) {
        Work_chain_init(5);
        tbl = win_tbl02;
        for (i = 0; i < sizeof(win_tbl02) / sizeof(win_tbl02[0]); tbl++, i++) {
            for (j = 0; j < tbl->max; j++) {
                if (!(wk = Pull_work(0, 5, 1))) {
                    return;
                }
                wk->jmp_addr = tbl->mov;
                wk->type = j;
                if (tbl->mdl == 10) {
                    wk->model_id = 10;
                } else {
                    wk->model_id = tbl->mdl + j;
                }
                wk->draw_type = 16;
                wk->obj = win_mdlw_ptr[1];
                wk->pos = pos_tbl;
                wk->scale = scale_tbl;
                wk->timer0 = 0;
            }
        }
    } else {
        w->argb.g = w->argb.r;
        w->argb.b = w->argb.r;
        w->argb.a = w->argb.r;
    }
}

static void win07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        win07_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 < 55) {
                w->pos.x -= w->speed.x;
                w->speed.x -= 0.36f;
                if (w->pos.x < 0.0f) {
                    w->pos.x = 0.0f;
                }
            } else if (w->type == 4) {
                w->routine_1++;
            } else {
                Push_work(w);
            }
            break;
        case 1:
            if (++w->timer0 > 100) {
                w->argb.a = 0.5f;
            }
            break;
        }
        break;
    }
}

static void win07_i(WORK *w)
{
    unsigned short tim_tbl[5] = { 21, 16, 11, 6, 1 };

    if (screen_fade_ck()) {
        return;
    }
    if (++w->timer0 == tim_tbl[w->type]) {
        w->routine_0++;
        w->in_screen = 1;
        w->timer0 = 0;
        w->pos.x = 560.0f;
        w->speed.x = 20.0f;
        w->draw_type = 0x430;
        w->argb.r = 1.0f;
        w->argb.g = 1.0f;
        w->argb.b = 1.0f;
        if (w->type == 4) {
            w->argb.a = 1.0f;
        } else {
            w->argb.a = 0.5f;
        }
    }
}

static void win08_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        if (++w->timer0 == 60) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 60;
            w->draw_type = 0x430;
            w->argb.r = 0.0f;
            w->argb.g = 0.0f;
            w->argb.b = 0.0f;
            w->argb.a = 0.0f;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 == 90) {
                w->routine_1++;
                w->argb.r = 1.0f;
                w->argb.g = 1.0f;
                w->argb.b = 1.0f;
                w->argb.a = 1.0f;
            } else {
                w->argb.r += 0.0334f;
                if (w->argb.r > 1.0f) {
                    w->argb.r = 1.0f;
                }
                w->argb.g = w->argb.r;
                w->argb.b = w->argb.r;
                w->argb.a = w->argb.r;
            }
            break;
        case 1:
            break;
        }
        break;
    }
}

static void win09_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        if (++w->timer0 == 80) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = 0.0f;
            w->pos.y = -128.0f;
            w->timer0 = 80;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 == 90) {
                w->routine_1++;
                w->pos.x = 0.0f;
                w->pos.y = 0.0f;
            } else {
                w->pos.y += 12.8f;
            }
            break;
        case 1:
            break;
        }
        break;
    }
}

/* the four faces, by pl (the team) and type (first or second of it) */
static void vs00_move(WORK *w)
{
    unsigned char pl = w->type >= 2;
    unsigned char type = w->type & 1;

    switch (w->routine_0) {
    case 0:
        vs00_i(w, pl, type);
        break;
    case 1:
        if (screen_fade_ck()) {
            break;
        }
        switch (w->routine_1) {
        case 0:
            vs00_m00(w, pl, type);
            break;
        case 1:
            break;
        }
        break;
    }
}

static void vs00_i(WORK *w, unsigned char pl, unsigned char type)
{
    unsigned char tbl;
    float pos_tbl[6][2] = {
        { -453.0f, 67.0f }, { -453.0f, -118.0f }, { 453.0f, 67.0f }, { 453.0f, -118.0f }, { -453.0f, 0.0f }, { 453.0f, 0.0f },
    };
    float mov_tbl[6][2] = {
        { 56.0f, 0.0f }, { 49.0f, 0.0f }, { -56.0f, 0.0f }, { -49.0f, 0.0f }, { 46.0f, 0.0f }, { -46.0f, 0.0f },
    };

    if (player_work[pl].keep_pl_type[type] < 0) {
        Push_work(w);
        return;
    }
    w->routine_0++;
    w->in_screen = 1;
    if (type == 0) {
        if (player_work[pl].keep_pl_type[1] < 0) {
            if (pl == 0) {
                tbl = 4;
            } else {
                tbl = 5;
            }
        } else if (pl == 0) {
            tbl = 0;
        } else {
            tbl = 2;
        }
    } else if (pl == 0) {
        tbl = 1;
    } else {
        tbl = 3;
    }
    w->pos.x = pos_tbl[tbl][0];
    w->pos.y = pos_tbl[tbl][1];
    w->speed.x = mov_tbl[tbl][0];
    w->speed.y = mov_tbl[tbl][1];
    w->timer0 = 0;
}

static void vs00_m00(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[6][2] = {
        { -143.0f, 89.0f }, { -185.0f, -97.0f }, { 143.0f, 89.0f }, { 185.0f, -97.0f }, { -200.0f, 0.0f }, { 200.0f, 0.0f },
    };
    float mov_tbl[6][2] = {
        { -5.6f, 2.2f }, { -4.9f, 2.1f }, { 5.6f, 2.2f }, { 4.9f, 2.1f }, { -4.6f, 0.0f }, { 4.6f, 0.0f },
    };
    unsigned char tbl;

    if (++w->timer0 <= 55) {
        return;
    }
    if (type == 0) {
        if (player_work[pl].keep_pl_type[1] < 0) {
            if (pl == 0) {
                tbl = 4;
            } else {
                tbl = 5;
            }
        } else if (pl == 0) {
            tbl = 0;
        } else {
            tbl = 2;
        }
    } else if (pl == 0) {
        tbl = 1;
    } else {
        tbl = 3;
    }
    w->pos.x += w->speed.x;
    w->pos.y += mov_tbl[tbl][1];
    w->speed.x += mov_tbl[tbl][0];
    if (w->timer0 == 65) {
        w->routine_1++;
        w->pos.x = pos_tbl[tbl][0];
        w->pos.y = pos_tbl[tbl][1];
    }
}

static void vs01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned char tim_tbl[2] = { 1, 5 };

        if (screen_fade_ck()) {
            break;
        }
        w->routine_0++;
        w->timer0 = tim_tbl[w->type];
        if (w->type == 0) {
            CpSnd_cm_sd_Req(0xAC, 8);
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0: {
            float pos_tbl[2][2] = { { -97.5f, -237.5f }, { 97.0f, 237.0f } };
            float spd_tbl[2][2] = { { 20.8f, 97.75f }, { -20.8f, -97.8f } };

            if (--w->timer0 == 0) {
                w->in_screen = 1;
                w->routine_1++;
                w->pos.x = pos_tbl[w->type][0];
                w->pos.y = pos_tbl[w->type][1];
                w->speed.x = spd_tbl[w->type][0];
                w->speed.y = spd_tbl[w->type][1];
                w->timer0 = 11;
            }
            break;
        }
        case 1:
            w->pos.x += w->speed.x;
            w->pos.y += w->speed.y;
            if (--w->timer0 == 1) {
                if (++w->timer1 == 3) {
                    Push_work(w);
                } else {
                    w->routine_1 = 0;
                }
            }
            break;
        }
        break;
    }
}

static void vs02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned char tim_tbl[2] = { 5, 8 };

        if (screen_fade_ck()) {
            break;
        }
        w->routine_0++;
        w->timer0 = tim_tbl[w->type];
        w->timer1 = 0;
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0:
            vs02_m00(w);
            break;
        case 1:
            vs02_m01(w);
            break;
        case 2:
            if (--w->timer0 == 0) {
                if (w->type == 0) {
                    w->model_id = 32;
                    w->speed.x = -5.0f;
                    w->speed.y = -1.071f;
                } else {
                    w->model_id = 37;
                    w->speed.x = 4.857f;
                    w->speed.y = 1.071f;
                }
                w->scale.x = 2.0f;
                w->scale.y = 2.0f;
                w->scale.z = 2.0f;
                w->timer0 = 14;
                w->routine_1++;
            }
            break;
        case 3:
            vs02_m03(w);
            break;
        }
        break;
    case 2:
        break;
    }
}

static void vs02_m00(WORK *w)
{
    float pos_tbl[2][2] = { { -44.0f, 15.0f }, { 46.0f, -15.0f } };
    unsigned char tim_tbl[2] = { 11, 12 };

    if (--w->timer0 != 0) {
        return;
    }
    w->in_screen = 1;
    w->routine_1++;
    if (w->timer1 == 0) {
        w->pos.x = pos_tbl[w->type][0];
        w->pos.y = pos_tbl[w->type][1];
        w->timer0 = tim_tbl[w->type];
    } else {
        if (w->type == 0) {
            w->model_id = 32;
            w->speed.x = -5.0f;
        } else {
            w->model_id = 37;
            w->speed.x = 4.857f;
        }
        w->scale.x = 2.0f;
        w->scale.y = 2.0f;
        w->scale.z = 2.0f;
        w->timer0 = 14;
        w->routine_1 = 2;
    }
}

static void vs02_m01(WORK *w)
{
    unsigned char tim_tbl[2][2] = { { 11, 9 }, { 10, 6 } };

    if (--w->timer0 != 0) {
        return;
    }
    w->timer0 = tim_tbl[w->type][w->timer1];
    if (++w->timer1 == 2) {
        w->routine_1++;
        if (w->type == 0) {
            w->model_id = 32;
            w->speed.x = 0.2f;
            w->speed.x = 0.2f; /* both sides set speed.x twice: the second was likely meant for speed.y */
        } else {
            w->model_id = 37;
            w->speed.x = 0.333f;
            w->speed.x = 0.2f;
        }
        w->scale.x = 2.0f;
        w->scale.y = 2.0f;
        w->scale.z = 2.0f;
    } else {
        w->model_id++;
    }
}

static void vs02_m03(WORK *w)
{
    w->pos.x += w->speed.x;
    w->pos.y += w->speed.y;
    w->scale.x -= 0.0715f;
    w->scale.y = w->scale.x;
    w->scale.z = w->scale.x;
    if (--w->timer0 == 0) {
        w->routine_0++;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->scale.z = 1.0f;
        if (w->type == 0) {
            w->pos.x = -114.0f;
        } else {
            w->pos.x = 114.0f;
        }
        w->pos.y = 0.0f;
    }
}

static void vs03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        w->routine_0++;
        if (w->type == 3) {
            w->timer0 = 51;
        } else {
            w->timer0 = 50;
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            w->in_screen = 1;
            w->routine_0++;
        }
        break;
    case 2:
        break;
    }
}

static void vs04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        w->routine_0++;
        w->timer0 = 45;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->timer0 = 15;
                w->in_screen = 1;
                w->routine_1++;
                w->pos.x = -354.0f;
            }
            break;
        case 1:
            w->pos.x += 91.866f;
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void vs05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (screen_fade_ck()) {
            break;
        }
        w->routine_0++;
        w->timer0 = 58;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
                w->in_screen = 1;
                w->scale.x = 1.4f;
                w->scale.y = 1.4f;
                w->scale.z = 1.4f;
            }
            break;
        case 1:
            if (++w->timer0 == 8) {
                w->routine_0++;
                w->scale.x = 1.0f;
                w->scale.y = 1.0f;
                w->scale.z = 1.0f;
            } else {
                w->scale.x -= 0.05f;
                w->scale.y = w->scale.x;
                w->scale.z = w->scale.x;
            }
            break;
        }
        break;
    case 2:
        break;
    }
}
