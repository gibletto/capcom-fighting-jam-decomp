/* Each side's entry during a game: an empty side's messages and start, the continue count, the name entry for
   the rankings and the game over. */
#include "arcade.h"
#include "continue.h"
#include "key.h"
#include "nando.h"
#include "o_over.h"
#include "o_sub0.h"
#include "player.h"
#include "q_sound.h"
#include "ranking.h"
#include "sysdemo.h"
#include "sysgame.h"
#include "system.h"
#include "trans.h"

#define NAME_LAST 65    /* the name entry's last letter; the special ones follow */
#define NAME_BS 66
#define NAME_END 67
#define NAME_CURSOR 68
#define NAME_LETTERS 68 /* the letters the entry cycles through */

#define NAME_NG_DEF 17  /* slang_tbl's first NAME_NG_DEF names become a default name, the rest one of slang_rename_tbl */
#define NAME_NG_NUM 21

static void pl_wait(PLW *wp);
static void pl_move(PLW *wp);
static void pl_move00(PLW *wp);
static void pl_move01(PLW *wp);
static void pl_move02(PLW *wp);
static void pl_continue(PLW *wp);
static void pl_entry(PLW *wp);
static void pl_entry_init(PLW *wp);
static void pl_entry_mv(PLW *wp);
static char name_time_limit(PLW *wp);
static void slang_check(PLW *wp);
static void pl_entry_mv00(PLW *wp);
static void pl_entry_mv01(PLW *wp);
static inline void pl_entry_mv02(PLW *wp);
static void pl_entry_mv03(PLW *wp);
static void pl_over(PLW *wp);

/* the name entry's letters, by letter number */
char *score_name_conv_tbl[72] = {
    "A",  "B",  "C",  "D",  "E",  "F",  "G",  "H",  "I",  "J",  "K",  "L",  "M",  "N",  "O",  "P",  "Q",  "R",
    "S",  "T",  "U",  "V",  "W",  "X",  "Y",  "Z",  "0",  "1",  "2",  "3",  "4",  "5",  "6",  "7",  "8",  "9",
    "!",  "^M", "#",  "$",  "%",  "&",  "(",  ")",  "*",  "+",  ",",  "-",  ".",  "/",  ":",  ";",  "<",  "=",
    ">",  "?",  "@",  "[",  "]",  "^Y", " ",  "^N", "^Z", "^A", "^C", "^B", "^L", "^K", "_",  " ",  " ",  " ",
};
/* the ranks' letters: first, second, third, the others */
static char *score_rank_conv_tbl[4] = { "^F", "^G", "^H", "^I" };
static char slang_tbl[NAME_NG_NUM][3] = {
    { 0, 7, 14 },  { 18, 4, 23 },  { 7, 8, 21 },   { 5, 20, 2 },   { 5, 20, 10 },  { 0, 18, 18 },  { 0, 20, 12 },
    { 3, 8, 4 },   { 4, 19, 0 },   { 8, 17, 0 },   { 14, 18, 8 },  { 15, 4, 4 },   { 15, 8, 18 },  { 15, 11, 14 },
    { 60, 60, 60 }, { 0, 0, 0 },   { 23, 23, 23 }, { 32, 32, 32 }, { 10, 0, 22 },  { 10, 10, 10 }, { 19, 11, 3 },
};
static char slang_rename_tbl[4][3] = {
    { 12, 13, 17 }, { 19, 11, 3 }, { 7, 17, 18 }, { 10, 0, 22 },
};

/* a one-player game's clear demo hides the sides' messages */
#define SIDE_DISP_OFF() (Sys->r_no_3 == 3 && !Sys->vs_flag)

/* the side joins the game */
static inline void to_attend_sub(PLW *wp)
{
    Sys->player_flag |= wp->pl_flag;
    Sys->sanka_flag |= wp->pl_flag;
    Sys->one_coin_flag = 1;
    Sys->here_r_no = 0;
    Sys->here_busy_flag = 1;
    wp->pl_r_no_0 = ENTRY_PLAY;
    wp->pl_r_no_1 = 0;
}

/* the side's game is over: the name entry */
static inline void to_over_sub(PLW *wp)
{
    wp->pl_r_no_0 = ENTRY_NAME;
    wp->pl_r_no_1 = 0;
    wp->pl_continue = 0;
    wp->pl_sc_rank = 10;
    wp->pl_vs_rank = 10;
    name_flag = 0;
    over_flag = 0;
}

/* the side continues: the wins so far are cleared */
static inline void to_continue_init(PLW *wp)
{
    if (++wp->pl_continue > 9) {
        wp->pl_continue = 9;
    }
    wp->rank.wins = 0;
    wp->pl_win_cnt = 0;
    wp->sv_win_cnt = 0;
    wp->complete_cnt = 0;
    cont_nando(wp);
    if ((Psw[wp->pl_id & 1].new & KEY_LP) && !Sys->loca_flag) {
        Sys->bgm_type_1p[wp->pl_id] = 1;
        Sys->bgm_type_vs[wp->pl_id] = 1;
    } else {
        Sys->bgm_type_1p[wp->pl_id] = 0;
        Sys->bgm_type_vs[wp->pl_id] = 0;
    }
}

/* the game over, after the name entry or with no place in the rankings */
static inline void to_game_over(PLW *wp)
{
    wp->pl_r_no_0 = ENTRY_OVER;
    wp->pl_r_no_1 = 0;
    wp->pl_r_no_2 = 0;
    wp->pl_r_no_3 = 0;
    wp->pl_cnt0 = 240;
    wp->pl_cnt1 = 0;
    wp->pl_cnt2 = 0;
    if (Sys->r_no_3 != 2) {
        over_flag = wp->pl_id + 1;
    } else if (player_work[wp->pl_id ^ 1].pl_r_no_0 == ENTRY_NAME) {
        name_flag = (wp->pl_id ^ 1) + 1;
    } else {
        over_flag = wp->pl_id + 1;
    }
}

/* the name's blink: on for 40 frames, off for 20; at the end of the entry it changes each frame */
static inline void ne_flash_sub(PLW *wp)
{
    wp->pl_cnt3--;
    if (wp->pl_cnt3 <= 0) {
        wp->pl_r_no_3 ^= 1;
        if (wp->pl_r_no_2 == 5) {
            wp->pl_cnt3 = 1;
        } else if (wp->pl_r_no_3) {
            wp->pl_cnt3 = 40;
        } else {
            wp->pl_cnt3 = 20;
        }
    }
}

static inline void ne_flash_reset(PLW *wp)
{
    wp->pl_cnt3 = 40;
    wp->pl_r_no_3 = 1;
}

/* the name is done: its unpicked places are blank */
#define NE_TO_END(wp)                                                                                              \
    do {                                                                                                           \
        char i;                                                                                                    \
                                                                                                                   \
        (wp)->pl_r_no_2 = 5;                                                                                       \
        (wp)->pl_cnt0 = 120;                                                                                       \
        (wp)->pl_cnt1 = 40;                                                                                        \
        (wp)->pl_cnt3 = 1;                                                                                         \
        Sys->name_ent_flag &= ~(wp)->pl_flag;                                                                      \
        for (i = 0; i < 3; i++) {                                                                                  \
            if ((wp)->rank.name[i] == NAME_END || (wp)->rank.name[i] == NAME_CURSOR                                \
                || !((wp)->ne_dec_flag & 1 << i)) {                                                                \
                (wp)->rank.name[i] = NAME_SPACE;                                                                   \
            }                                                                                                      \
        }                                                                                                          \
        (wp)->rank.name[3] = NAME_SPACE;                                                                           \
    } while (0)

/* a default name */
#define RENAME_SUB(wp)                                                                                             \
    do {                                                                                                           \
        if (Rnd() & 1) {                                                                                           \
            (wp)->rank.name[0] = 2;                                                                                \
            (wp)->rank.name[1] = 0;                                                                                \
            (wp)->rank.name[2] = 15;                                                                               \
        } else {                                                                                                   \
            (wp)->rank.name[0] = 2;                                                                                \
            (wp)->rank.name[1] = 14;                                                                               \
            (wp)->rank.name[2] = 12;                                                                               \
        }                                                                                                          \
        (wp)->rank.name[3] = NAME_SPACE;                                                                           \
        (wp)->ne_dec_flag = 7;                                                                                     \
    } while (0)

static inline void rename_sub2(PLW *wp, char no)
{
    char i;

    for (i = 0; i < 3; i++) {
        wp->rank.name[i] = slang_rename_tbl[no - NAME_NG_DEF][i];
    }
    wp->rank.name[3] = NAME_SPACE;
    wp->ne_dec_flag = 7;
}

static inline void pl_over_main(PLW *wp)
{
    static void (*pl_over_jmp[5])(PLW *) = { pl_wait, pl_move, pl_continue, pl_entry, pl_over };

    pl_over_jmp[wp->pl_r_no_0](wp);
}

/* both sides' entries, each frame */
void PlOverMove(void)
{
    Sys->cont_condition = 0;
    if (Sys->event_flag) {
        return;
    }
    pl_over_main(&player_work[0]);
    pl_over_main(&player_work[1]);
}

/* an empty side: what it takes to join in */
static void pl_wait(PLW *wp)
{
    int cur_x;

    if (Sys->next_ending || Sys->no_attend_flag || Sys->here_busy_flag || CS_Pause_Work.pause_flag
        || Sys->r_no_2 == 5) {
        return;
    }
    if (Sys->cs_mode_flag == HOME_VERSUS) {
        return;
    }
    if (Sys->cs_mode_flag == HOME_TRAINING) {
        return;
    }
    if (!wp->pl_cnt0) {
        wp->pl_cnt0 = 20;
        wp->pl_cnt1++;
        wp->pl_cnt1 &= 1;
    }
    wp->pl_cnt0--;
    if (Sys->here_disable) {
        if (Sys->here_disable > 0) {
            if (wp->pl_id == 1) {
                cur_x = 408;
            } else {
                cur_x = 50;
            }
            if (Sys->cs_mode_flag == HOME_SURVIVAL) {
                GTrPrint(cur_x, Sys->pit_y, 9, "SURVIVAL MODE");
            } else if (!wp->pl_cnt1) {
                GTrPrint(cur_x, Sys->pit_y, 9, "NO CHALLENGER");
            }
        }
        return;
    }
#ifdef TARGET_PS2
    GTrPrint(wp->pl_id == 1 ? 373 : 15, Sys->pit_y, 9, "PRESS START BUTTON");
    if (Psw[wp->pl_id & 1].new & KEY_START) {
#else
    if (!wp->pl_id) {
        credit_disp(0);
    } else {
        credit_disp(1);
    }
    if ((Psw[wp->pl_id & 1].new & KEY_START) && start_credit_ck(wp->pl_id & 1)) {
#endif
        to_game_init(wp);
        to_attend_sub(wp);
    }
}

static void pl_move(PLW *wp)
{
    static void (*pl_move_jmp[3])(PLW *) = { pl_move00, pl_move01, pl_move02 };

    pl_move_jmp[wp->pl_r_no_1](wp);
}

static void pl_move00(PLW *wp)
{
    wp->pl_r_no_1++;
}

static void pl_move01(PLW *wp)
{
    if (!((Sys->entry_flag | Sys->sanka_flag) & wp->pl_flag) || Sys->next_ending) {
        wp->pl_r_no_1++;
    }
}

/* each side's score in a one-player game */
void pl_score_disp(void)
{
    int i;

    if (Sys->vs_flag) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (!Sys->cs_mode_flag && Sys->r_no_3 == 2
            && ((player_work[i].pl_flag & (Sys->entry_flag | Sys->sanka_flag)) || !Sys->next_ending)
            && player_work[i].pl_r_no_0 == ENTRY_PLAY && player_work[i].pl_r_no_1 == 1) {
            GTrPrint2(player_work[i].pl_id == 1 ? 429 : 141, Sys->pit_y, 9, "%7d", player_work[i].score);
        }
    }
}

/* the side has lost: its ranking entry made, then a continue or the name entry */
static void pl_move02(PLW *wp)
{
    int i;

    if (Sys->event_flag) {
        to_over_sub(wp);
        return;
    }
    for (i = 0; i < 4; i++) {
        wp->rank.pl_type[i] = 48;
    }
    for (i = 0; i < wp->keep_pl_num; i++) {
        wp->rank.pl_type[i] = wp->keep_pl_type[i];
    }
    wp->rank.score = wp->score;
    wp->rank.wins = wp->pl_win_cnt;
    wp->rank.groove = wp->keep_pl_mode;
    wp->rank.play_time = Sys->game_play_time;
    wp->rank.gc_grv_flag = wp->gc_grv_flag;
    wp->rank.sv_wins = wp->sv_win_cnt;
    if (!Sys->boss_mode_flag && (Sys->continue_on || Sys->next_ending)) {
        if (Sys->vs_flag) {
            to_over_sub(wp);
        } else {
            wp->pl_r_no_0 = ENTRY_CONT;
            wp->pl_r_no_1 = 0;
            wp->pl_cnt0 = 10;
            wp->pl_cnt1 = 180;
            name_flag = 0;
            over_flag = 0;
#ifndef TARGET_PS2
            credit_keep(wp->pl_id & 1);
#endif
        }
    } else {
        to_over_sub(wp);
    }
}

/* the continue count */
static void pl_continue(PLW *wp)
{
    int cur_x;

    Sys->cont_condition += wp->pl_flag;
    if (Sys->next_ending) {
        Sys->cont_condition -= wp->pl_flag;
        to_over_sub(wp);
        return;
    }
    if (Sys->no_attend_flag || Sys->here_busy_flag || CS_Pause_Work.pause_flag) {
        return;
    }
    if (wp->pl_id == 1) {
        cur_x = 429;
    } else {
        cur_x = 71;
    }
    if (!SIDE_DISP_OFF()) {
        wp->pl_cnt1--;
        if (wp->pl_cnt1 == 0) {
            wp->pl_cnt1 = 120;
            wp->pl_cnt0--;
            if (wp->pl_cnt0 < 10 && wp->pl_cnt0 != 0) {
                unsigned char code = 153 - (wp->pl_cnt0 - 1);

                if (Sys->r_no_2 == 3) {
                    CpSnd_na_vo_Req(code, 8);
                }
            }
        }
    }
    if (wp->pl_cnt0 == 0) {
        Sys->cont_condition -= wp->pl_flag;
        to_over_sub(wp);
        return;
    }
    if (!SIDE_DISP_OFF()) {
        GTrPrint(cur_x, Sys->pit_y, 9, "CONTINUE %1d", wp->pl_cnt0 - 1);
    }
#ifdef TARGET_PS2
    if (Psw[wp->pl_id & 1].new & KEY_START) {
#else
    if ((Psw[wp->pl_id & 1].new & KEY_START) && cont_credit_ck(wp->pl_id & 1)) {
#endif
        to_continue_init(wp);
        to_attend_sub(wp);
        if (!select_flag) {
            CpSnd_cm_sd_Req(0xA9, 8);
        }
        wp->total_score++;
    }
    if (!SIDE_DISP_OFF() && wp->pl_cnt0 < 9 && wp->pl_cnt0 != 0 && wp->pl_r_no_0 == ENTRY_CONT
        && (Psw[wp->pl_id & 1].on & KEY_BUTTON)) {
        unsigned char code;

        wp->pl_cnt0--;
        code = 153 - (wp->pl_cnt0 - 1);
        if (Sys->r_no_2 == 3 && code != 154) {
            CpSnd_na_vo_Req(code, 8);
        }
    }
#ifndef TARGET_PS2
    if (credit_change_ck(wp->pl_id & 1)) {
        wp->pl_cnt0 = 10;
        wp->pl_cnt1 = 120;
        if (Sys->r_no_2 == 3 && wp->pl_r_no_0 == ENTRY_CONT) {
            CpSnd_na_vo_Req(0x90, 8);
        }
        credit_keep(wp->pl_id & 1);
    }
#endif
    if (wp->pl_cnt0 == 0) {
        Sys->cont_condition -= wp->pl_flag;
        to_over_sub(wp);
    }
}

/* the name entry */
static void pl_entry(PLW *wp)
{
    static void (*pl_entry_jmp[2])(PLW *) = { pl_entry_init, pl_entry_mv };

    if (Sys->r_no_2 != 5) {
        if (Sys->no_attend_flag || Sys->here_busy_flag || CS_Pause_Work.pause_flag) {
            return;
        }
    }
    pl_entry_jmp[wp->pl_r_no_1](wp);
}

/* the side's game goes in the rankings; a place in one starts the name entry, else the game is over */
static void pl_entry_init(PLW *wp)
{
    static unsigned char rank_type_tbl[4] = { 0, 1, 0, 1 };
    int next_loop;

    rank_data_set(wp);
    if (Sys->cs_mode_flag == HOME_SURVIVAL) {
        wp->pl_disp_rank = 10;
        sort_survival(wp);
    } else {
        sort_score(wp);
        sort_win(wp);
        wp->pl_disp_rank = wp->pl_sc_rank;
        if (wp->pl_vs_rank < wp->pl_sc_rank) {
            wp->pl_disp_rank = wp->pl_vs_rank;
        }
    }
    if (wp->pl_disp_rank < 10) {
        wp->rank.name[0] = NAME_CURSOR;
        wp->rank.name[1] = NAME_CURSOR;
        wp->rank.name[2] = NAME_CURSOR;
        wp->rank.name[0] = 0;
        wp->rank.name[3] = NAME_SPACE;
        wp->pl_cnt0 = 3600;
        wp->pl_cnt1 = 2400;
        wp->pl_cnt2 = 0;
        wp->pl_cnt3 = 40;
        wp->pl_r_no_2 = 0;
        wp->pl_r_no_3 = 1;
        wp->ne_dec_flag = 0;
    }
    wp->pl_r_no_1++;
    next_loop = 0;
    if (Sys->cs_mode_flag != HOME_SURVIVAL) {
        wp->pl_disp_rank = wp->pl_sc_rank;
        if (wp->pl_vs_rank < wp->pl_sc_rank) {
            next_loop = 1;
            wp->pl_disp_rank = wp->pl_vs_rank;
        }
    }
    if (wp->pl_disp_rank < 10) {
        Sys->demo_loop_cnt = next_loop;
        Sys->name_ent_flag |= wp->pl_flag;
        if (!Sys->cs_mode_flag) {
            if (wp->pl_vs_rank < wp->pl_sc_rank) {
                Sys->demo_rank_type = 1;
            } else {
                Sys->demo_rank_type = 0;
            }
        } else {
            Sys->demo_rank_type = 0;
        }
        Sys->demo_rank_cnt = rank_type_tbl[Sys->demo_rank_type];
        if (!name_flag) {
            name_flag = wp->pl_id + 1;
        }
        if (over_flag) {
            over_flag = 0;
        }
    } else {
        to_game_over(wp);
    }
}

/* the name entry's frame: the place and the name */
static void pl_entry_mv(PLW *wp)
{
    static void (*pl_entry_jp[6])(PLW *) = {
        pl_entry_mv00, pl_entry_mv00, pl_entry_mv00, pl_entry_mv01, pl_entry_mv02, pl_entry_mv03,
    };
    int cur_x;
    int i;
    unsigned char ten_w, one_w;

    if (Sys->name_entry_off) {
        return;
    }
    if (SIDE_DISP_OFF()) {
        return;
    }
    pl_entry_jp[wp->pl_r_no_2](wp);
    if (wp->pl_id == 1) {
        cur_x = 429;
    } else {
        cur_x = 71;
    }
    ten_w = (wp->pl_disp_rank + 1) / 10;
    one_w = (wp->pl_disp_rank + 1) - ten_w * 10;
    if (ten_w) {
        GTrPrint(cur_x, Sys->pit_y, 9, "%s", score_name_conv_tbl[ten_w + 26]);
    } else {
        GTrPrint(cur_x, Sys->pit_y, 9, "%s", score_name_conv_tbl[NAME_SPACE]);
    }
    cur_x += 16;
    GTrPrint(cur_x, Sys->pit_y, 9, "%s", score_name_conv_tbl[one_w + 26]);
    cur_x += 16;
    if (wp->pl_disp_rank < 3) {
        GTrPrint(cur_x, Sys->pit_y, 9, "%s", score_rank_conv_tbl[wp->pl_disp_rank]);
    } else {
        GTrPrint(cur_x, Sys->pit_y, 9, "%s", score_rank_conv_tbl[3]);
    }
    cur_x += 32;
    for (i = 0; i < 4; i++) {
        if (wp->pl_r_no_2 == 5) {
            if (wp->pl_r_no_3) {
                GTrPrint(cur_x + i * 16, Sys->pit_y, 9, "%s", score_name_conv_tbl[wp->rank.name[i]]);
            } else {
                GTrPrint(cur_x + i * 16, Sys->pit_y, 10, "%s", score_name_conv_tbl[wp->rank.name[i]]);
            }
        } else if (i != wp->pl_r_no_2 || wp->pl_r_no_3) {
            GTrPrint(cur_x + i * 16, Sys->pit_y, 9, "%s", score_name_conv_tbl[wp->rank.name[i]]);
        } else if (wp->rank.name[i] == NAME_CURSOR) {
            GTrPrint(cur_x + i * 16, Sys->pit_y, 9, "%s", score_name_conv_tbl[NAME_SPACE]);
        } else {
            GTrPrint(cur_x + i * 16, Sys->pit_y, 9, "%s", score_name_conv_tbl[NAME_CURSOR]);
        }
    }
}

/* start ends the name entry, and so does time; the places left are blank */
static char name_time_limit(PLW *wp)
{
    int i;

    if (Psw[wp->pl_id & 1].on & KEY_START) {
        wp->pl_cnt1 = 1;
        wp->pl_cnt0 = 1;
        CpSnd_cm_sd_Req(0xA9, 8);
    }
    wp->pl_cnt0--;
    wp->pl_cnt1--;
    if (wp->pl_cnt0 <= 0 || wp->pl_cnt1 <= 0) {
        for (i = wp->pl_r_no_2; i < 3; i++) {
            wp->rank.name[i] = NAME_SPACE;
        }
        pl_entry_mv02(wp);
        return 1;
    }
    return 0;
}

/* a name of slang_tbl's is replaced */
static void slang_check(PLW *wp)
{
    char i, j, slang_cnt;

    for (i = 0; i < 3; i++) {
        if (wp->rank.name[i] == NAME_CURSOR || wp->rank.name[i] > NAME_LAST) {
            wp->rank.name[i] = NAME_SPACE;
        }
    }
    for (i = 0; i < NAME_NG_NUM; i++) {
        slang_cnt = 0;
        if (i >= NAME_NG_DEF) {
            for (j = 0; j < 3; j++) {
                if (slang_tbl[i][j] == wp->rank.name[j]) {
                    slang_cnt++;
                } else {
                    break;
                }
            }
            if (slang_cnt == 3) {
                rename_sub2(wp, i);
                return;
            }
        } else {
            for (j = 0; j < 3; j++) {
                if (slang_tbl[i][j] == wp->rank.name[j]) {
                    slang_cnt++;
                } else {
                    break;
                }
            }
            if (slang_cnt == 3) {
                RENAME_SUB(wp);
                return;
            }
        }
    }
}

/* picking the three letters */
static void pl_entry_mv00(PLW *wp)
{
    if (name_time_limit(wp)) {
        return;
    }
    if (Psw[wp->pl_id & 1].on & KEY_BUTTON) {
        wp->pl_cnt1 += 300;
        ne_flash_reset(wp);
        if (wp->pl_cnt2 == NAME_BS) {
            wp->rank.name[wp->pl_r_no_2] = NAME_CURSOR;
            wp->pl_r_no_2--;
            if (wp->pl_r_no_2 < 0) {
                wp->pl_r_no_2 = 0;
                wp->rank.name[wp->pl_r_no_2] = 0;
            }
            wp->ne_dec_flag ^= 1 << wp->pl_r_no_2;
            wp->pl_cnt2 = wp->rank.name[wp->pl_r_no_2];
            CpSnd_cm_sd_Req(0xA9, 8);
        } else if (wp->pl_cnt2 == NAME_END) {
            CpSnd_cm_sd_Req(0xA9, 8);
            pl_entry_mv02(wp);
        } else {
            CpSnd_cm_sd_Req(0xA9, 8);
            wp->ne_dec_flag |= 1 << wp->pl_r_no_2;
            wp->pl_r_no_2++;
            if (wp->pl_r_no_2 == 3) {
                wp->rank.name[3] = NAME_END;
                wp->pl_cnt2 = 0;
            }
        }
    } else {
        if ((Psw[wp->pl_id & 1].on & (KEY_LEFT | KEY_RIGHT)) || (Psw[wp->pl_id & 1].repeat & (KEY_LEFT | KEY_RIGHT))) {
            ne_flash_reset(wp);
        } else {
            ne_flash_sub(wp);
        }
        if (Psw[wp->pl_id & 1].on == KEY_RIGHT || Psw[wp->pl_id & 1].repeat == KEY_RIGHT) {
            CpSnd_cm_sd_Req(0xA8, 8);
            wp->pl_cnt2++;
            wp->pl_cnt2 = (wp->pl_cnt2 + NAME_LETTERS) % NAME_LETTERS;
        }
        if (Psw[wp->pl_id & 1].on == KEY_LEFT || Psw[wp->pl_id & 1].repeat == KEY_LEFT) {
            CpSnd_cm_sd_Req(0xA8, 8);
            wp->pl_cnt2--;
            wp->pl_cnt2 = (wp->pl_cnt2 + NAME_LETTERS) % NAME_LETTERS;
        }
        wp->rank.name[wp->pl_r_no_2] = wp->pl_cnt2;
    }
}

/* the last place: back space or end */
static void pl_entry_mv01(PLW *wp)
{
    if (name_time_limit(wp)) {
        return;
    }
    if (Psw[wp->pl_id & 1].on & KEY_BUTTON) {
        ne_flash_reset(wp);
        if (wp->pl_cnt2) {
            wp->pl_cnt1 += 300;
            wp->rank.name[wp->pl_r_no_2] = NAME_SPACE;
            wp->pl_r_no_2--;
            wp->pl_cnt2 = wp->rank.name[wp->pl_r_no_2];
            wp->ne_dec_flag ^= 1 << wp->pl_r_no_2;
            CpSnd_cm_sd_Req(0xA9, 8);
        } else {
            slang_check(wp);
            NE_TO_END(wp);
            CpSnd_cm_sd_Req(0xA9, 8);
        }
    } else {
        if ((Psw[wp->pl_id & 1].on & (KEY_LEFT | KEY_RIGHT)) || (Psw[wp->pl_id & 1].repeat & (KEY_LEFT | KEY_RIGHT))) {
            ne_flash_reset(wp);
        } else {
            ne_flash_sub(wp);
        }
        if (Psw[wp->pl_id & 1].on == KEY_RIGHT || Psw[wp->pl_id & 1].repeat == KEY_RIGHT) {
            CpSnd_cm_sd_Req(0xA8, 8);
            wp->pl_cnt2++;
        }
        if (Psw[wp->pl_id & 1].on == KEY_LEFT || Psw[wp->pl_id & 1].repeat == KEY_LEFT) {
            CpSnd_cm_sd_Req(0xA8, 8);
            wp->pl_cnt2--;
        }
        wp->pl_cnt2 &= 1;
        wp->rank.name[3] = NAME_END - wp->pl_cnt2;
    }
}

static inline void pl_entry_mv02(PLW *wp)
{
    if (wp->ne_dec_flag) {
        slang_check(wp);
    } else {
        RENAME_SUB(wp);
    }
    NE_TO_END(wp);
}

/* the name shown done; then it goes in the rankings */
static void pl_entry_mv03(PLW *wp)
{
    int type;
    char i;

    wp->pl_cnt0--;
    if (wp->pl_cnt0 == 0) {
        to_game_over(wp);
        for (i = 0; i < 4; i++) {
            if (wp->rank.name[i] == NAME_END || wp->rank.name[i] == NAME_BS) {
                wp->rank.name[i] = NAME_SPACE;
            }
            type = Sys->battle_type;
            if (Sys->cs_mode_flag != HOME_SURVIVAL) {
                if (wp->pl_sc_rank < 10) {
                    RankingWork[type][wp->pl_sc_rank].name[0] = wp->rank.name[0];
                    RankingWork[type][wp->pl_sc_rank].name[1] = wp->rank.name[1];
                    RankingWork[type][wp->pl_sc_rank].name[2] = wp->rank.name[2];
                    RankingWork[type][wp->pl_sc_rank].rankin = 1;
                }
                if (wp->pl_vs_rank < 10) {
                    RankingWork[type + 1][wp->pl_vs_rank].name[0] = wp->rank.name[0];
                    RankingWork[type + 1][wp->pl_vs_rank].name[1] = wp->rank.name[1];
                    RankingWork[type + 1][wp->pl_vs_rank].name[2] = wp->rank.name[2];
                    RankingWork[type + 1][wp->pl_vs_rank].rankin = 1;
                }
            } else {
                RankingWork[type + 2][wp->pl_disp_rank].name[0] = wp->rank.name[0];
                RankingWork[type + 2][wp->pl_disp_rank].name[1] = wp->rank.name[1];
                RankingWork[type + 2][wp->pl_disp_rank].name[2] = wp->rank.name[2];
                RankingWork[type + 2][wp->pl_disp_rank].rankin = 1;
            }
        }
#ifndef TARGET_PS2
        ranking_save();
#endif
    } else {
        if (wp->pl_cnt1) {
            wp->pl_cnt1--;
        }
        if (wp->pl_cnt1 > 0) {
            ne_flash_sub(wp);
        } else {
            ne_flash_reset(wp);
        }
    }
}

/* the game over: then the side is empty again */
static void pl_over(PLW *wp)
{
    int flag;

    if (SIDE_DISP_OFF()) {
        return;
    }
    GTrPrint(wp->pl_id == 1 ? 436 : 78, Sys->pit_y, 9, "GAME OVER");
    wp->pl_cnt0--;
    flag = wp->pl_cnt0;
    if (flag < 160 && (Psw[wp->pl_id & 1].new & KEY_START)) {
        flag = 0;
    }
    if (!flag) {
        wp->pl_r_no_0 = ENTRY_WAIT;
        wp->pl_r_no_1 = 0;
        wp->pl_cnt0 = 0;
        wp->pl_cnt1 = 0;
        to_game_init(wp);
        Sys->player_flag -= wp->pl_flag;
        Sys->cnt_0 = 80;
    }
}

/* a side's entry, as it starts the game */
void to_game_init(PLW *wp)
{
    wp->pl_boss_mode = 0;
    wp->pl_continue = 0;
    wp->pl_turbo_speed = 1;
    wp->pl_sc_rank = 10;
    wp->pl_vs_rank = 10;
    wp->pl_die_status[0] = 0;
    wp->pl_die_status[1] = 0;
    wp->pl_total_time = 0;
    wp->score = 0;
    wp->total_score = 0;
    wp->pl_win_cnt = 0;
    wp->pl_demo_bit = 0;
    wp->my_stage_num = 0;
    wp->first_atck_cnt = 0;
    wp->provoke_cnt = 0;
    wp->boss_ng_flag = 0;
    wp->sv_win_cnt = 0;
    wp->complete_cnt = 0;
    wp->perfect_cnt = 0;
    wp->pl_lose_cnt = 0;
    Sys->sp_com_cnt[wp->pl_id] = 0;
    Sys->charisma_cnt[wp->pl_id] = 0;
    Sys->sp_kcom_cnt[wp->pl_id] = 0;
    Sys->sp_em_cnt[wp->pl_id] = 0;
    BossModeCk(wp);
    /* LP held as the side starts picks the second BGM; on the console, once it is unlocked */
#ifdef TARGET_PS2
    if ((Psw[wp->pl_id & 1].new & KEY_LP) && !Sys->loca_flag && (UsePlayer[1] & 0x80000000)) {
#else
    if ((Psw[wp->pl_id & 1].new & KEY_LP) && !Sys->loca_flag) {
#endif
        Sys->bgm_type_1p[wp->pl_id] = 1;
        Sys->bgm_type_vs[wp->pl_id] = 1;
        Sys->bgm_type_vs[wp->pl_id ^ 1] = 0;
    } else {
        Sys->bgm_type_1p[wp->pl_id] = 0;
        Sys->bgm_type_vs[wp->pl_id] = 0;
    }
}
