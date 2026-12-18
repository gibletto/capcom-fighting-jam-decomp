/* sel: the character select: each side's cursor and choices, the models that dress the screen, and the hand-off
   to the versus screen. */
#include "common.h"
#include "player.h"
#include "system.h"
#include "sysdemo.h"
#include "work.h"
#include "o_sub0.h"
#include "q_sound.h"
#include "sound.h"
#include "screen.h"
#include "scrdisp.h"
#include "trans.h"
#include "draw.h"
#include "here.h"
#include "game.h"
#include "adxsub.h"
#include "loader.h"
#include "main.h"
#include "continue.h"
#include "string.h"
#include "key.h"
#include "sel.h"
#ifdef TARGET_PS2
#include "drawsub.h"
#include "op_mode.h"
#include "pause.h"
#include "sub0.h"
#endif

/* one register for each variable, for the whole routine */
#pragma opt_lifetimes off

/* a model on the select screen: its routine and its model numbers */
typedef struct {
    void (*mov_tbl)(WORK *); /* 0x0 */
    short *mdl_tbl;          /* 0x4 */
    char x;                  /* 0x8 */
    char y;                  /* 0x9 */
} SEL_MDL;

#ifdef TARGET_PS2
/* a run of the versus screen's models: its routine, its count and its first model */
typedef struct {
    void (*mov)(WORK *); /* 0x0 */
    short max;           /* 0x4 */
    short mdl;           /* 0x6 */
} SEL_VS;
#endif

static void sel_init(void);
static void sel_wait(void);
static void sel_main(void);
static void sel_exit(void);
static void sel_ewait(void);
static void sel_ewait2(void);
static void sel_init_sub(void);
static void sel_m00(void);
static void sel_m03(void);
#ifdef TARGET_PS2
static void sel_m01(void);
static void sel_m04(void);
static char sel_sel_stg(PLW *pw);
static void sel_sel_handi(PLW *pw);
static void vs_mdl_init(unsigned char no);
static void vs00_move(WORK *w);
static void vs01_move(WORK *w);
static void vs02_move(WORK *w);
static void vs03_move(WORK *w);
static void vs03_m(WORK *w);
static void vs04_move(WORK *w);
static void vs05_move(WORK *w);
static void vs05_m(WORK *w);
static void sel_pause_check(void);
static void sel_pause_main(void);
static void sel_pause_draw(void);
static void draw_mado(int x, int y, unsigned int w, unsigned int h);
#endif
static void sel_pl_main(PLW *pw);
static void cur_move_check(unsigned char pl, char x, char y);
static void sel_time_check(void);
static void sel_sanka_ini(PLW *pw, int i);
static void player_sanka_set(void);
static void sel01_move(WORK *w);
static void sel02_move(WORK *w);
/* The model shrinks away, then frees itself. */
static inline void sel_shrink_move(WORK *w)
{
    w->scale.x -= w->speed.x;
    w->scale.y = w->scale.x;
    w->scale.z = w->scale.x;
    w->speed.x += 0.005f;
    if (w->scale.x < 0.0f) {
        Push_work(w);
    }
}

static void sel03_move(WORK *w);
static void sel04_move(WORK *w);
static void sel05_move(WORK *w);
static void sel06_move(WORK *w);
static void sel07_move(WORK *w);
static void sel08_move(WORK *w);
static void sel09_move(WORK *w);
static void sel10_move(WORK *w);
static void sel11_move(WORK *w);
static void sel12_move(WORK *w);
static void sel13_move(WORK *w);
static void sel14_move(WORK *w);
static void sel15_move(WORK *w);
static void sel16_move(WORK *w);
static void sel17_move(WORK *w);
static void sel02_i02(WORK *w);
static void sel03_i01(WORK *w);
static void sel06_i01(WORK *w);
static void sel07_i00(WORK *w, unsigned char pl, unsigned char type);
static void sel07_i01(WORK *w, unsigned char pl, unsigned char type);
static void sel08_i00(WORK *w, unsigned char pl, unsigned char type);
static void sel09_i00(WORK *w, unsigned char pl, unsigned char type);
static inline void sel09_i01(WORK *w, unsigned char pl, unsigned char type);
static void sel09_m(WORK *w, unsigned char pl, unsigned char type);
static void sel09_e00(WORK *w, unsigned char pl, unsigned char type);
static void sel09_e01(WORK *w, unsigned char pl, unsigned char type);
static void sel10_m00(WORK *w, unsigned char pl);
static void sel10_m01(WORK *w, unsigned char pl);
static void sel11_i(WORK *w);
static void sel11_m00(WORK *w);
static inline void sel11_m01(WORK *w);
static void sel11_w(WORK *w);
static void sel14_m00(WORK *w);
static void sel14_m01(WORK *w);
static void sel14_m03(WORK *w);
static void back_move(WORK *w);

#ifdef TARGET_PS2
/* the stage picked at each place of the select's stage list */
static short stg_sel_tbl[11] = { 2, 9, 3, 8, 4, 5, 6, 7, 10, 12, 11 };
#endif

static Vec3 pos_tbl = { 0.0f, 0.0f, -0.1f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };

/* each model's count, then its model numbers, or the first of a run after a -1 */
static short mdl_tbl01[3] = { 2, 0, 0 };
static short mdl_tbl02[3] = { 12, 10, -1 };
static short mdl_tbl03[3] = { 5, 22, -1 };
static short mdl_tbl04[3] = { 2, 27, -1 };
static short mdl_tbl05[3] = { 2, 29, -1 };
static short mdl_tbl06[3] = { 5, 31, -1 };
static short mdl_tbl09[3] = { 4, 76, -1 };
static short mdl_tbl07[9] = { 8, 37, 37, 36, 36, 39, 39, 38, 38 };
static short mdl_tbl08[5] = { 4, 40, 40, 52, 52 };
static short mdl_tbl10[5] = { 4, 63, 65, 64, 66 };
static short mdl_tbl11_0[3] = { 2, 73, -1 };
static short mdl_tbl11_1[3] = { 2, 75, 75 };
static short mdl_tbl12[3] = { 2, 69, 69 };
static short mdl_tbl17[3] = { 2, 94, 93 };
static short mdl_tbl13[3] = { 2, 80, -1 };
static short mdl_tbl14[3] = { 2, 83, 85 };
static short mdl_tbl15[3] = { 4, 88, -1 };
static short mdl_tbl16[3] = { 1, 82, -1 };

static SEL_MDL mdl_tbl[18] = {
    { sel09_move, mdl_tbl09, 0, 0 },   { sel01_move, mdl_tbl01, 0, 0 },   { sel02_move, mdl_tbl02, 0, 0 },
    { sel11_move, mdl_tbl11_0, 0, 0 }, { sel03_move, mdl_tbl03, 0, 0 },   { sel04_move, mdl_tbl04, 0, 0 },
    { sel05_move, mdl_tbl05, 0, 0 },   { sel06_move, mdl_tbl06, 0, 0 },   { sel07_move, mdl_tbl07, 0, 0 },
    { sel08_move, mdl_tbl08, 0, 0 },   { sel10_move, mdl_tbl10, 0, 0 },   { sel11_move, mdl_tbl11_1, 0, 0 },
    { sel12_move, mdl_tbl12, 0, 0 },   { sel13_move, mdl_tbl13, 0, 0 },   { sel14_move, mdl_tbl14, 0, 0 },
    { sel15_move, mdl_tbl15, 0, 0 },   { sel16_move, mdl_tbl16, 0, 0 },   { sel17_move, mdl_tbl17, 0, 0 },
};

/* each grid place's position on the screen */
static float cur_pos_tbl[23][2] = {
    { -108.0f, 32.0f },  { 21.0f, 83.5f },   { -67.0f, 32.0f },   { -108.0f, -17.0f }, { -67.0f, -17.0f },
    { -65.0f, -121.0f }, { 66.0f, -72.5f },  { 25.0f, -72.5f },   { -65.0f, -72.5f },  { -24.0f, -121.0f },
    { -24.0f, -72.5f },  { 115.0f, -74.0f }, { 109.0f, 32.0f },   { 68.0f, 32.0f },    { 109.0f, -17.0f },
    { 68.0f, -17.0f },   { -20.0f, 83.5f },  { 21.0f, 35.0f },    { 66.0f, -121.0f },  { 25.0f, -121.0f },
    { -20.0f, 35.0f },   { -114.0f, -74.0f }, { 0.0f, -18.0f },
};

/* the grid place at each cursor position, -1 for none: as moved, and as taken for the second choice */
static const char cur_mv_tbl[5][6] = {
    { -1, -1, 16, 1, -1, -1 }, { 0, 2, 20, 17, 13, 12 }, { 3, 4, 22, 22, 15, 14 },
    { 21, 8, 10, 7, 6, 11 },   { -1, 5, 9, 19, 18, -1 },
};
static const char next_cur_tbl[5][6] = {
    { -1, -1, 1, 16, -1, -1 }, { 2, 0, 17, 20, 12, 13 }, { 4, 3, 10, 10, 14, 15 },
    { 3, 10, 8, 6, 7, 14 },    { -1, 9, 5, 18, 19, -1 },
};

/* the character at each grid place */
static unsigned char pl_id_tbl[23] = {
    0, 2, 3, 4, 10, 11, 16, 17, 18, 19, 20, 21, 22, 31, 24, 25, 26, 27, 28, 29, 44, 45, 34,
};

/* each character's grid place */
unsigned char pl_new_id_tbl[PL_MAX] = {
    0, 0, 1,  2,  3,  0,  0,  0,  0, 0, 4,  5, 0,  0,  0,  0, 6,  7,  8,  9,  10, 11, 12, 0,
    14, 15, 16, 17, 18, 19, 0, 13, 0, 0, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 21, 0, 0,
};

/* the select's kind for each Sys->cs_mode_flag */
static char sel_mode_tbl[8] = { 0, 2, 1, 3, 0, 0, 0, 0 };

/* MW lays .bss out last declared first. */
unsigned char disable_request;
#ifdef TARGET_PS2
short stage_select;
#endif
CUR_POS cur_pos_wk[2];
PL_SEL_WORK pl_sel_wk[2];
char sel_chr_ok[4];
unsigned char key_cng_flag;
static unsigned char vs_flag;
static unsigned char sel_flag;

int SelectMainMove(void)
{
    static void (*sel_main_jmp[6])(void) = { sel_init, sel_wait, sel_main, sel_exit, sel_ewait, sel_ewait2 };

    switch (Sys->r_no_3) {
    case 0:
        Sys->r_no_3++;
        Sys->demo_init_load = 0;
        SelectWork.freeDT = sel_mode_tbl[Sys->cs_mode_flag];
        sel_init_sub();
        return 0;
    case 1:
        sel_main_jmp[SelectWork.r_no[0]]();
        return 0;
    }
    if (Sys->r_no_2 == 1) {
        Sys->r_no_2 = 2;
    }
    Sys->r_no_3 = 0;
    return 1;
}

/* Starts the select screen: clears the works, loads the models and puts them up, and resets the cursors. */
static void sel_init(void)
{
    WORK *w;
    void (*mov)(WORK *);
    short *mdl;
    short max;
    short chr;
    short i;
    short j;

    SelectWork.r_no[0]++;
    Sys->cnt_3 = 3600;
    Sys->no_attend_flag = 1;
    Work_init_all();
    Texture_Init();
    load_req_kill();
    sel_load_model();
    back_mdl_init(0);
    for (i = 0; i < sizeof(mdl_tbl) / sizeof(mdl_tbl[0]); i++) {
        mov = mdl_tbl[i].mov_tbl;
        mdl = mdl_tbl[i].mdl_tbl;
        max = mdl[0];
        chr = mdl[1];
        mdl = (short *)((int *)mdl + 1);
        for (j = 0; j < max; j++) {
            w = Pull_work(0, 5, 1);
            if (!w) {
                return;
            }
            w->jmp_addr = mov;
            w->draw_type = 16;
            w->type = j;
            w->obj = sel_mdlw_ptr[0];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            if (*mdl < 0) {
                w->model_id = chr;
            } else {
                w->model_id = mdl[j - 1];
            }
            if (w->model_id == 75) {
                w->type += 2;
            }
            chr++;
        }
    }
    cur_pos_wk[0].x = 0;
    cur_pos_wk[0].y = 1;
    cur_pos_wk[1].x = 5;
    cur_pos_wk[1].y = 1;
    sel_chr_ok[0] = -1;
    sel_chr_ok[1] = -1;
    sel_chr_ok[2] = -1;
    sel_chr_ok[3] = -1;
    if (Sys->use_player[0] & (1 << pl_new_id_tbl[45])) {
        sel_chr_ok[0] = 0;
    }
    if (Sys->use_player[0] & (1 << pl_new_id_tbl[21])) {
        sel_chr_ok[1] = 0;
    }
    if (Sys->use_player[0] & (1 << pl_new_id_tbl[34])) {
        sel_chr_ok[2] = 0;
    }
    sel_chr_ok[2] = 0;
    key_cng_flag = 0;
#ifndef TARGET_PS2
    sel_chr_ok[0] = -1;
    sel_chr_ok[1] = -1;
#endif
}

static void sel_wait(void)
{
    switch (SelectWork.r_no[1]) {
    case 0:
        if (!load_busy_ck()) {
            SelectWork.r_no[1]++;
            if (!SelectWork.freeDT) {
                Sys->no_attend_flag = 0;
            }
            screen_fade_set(0xFF000000, 30, 0);
            Sys->cnt_4 = 70;
            CpSnd_stream_play(2);
        }
        break;
    case 1:
        if (!screen_fade_ck() && --Sys->cnt_4 == 0) {
            SelectWork.r_no[1] = 0;
            SelectWork.r_no[0] = 2;
        }
        break;
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

/* Each side's choices into its fighter: its characters and colors for the rounds. */
static void player_sanka_set(void)
{
    PLW *pw;
    short i;
    short j;

    player_work[0].gc_grv_flag = 0;
    player_work[1].gc_grv_flag = 0;
    gcgrv_work.grv[0] = 1;
    gcgrv_work.grv[1] = 1;
    for (i = 0, pw = player_work; i < 2; i++, pw++) {
        pw->keep_pl_win[0] = 0;
        pw->keep_pl_win[1] = 0;
        pw->keep_pl_win[2] = 0;
        if (SelectWork.keep_sanka_flag & pw->pl_flag) {
            pw->keep_pl_num = 2;
            pw->keep_pl_type[0] = pl_id_tbl[pl_sel_wk[i].sel[0]];
            pw->keep_pl_col[0] = pl_sel_wk[i].col[0];
            pw->pl_new_buff[0] = pl_sel_wk[i].sel[0];
            pw->keep_pl_type[1] = pl_id_tbl[pl_sel_wk[i].sel[1]];
            pw->keep_pl_col[1] = pl_sel_wk[i].col[1];
            pw->pl_new_buff[1] = pl_sel_wk[i].sel[1];
            if (Sys->fix_mode == 1 && Sys->round_mode > 1) {
                for (j = 1; j < Sys->round_mode; j++) {
                    pw->keep_pl_type[j] = pw->keep_pl_type[0];
                    pw->keep_pl_col[j] = pw->keep_pl_col[0];
                }
                pw->keep_pl_type[j] = -1;
            }
        }
        pw->pl_new_type = pw->pl_new_buff[0];
        pw->pl_type_buff = pw->pl_type = pw->keep_pl_type[0];
        pw->pl_color_buff = pw->pl_color = pw->keep_pl_col[0];
    }
    Sys->entry_flag |= Sys->sanka_flag;
    Sys->sanka_flag = 0;
}

#ifdef TARGET_PS2
static void sel_main(void)
{
    if (Sys->here_busy_flag && SelectWork.r_no[1]) {
        HereDemoMain2();
    } else {
        sel_pause_check();
        if (SelectWork.pause_flag) {
            sel_pause_main();
        } else {
            switch (SelectWork.r_no[1]) {
            case 0:
                sel_m00();
                break;
            case 1:
                sel_m01();
                break;
            case 2:
                if (--Sys->cnt_4 == 0) {
                    vs_flag = 0xFF;
                    SelectWork.r_no[1]++;
                    Sys->cnt_4 = 180;
                    CpSnd_stream_play(3);
                    player_work[0].pl_oder = 0;
                    player_work[1].pl_oder = 0;
                }
                break;
            case 3:
                sel_m03();
                break;
            case 4:
                sel_m04();
                break;
            case 5:
                /* both sides set their handicaps */
                if (Sys->cnt_4) {
                    Sys->cnt_4--;
                    break;
                }
                if (!SelectWork.sel_wait_flag[0]) {
                    sel_sel_handi(&player_work[0]);
                }
                if (!SelectWork.sel_wait_flag[1]) {
                    sel_sel_handi(&player_work[1]);
                }
                if (SelectWork.sel_wait_flag[0] + SelectWork.sel_wait_flag[1] == 2) {
                    Sys->handicap[0] = SelectWork.now_sel_no[0];
                    Sys->handicap[1] = SelectWork.now_sel_no[1];
                    SelectWork.r_no[1]++;
                    Sys->cnt_4 = 60;
                }
                break;
            case 6:
                /* the music fades out; training goes straight on */
                if (--Sys->cnt_4 == 0) {
                    if (SelectWork.freeDT == 3) {
                        SelectWork.r_no[1] = 3;
                        Sys->cnt_4 = 60;
                    } else {
                        SelectWork.r_no[1] = 2;
                        sel_flag = 0xFF;
                        Sys->cnt_4 = 30;
                    }
                    sdStreamFadeOutN(Sys->cnt_4);
                }
                break;
            }
        }
    }
    if (!SelectWork.pause_flag) {
        Work_move(5);
        Work_move(6);
    }
    GameTransSet(draw_dm00);
}
#else
static void sel_main(void)
{
    if (Sys->here_busy_flag && SelectWork.r_no[1]) {
        HereDemoMain2();
    } else {
        switch (SelectWork.r_no[1]) {
        case 0:
            sel_m00();
            break;
        case 1:
            if (--Sys->cnt_4 == 0) {
                sel_flag = 0xFF;
                SelectWork.r_no[1]++;
                Sys->cnt_4 = 30;
                sdStreamFadeOutN(Sys->cnt_4);
            }
            break;
        case 2:
            if (--Sys->cnt_4 == 0) {
                vs_flag = 0xFF;
                SelectWork.r_no[1]++;
                Sys->cnt_4 = 180;
                CpSnd_stream_play(3);
                player_work[0].pl_oder = 0;
                player_work[1].pl_oder = 0;
            }
            break;
        case 3:
            sel_m03();
            break;
        }
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}
#endif

/* Side pl's current choice takes color col, or the other color when the other side has that character in col. */
static inline void sel_col_set(unsigned char pl, unsigned char col)
{
    unsigned char num = pl_sel_wk[pl].ctr;
    unsigned char chr = pl_sel_wk[pl].sel[num];
    unsigned char i;

    for (i = 0; i < 2; i++) {
        if (chr == pl_sel_wk[pl ^ 1].sel[i] && col == pl_sel_wk[pl ^ 1].col[i]) {
            col ^= 1;
            break;
        }
    }
    pl_sel_wk[pl].col[num] = col;
}

static void sel_m00(void)
{
    unsigned char pl;

    if (!SelectWork.freeDT && --Sys->cnt_3 < 0) {
        Sys->cnt_3 = 3600;
    }
    if (SelectWork.keep_sanka_flag & 1) {
        sel_pl_main(&player_work[0]);
    }
    if (SelectWork.keep_sanka_flag & 2) {
        sel_pl_main(&player_work[1]);
    }
    sel_time_check();
    if (!SelectWork.freeDT && SelectWork.keep_sanka_flag != Sys->sanka_flag) {
        if (SelectWork.keep_sanka_flag & 1) {
            sel_sanka_ini(&player_work[1], 1);
            pl_sel_wk[1].tim = 60;
        } else if (SelectWork.keep_sanka_flag & 2) {
            sel_sanka_ini(&player_work[0], 0);
            pl_sel_wk[0].tim = 60;
        }
        SelectWork.keep_sanka_flag |= Sys->sanka_flag;
        Sys->cnt_3 = 3600;
    }
    if (SelectWork.keep_sanka_flag != 3) {
        pl = (SelectWork.keep_sanka_flag & 1) != 0;
        if (SelectWork.freeDT == 3) {
            if (pl_sel_wk[pl ^ 1].ctr == 1) {
                CS_Train_Work.key_cng_flag ^= 1;
                SelectWork.keep_sanka_flag |= player_work[pl].pl_flag;
                pl_sel_wk[0].tim = 60;
                pl_sel_wk[1].tim = 60;
            }
        } else if (pl_sel_wk[pl ^ 1].ctr == 2) {
            SelectWork.r_no[1]++;
            Sys->cnt_4 = 120;
            pl_sel_wk[pl].ctr = 2;
            pl_sel_wk[pl].num = 2;
            pl_sel_wk[pl].sel[0] = player_work[pl].pl_new_buff[0];
            pl_sel_wk[pl].sel[1] = player_work[pl].pl_new_buff[1];
            pl_sel_wk[pl].now = 1;
            sel_col_set(pl, player_work[pl].keep_pl_col[1]);
            pl_sel_wk[pl].now = 0;
            sel_col_set(pl, player_work[pl].keep_pl_col[0]);
            player_sanka_set();
        }
    } else {
        pl = SelectWork.freeDT == 3 ? 1 : 3;
        if (pl_sel_wk[0].ctr + pl_sel_wk[1].ctr > pl) {
            SelectWork.r_no[1]++;
            if (!SelectWork.freeDT) {
                Sys->cnt_4 = 120;
            } else {
                Sys->cnt_4 = 30;
            }
        }
    }
    if (!SelectWork.freeDT && SelectWork.r_no[1]) {
        if ((SelectWork.keep_sanka_flag | Sys->entry_flag) == 3) {
            stage_type = Rnd() % 7;
        }
        Sys->stg_load_flag = 1;
        load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
    }
}

#ifdef TARGET_PS2
/* The time's up: on to the versus screen, or to the stage and handicap select in the free modes. */
static void sel_m01(void)
{
    if (--Sys->cnt_4 == 0) {
        if (!SelectWork.freeDT) {
            SelectWork.r_no[1]++;
            sel_flag = 0xFF;
            Sys->cnt_4 = 30;
        } else {
            SelectWork.r_no[1] = 4;
            Sys->cnt_4 = 30;
            vs_mdl_init(0);
            if (SelectWork.freeDT == 3) {
                stage_select = 10;
            } else {
                stage_select = 0;
            }
            CS_Train_Work.key_cng_flag = 0;
            return;
        }
        sdStreamFadeOutN(Sys->cnt_4);
    }
}
#endif

static void sel_m03(void)
{
    if (--Sys->cnt_4 == 0) {
        SelectWork.r_no[0]++;
        Sys->no_attend_flag = 1;
        if (player_work[0].pl_oder) {
            player_work[0].pl_oder--;
        }
        if (player_work[1].pl_oder) {
            player_work[1].pl_oder--;
        }
    } else if (SelectWork.freeDT != 3 && Sys->cnt_4 < 60) {
        if (!player_work[0].pl_oder && ((SelectWork.keep_sanka_flag | Sys->entry_flag) & 1)) {
            player_work[0].pl_oder = pl_sel_type(&player_work[0]);
        }
        if (!player_work[1].pl_oder && ((SelectWork.keep_sanka_flag | Sys->entry_flag) & 2)) {
            player_work[1].pl_oder = pl_sel_type(&player_work[1]);
        }
    }
}

/* The side's order of play: 1 for P on the pad, 2 for K, else 0 (inlined in sel_m03). */
#pragma auto_inline on
int pl_sel_type(PLW *pw)
{
    if (sys_PP_check(pw)) {
        return 1;
    }
    if (sys_KK_check(pw)) {
        return 2;
    }
    return 0;
}
#pragma auto_inline reset

#ifdef TARGET_PS2
/* The stage select, then the handicaps; training's own side picks the stage. */
static void sel_m04(void)
{
    char ret;

    if (Sys->cnt_4) {
        Sys->cnt_4--;
        return;
    }
    if (SelectWork.freeDT == 3) {
        ret = !(Sys->sanka_flag & 1);
        ret = sel_sel_stg(&player_work[ret]);
    } else {
        ret = sel_sel_stg(&player_work[0]);
        if (!ret) {
            ret = sel_sel_stg(&player_work[1]);
        }
    }
    if (ret) {
        if (SelectWork.freeDT == 3) {
            SelectWork.r_no[1] = 6;
            Sys->cnt_4 = 120;
        } else {
            SelectWork.r_no[1]++;
            Sys->cnt_4 = 30;
            SelectWork.sel_wait_flag[0] = 0;
            SelectWork.sel_wait_flag[1] = 0;
            SelectWork.now_sel_no[0] = 8;
            SelectWork.now_sel_no[1] = 8;
            vs_mdl_init(1);
        }
        Sys->stg_load_flag = 1;
        load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
    }
}
#endif

static void sel_exit(void)
{
    PLW *pw;
    short i;
    short j;

    SelectWork.r_no[0]++;
    if (SelectWork.freeDT == 3) {
#ifdef TARGET_PS2
        Sys->cnt_4 = 10;
#else
        Sys->cnt_4 = 60;
#endif
    } else {
        Sys->cnt_4 = 240;
    }
    CS_Train_Work.key_cng_flag = 0;
    player_work[0].gc_grv_flag = 0;
    player_work[1].gc_grv_flag = 0;
    gcgrv_work.grv[0] = 1;
    gcgrv_work.grv[1] = 1;
    for (i = 0, pw = player_work; i < 2; i++, pw++) {
        pw->keep_pl_win[0] = 0;
        pw->keep_pl_win[1] = 0;
        pw->keep_pl_win[2] = 0;
        if (SelectWork.keep_sanka_flag & pw->pl_flag) {
            pw->keep_pl_num = 2;
            pw->keep_pl_type[0] = pl_id_tbl[pl_sel_wk[i].sel[0]];
            pw->keep_pl_col[0] = pl_sel_wk[i].col[0];
            pw->pl_new_buff[0] = pl_sel_wk[i].sel[0];
            pw->keep_pl_type[1] = pl_id_tbl[pl_sel_wk[i].sel[1]];
            pw->keep_pl_col[1] = pl_sel_wk[i].col[1];
            pw->pl_new_buff[1] = pl_sel_wk[i].sel[1];
            if (Sys->fix_mode == 1 && Sys->round_mode > 1) {
                for (j = 1; j < Sys->round_mode; j++) {
                    pw->keep_pl_type[j] = pw->keep_pl_type[0];
                    pw->keep_pl_col[j] = pw->keep_pl_col[0];
                }
                pw->keep_pl_type[j] = -1;
            }
        }
        pw->pl_new_type = pw->pl_new_buff[pw->pl_oder];
        pw->pl_type_buff = pw->pl_type = pw->keep_pl_type[pw->pl_oder];
        pw->pl_color_buff = pw->pl_color = pw->keep_pl_col[pw->pl_oder];
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
    Sys->back_load_flag = 1;
#ifdef TARGET_PS2
    /* training keeps the fighters it has */
    if (SelectWork.freeDT == 3) {
        return;
    }
#endif
    load_req_player(&player_work[0], player_work[0].pl_type_buff);
    load_req_player(&player_work[1], player_work[1].pl_type_buff);
}

static void sel_ewait(void)
{
    if (--Sys->cnt_4 == 0) {
        SelectWork.r_no[0]++;
        Sys->cnt_4 = 0;
        screen_fade_set(0xFFFFFFFF, 30, 6);
    }
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

static void sel_ewait2(void)
{
    PLW *pw;
    int i;

    if (screen_fade_ck()) {
        Work_move(5);
        Work_move(6);
        GameTransSet(draw_dm00);
        return;
    }
    Sys->r_no_3++;
    sdStreamStopN();
    Sys->entry_flag |= Sys->sanka_flag;
    Sys->sanka_flag = 0;
    for (i = 0; i < 2; i++) {
        pw = &player_work[i];
        pw->routine_0 = pw->routine_1 = pw->routine_2 = pw->routine_3 = 0;
        pw->rate_y = 0;
        pw->rate_gx = 0;
        pw->rate_gy = 0;
        pw->now_pl_seq = 0;
        pw->round_win_cnt = 0;
    }
    Work_chain_init(5);
    Work_chain_init(6);
    memset(&SelectWork, 0, sizeof(SelectWork));
}

static void sel_init_sub(void)
{
    SELECT_WORK *selw;
    char i;

    sel_flag = 0;
    vs_flag = 0;
    selw = &SelectWork;
    memset(cur_pos_wk, 0, sizeof(cur_pos_wk));
    memset(pl_sel_wk, 0, sizeof(pl_sel_wk));
    pl_sel_wk[0].col[0] = -1;
    pl_sel_wk[0].col[1] = -1;
    pl_sel_wk[1].col[0] = -1;
    pl_sel_wk[1].col[1] = -1;
    sel_flag = 0;
    vs_flag = 0;
    sel_chr_ok[0] = 0;
    sel_chr_ok[1] = 0;
    sel_chr_ok[2] = 0;
    sel_chr_ok[3] = 0;
    if (SelectWork.freeDT == 3) {
        selw->end_ratio = 1;
    } else {
        selw->end_ratio = 2;
    }
    selw->keep_sanka_flag = 0;
    CS_Train_Work.key_cng_flag = 0;
    if (selw->freeDT == 1) {
        Sys->sanka_flag = 3;
    } else if (selw->freeDT == 3 || selw->freeDT == 2) {
        Sys->sanka_flag = Sys->cs_player_flag;
        selw->end_ratio = 1;
    }
    selw->keep_sanka_flag |= Sys->sanka_flag;
    player_work[0].vs_player = &player_work[1];
    player_work[1].vs_player = &player_work[0];
    player_work[0].pl_flag = 1;
    player_work[1].pl_flag = 2;
    player_work[0].pl_id = 0;
    player_work[1].pl_id = 1;
    selw->sel_timer = 0xFFFF;
    for (i = 0; i < 2; i++) {
        if ((Sys->sanka_flag & player_work[i].pl_flag) || selw->freeDT == 3) {
            sel_sanka_ini(&player_work[i], i);
            if ((selw->keep_sanka_flag | Sys->entry_flag) != 3 && selw->freeDT != 3) {
                next_stage_set(&player_work[i]);
            }
        }
    }
    pl_sel_wk[0].sel[0] = 0;
    pl_sel_wk[0].sel[1] = -1;
    pl_sel_wk[1].sel[0] = 12;
    pl_sel_wk[1].sel[1] = -1;
    if (!selw->freeDT && Sys->entry_flag) {
        i = !(Sys->entry_flag & 1);
        pl_sel_wk[i].ctr = 2;
        pl_sel_wk[i].num = 2;
        pl_sel_wk[i].sel[0] = player_work[i].pl_new_buff[0];
        pl_sel_wk[i].sel[1] = player_work[i].pl_new_buff[1];
        pl_sel_wk[i].col[0] = player_work[i].keep_pl_col[0];
        pl_sel_wk[i].col[1] = player_work[i].keep_pl_col[1];
    }
    name_flag = 0;
    over_flag = 0;
}

/* the arcade keeps &SelectWork in a register here */
#pragma opt_propagation off
/* A side joins: its fighter and choices start over. */
static void sel_sanka_ini(PLW *pw, int i)
{
    SELECT_WORK *selw = &SelectWork;

    SelectWork.rnd_pl_type[i] = 0;
    SelectWork.ratio_ratio[i] = 0;
    SelectWork.free_timer1[i] = 4;
    SelectWork.sel_wait_flag[i] = 0;
    Sys->handicap[i] = 8;
    pw->pl_id = i;
    pw->pl_flag = 1 << i;
    pw->routine_3 = 0;
    pw->routine_2 = 0;
    pw->routine_1 = 0;
    pw->routine_0 = 0;
    pw->keep_pl_mode = 0;
    pw->mode_tbl_type = 0;
    pw->keep_pl_num = 0;
    pw->rate_gx = 0;
    pw->rate_gy = 0;
    pw->rate_y = 4;
    pw->keep_pl_type[0] = -1;
    pw->keep_pl_col[0] = -1;
    pw->keep_pl_type[1] = -1;
    pw->keep_pl_col[1] = -1;
    pw->keep_pl_type[2] = -1;
    pw->keep_pl_col[2] = -1;
    pw->keep_pl_type[3] = -1;
    pw->pl_type = pw->keep_pl_type[0] = selw->now_sel_no[i];
    Sys->here_busy_flag = 0;
    Sys->slow_busy_flag = 0;
    key_cng_flag = 0;
}
#pragma opt_propagation reset

/* Time's up: each side's unfinished choice is the character under its cursor. */
static void sel_time_check(void)
{
    unsigned char i;

    if (SelectWork.freeDT) {
        return;
    }
    if (Sys->cnt_3) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (SelectWork.keep_sanka_flag & (1 << i)) {
            if (pl_sel_wk[i].ctr < 2) {
                sel_col_set(i, 0);
                if (pl_sel_wk[i].ctr == 0) {
                    pl_sel_wk[i].ctr = 1;
                    pl_sel_wk[i].sel[1] = next_cur_tbl[cur_pos_wk[i].y][cur_pos_wk[i].x];
                    sel_col_set(i, 0);
                }
            }
            pl_sel_wk[i].ctr = 2;
            pl_sel_wk[i].num = 2;
            pl_sel_wk[i].now = 0;
        }
    }
}

/* The cursor's sound: on the console, in training only for the side that has the pad. */
static inline void sel_cur_snd(unsigned char pl)
{
#ifdef TARGET_PS2
    unsigned char id;

    if (SelectWork.freeDT == 3) {
#ifdef TARGET_US
        if (SelectWork.keep_sanka_flag & 1) {
#else
        if (Sys->sanka_flag & 1) {
#endif
            id = 0;
        } else {
            id = 1;
        }
        if (CS_Train_Work.key_cng_flag) {
            id ^= 1;
        }
        if (id == pl) {
            CpSnd_cm_sd_Req(0xA8, 8);
        }
    } else {
        CpSnd_cm_sd_Req(0xA8, 8);
    }
#else
    CpSnd_cm_sd_Req(0xA8, 8);
#endif
}

/* One side picks: its cursor, its two choices and their colors, and the random pick that holding start
   turns on. */
static void sel_pl_main(PLW *pw)
{
    char rnd_tbl[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    unsigned char type;
    unsigned char mv;
    unsigned char x;
    unsigned char y;
    unsigned char col;

    if (SelectWork.freeDT != 3 && SelectWork.end_ratio == pl_sel_wk[pw->pl_id].num) {
        return;
    }
    if (pl_sel_wk[pw->pl_id].tim) {
        pl_sel_wk[pw->pl_id].tim--;
        return;
    }
    if (pl_sel_wk[pw->pl_id].ok) {
        return;
    }
    if (pl_sel_wk[pw->pl_id].rnd_flg) {
        if (--pl_sel_wk[pw->pl_id].rnd_cnt) {
            if (pl_sel_wk[pw->pl_id].rnd_cnt & 3) {
                return;
            }
            if (!SelectWork.freeDT && !Sys->cnt_3) {
                return;
            }
            type = Rnd() % 23;
            if (type == 11) {
                type = 0;
            }
            if (type == 22) {
                type = 12;
            }
            while (1) {
                for (y = 0; y < 5; y++) {
                    for (x = 0; x < 6; x++) {
                        if (type == cur_mv_tbl[y][x]) {
                            cur_pos_wk[pw->pl_id].x = x;
                            cur_pos_wk[pw->pl_id].y = y;
                            mv = Rnd() & 3;
                            cur_move_check(pw->pl_id, rnd_tbl[mv][0], rnd_tbl[mv][1]);
                            return;
                        }
                    }
                }
            }
        }
        pl_sel_wk[pw->pl_id].rnd_cnt = 120;
        goto decide;
    }
    if (pw->sys_sw_buff->on & KEY_BUTTON) {
    decide:
        if (pl_sel_wk[pw->pl_id].ctr < 2) {
        pl_sel_wk[pw->pl_id].ok++;
        if (pl_sel_wk[pw->pl_id].rnd_flg) {
            col = Rnd() & 1;
            sel_col_set(pw->pl_id, col);
        } else if (pw->sys_sw_buff->on & KEY_PUNCH) {
            sel_col_set(pw->pl_id, 0);
        } else {
            sel_col_set(pw->pl_id, 1);
        }
        pl_sel_wk[pw->pl_id].num++;
#ifdef TARGET_PS2
        if (SelectWork.freeDT == 3) {
            load_req_player(pw, pl_id_tbl[pl_sel_wk[pw->pl_id].sel[0]]);
        }
#endif
        return;
        }
    }
    if (!SelectWork.freeDT && !Sys->cnt_3) {
        return;
    }
#if defined(TARGET_JP) || defined(TARGET_EU)
    if (!pl_sel_wk[pw->pl_id].rnd_flg) {
#else
    if (!SelectWork.freeDT && !pl_sel_wk[pw->pl_id].rnd_flg) {
#endif
#ifdef TARGET_PS2
        if (pw->sys_sw_buff->new == KEY_SELECT) {
#else
        if (pw->sys_sw_buff->new == KEY_START) {
#endif
            pl_sel_wk[pw->pl_id].rnd_cnt++;
        } else {
            pl_sel_wk[pw->pl_id].rnd_cnt = 0;
        }
        if (pl_sel_wk[pw->pl_id].rnd_cnt == 180) {
            pl_sel_wk[pw->pl_id].rnd_flg = 1;
            pl_sel_wk[pw->pl_id].rnd_cnt = 120;
        }
    }
    if ((pw->sys_sw_buff->on | pw->sys_sw_buff->repeat) & KEY_LEFT) {
        cur_move_check(pw->pl_id, -1, 0);
        sel_cur_snd(pw->pl_id);
    } else if ((pw->sys_sw_buff->on | pw->sys_sw_buff->repeat) & KEY_RIGHT) {
        cur_move_check(pw->pl_id, 1, 0);
        sel_cur_snd(pw->pl_id);
    }
    if ((pw->sys_sw_buff->on | pw->sys_sw_buff->repeat) & KEY_UP) {
        cur_move_check(pw->pl_id, 0, -1);
        sel_cur_snd(pw->pl_id);
    } else if ((pw->sys_sw_buff->on | pw->sys_sw_buff->repeat) & KEY_DOWN) {
        cur_move_check(pw->pl_id, 0, 1);
        sel_cur_snd(pw->pl_id);
    }
}

/* Moves side pl's cursor by (x, y), wrapping around, past empty places, its own first choice and locked
   characters. */
static void cur_move_check(unsigned char pl, char x, char y)
{
    char type;
    char now;

    do {
        now = cur_mv_tbl[cur_pos_wk[pl].y][cur_pos_wk[pl].x];
        cur_pos_wk[pl].x = (x + cur_pos_wk[pl].x + 6) % 6;
        cur_pos_wk[pl].y = (y + cur_pos_wk[pl].y + 5) % 5;
    } while ((type = cur_mv_tbl[cur_pos_wk[pl].y][cur_pos_wk[pl].x]) < 0 || now == type ||
             (pl_sel_wk[pl].now && type == pl_sel_wk[pl].sel[0]) || (type == 21 && sel_chr_ok[0] < 0) ||
             (type == 11 && sel_chr_ok[1] < 0) || (type == 22 && sel_chr_ok[2] < 0));
}

/* After a short wait the model drops off the screen, then frees itself. */
static inline void sel_drop_move(WORK *w)
{
    if (++w->timer0 > 6) {
        w->pos.y += w->speed.y;
        w->speed.y += 3.2f;
        if (w->timer0 == 15) {
            Push_work(w);
        }
    }
}

/* The countdown digit: its seconds' ones for type 0, its tens for type 1. */
static inline void sel01_digit_set(WORK *w)
{
    if (w->type == 0) {
        w->model_id = Sys->cnt_3 / 60 % 10;
    } else {
        w->model_id = Sys->cnt_3 / 600;
    }
}

/* The countdown's two digits. */
static void sel01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0: {
            float pos_tbl[2][2] = { { 84.0f, 143.0f }, { 66.0f, 143.0f } };

            if (screen_fade_ck()) {
                break;
            }
            if (SelectWork.freeDT) {
                Push_work(w);
                break;
            }
            w->routine_1++;
            w->pos.x = pos_tbl[w->type][0];
            w->pos.y = pos_tbl[w->type][1];
            sel01_digit_set(w);
            break;
        }
        case 1:
            if (++w->timer0 >= 45) {
                w->timer0 = 0;
                w->speed.y = 0.0f;
                w->in_screen = 1;
                w->routine_0++;
            }
            break;
        }
        break;
    case 1:
        sel01_digit_set(w);
        if (sel_flag) {
            w->routine_0++;
        }
        break;
    case 2:
        sel_drop_move(w);
        break;
    }
}

static void sel02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            if (!screen_fade_ck()) {
                w->routine_1++;
                w->pos.y = 128.0f;
            }
            break;
        case 1: {
            unsigned char tim_tbl[12] = { 8, 9, 9, 10, 10, 11, 12, 12, 12, 13, 13, 14 };

            if (++w->timer0 == tim_tbl[w->type]) {
                w->in_screen = 1;
                w->routine_1++;
            }
            break;
        }
        case 2:
            sel02_i02(w);
            break;
        }
        break;
    case 1:
        if (sel_flag) {
            w->routine_0++;
        }
        break;
    case 2:
        sel_drop_move(w);
        break;
    }
}

static void sel02_i02(WORK *w)
{
    if (++w->timer0 >= 23) {
        w->scale.x -= 0.025f;
        w->scale.y = w->scale.x;
        w->scale.z = w->scale.x;
        w->pos.y += 3.5625f;
        if (w->timer0 >= 39) {
            w->pos.y = 185.0f;
            w->scale.x = 0.6f;
            w->scale.y = 0.6f;
            w->scale.z = 0.6f;
            w->timer0 = 0;
            w->speed.y = 0.0f;
            w->routine_0++;
        }
    }
}

static void sel03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            if (!screen_fade_ck()) {
                w->routine_1++;
                w->pos.y = -18.0f;
                w->scale.x = 0.64f;
                w->scale.y = 0.64f;
                w->scale.z = 0.64f;
                w->speed.x = 0.042f;
            }
            break;
        case 1:
            sel03_i01(w);
            break;
        }
        break;
    case 1:
        if (sel_flag) {
            w->routine_0++;
        }
        break;
    case 2:
        sel_shrink_move(w);
        break;
    }
}

static void sel03_i01(WORK *w)
{
    if (++w->timer0 >= 25) {
        w->in_screen = 1;
        w->scale.x += w->speed.x;
        if (w->scale.x > 1.0f) {
            w->scale.x = 1.0f;
        }
        w->scale.y = w->scale.x;
        w->scale.z = w->scale.x;
        w->speed.x -= 0.0025f;
        if (w->timer0 >= 42) {
            w->scale.x = 1.0f;
            w->scale.y = 1.0f;
            w->scale.z = 1.0f;
            w->timer0 = 0;
            w->speed.x = 0.0f;
            w->routine_0++;
        }
    }
}

static void sel04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0: {
            float pos_tbl[2][2] = { { 0.0f, -18.0f }, { 0.0f, -18.0f } };

            if (screen_fade_ck()) {
                break;
            }
            if (w->type == 0) {
                if (sel_chr_ok[2] >= 0) {
                    Push_work(w);
                }
            } else if (sel_chr_ok[2] < 0) {
                Push_work(w);
            }
            w->routine_1++;
            w->pos.x = pos_tbl[w->type][0];
            w->pos.y = pos_tbl[w->type][1];
            break;
        }
        case 1:
            if (++w->timer0 >= 49) {
                w->timer0 = 0;
                w->speed.x = 0.0f;
                w->in_screen = 1;
                w->routine_0++;
            }
            break;
        }
        break;
    case 1:
        if (sel_flag) {
            w->routine_0++;
        }
        break;
    case 2:
        sel_shrink_move(w);
        break;
    }
}

static void sel05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0: {
            float pos_tbl[2][2] = { { 0.0f, -18.0f }, { 0.0f, -18.0f } };

            if (screen_fade_ck()) {
                break;
            }
            if (sel_chr_ok[w->type] < 0) {
                Push_work(w);
            }
            w->routine_1++;
            w->pos.x = pos_tbl[w->type][0];
            w->pos.y = pos_tbl[w->type][1];
            break;
        }
        case 1:
            if (++w->timer0 >= 49) {
                w->timer0 = 0;
                w->speed.x = 0.0f;
                w->in_screen = 1;
                w->routine_0++;
            }
            break;
        }
        break;
    case 1:
        if (sel_flag) {
            w->routine_0++;
        }
        break;
    case 2:
        sel_shrink_move(w);
        break;
    }
}

static void sel06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            if (!screen_fade_ck()) {
                w->routine_1++;
                w->pos.y = -18.0f;
                w->scale.x = 1.52f;
                w->scale.y = 1.52f;
                w->scale.z = 1.52f;
                w->speed.x = 0.06f;
            }
            break;
        case 1:
            sel06_i01(w);
            break;
        }
        break;
    case 1:
        if (sel_flag) {
            w->routine_0++;
        }
        break;
    case 2:
        sel_shrink_move(w);
        break;
    }
}

static void sel06_i01(WORK *w)
{
    if (++w->timer0 >= 25) {
        w->in_screen = 1;
        w->scale.x -= w->speed.x;
        if (w->scale.x < 1.0f) {
            w->scale.x = 1.0f;
        }
        w->scale.y = w->scale.x;
        w->scale.z = w->scale.x;
        w->speed.x -= 0.0036f;
        if (w->timer0 >= 42) {
            w->scale.x = 1.0f;
            w->scale.y = 1.0f;
            w->scale.z = 1.0f;
            w->timer0 = 0;
            w->speed.x = 0.0f;
            w->routine_0++;
        }
    }
}

/* A frame on show: it blinks while its choice is being colored. */
static inline void sel07_m(WORK *w, unsigned char pl, unsigned char type)
{
    if (pl_sel_wk[pl].sel[type] < 0) {
        w->in_screen = 0;
    } else {
        w->in_screen = 1;
        if (pl_sel_wk[pl].ok && pl_sel_wk[pl].now == type) {
            w->timer0++;
            w->in_screen = w->timer0 / 4 & 1;
        }
    }
    if (sel_flag) {
        w->routine_0++;
        w->timer0 = 0;
        if (pl_sel_wk[pl].sel[type] > -1) {
            w->in_screen = 1;
        }
    }
}

/* The model slides toward its side of the screen, faster each frame. */
static inline void sel_slide(WORK *w, unsigned char pl)
{
    if (pl == 0) {
        w->pos.x -= w->speed.x;
    } else {
        w->pos.x += w->speed.x;
    }
    w->speed.x += 5.4f;
}

/* After a short wait the model slides off its side of the screen, then frees itself. */
static inline void sel_slide_out(WORK *w, unsigned char pl)
{
    if (++w->timer0 > 6) {
        sel_slide(w, pl);
        if (w->timer0 == 15) {
            Push_work(w);
        }
    }
}

/* The frames of both sides' two choices. */
static void sel07_move(WORK *w)
{
    unsigned char pl = w->type >= 4;
    unsigned char type = w->type & 1;

    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            sel07_i00(w, pl, type);
            break;
        case 1:
            sel07_i01(w, pl, type);
            break;
        }
        if (sel_flag) {
            Push_work(w);
        }
        break;
    case 1:
        sel07_m(w, pl, type);
        break;
    case 2:
        sel_slide_out(w, pl);
        break;
    }
}

static void sel07_i00(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[8][2] = {
        { -415.0f, 90.0f }, { -415.0f, -100.0f }, { -415.0f, 90.0f }, { -415.0f, -100.0f },
        { 415.0f, 90.0f },  { 415.0f, -100.0f },  { 415.0f, 90.0f },  { 415.0f, -100.0f },
    };

    if (screen_fade_ck()) {
        return;
    }
    if (SelectWork.end_ratio == 1 && type) {
        Push_work(w);
        return;
    }
    if (SelectWork.keep_sanka_flag & (1 << pl)) {
        w->routine_1++;
        w->pos.x = pos_tbl[w->type][0];
        w->pos.y = pos_tbl[w->type][1];
    } else if (pl_sel_wk[pl].ctr == 2) {
        w->routine_1++;
        w->pos.x = pos_tbl[w->type][0];
        w->pos.y = pos_tbl[w->type][1];
        if (player_work[pl].keep_pl_type[type] < 0) {
            Push_work(w);
        }
    }
    w->speed.x = 0.0f;
}

static void sel07_i01(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[2] = { -242.0f, 242.0f };
    float mov_tbl[2] = { 11.53f, -11.53f };

    if (++w->timer0 >= 29) {
        if (pl_sel_wk[pl].sel[type] < 0) {
            w->in_screen = 0;
            w->timer0 = 45;
        } else {
            w->in_screen = 1;
            if (w->timer0 < 44) {
                w->pos.x += mov_tbl[pl];
            } else {
                w->pos.x = pos_tbl[pl];
                w->timer0 = 0;
                w->routine_0++;
            }
        }
    }
}

/* The name shown when a choice's frame opens. */
static inline void sel08_i01(WORK *w, unsigned char pl, unsigned char type)
{
    if (++w->timer0 >= 45) {
        if (pl_sel_wk[pl].sel[type] < 0) {
            w->timer0 = 62;
        } else {
            w->routine_0++;
            if (type) {
                w->timer0 = 4;
            } else {
                w->timer0 = 0;
            }
        }
    }
}

/* The name of the choice, shown once it is made. */
static inline void sel08_m(WORK *w, unsigned char pl, unsigned char type)
{
    if (w->timer0) {
        w->timer0--;
    } else {
        w->in_screen = 1;
        if (pl_sel_wk[pl].sel[type] < 0) {
            w->in_screen = 0;
            w->routine_0 = 0;
            w->routine_1 = 1;
            w->timer0 = 46;
        } else {
            w->model_id = pl_sel_wk[pl].sel[type] + 40;
        }
    }
    if (sel_flag) {
        w->routine_0++;
        w->timer0 = 0;
    }
}

/* The names of both sides' two choices. */
static void sel08_move(WORK *w)
{
    unsigned char pl = w->type >= 2;
    unsigned char type = w->type & 1;

    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            sel08_i00(w, pl, type);
            break;
        case 1:
            sel08_i01(w, pl, type);
            break;
        }
        if (sel_flag) {
            Push_work(w);
        }
        break;
    case 1:
        sel08_m(w, pl, type);
        break;
    case 2:
        sel_slide_out(w, pl);
        break;
    }
}

static void sel08_i00(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[4][2] = { { -242.0f, 24.0f }, { -242.0f, -166.0f }, { 242.0f, 24.0f }, { 242.0f, -166.0f } };

    if (screen_fade_ck()) {
        return;
    }
    if (SelectWork.end_ratio == 1 && type) {
        Push_work(w);
        return;
    }
    if (SelectWork.keep_sanka_flag & (1 << pl)) {
        w->routine_1++;
        w->pos.x = pos_tbl[w->type][0];
        w->pos.y = pos_tbl[w->type][1];
    } else if (pl_sel_wk[pl].ctr == 2) {
        w->routine_1++;
        w->pos.x = pos_tbl[w->type][0];
        w->pos.y = pos_tbl[w->type][1];
        if (player_work[pl].keep_pl_type[type] < 0) {
            Push_work(w);
        }
    }
    w->speed.x = 0.0f;
}

/* The faces of both sides' two choices. */
static void sel09_move(WORK *w)
{
    unsigned char pl = w->type >= 2;
    unsigned char type = w->type & 1;

    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            sel09_i00(w, pl, type);
            break;
        case 1:
            sel09_i01(w, pl, type);
            break;
        }
        break;
    case 1:
        sel09_m(w, pl, type);
        break;
    case 2:
        switch (w->routine_1) {
        case 0:
            sel09_e00(w, pl, type);
            break;
        case 1:
            sel09_e01(w, pl, type);
            break;
        case 2:
            break;
        }
        break;
    }
}

static void sel09_i00(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[4][2] = { { -453.0f, 67.0f }, { -453.0f, -118.0f }, { 453.0f, 67.0f }, { 453.0f, -118.0f } };
    unsigned char fac_tbl[4] = { 0, 5, 1, 6 };

    if (screen_fade_ck()) {
        return;
    }
    if (SelectWork.end_ratio == 1 && type) {
        Push_work(w);
        return;
    }
    if (SelectWork.keep_sanka_flag & (1 << pl)) {
        if (type == 0) {
            w->routine_1++;
            w->pos.x = pos_tbl[w->type][0];
            w->pos.y = pos_tbl[w->type][1];
            w->timer0 = 0;
            w->timer1 = pl_sel_wk[pl].sel[type];
        } else if (pl_sel_wk[pl].ctr == 2 || type == pl_sel_wk[pl].now) {
            load_sel_face(fac_tbl[w->type], pl_sel_wk[pl].sel[type], 0);
            w->routine_1++;
            w->pos.x = pos_tbl[w->type][0];
            w->pos.y = pos_tbl[w->type][1];
            w->timer0 = 36;
            w->timer1 = pl_sel_wk[pl].sel[type];
        }
    } else if (pl_sel_wk[pl].ctr == 2) {
        if (player_work[pl].keep_pl_type[type] < 0) {
            Push_work(w);
            return;
        }
        load_sel_face(fac_tbl[w->type], pl_sel_wk[pl].sel[type], 0);
        w->routine_1++;
        w->pos.x = pos_tbl[w->type][0];
        w->pos.y = pos_tbl[w->type][1];
        w->timer0 = 0;
        w->timer1 = pl_sel_wk[pl].sel[type];
    }
}

/* A choice's face slides in once its frame is up. */
static inline void sel09_i01(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[2] = { -242.0f, 242.0f };
    float mov_tbl[2] = { 21.1f, -21.1f };

    if (++w->timer0 >= 35) {
        if (pl_sel_wk[pl].sel[type] < 0) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
        }
        if (w->timer0 < 45) {
            w->pos.x += mov_tbl[pl];
        } else {
            w->pos.x = pos_tbl[pl];
            w->timer0 = 0;
            w->routine_0++;
        }
    }
}

static void sel09_m(WORK *w, unsigned char pl, unsigned char type)
{
    float mov_tbl[2] = { -453.0f, 453.0f };
    unsigned char fac_tbl[4] = { 0, 5, 1, 6 };

    if (type == pl_sel_wk[pl].now) {
        if (w->timer1 != pl_sel_wk[pl].sel[type]) {
            w->timer1 = pl_sel_wk[pl].sel[type];
            load_sel_face(fac_tbl[w->type], pl_sel_wk[pl].sel[type], 0);
            w->routine_0 = 0;
            w->routine_1 = 1;
            w->in_screen = 1;
            w->timer0 = 36;
            w->pos.x = mov_tbl[pl];
        }
    } else if (w->timer1 != pl_sel_wk[pl].sel[type]) {
        if (Sys->cnt_3) {
            w->timer1 = pl_sel_wk[pl].sel[type];
            w->in_screen = 0;
        } else {
            load_sel_face(fac_tbl[w->type], pl_sel_wk[pl].sel[type], 0);
        }
    }
    if (sel_flag) {
        w->routine_0++;
        w->routine_1 = 0;
        w->timer0 = 0;
        w->speed.x = 0.0f;
    }
}

/* Where a choice's face goes on the versus screen: by side and choice, centred for a side with one
   character. */
static inline unsigned char sel09_tbl_get(unsigned char pl, unsigned char type, unsigned char flag)
{
    unsigned char tbl;

    if (type == 0) {
        if (flag & (1 << pl)) {
            if (pl == 0) {
                tbl = 0;
            } else {
                tbl = 2;
            }
        } else if (player_work[pl].keep_pl_type[1] < 0) {
            if (pl == 0) {
                tbl = 4;
            } else {
                tbl = 5;
            }
        } else {
            if (pl == 0) {
                tbl = 0;
            } else {
                tbl = 2;
            }
        }
    } else {
        if (pl == 0) {
            tbl = 1;
        } else {
            tbl = 3;
        }
    }
    return tbl;
}

static void sel09_e00(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[6][2] = {
        { -453.0f, 67.0f }, { -453.0f, -118.0f }, { 453.0f, 67.0f }, { 453.0f, -118.0f }, { -453.0f, 0.0f }, { 453.0f, 0.0f },
    };
    float mov_tbl[6][2] = {
        { 56.0f, 0.0f }, { 49.0f, 0.0f }, { -56.0f, 0.0f }, { -49.0f, 0.0f }, { 46.0f, 0.0f }, { -46.0f, 0.0f },
    };
    unsigned char tbl;
    unsigned char flag = SelectWork.keep_sanka_flag | Sys->entry_flag;

    if (++w->timer0 > 6) {
        sel_slide(w, pl);
        if (w->timer0 == 16) {
            w->routine_1++;
            tbl = sel09_tbl_get(pl, type, flag);
            w->pos.x = pos_tbl[tbl][0];
            w->pos.y = pos_tbl[tbl][1];
            w->speed.x = mov_tbl[tbl][0];
            w->speed.y = mov_tbl[tbl][1];
            w->timer0 = 0;
        }
    }
}

static void sel09_e01(WORK *w, unsigned char pl, unsigned char type)
{
    float pos_tbl[6][2] = {
        { -143.0f, 89.0f }, { -185.0f, -97.0f }, { 143.0f, 89.0f }, { 185.0f, -97.0f }, { -200.0f, 0.0f }, { 200.0f, 0.0f },
    };
    float mov_tbl[6][2] = {
        { -5.6f, 2.2f }, { -4.9f, 2.1f }, { 5.6f, 2.2f }, { 4.9f, 2.1f }, { -4.6f, 0.0f }, { 4.6f, 0.0f },
    };
    unsigned char tbl;
    unsigned char flag;

    if (!vs_flag) {
        return;
    }
    flag = SelectWork.keep_sanka_flag | Sys->entry_flag;
    if (++w->timer0 > 55) {
        tbl = sel09_tbl_get(pl, type, flag);
        w->pos.x += w->speed.x;
        w->pos.y += mov_tbl[tbl][1];
        w->speed.x += mov_tbl[tbl][0];
        if (w->timer0 == 65) {
            w->routine_1++;
            w->pos.x = pos_tbl[tbl][0];
            w->pos.y = pos_tbl[tbl][1];
        }
    }
}

/* A side's cursor appears on its grid place once the screen is up. */
static inline void sel10_i00(WORK *w, unsigned char pl)
{
    unsigned char type;

    if (screen_fade_ck()) {
        return;
    }
    if (SelectWork.keep_sanka_flag & (1 << pl)) {
        if (pl_sel_wk[pl].ctr == 2) {
            Push_work(w);
        }
        w->routine_1++;
        type = cur_mv_tbl[cur_pos_wk[pl].y][cur_pos_wk[pl].x];
        w->pos.x = cur_pos_tbl[type][0];
        w->pos.y = cur_pos_tbl[type][1];
    }
}

/* The cursors of both sides. */
static void sel10_move(WORK *w)
{
    unsigned char pl = w->type >= 2;

    if (pl_sel_wk[pl].ctr == 2) {
        Push_work(w);
        return;
    }
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            sel10_i00(w, pl);
            break;
        case 1:
            if (++w->timer0 >= 50) {
                w->timer0 = 0;
                w->in_screen = 1;
                w->routine_0++;
                w->routine_1 = 0;
                w->draw_type |= 0x4000;
                w->u = 0.0f;
                w->v = 1.0f;
            }
            break;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            sel10_m00(w, pl);
            break;
        case 1:
            sel10_m01(w, pl);
            break;
        }
        if (pl_sel_wk[pl].ctr > SelectWork.end_ratio - 1) {
            Push_work(w);
        }
        break;
    }
}

static void sel10_m00(WORK *w, unsigned char pl)
{
    char type = cur_mv_tbl[cur_pos_wk[pl].y][cur_pos_wk[pl].x];

    w->pos.x = cur_pos_tbl[type][0];
    w->pos.y = cur_pos_tbl[type][1];
    if ((w->type & 1) == 0) {
        if (type == 22) {
            w->model_id = pl + 70;
        } else {
            w->model_id = pl + 63;
        }
        if (pl_sel_wk[pl].ok) {
            w->routine_1++;
            w->timer0 = 60;
            CpSnd_cm_sd_Req(0xA9, 8);
        }
    }
    pl_sel_wk[pl].sel[pl_sel_wk[pl].now] = type;
    if (w->u < 1.0f) {
        w->u += 0.032f;
    } else {
        w->u = 0.0f;
    }
}

static void sel10_m01(WORK *w, unsigned char pl)
{
    unsigned char type;
    unsigned char x;
    unsigned char y;

    if (pl_sel_wk[pl].ok) {
        return;
    }
    pl_sel_wk[pl].ctr++;
    if (pl_sel_wk[pl].now == 0) {
        pl_sel_wk[pl].now++;
        w->routine_1 = 0;
        w->timer0 = 0;
        type = next_cur_tbl[cur_pos_wk[pl].y][cur_pos_wk[pl].x];
        pl_sel_wk[pl].sel[1] = type;
        while (1) {
            for (y = 0; y < 5; y++) {
                for (x = 0; x < 6; x++) {
                    if (type == cur_mv_tbl[y][x]) {
                        cur_pos_wk[pl].x = x;
                        cur_pos_wk[pl].y = y;
                        return;
                    }
                }
            }
        }
    } else if (--w->timer0 == 0) {
        Push_work(w);
    }
}

/* The banners: once both sides are in they flatten away and come back as the versus banners. */
static void sel11_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        sel11_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            sel11_m00(w);
            break;
        case 1:
            sel11_m01(w);
            break;
        }
        break;
    case 2:
        sel11_w(w);
        break;
    }
}

static void sel11_i(WORK *w)
{
    float pos_tbl[4][2] = { { -350.0f, 128.0f }, { 94.0f, 237.5f }, { -335.0f, 22.0f }, { 335.0f, 22.0f } };

    if (screen_fade_ck()) {
        return;
    }
    if (SelectWork.freeDT && w->type == 1) {
        Push_work(w);
        return;
    }
    if (w->type <= 1 || (SelectWork.keep_sanka_flag & (1 << (w->type & 1)))) {
        w->routine_0++;
        w->timer1 = 0;
        w->pos.x = pos_tbl[w->type][0];
        w->pos.y = pos_tbl[w->type][1];
        if (w->type == 3) {
            w->draw_type |= 4;
            w->ang.y = 180.0f;
        }
    }
}

static void sel11_m00(WORK *w)
{
    float mov_tbl[4][2] = { { 40.85f, 0.0f }, { -11.33f, -53.25f }, { 31.7f, 0.0f }, { -31.7f, 0.0f } };
    unsigned char time_tbl[4][2] = { { 0, 26 }, { 40, 55 }, { 40, 50 }, { 40, 50 } };

    if (++w->timer0 < time_tbl[w->type][0]) {
        return;
    }
    w->in_screen = 1;
    if (w->timer0 < time_tbl[w->type][1]) {
        w->pos.x += mov_tbl[w->type][0];
        w->pos.y += mov_tbl[w->type][1];
        return;
    }
    switch (w->type) {
    case 0:
        Push_work(w);
        break;
    case 1:
        w->routine_0++;
        break;
    default:
        w->routine_1++;
        break;
    }
}

/* The banner flattens away, then waits under its side's name for the versus screen. */
static inline void sel11_m01(WORK *w)
{
    float pos_tbl[2] = { -335.0f, 335.0f };
    unsigned char pl = w->type & 1;

    w->scale.y -= 0.1f;
    if (w->scale.y < 0.0f) {
        w->scale.y = 1.0f;
        w->routine_0++;
        w->routine_1 = 0;
        w->in_screen = 0;
        w->timer0 = 40;
        w->pos.x = pos_tbl[pl];
        w->pos.y = -168.0f;
        if (SelectWork.end_ratio == 1) {
            Push_work(w);
        }
    }
}

static void sel11_w(WORK *w)
{
    PL_SEL_WORK *sw;

    if (w->type == 1) {
        if (Sys->cnt_3 % 60 == 0 && SelectWork.r_no[0] == 2) {
            if (Sys->cnt_3 == 0) {
                Push_work(w);
            } else {
                w->routine_0 = 1;
                w->pos.x = 94.0f;
                w->pos.y = 237.5f;
                w->timer0 = 40;
            }
        }
    } else {
        sw = &pl_sel_wk[w->type & 1];
        if (sw->now == 0) {
            w->timer1 = 0;
        }
        if (sw->now && w->timer1 == 0) {
            w->routine_0 = 1;
            w->timer1 = 1;
        }
    }
    if (sel_flag) {
        Push_work(w);
    }
}

/* The mark on a side's chosen character, blinking for a while after the choice. */
static void sel12_move(WORK *w)
{
    unsigned char now;

    switch (w->routine_0) {
    case 0:
        if (pl_sel_wk[w->type].ok) {
            w->routine_0++;
            w->in_screen = 1;
            now = pl_sel_wk[w->type].now;
            w->pos.x = cur_pos_tbl[pl_sel_wk[w->type].sel[now]][0];
            w->pos.y = cur_pos_tbl[pl_sel_wk[w->type].sel[now]][1];
            if (pl_sel_wk[w->type].sel[now] == 22) {
                w->model_id = 72;
            } else {
                w->model_id = 69;
            }
            w->timer0 = 40;
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            w->routine_0 = 0;
            w->in_screen = 0;
            pl_sel_wk[w->type].ok = 0;
            pl_sel_wk[w->type].tim = 8;
            if (SelectWork.freeDT == 3) {
                Push_work(w);
            }
        } else {
            w->in_screen = (w->timer0 / 8 & 1) ^ 1;
        }
        break;
    }
}

/* The two halves of the versus mark fly in from the corners, three times over. */
static void sel13_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned char tim_tbl[2] = { 1, 5 };

        if (vs_flag) {
            w->routine_0++;
            w->timer0 = tim_tbl[w->type];
            if (w->type == 0) {
                CpSnd_cm_sd_Req(0xAC, 8);
            }
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0: {
            float pos_tbl[2][2] = { { -97.5f, -237.5f }, { 97.0f, 237.0f } };
            float mov_tbl[2][2] = { { 20.8f, 97.75f }, { -20.8f, -97.8f } };

            if (--w->timer0 == 0) {
                w->in_screen = 1;
                w->routine_1++;
                w->pos.x = pos_tbl[w->type][0];
                w->pos.y = pos_tbl[w->type][1];
                w->speed.x = mov_tbl[w->type][0];
                w->speed.y = mov_tbl[w->type][1];
                w->timer0 = 11;
            }
            break;
        }
        case 1:
            w->pos.x += w->speed.x;
            w->pos.y += w->speed.y;
            if (--w->timer0 == 1) {
                if (++w->timer1 == 3) {
                    w->routine_0++;
                } else {
                    w->routine_1 = 0;
                }
            }
            break;
        }
        break;
    case 2:
        break;
    }
}

/* Each side's mark waits for the versus screen. */
static inline void sel14_i(WORK *w)
{
    unsigned char tim_tbl[2] = { 5, 8 };

    if (vs_flag) {
        w->routine_0++;
        w->timer0 = tim_tbl[w->type];
        w->timer1 = 0;
    }
}

static inline void sel14_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        sel14_m00(w);
        break;
    case 1:
        sel14_m01(w);
        break;
    case 2:
        if (--w->timer0 == 0) {
            if (w->type == 0) {
                w->model_id = 87;
                w->speed.x = -5.0f;
                w->speed.y = -1.071f;
            } else {
                w->model_id = 92;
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
        sel14_m03(w);
        break;
    }
}

/* The sides' marks on the versus screen: they flash in, grow, and shrink into place. */
static void sel14_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        sel14_i(w);
        break;
    case 1:
        sel14_m(w);
        break;
    case 2:
        break;
    }
}

static void sel14_m00(WORK *w)
{
    float pos_tbl[2][2] = { { -44.0f, 15.0f }, { 46.0f, -15.0f } };
    unsigned char tim_tbl[2] = { 11, 12 };

    if (--w->timer0 == 0) {
        w->in_screen = 1;
        w->routine_1++;
        if (w->timer1 == 0) {
            w->pos.x = pos_tbl[w->type][0];
            w->pos.y = pos_tbl[w->type][1];
            w->timer0 = tim_tbl[w->type];
        } else {
            if (w->type == 0) {
                w->model_id = 87;
                w->speed.x = -5.0f;
            } else {
                w->model_id = 92;
                w->speed.x = 4.857f;
            }
            w->scale.x = 2.0f;
            w->scale.y = 2.0f;
            w->scale.z = 2.0f;
            w->timer0 = 14;
            w->routine_1 = 2;
        }
    }
}

static void sel14_m01(WORK *w)
{
    unsigned char tim_tbl[2][2] = { { 11, 9 }, { 10, 6 } };

    if (--w->timer0 == 0) {
        w->timer0 = tim_tbl[w->type][w->timer1];
        if (++w->timer1 == 2) {
            w->routine_1++;
            if (w->type == 0) {
                w->model_id = 87;
                w->speed.x = 0.2f;
                w->speed.x = 0.2f;
            } else {
                w->model_id = 92;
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
}

static void sel14_m03(WORK *w)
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

/* The left side's versus name plates. */
static void sel15_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (vs_flag) {
            w->routine_0++;
            if (w->type == 3) {
                w->timer0 = 51;
            } else {
                w->timer0 = 50;
            }
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->in_screen = 1;
                w->routine_0++;
            }
            break;
        case 1:
            break;
        }
        break;
    case 2:
        break;
    }
}

/* The versus streak that sweeps across the screen. */
static void sel16_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (vs_flag) {
            w->routine_0++;
            w->timer0 = 45;
        }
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
                w->routine_0++;
                w->routine_1 = 0;
            }
            break;
        }
        break;
    case 2:
        break;
    }
}

/* The versus mark that lands with a thump. */
static void sel17_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (vs_flag) {
            w->routine_0++;
            w->timer0 = 58;
        }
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

/* Puts up the select screen's background: its root model and the parts hung under it. */
void back_mdl_init(unsigned char type)
{
    short i;
    WORK *w;
    WORK *oya;
    unsigned short mdl_tbl[7][2] = { { 0, 0 }, { 6, 6 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 }, { 5, 5 } };

    for (i = 0; i < sizeof(mdl_tbl) / sizeof(mdl_tbl[0]); i++) {
        if (i == 0) {
            if ((w = Pull_work(0, 6, 1)) == 0) {
                return;
            }
        } else if (i == 1) {
            if ((w = Pull_work(0, 6, 0)) == 0) {
                return;
            }
            oya = w;
        } else {
            if ((w = Pull_work(oya, 6, 2)) == 0) {
                return;
            }
        }
        w->jmp_addr = back_move;
        w->draw_type = 16;
        w->obj = bak_mdlw_ptr;
        w->pos = pos_tbl;
        w->scale = scale_tbl;
        w->master_add = oya;
        w->type = mdl_tbl[i][0];
        if (w->type == 6) {
            w->model_id = type + mdl_tbl[i][1];
        } else {
            w->model_id = mdl_tbl[i][1];
        }
    }
}

/* The background's light pulses up and down. */
static inline void back_glow(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type |= 0x420;
        w->argb.r = 0.0f;
        w->argb.g = 0.0f;
        w->argb.b = 0.0f;
        w->argb.a = 0.0f;
        w->speed.x = 0.0084f;
        break;
    case 1:
        w->argb.r += w->speed.x;
        if (w->argb.r > 1.0f) {
            w->argb.r = 1.0f;
            w->speed.x = -0.0084f;
        } else if (w->argb.r < 0.0f) {
            w->argb.r = 0.0f;
            w->speed.x = 0.0084f;
        }
        w->argb.g = w->argb.r;
        w->argb.b = w->argb.r;
        w->argb.a = w->argb.r;
        break;
    }
}

/* A background layer drifts across; partway along it hangs the next copy of itself under the root, and
   further on it frees itself. */
static inline void back_scroll(WORK *w)
{
    WORK *nw;

    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[5] = { 410, 320, 338, 340, 350 };
        float spd_tbl[5] = { 0.83f, 1.36f, 1.76f, 1.29f, 2.93f };

        w->routine_0++;
        w->in_screen = 1;
        w->timer1 = tim_tbl[w->model_id - 1];
        w->speed.x = spd_tbl[w->model_id - 1];
        break;
    }
    case 1: {
        unsigned short end_tbl[5] = { 900, 800, 700, 600, 500 };

        w->pos.x += w->speed.x;
        if (++w->timer0 == w->timer1) {
            if ((nw = Pull_work(w->master_add, 6, 2)) != 0) {
                nw->jmp_addr = back_move;
                nw->draw_type = 16;
                nw->type = w->type;
                nw->model_id = w->model_id;
                nw->obj = bak_mdlw_ptr;
                nw->pos = pos_tbl;
                nw->scale = scale_tbl;
                nw->master_add = w->master_add;
            }
        }
        if (w->timer0 == end_tbl[w->model_id - 1]) {
            Push_work(w);
        }
        break;
    }
    }
}

/* The background's root: it waits forever if its model never loaded. */
static inline void back_root(WORK *w)
{
    MDLW *mdlw;

    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        break;
    }
    mdlw = w->obj;
    if (mdlw->model_ptr == 0) {
        HANG();
    }
}

static void back_move(WORK *w)
{
    switch (w->type) {
    case 0:
        back_glow(w);
        break;
    case 1:
        back_scroll(w);
        break;
    case 2:
        back_scroll(w);
        break;
    case 3:
        back_scroll(w);
        break;
    case 4:
        back_scroll(w);
        break;
    case 5:
        back_scroll(w);
        break;
    case 6:
        back_root(w);
        break;
    }
}

#ifdef TARGET_PS2
/* A side sets its handicap with the lever; a button settles it. */
static void sel_sel_handi(PLW *pw)
{
    unsigned short sw;
    char id;
    char old;

    sw = pw->sys_sw_buff->on;
    id = pw->pl_id;
    if (sw & (KEY_START | KEY_BUTTON)) {
        CpSnd_cm_sd_Req(0xA9, 8);
        SelectWork.sel_wait_flag[id] = 1;
        return;
    }
    sw = (sw | pw->sys_sw_buff->repeat) & (KEY_LEFT | KEY_RIGHT);
    if (sw != 0) {
        int pl = id;

        if (!pl) {
            if (sw & KEY_LEFT) {
                sw = KEY_RIGHT;
            } else {
                sw = KEY_LEFT;
            }
        }
        old = SelectWork.now_sel_no[pl];
        if ((sw & KEY_RIGHT) && old < 8) {
            SelectWork.now_sel_no[pl]++;
        } else if ((sw & KEY_LEFT) && old > 0) {
            SelectWork.now_sel_no[pl]--;
        }
        if (old != SelectWork.now_sel_no[pl]) {
            cs_snd_cur4(pw->pl_id);
        }
    }
}

/* A side picks the stage with the lever, or a random one; 1 once it's picked. */
static char sel_sel_stg(PLW *pw)
{
    unsigned short sw;
    short old;

    if (pw->sys_sw_buff->on & (KEY_START | KEY_BUTTON)) {
        CpSnd_cm_sd_Req(0xA9, 8);
        if (stage_select) {
            stage_type = stg_sel_tbl[stage_select] - 3;
        } else {
            stage_type = Rnd() % 10;
            if (stage_type == 7 && !(Sys->use_player[0] & 1 << pl_new_id_tbl[21])) {
                stage_type = 8;
            }
            if (stage_type == 9 && !(Sys->use_player[0] & 1 << pl_new_id_tbl[45])) {
                stage_type = 8;
            }
        }
        return 1;
    }
    sw = (pw->sys_sw_buff->on | pw->sys_sw_buff->repeat) & (KEY_LEFT | KEY_RIGHT);
    if (sw == 0) {
        return 0;
    }
    old = stage_select;
    if (sw & KEY_LEFT) {
        stage_select = (stage_select + 10) % 11;
        if (stage_select == 9 && !(Sys->use_player[0] & 1 << pl_new_id_tbl[45])) {
            stage_select = 8;
        }
        if (stage_select == 8 && !(Sys->use_player[0] & 1 << pl_new_id_tbl[21])) {
            stage_select = 7;
        }
    } else {
        stage_select = (stage_select + 1) % 11;
        if (stage_select == 8 && !(Sys->use_player[0] & 1 << pl_new_id_tbl[21])) {
            stage_select = 9;
        }
        if (stage_select == 9 && !(Sys->use_player[0] & 1 << pl_new_id_tbl[45])) {
            stage_select = 10;
        }
    }
    if (old != stage_select) {
        cs_snd_cur3(pw->pl_id);
    }
    return 0;
}

static SEL_VS vs_tbl00[4] = {
    { vs00_move, 1, 1 },
    { vs00_move, 1, 0 },
    { vs01_move, 1, 2 },
    { vs02_move, 2, 13 },
};
static SEL_VS vs_tbl01[8] = {
    { vs03_move, 1, 16 },
    { vs03_move, 1, 15 },
    { vs03_move, 1, 19 },
    { vs03_move, 1, 18 },
    { vs04_move, 8, 17 },
    { vs04_move, 8, 20 },
    { vs05_move, 2, 13 },
    { vs05_move, 2, 13 },
};
static SEL_VS *vs_tbl[2] = { vs_tbl00, vs_tbl01 };
static short vs_max[2] = { 4, 8 };

/* Puts up the stage select's models (no 0) or the handicap select's (no 1). */
static void vs_mdl_init(unsigned char no)
{
    WORK *w;
    SEL_VS *tbl;
    short i;
    short j;

    tbl = vs_tbl[no];
    for (i = 0; i < vs_max[no]; tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            w = Pull_work(0, 5, 1);
            if (!w) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = i;
            w->type0 = j;
            w->model_id = tbl->mdl + j;
            w->draw_type = 16;
            w->obj = sel_mdlw_ptr[1];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
}

/* The stage select's title drops in, blinks until the stage is picked, and flies off. */
static void vs00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 260.0f;
        w->speed.y = 35.0f;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 == 14) {
                w->routine_1++;
                w->pos.y = 0.0f;
                w->speed.y = 0.0f;
                w->timer0 = 0;
            } else {
                w->pos.y -= w->speed.y;
                w->speed.y -= 2.5f;
            }
            break;
        case 1:
            if (SelectWork.r_no[1] != 4 && w->timer0 != 64) {
                if (++w->timer0 & 4) {
                    w->src_mode = 1;
                    w->dst_mode = 1;
                } else {
                    w->src_mode = 4;
                    w->dst_mode = 5;
                }
            }
            if (SelectWork.r_no[1] < 4) {
                w->routine_1++;
                w->timer0 = 0;
                w->src_mode = 4;
                w->dst_mode = 5;
            }
            break;
        case 2:
            if (++w->timer0 == 14) {
                Push_work(w);
            } else {
                w->pos.y += w->speed.y;
                w->speed.y += 2.5f;
            }
            break;
        }
        break;
    }
}

/* The picked stage's picture. */
static void vs01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 260.0f;
        w->speed.y = 35.0f;
        w->model_id = stg_sel_tbl[stage_select];
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 == 14) {
                w->routine_1++;
                w->pos.y = 0.0f;
                w->speed.y = 0.0f;
            } else {
                w->pos.y -= w->speed.y;
                w->speed.y -= 2.5f;
            }
            break;
        case 1:
            w->model_id = stg_sel_tbl[stage_select];
            if (SelectWork.r_no[1] < 4) {
                w->routine_1++;
            }
            break;
        case 2:
            if (++w->timer0 == 14) {
                Push_work(w);
            } else {
                w->pos.y += w->speed.y;
                w->speed.y += 2.5f;
            }
            break;
        }
        break;
    }
}

/* The stage select's arrows. */
static void vs02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 16) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
        }
        break;
    case 1:
        if (SelectWork.r_no[1] != 4) {
            Push_work(w);
        }
        break;
    }
}

/* The handicap select's panels slide in from the sides. */
static void vs03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        if (w->type < 2) {
            w->pos.x = -340.0f;
        } else {
            w->pos.x = 340.0f;
        }
        w->speed.x = 42.0f;
        break;
    case 1:
        vs03_m(w);
        break;
    }
}

static void vs03_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (++w->timer0 == 15) {
            w->routine_1++;
            w->pos.x = 0.0f;
            w->speed.x = 0.0f;
        } else {
            if (w->type < 2) {
                w->pos.x += w->speed.x;
            } else {
                w->pos.x -= w->speed.x;
            }
            w->speed.x -= 2.7f;
        }
        break;
    case 1:
        if (SelectWork.sel_wait_flag[w->type >> 1 & 1] && w->timer0 != 64) {
            if (++w->timer0 & 4) {
                w->src_mode = 1;
                w->dst_mode = 1;
            } else {
                w->src_mode = 4;
                w->dst_mode = 5;
            }
        }
        if (SelectWork.r_no[1] < 4) {
            w->routine_1++;
            w->timer0 = 0;
            w->src_mode = 4;
            w->dst_mode = 5;
        }
        break;
    case 2:
        if (++w->timer0 == 15) {
            Push_work(w);
        } else {
            if (w->type < 2) {
                w->pos.x -= w->speed.x;
            } else {
                w->pos.x += w->speed.x;
            }
            w->speed.x += 2.7f;
        }
        break;
    }
}

/* Each side's handicap stars. */
static void vs04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[2][8] = {
            { -82.0f, -98.0f, -114.0f, -130.0f, -146.0f, -162.0f, -178.0f, -194.0f },
            { 82.0f, 98.0f, 114.0f, 130.0f, 146.0f, 162.0f, 178.0f, 194.0f },
        };

        if (++w->timer0 == 15) {
            w->routine_0++;
            w->timer0 = 0;
            if (w->type == 4) {
                w->model_id = 17;
            } else {
                w->model_id = 20;
            }
            w->pos.y = 0.0f;
            w->pos.x = pos_tbl[w->type - 4][w->type0];
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0:
            if (w->type0 < SelectWork.now_sel_no[w->type - 4]) {
                w->in_screen = 1;
            } else {
                w->in_screen = 0;
            }
            if (SelectWork.r_no[1] < 4) {
                w->routine_1++;
            }
            break;
        case 1:
            if (++w->timer0 == 15) {
                Push_work(w);
            } else {
                if (w->type == 4) {
                    w->pos.x -= w->speed.x;
                } else {
                    w->pos.x += w->speed.x;
                }
                w->speed.x += 2.7f;
            }
            break;
        }
        break;
    }
}

/* The arrows either side of each side's stars. */
static void vs05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[2][2] = { { -102.0f, -174.0f }, { 174.0f, 102.0f } };

        if (++w->timer0 == 15) {
            w->routine_0++;
            w->timer0 = 0;
            w->pos.y = -194.0f;
            w->pos.x = pos_tbl[w->type - 6][w->type0];
        }
        break;
    }
    case 1:
        vs05_m(w);
        break;
    }
}

/* An arrow shows while its side can still go that way, and goes once the side has settled. */
static void vs05_m(WORK *w)
{
    if (w->type == 6) {
        if (w->type0) {
            if (!SelectWork.now_sel_no[0]) {
                w->in_screen = 0;
            } else {
                w->in_screen = 1;
            }
        } else if (SelectWork.now_sel_no[0] == 8) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
        }
    } else if (w->type0) {
        if (SelectWork.now_sel_no[1] == 8) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
        }
    } else if (!SelectWork.now_sel_no[1]) {
        w->in_screen = 0;
    } else {
        w->in_screen = 1;
    }
    if (SelectWork.r_no[1] == 6) {
        Push_work(w);
    } else if (SelectWork.sel_wait_flag[w->type - 6]) {
        Push_work(w);
    }
}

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

/* Start with the cancel button pauses the select and asks about quitting. */
static void sel_pause_check(void)
{
    int i;
    int flag;
    SELECT_WORK *sw = &SelectWork;

    if (sw->pause_flag) {
        return;
    }
    flag = sw->freeDT == 0 ? sw->keep_sanka_flag : Sys->sanka_flag;
    for (i = 0; i < 2; i++) {
        if ((flag & 1 << i) && (Psw[i].new & KEY_START) && (Psw[i].on & KEY_CANCEL)) {
            sw->pause_flag = i + 1;
            sw->pause_yesno = 1;
            sw->p_r_no[0] = 0;
            sw->p_r_no[1] = 0;
            CS_Music_Pause(1);
            CpSnd_pause_Req(0xBB, 8);
            break;
        }
    }
    CS_Pause_Work.pause_flag = sw->pause_flag;
}

/* The quit question: yes fades out to the title, no or the cancel button goes back. */
static void sel_pause_main(void)
{
    int val;
    SELECT_WORK *sw = &SelectWork;
    unsigned short tr = Psw[SelectWork.pause_flag - 1].on;

    switch (sw->p_r_no[0]) {
    case 0:
        sw->p_r_no[0]++;
        break;
    case 1:
        if (tr & KEY_OK) {
            if (sw->pause_yesno) {
                goto cancel;
            }
            CpSnd_pause_Req(0xA9, 8);
            sw->p_r_no[0]++;
            sw->p_r_no[1] = 120;
            screen_fade_set(0xFF000000, 60, SCREEN_FADE_OUT);
            break;
        }
        if (tr & KEY_CANCEL) {
        cancel:
            CpSnd_pause_Req(0xBB, 8);
            CS_Music_Pause(0);
            CS_Pause_Work.pause_flag = 0;
            sw->pause_flag = 0;
            break;
        }
        val = sw->pause_yesno;
        if ((tr & KEY_RIGHT) && val == 0) {
            val = 1;
        }
        if ((tr & KEY_LEFT) && val == 1) {
            val = 0;
        }
        if (sw->pause_yesno != val) {
            sw->pause_yesno = val;
            CpSnd_pause_Req(0xA8, 8);
        }
        SysTransSet(sel_pause_draw);
        break;
    case 2:
        if (--sw->p_r_no[1] <= 0) {
            sw->p_r_no[0]++;
        }
        break;
    case 3:
        CS_SoftReset(1);
        return;
    }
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

/* a black window with a white frame */
static void draw_mado(int x, int y, unsigned int w, unsigned int h)
{
    draw_rect(x, y, w, h, 0xFF000000, 1.1f);
    draw_rect(x - 2, y, 2, h, 0xFFFFFFFF, 1.0f);
    draw_rect(x + w, y, 2, h, 0xFFFFFFFF, 1.0f);
    draw_rect(x - 1, y - 2, w + 2, 2, 0xFFFFFFFF, 1.0f);
    draw_rect(x - 1, y + h, w + 2, 2, 0xFFFFFFFF, 1.0f);
}

/* the quit question */
static void sel_pause_draw(void)
{
    int yc, nc;
    float scr_w = 640.0f;
    int w = scr_w - 92 * 2;

    draw_mado(92, 172, w, 101);
#ifdef TARGET_OVERSEAS
    GTrPrint2(108, 186, 16, exit_msg[0]);
    GTrPrint2(236, 208, 16, exit_msg[1]);
#else
    GTrPrint2(108, 196, 16, exit_msg[0]);
#endif
    if (!SelectWork.pause_yesno) {
        yc = 17;
        nc = 20;
    } else {
        yc = 20;
        nc = 17;
    }
    GTrPrint2(264, 242, yc, "YES");
    GTrPrint2(348, 242, nc, "NO");
    GTrPrint2(320, 242, 16, "/");
}
#endif
