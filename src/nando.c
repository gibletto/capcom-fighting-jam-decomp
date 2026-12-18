/* The difficulty: points the fighters' moves add, which the computer opponent's level follows. */
#include "nando.h"
#include "o_sub0.h"
#include "system.h"

#pragma inline_depth(4)

/* the starting nando, by the difficulty setting (nando1) */
static char nando_min_tbl[8] = { 5, 7, 7, 9, 14, 19, 23, 31 };
/* taken off the points at the end of a round, by nando1 */
static short clr_nando_tbl[8] = { 12, 8, 7, 6, 4, 3, 2, 0 };
/* and a random amount more */
static short clr_adj_tbl[32] = {
    8, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -4, -4, -4, -4, -4, -4, -8, -8, -8, -8,
};
/* the least nando a stage may have, by nando1 and stage */
static short stage_nando_tbl[8][9] = {
    { 5, 6, 10, 11, 12, 13, 14, 15, 0 },
    { 7, 9, 12, 16, 17, 18, 19, 20, 0 },
    { 8, 10, 12, 16, 20, 24, 25, 26, 0 },
    { 9, 11, 16, 21, 23, 25, 26, 27, 0 },
    { 14, 16, 20, 26, 28, 29, 30, 31, 0 },
    { 19, 21, 25, 28, 29, 30, 31, 31, 0 },
    { 23, 25, 29, 30, 31, 31, 31, 31, 0 },
    { 31, 31, 31, 31, 31, 31, 31, 31, 0 },
};
/* added to the points at a continue, at random */
static short cont_adj_tbl[32] = {
    8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -8, -8, -8, -8, -8, -8, -16, -16, -24,
};
/* by nando1, round and stage: how many of 32 draws give em_oni_flag 0, then how many 32; the rest give 64 */
static unsigned char em_oni_tbl[8][4][18] = {
    {
        { 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 0, 0, 0, 0, 0, 0 },
        { 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 0, 0, 0, 0, 0, 0 },
        { 32, 0, 32, 0, 31, 1, 32, 0, 29, 3, 32, 0, 0, 0, 0, 0, 0, 0 },
        { 32, 0, 32, 0, 29, 3, 32, 0, 28, 4, 32, 0, 0, 0, 0, 0, 0, 0 },
    },
    {
        { 32, 0, 31, 1, 30, 2, 28, 4, 25, 6, 18, 11, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 30, 2, 29, 3, 27, 5, 25, 6, 16, 12, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 29, 3, 28, 4, 26, 6, 25, 6, 15, 13, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 28, 4, 26, 5, 25, 6, 25, 6, 14, 14, 0, 0, 0, 0, 0, 0 },
    },
    {
        { 32, 0, 31, 1, 28, 4, 20, 10, 25, 6, 18, 11, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 30, 2, 27, 5, 18, 11, 25, 6, 16, 12, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 29, 3, 26, 6, 17, 12, 25, 6, 15, 13, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 28, 4, 24, 7, 15, 13, 25, 6, 14, 14, 0, 0, 0, 0, 0, 0 },
    },
    {
        { 32, 0, 31, 1, 28, 4, 20, 10, 25, 6, 18, 11, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 30, 2, 27, 5, 18, 11, 25, 6, 16, 12, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 29, 3, 26, 6, 17, 12, 25, 6, 15, 13, 0, 0, 0, 0, 0, 0 },
        { 31, 1, 28, 4, 24, 7, 15, 13, 25, 6, 14, 14, 0, 0, 0, 0, 0, 0 },
    },
    {
        { 30, 2, 29, 3, 27, 5, 20, 9, 25, 7, 18, 10, 0, 0, 0, 0, 0, 0 },
        { 28, 3, 27, 4, 25, 6, 18, 10, 23, 8, 16, 11, 0, 0, 0, 0, 0, 0 },
        { 26, 4, 25, 5, 23, 7, 16, 11, 21, 9, 14, 12, 0, 0, 0, 0, 0, 0 },
        { 24, 5, 23, 6, 21, 8, 14, 12, 19, 10, 12, 13, 0, 0, 0, 0, 0, 0 },
    },
    {
        { 24, 5, 23, 6, 12, 13, 10, 14, 8, 15, 6, 16, 0, 0, 0, 0, 0, 0 },
        { 22, 6, 21, 7, 10, 14, 8, 15, 6, 16, 4, 17, 0, 0, 0, 0, 0, 0 },
        { 20, 7, 19, 8, 8, 15, 6, 16, 4, 17, 2, 18, 0, 0, 0, 0, 0, 0 },
        { 18, 8, 17, 9, 6, 16, 4, 17, 2, 18, 0, 19, 0, 0, 0, 0, 0, 0 },
    },
    {
        { 0, 24, 0, 22, 0, 16, 0, 14, 0, 12, 0, 10, 0, 0, 0, 0, 0, 0 },
        { 0, 23, 0, 21, 0, 15, 0, 13, 0, 11, 0, 9, 0, 0, 0, 0, 0, 0 },
        { 0, 22, 0, 20, 0, 14, 0, 12, 0, 10, 0, 8, 0, 0, 0, 0, 0, 0 },
        { 0, 21, 0, 19, 0, 13, 0, 11, 0, 9, 0, 7, 0, 0, 0, 0, 0, 0 },
    },
    {
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    },
};

short nando_point;
short nando_timer;
char nando_cont_cnt;

static char training_nando_check(void);
static void nando_limit(void);
static void em_level_sub(PLW *pl_w);

/* keeps the points to 0..255 */
static inline void nando_point_clamp(void)
{
    if (nando_point < 0) {
        nando_point = 0;
    } else if (nando_point >= 256) {
        nando_point = 255;
    }
}

static inline void nando_point_add(short add)
{
    nando_point += add;
    nando_point_clamp();
}

/* a computer opponent's nando follows the points, or is the highest in the boss game */
static inline void em_nando_set(PLW *pw)
{
    if (pw->pl_enemy_flag && pw->be_flag) {
        if (Sys->game_status == PLAY_DEMO) {
            pw->pl_nando = 31;
        } else {
            pw->pl_nando = Sys->nando;
        }
    }
}

static inline void nando_set(void)
{
    nando_point_clamp();
    Sys->nando = nando_point / 8;
    em_nando_set(&player_work[0]);
    em_nando_set(&player_work[1]);
}

/* from the points a stage may not go under */
static inline void nando_stage_set(void)
{
    nando_limit();
    nando_set();
}

static inline void nando_default_set(void)
{
    player_work[0].pl_nando = 16;
    player_work[1].pl_nando = 16;
}

/* 1 when a move adds no points: in training, in a versus game, or for the computer */
static inline int nando_off_ck(PLW *pl_w)
{
    if (!training_nando_check()) {
        return 1;
    }
    if (Sys->vs_flag) {
        return 1;
    }
    if (pl_w->pl_enemy_flag) {
        return 1;
    }
    return 0;
}

void nando_init(void)
{
    Sys->nando = nando_min_tbl[Sys->nando1];
    nando_point = Sys->nando * 8;
    nando_timer = 1920;
    nando_cont_cnt = 0;
}

/* 0 when the nando is fixed (training, or a versus game unless the computer plays), all at 16 */
static char training_nando_check(void)
{
    if (Sys->cs_mode_flag == HOME_TRAINING) {
        if (Sys->vs_flag) {
            nando_default_set();
            return (Sys->cs_player_flag == 1 ? &player_work[1] : &player_work[0])->pl_enemy_flag;
        }
    } else if (Sys->cs_mode_flag == HOME_VERSUS || Sys->cs_mode_flag == HOME_REPLAY) {
        nando_default_set();
        if (player_work[0].pl_enemy_flag || player_work[1].pl_enemy_flag) {
            return 1;
        }
    } else if (Sys->vs_flag == 0) {
        return 1;
    }
    return 0;
}

void stage_nando(void)
{
    if (training_nando_check()) {
        nando_stage_set();
    } else {
        nando_default_set();
    }
}

void round_nando(void)
{
    nando_timer = 1920;
    if (Sys->vs_flag) {
        if (training_nando_check()) {
            nando_stage_set();
        } else {
            nando_default_set();
        }
    } else {
        if (player_work[0].pl_enemy_flag == 0) {
            player_work[0].pl_nando = 16;
        }
        if (player_work[1].pl_enemy_flag == 0) {
            player_work[1].pl_nando = 16;
        }
    }
}

/* every 32 seconds the points go up 8 */
void nando_move(void)
{
    if (Sys->game_status == PLAY_DEMO) {
        player_work[0].pl_nando = 31;
        player_work[1].pl_nando = 31;
        return;
    }
    if (!training_nando_check()) {
        return;
    }
    em_level_sub(&player_work[0]);
    em_level_sub(&player_work[1]);
    nando_timer--;
    if (nando_timer <= 0) {
        nando_timer = 1920;
        nando_point_add(8);
    }
    nando_set();
}

/* after a continue the points stay a while; then they go no lower than the stage allows */
static void nando_limit(void)
{
    char stage_w;

    if (nando_cont_cnt) {
        nando_cont_cnt--;
    } else if (Sys->cs_mode_flag == HOME_SURVIVAL) {
        stage_w = Sys->stage % 10;
        if (stage_w < 9) {
            nando_point = stage_nando_tbl[Sys->nando1][stage_w] * 8;
        }
    } else {
        stage_w = Sys->stage;
        if (stage_w > 8) {
            stage_w = 8;
        }
        nando_point = stage_nando_tbl[Sys->nando1][stage_w] * 8;
    }
}

/* a continue takes points off, by how often the player has continued */
void cont_nando(PLW *pl_w)
{
    if (Sys->country_flag == 0) {
        if (training_nando_check()) {
            nando_stage_set();
        } else {
            nando_default_set();
        }
        nando_cont_cnt = 1;
    }
    if (Rnd() & 1) {
        nando_point -= pl_w->pl_continue * 48;
    } else {
        nando_point -= pl_w->pl_continue * 64;
    }
    nando_point_add(cont_adj_tbl[Rnd() & 31]);
    nando_point_clamp();
}

/* the points for the vitality the loser had left */
static inline short vital_nando(PLW *pw)
{
    short work = 16;

    if (pw->damage_new < 11200) {
        work = 10;
        if (pw->damage_new < 8000) {
            work = 8;
            if (pw->damage_new < 4800) {
                work = 0;
                if (pw->damage_new < 1600) {
                    work = -8;
                }
            }
        }
    }
    return work;
}

/* at the end of a round: points for a quick win and for the winner's vitality, less if the time ran out */
void round_end_nando(void)
{
    short work;

    if (training_nando_check()) {
        work = 16;
        if (Sys->round_timer0 < 80) {
            work = 6;
            if (Sys->round_timer0 < 60) {
                work = 4;
                if (Sys->round_timer0 < 40) {
                    work = 6;
                    if (Sys->round_timer0 < 20) {
                        work = 10;
                    }
                }
            }
        }
        nando_point_add(work);
        if (player_work[Sys->win_player].pl_enemy_flag == 0) {
            nando_point_add(vital_nando(&player_work[(Sys->win_player ^ 1) & 1]));
        }
        if (Sys->time_over_flag) {
            work = 2;
            if (player_work[Sys->win_player].pl_enemy_flag) {
                work = -8;
            }
            nando_point_add(work);
        }
        nando_point -= clr_nando_tbl[Sys->nando1];
        nando_point -= clr_adj_tbl[Rnd() & 31];
        nando_point_clamp();
        Sys->nando = nando_point / 8;
    }
}

void nage_nando(PLW *pl_w)
{
    if (nando_off_ck(pl_w) == 0) {
        nando_point_add(1);
    }
}

void special_nando(PLW *pl_w)
{
    if (nando_off_ck(pl_w) == 0) {
        nando_point_add(2);
    }
}

void super_nando(PLW *pl_w)
{
    pl_w->pl_guard_req = 1;
    if (nando_off_ck(pl_w) == 0) {
        nando_point_add(pl_w->atck_level + 3);
    }
}

void atemi_nando(PLW *pl_w)
{
    if (nando_off_ck(pl_w) == 0) {
        nando_point_add(4);
    }
}

/* the arcade's test of the opponent's routine_2 is never true */
void combo_nando(PLW *pl_w)
{
    PLW *vs = pl_w->vs_player;

    if (nando_off_ck(pl_w) == 0 && pl_w->dm_dm_cnt >= 2) {
        if (vs->routine_0 != 1 || vs->routine_1 != 0) {
            return;
        }
        if (vs->routine_2 == 7 && vs->routine_2 == 5) {
            nando_point_add(2);
        }
    }
}

/* nando_off_ck already turns the computer away, so this never adds */
void touroku_nando(PLW *pl_w)
{
    if (nando_off_ck(pl_w) == 0 && pl_w->pl_enemy_flag) {
        nando_point_add(1);
    }
}

/* the computer's level: the lower of what the round's time and its vitality allow */
static void em_level_sub(PLW *pl_w)
{
    unsigned char work1;
    unsigned char work2;

    if (Sys->game_status == PLAY_DEMO) {
        pl_w->em_level = 3;
        return;
    }
    work1 = 0;
    if (Sys->round_timer0 < 80) {
        work1 = 1;
        if (Sys->round_timer0 < 60) {
            work1 = 2;
            if (Sys->round_timer0 < 40) {
                work1 = 3;
            }
        }
    }
    work2 = 0;
    if (pl_w->damage_new < 11200) {
        work2 = 1;
        if (pl_w->damage_new < 7200) {
            work2 = 2;
            if (pl_w->damage_new < 3200) {
                work2 = 3;
            }
        }
    }
    if (work1 <= work2) {
        pl_w->em_level = work2;
    } else {
        pl_w->em_level = work1;
    }
}

/* the 32 values oni_tbl_set draws from */
typedef struct {
    char work[32];
} ONI_TBL_WORK;

/* a computer's fighter takes flag for its em_oni_flag */
static inline void em_oni_flag_set(char flag)
{
    if (player_work[0].pl_enemy_flag) {
        player_work[0].em_oni_flag = flag;
    }
    if (player_work[1].pl_enemy_flag) {
        player_work[1].em_oni_flag = flag;
    }
}

/* draws the computer's em_oni_flag from 32 values set by em_oni_tbl */
void oni_tbl_set(void)
{
    char work;
    char lp_cnt = 0;
    unsigned char *ptr;
    ONI_TBL_WORK oni_tbl_work;

    if (Sys->country_flag) {
        em_oni_flag_set(64);
        return;
    }
    if (Sys->game_status == PLAY_DEMO) {
        em_oni_flag_set(64);
        return;
    }
    work = Sys->stage;
    if (work >= 8) {
        work = 8;
    }
    work *= 2;
    ptr = &em_oni_tbl[Sys->nando1][Sys->round & 3][work];
    for (lp_cnt = 0; lp_cnt < 32; lp_cnt++) {
        oni_tbl_work.work[lp_cnt] = 64;
    }
    work = ptr[0];
    lp_cnt = 0;
    if (work) {
        work--;
        while (work >= 0) {
            oni_tbl_work.work[lp_cnt] = 0;
            work--;
            lp_cnt++;
        }
    }
    work = ptr[1];
    if (work) {
        work--;
        while (work >= 0) { /* lp_cnt doesn't step: one 32 at most */
            oni_tbl_work.work[lp_cnt] = 32;
            work--;
        }
    }
    if (player_work[0].pl_enemy_flag) {
        player_work[0].em_oni_flag = oni_tbl_work.work[Rnd() & 31];
    }
    if (player_work[1].pl_enemy_flag) {
        player_work[1].em_oni_flag = oni_tbl_work.work[Rnd() & 31];
    }
}
