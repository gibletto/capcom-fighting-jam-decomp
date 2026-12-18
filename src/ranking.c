/* The attract's ranking: the score, win and survival tables built of model works line by line, and the
   players' entries sorted into them at the game's end. */
#include "adxsub.h"
#include "camera.h"
#include "cardinit.h"
#include "continue.h"
#include "draw.h"
#include "loader.h"
#include "main.h"
#include "player.h"
#include "q_sound.h"
#include "ranking.h"
#include "screen.h"
#include "scrdisp.h"
#include "sel.h"
#include "sound.h"
#include "string.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

#define RANK_MAX 10 /* places in a table; the eleventh line is the newest entry */

/* a run of the table's model works: their move routine, how many and the first model */
typedef struct {
    void (*mov)(WORK *w); /* 0x0 */
    short max;            /* 0x4 */
    short mdl;            /* 0x6 */
} RNK_TBL;

static void rank_demo00(void);
static void rank_demo01(void);
static void rank_demo02(void);
static void rank_demo03(void);
static void rnk_mdl_init(void);
static void rnk01_move(WORK *w);
static void rnk02_move(WORK *w);
static void rnk03_move(WORK *w);
static void rnk04_move(WORK *w);
static void rnk04_i(WORK *w);
static void rnk05_move(WORK *w);
static void rnk06_move(WORK *w);
static void rnk07_move(WORK *w);
static void rnk08_move(WORK *w);
static void rnk08_i(WORK *w);
static void rnk02_i(WORK *w);
static void rnk02_m(WORK *w);
static void rnk03_i(WORK *w);
static void rnk03_m(WORK *w);
static void rnk04_m(WORK *w);
static void rnk05_i(WORK *w);
static void rnk05_m(WORK *w);
static void rnk06_i(WORK *w);
static void rnk06_m(WORK *w);
static void rnk07_i(WORK *w);
static void rnk07_m(WORK *w);
static void rnk08_m(WORK *w);

void Ranking_demo(void)
{
    static void (*rank_demo_jmp[4])(void) = { rank_demo00, rank_demo01, rank_demo02, rank_demo03 };

    rank_demo_jmp[Sys->r_no_2]();
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

static void rank_demo00(void)
{
    load_req_kill();
    if (Sys->demo_loop_cnt & 1) {
        play_demo_work_set();
        load_req_player(&player_work[0], player_work[0].pl_type_buff);
        load_req_player(&player_work[1], player_work[1].pl_type_buff);
        Sys->stg_load_flag = 1;
        load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
        logo_load_req(2);
    }
    Texture_Init();
    Work_init_all();
    camera_init(0);
    rnk_load_model();
    rnk_mdl_init();
    Sys->r_no_2++;
    Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    Sys->cnt_0 = 180;
    sdStreamStopN();
    Sys->cnt_3 = 0;
    Sys->cnt_4 = 0;
    Sys->cnt_5 = 10;
    Sys->cnt_6 = 10;
    RankingWork[0][RANK_MAX].rankin = 0;
    RankingWork[1][RANK_MAX].rankin = 0;
    RankingWork[2][RANK_MAX].rankin = 0;
    CpSnd_stream_play(7);
    screen_fade_set(0xFF000000, 30, 0);
}

static void rank_demo01(void)
{
    if (!screen_fade_ck()) {
        Sys->r_no_2++;
        Sys->cnt_0 = 660;
    }
}

static void rank_demo02(void)
{
    if (--Sys->cnt_0 == 0) Sys->r_no_2++;
    if (Sys->cnt_0 == 60) {
        sdStreamFadeOutN(30);
        screen_fade_set(0xFF000000, 30, 1);
    }
}

static void rank_demo03(void)
{
    static unsigned short rank_type_tbl[4] = { 0, 1, 0, 1 };

    sdStreamStopN();
    Work_init_all();
    Sys->r_no_1++;
    Sys->r_no_2 = Sys->r_no_3 = Sys->r_no_4 = Sys->r_no_5 = Sys->r_no_6 = Sys->r_no_7 = 0;
    if (Sys->loca_flag && Sys->r_no_1 == 2) Sys->r_no_1 = 5;
    Sys->demo_loop_cnt++;
    if (!(Sys->demo_loop_cnt & 1)) {
        Sys->demo_rank_cnt++;
        if (Sys->demo_rank_cnt > 2) Sys->demo_rank_cnt = 0;
        Sys->demo_rank_type = rank_type_tbl[Sys->demo_rank_cnt];
    }
}

/* Puts the rankings back to their defaults. */
void Rank_work_init(void)
{
    int ctr;

    for (ctr = 0; ctr < 3; ctr++) {
        memcpy(RankingWork[ctr], ranking_init_tbl[ctr], sizeof(RankingWork[0]));
    }
}

/* Fills in a player's entry at the game's end; default_flag marks a game not played on the default settings. */
void rank_data_set(PLW *plw)
{
    plw->rank.score = plw->score;
    plw->rank.gc_grv_flag = plw->gc_grv_flag;
    plw->rank.ending = 0;
    if (Sys->next_ending) {
        if (Sys->ending_type) plw->rank.ending = (Sys->ending_type - 1 >> 1) + 1;
        if (!Sys->one_coin_flag) plw->rank.ending |= 0x80;
    }
    plw->rank.default_flag = 0;
    if (Sys->nando0 != option_init_tbl.nando || Sys->timer_type != option_init_tbl.timer_level
        || Sys->damage_level != option_init_tbl.damage_level) {
        plw->rank.default_flag = 1;
    }
}

/* 1, marking the entry, when the extra options aren't their defaults. */
static inline int rank_exop_ck(PLW *plw)
{
    if (Sys->life_type[0] == option_init_tbl.exop_gauge1 && Sys->guard_type[0] == option_init_tbl.exop_guard1
        && Sys->super_type[0] == option_init_tbl.exop_gr_guard1 && Sys->life_type[1] == option_init_tbl.exop_gauge2
        && Sys->guard_type[1] == option_init_tbl.exop_guard2
        && Sys->super_type[1] == option_init_tbl.exop_gr_guard2) {
        return 0;
    }
    plw->rank.default_flag = 1;
    return 1;
}

/* Sorts a player's entry into the score ranking. */
void sort_score(PLW *plw)
{
    RANK_WORK *rw0;
    RANK_WORK *rw1;
    int rank_num;

    rank_num = plw->pl_sc_rank;
    rw0 = &RankingWork[0][rank_num];
    rw1 = rw0 - 1;
    if (!rank_exop_ck(plw)) {
        do {
            if (rw1->score > plw->rank.score) break;
            *rw0 = *rw1;
            rw0 = rw1;
            rank_num--;
            rw1--;
        } while (rank_num);
        rw0->score = plw->rank.score;
        rw0->ending = plw->rank.ending;
        rw0->wins = plw->rank.wins;
        rw0->groove = plw->rank.groove;
        rw0->pl_type[0] = plw->rank.pl_type[0];
        rw0->pl_type[1] = plw->rank.pl_type[1];
        rw0->pl_type[2] = plw->rank.pl_type[2];
        rw0->pl_type[3] = plw->rank.pl_type[3];
        rw0->name[0] = 2;
        rw0->name[1] = 0;
        rw0->name[2] = 15;
        rw0->name[3] = 60;
        rw0->default_flag = plw->rank.default_flag;
        plw->pl_sc_rank = rank_num;
    } else {
        plw->pl_sc_rank = rank_num;
    }
}

/* Sorts a player's entry into the win ranking. */
void sort_win(PLW *plw)
{
    RANK_WORK *rw0;
    RANK_WORK *rw1;
    int rank_num;

    rank_num = plw->pl_vs_rank;
    rw0 = &RankingWork[1][rank_num];
    rw1 = rw0 - 1;
    if (!rank_exop_ck(plw)) {
        do {
            if (rw1->wins > plw->rank.wins) break;
            *rw0 = *rw1;
            rw0 = rw1;
            rank_num--;
            rw1--;
        } while (rank_num);
        rw0->score = plw->rank.score;
        rw0->ending = 0;
        rw0->wins = plw->rank.wins;
        rw0->groove = plw->rank.groove;
        rw0->pl_type[0] = plw->rank.pl_type[0];
        rw0->pl_type[1] = plw->rank.pl_type[1];
        rw0->pl_type[2] = plw->rank.pl_type[2];
        rw0->pl_type[3] = plw->rank.pl_type[3];
        rw0->name[0] = 2;
        rw0->name[1] = 14;
        rw0->name[2] = 12;
        rw0->name[3] = 60;
        rw0->default_flag = plw->rank.default_flag;
        plw->pl_vs_rank = rank_num;
    } else {
        plw->pl_vs_rank = rank_num;
    }
}

/* 1 when the entry beats rw: more wins, then less time, then more score. */
static inline int rank_survival_ck(RANK_WORK *rw, PLW *plw)
{
    if (plw->rank.sv_wins > rw->sv_wins
        || plw->rank.sv_wins >= rw->sv_wins
               && (plw->rank.play_time < rw->play_time
                   || plw->rank.play_time <= rw->play_time && plw->rank.score > rw->score)) {
        return 1;
    }
    return 0;
}

/* Sorts a player's entry into the survival ranking. */
void sort_survival(PLW *plw)
{
    RANK_WORK *rw0;
    RANK_WORK *rw1;
    int rank_num;

    if (Sys->cs_mode_flag != HOME_SURVIVAL) return;
    rank_num = plw->pl_disp_rank;
    rw0 = &RankingWork[2][rank_num];
    rw1 = rw0 - 1;
    if (rank_survival_ck(rw1, plw) && !rank_exop_ck(plw)) {
        do {
            if (!rank_survival_ck(rw1, plw)) break;
            *rw0 = *rw1;
            rw0 = rw1;
            rank_num--;
            rw1--;
        } while (rank_num);
        rw0->score = plw->rank.score;
        rw0->ending = plw->rank.ending;
        rw0->wins = plw->rank.wins;
        rw0->groove = plw->rank.groove;
        rw0->pl_type[0] = plw->rank.pl_type[0];
        rw0->pl_type[1] = plw->rank.pl_type[1];
        rw0->pl_type[2] = plw->rank.pl_type[2];
        rw0->pl_type[3] = plw->rank.pl_type[3];
        rw0->play_time = plw->rank.play_time;
        rw0->default_flag = plw->rank.default_flag;
        rw0->sv_wins = plw->rank.sv_wins;
        rw0->name[0] = 2;
        rw0->name[1] = 0;
        rw0->name[2] = 15;
        rw0->name[3] = 60;
        plw->pl_disp_rank = rank_num;
    } else {
        plw->pl_disp_rank = rank_num;
    }
}

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };

/* the score and win tables' model works, line by line */
static RNK_TBL rnk_tbl00[20] = {
    { rnk01_move, 1, 1 },   { rnk01_move, 1, 0 },   { rnk02_move, 1, 20 },  { rnk03_move, 4, 2 },
    { rnk04_move, 7, 10 },  { rnk04_move, 7, 10 },  { rnk04_move, 7, 10 },  { rnk04_move, 7, 10 },
    { rnk04_move, 7, 10 },  { rnk05_move, 5, 21 },  { rnk06_move, 3, 43 },  { rnk06_move, 3, 43 },
    { rnk06_move, 3, 43 },  { rnk06_move, 3, 43 },  { rnk06_move, 3, 43 },  { rnk07_move, 2, 112 },
    { rnk07_move, 2, 112 }, { rnk07_move, 2, 112 }, { rnk07_move, 2, 112 }, { rnk07_move, 2, 112 },
};
static RNK_TBL rnk_tbl01[20] = {
    { rnk01_move, 1, 1 },   { rnk01_move, 1, 0 },   { rnk02_move, 1, 20 },  { rnk03_move, 4, 2 },
    { rnk08_move, 4, 10 },  { rnk08_move, 4, 10 },  { rnk08_move, 4, 10 },  { rnk08_move, 4, 10 },
    { rnk08_move, 4, 10 },  { rnk05_move, 5, 21 },  { rnk06_move, 3, 43 },  { rnk06_move, 3, 43 },
    { rnk06_move, 3, 43 },  { rnk06_move, 3, 43 },  { rnk06_move, 3, 43 },  { rnk07_move, 2, 112 },
    { rnk07_move, 2, 112 }, { rnk07_move, 2, 112 }, { rnk07_move, 2, 112 }, { rnk07_move, 2, 112 },
};

/* Sets the table's model works: type is the work's place in its run, type0 its run. */
static void rnk_mdl_init(void)
{
    WORK *w;
    RNK_TBL *tbl;
    short i;
    short j;

    if (Sys->demo_loop_cnt & 1) tbl = rnk_tbl01;
    else tbl = rnk_tbl00;
    back_mdl_init(2);
    for (i = 0; i < sizeof(rnk_tbl00) / sizeof(rnk_tbl00[0]); i++, tbl++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 5, 1))) return;
            w->jmp_addr = tbl->mov;
            w->type = j;
            w->type0 = i;
            w->model_id = tbl->mdl + j;
            w->draw_type = 16;
            w->obj = rnk_mdlw_ptr[1];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
}

static void rnk01_move(WORK *w)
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

static void rnk02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        rnk02_i(w);
        break;
    case 1:
        rnk02_m(w);
        break;
    }
}

static inline void rnk02_i(WORK *w)
{
    if (screen_fade_ck()) return;
    w->routine_0++;
    w->in_screen = 1;
    w->pos.x = -338.0f;
}

static inline void rnk02_m(WORK *w)
{
    if (++w->timer0 == 23) Push_work(w);
    else w->pos.x += 47.0f;
}

static void rnk03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        rnk03_i(w);
        break;
    case 1:
        rnk03_m(w);
        break;
    case 2:
        break;
    }
}

static inline void rnk03_i(WORK *w)
{
    unsigned short timer_tbl[4] = { 9, 12, 34, 34 };
    unsigned short score_mdl_tbl[4] = { 2, 3, 5, 4 };
    unsigned short win_mdl_tbl[4] = { 6, 7, 9, 8 };

    if (screen_fade_ck()) return;
    if (++w->timer0 != timer_tbl[w->type]) return;
    w->routine_0++;
    w->in_screen = 1;
    if (Sys->demo_loop_cnt & 1) w->model_id = win_mdl_tbl[w->type];
    else w->model_id = score_mdl_tbl[w->type];
}

static inline void rnk03_m(WORK *w)
{
    if (++w->timer0 != 34) return;
    if (w->type < 2) Push_work(w);
    else w->routine_0++;
}

static void rnk04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        rnk04_i(w);
        break;
    case 1:
        rnk04_m(w);
        break;
    case 2:
        break;
    }
}

static void rnk04_i(WORK *w)
{
    float pos_tblyy[5] = { 127.0f, 55.5f, -16.0f, -87.5f, -159.0f };
    float pos_tblxx[7] = { 453.0f, 473.0f, 493.0f, 513.0f, 533.0f, 553.0f, 573.0f };
    unsigned int score_tbl[7] = { 1000000, 100000, 10000, 1000, 100, 10, 1 };
    unsigned char i;

    if (screen_fade_ck()) return;
    if (++w->timer0 != 23) return;
    w->routine_0++;
    w->pos.y = pos_tblyy[w->type0 - 4];
    w->pos.x = pos_tblxx[w->type];
    w->model_id = RankingWork[0][w->type0 - 4 + w->timer1 * 5].score / score_tbl[w->type] % 10 + 10;
    for (i = 0; i < 6; i++) {
        if (RankingWork[0][w->type0 - 4 + w->timer1 * 5].score / score_tbl[i]) break;
    }
    if (w->type < i) w->in_screen = 0;
    else w->in_screen = 1;
}

static inline void rnk04_m(WORK *w)
{
    switch (w->routine_1) {
    case 0: {
        float pos_tblxx[7] = { 114.0f, 134.0f, 154.0f, 174.0f, 194.0f, 214.0f, 234.0f };

        if (++w->timer0 != 34) {
            w->pos.x -= 30.82f;
        } else {
            w->pos.x = pos_tblxx[w->type];
            w->routine_1++;
            w->timer0 = 300;
        }
        break;
    }
    case 1:
        if (--w->timer0 != 0) break;
        if (++w->timer1 == 2) {
            w->routine_0++;
        } else {
            w->routine_0 = 0;
            w->routine_1 = 0;
            w->timer0 = 22;
        }
        break;
    }
}

static void rnk05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        rnk05_i(w);
        break;
    case 1:
        rnk05_m(w);
        break;
    case 2:
        break;
    }
}

static inline void rnk05_i(WORK *w)
{
    if (screen_fade_ck()) return;
    if (++w->timer0 != 29) return;
    w->routine_0++;
    w->in_screen = 1;
    w->pos.x = -125.0f;
    w->model_id = w->type + 21 + w->timer1 * 5;
}

static inline void rnk05_m(WORK *w)
{
    switch (w->routine_1) {
    case 0:
        if (++w->timer0 != 34) {
            w->pos.x += 25.0f;
        } else {
            w->pos.x = 0.0f;
            w->routine_1++;
            w->timer0 = 300;
        }
        break;
    case 1:
        if (--w->timer0 != 0) break;
        if (++w->timer1 == 2) {
            w->routine_0++;
        } else {
            w->routine_0 = 0;
            w->routine_1 = 0;
            w->timer0 = 28;
        }
        break;
    }
}

static void rnk06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        rnk06_i(w);
        break;
    case 1:
        rnk06_m(w);
        break;
    case 2:
        break;
    }
}

static inline void rnk06_i(WORK *w)
{
    float pos_tblyy[5] = { 127.0f, 55.5f, -16.0f, -87.5f, -159.0f };
    float pos_tblxx[3] = { 334.0f, 365.0f, 396.0f };

    if (screen_fade_ck()) return;
    if (++w->timer0 != 23) return;
    w->routine_0++;
    w->pos.y = pos_tblyy[w->type0 - 10];
    w->pos.x = pos_tblxx[w->type];
    w->model_id = name_cnv_tbl[(unsigned char)RankingWork[Sys->demo_loop_cnt & 1][w->type0 - 10 + w->timer1 * 5].name[w->type]];
    if (w->model_id == 103) w->in_screen = 0;
    else w->in_screen = 1;
}

static inline void rnk06_m(WORK *w)
{
    switch (w->routine_1) {
    case 0: {
        float pos_tblxx[3] = { -5.0f, 26.0f, 57.0f };

        if (++w->timer0 != 34) {
            w->pos.x -= 30.82f;
        } else {
            w->pos.x = pos_tblxx[w->type];
            w->routine_1++;
            w->timer0 = 300;
        }
        break;
    }
    case 1:
        if (--w->timer0 != 0) break;
        if (++w->timer1 == 2) {
            w->routine_0++;
        } else {
            w->routine_0 = 0;
            w->routine_1 = 0;
            w->timer0 = 22;
        }
        break;
    }
}

static void rnk07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        rnk07_i(w);
        break;
    case 1:
        rnk07_m(w);
        break;
    case 2:
        break;
    }
}

static inline void rnk07_i(WORK *w)
{
    float pos_tblyy[5] = { 121.5f, 50.0f, -21.0f, -92.0f, -162.0f };
    float pos_tblxx[2] = { -140.5f, -79.0f };

    if (screen_fade_ck()) return;
    if (++w->timer0 != 34) return;
    w->routine_0++;
    w->in_screen = 1;
    w->pos.y = pos_tblyy[w->type0 - 15];
    w->pos.x = pos_tblxx[w->type];
    w->timer0 = 300;
    w->model_id = pl_new_id_tbl[RankingWork[Sys->demo_loop_cnt & 1][w->type0 - 15 + w->timer1 * 5].pl_type[w->type]] + 112;
}

static inline void rnk07_m(WORK *w)
{
    if (--w->timer0 != 0) return;
    if (++w->timer1 == 2) {
        w->routine_0++;
    } else {
        w->routine_0 = 0;
        w->in_screen = 0;
        w->timer0 = 22;
    }
}

static void rnk08_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        rnk08_i(w);
        break;
    case 1:
        rnk08_m(w);
        break;
    case 2:
        break;
    }
}

static void rnk08_i(WORK *w)
{
    float pos_tblyy[5] = { 127.0f, 55.5f, -16.0f, -87.5f, -159.0f };
    float pos_tblxx[4] = { 453.0f, 473.0f, 493.0f, 339.0f };
    unsigned char win_tbl[3] = { 100, 10, 1 };
    unsigned char i;

    if (screen_fade_ck()) return;
    if (++w->timer0 != 23) return;
    w->routine_0++;
    w->in_screen = 1;
    w->pos.y = pos_tblyy[w->type0 - 4];
    w->pos.x = pos_tblxx[w->type];
    if (w->type != 3) {
        w->model_id = RankingWork[1][w->type0 - 4 + w->timer1 * 5].wins / win_tbl[w->type] % 10 + 10;
        for (i = 0; i < 2; i++) {
            if (RankingWork[1][w->type0 - 4 + w->timer1 * 5].wins / win_tbl[i]) break;
        }
        if (w->type < i) w->in_screen = 0;
        else w->in_screen = 1;
    } else if (RankingWork[1][w->type0 - 4 + w->timer1 * 5].wins == 1) {
        w->model_id = 41;
    } else {
        w->model_id = 42;
    }
}

static inline void rnk08_m(WORK *w)
{
    switch (w->routine_1) {
    case 0: {
        float pos_tblxx[4] = { 114.0f, 134.0f, 154.0f };

        if (++w->timer0 != 34) {
            w->pos.x -= 30.82f;
        } else {
            w->pos.x = pos_tblxx[w->type];
            w->routine_1++;
            w->timer0 = 300;
        }
        break;
    }
    case 1:
        if (--w->timer0 != 0) break;
        if (++w->timer1 == 2) {
            w->routine_0++;
        } else {
            w->routine_0 = 0;
            w->routine_1 = 0;
            w->timer0 = 22;
        }
        break;
    }
}
