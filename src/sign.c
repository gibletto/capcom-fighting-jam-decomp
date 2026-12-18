/* The sign boards of a round: each side's control work queues the bonuses its fighter earns (first attack, counter,
   reversal, combo, finish) and shows them one at a time on a board of twelve works, with the combo's hit count and
   the points added to the score. */
#include "player.h"
#include "q_sound.h"
#include "sign.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

/* the control work's queue of bonuses, over its WORK from table_bin on */
typedef struct {
    WORK *board[3];        /* 0x00: the three boards, by id */
    char code[16];         /* 0x0C: each queued bonus's message */
    int gp[16];            /* 0x1C: and its points */
    unsigned char q_get;   /* 0x5C */
    unsigned char q_put;   /* 0x5D */
} SIGN_QUEUE;

#define SIGN_Q(w) ((SIGN_QUEUE *)&(w)->table_bin)

static void sign_mv(WORK *w);
static void sign_type03(WORK *w, PLW *plw);
static void sign_type02(WORK *w, PLW *plw);
static void sign_type01(WORK *w, PLW *plw);
static void sign_type00(WORK *w, PLW *plw);
static void sign_type00_end(WORK *w, PLW *plw);
static void sign_type00_set(WORK *w);
static void add_gp_calc(WORK *w);
static void sign_control(WORK *w);
static void push_q(WORK *w, unsigned char code, int gp);
static void sign_mess_set(WORK *w, short mes);
static WORK *pull_sign_sub(WORK *work, char plno, char id);

/* each message's board size (0 to 2), its model, and the voice it calls (0 for none) */
static unsigned short sign_mes_mdl[66][3] = {
    { 1, 187, 0 },   { 1, 188, 0 },   { 2, 194, 0 },   { 1, 193, 0 },   { 2, 208, 161 }, { 2, 209, 161 },
    { 2, 210, 162 }, { 2, 211, 162 }, { 2, 212, 175 }, { 2, 213, 175 }, { 1, 220, 163 }, { 1, 221, 163 },
    { 1, 214, 164 }, { 1, 215, 164 }, { 1, 216, 165 }, { 1, 217, 165 }, { 1, 218, 166 }, { 1, 219, 166 },
#ifdef TARGET_OVERSEAS
    { 1, 237, 167 }, { 1, 238, 167 }, { 2, 198, 0 },   { 2, 198, 0 },   { 1, 192, 0 },   { 1, 201, 0 },
#else
    { 1, 237, 167 }, { 1, 238, 167 }, { 2, 197, 0 },   { 2, 198, 0 },   { 1, 192, 0 },   { 1, 201, 0 },
#endif
    { 1, 202, 0 },   { 1, 203, 0 },   { 1, 195, 0 },   { 1, 207, 0 },   { 1, 204, 0 },   { 1, 205, 0 },
#ifdef TARGET_OVERSEAS
    { 1, 206, 0 },   { 1, 195, 0 },   { 1, 196, 0 },   { 1, 222, 0 },   { 1, 223, 0 },   { 1, 239, 0 },
    { 2, 192, 0 },   { 2, 201, 0 },   { 0, 190, 0 },   { 2, 202, 0 },   { 0, 200, 0 },   { 0, 224, 0 },
    { 0, 226, 0 },   { 2, 192, 0 },   { 2, 201, 0 },   { 0, 190, 0 },   { 2, 202, 0 },   { 0, 200, 0 },
#else
    { 1, 206, 0 },   { 1, 195, 0 },   { 1, 196, 0 },   { 1, 222, 0 },   { 1, 223, 0 },   { 1, 225, 0 },
    { 2, 192, 0 },   { 2, 201, 0 },   { 0, 190, 0 },   { 2, 202, 0 },   { 0, 199, 0 },   { 0, 224, 0 },
    { 0, 226, 0 },   { 2, 192, 0 },   { 2, 201, 0 },   { 0, 190, 0 },   { 2, 202, 0 },   { 0, 199, 0 },
#endif
    { 0, 224, 0 },   { 0, 226, 0 },   { 2, 192, 0 },   { 2, 201, 0 },   { 0, 189, 0 },   { 0, 190, 0 },
    { 0, 191, 0 },   { 0, 200, 0 },   { 0, 259, 0 },   { 2, 192, 0 },   { 2, 201, 0 },   { 0, 189, 0 },
    { 0, 190, 0 },   { 0, 191, 0 },   { 0, 200, 0 },   { 0, 259, 0 },   { 1, 226, 0 },   { 1, 225, 0 },
};

/* how long each message stays up, in frames */
static unsigned short sign_mes_time[66] = {
    26, 26, 26, 26, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 20, 20,
    30, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
};

/* each message's points */
static int bonus_gp_pts[66] = {
    2000,  100,   2000,  0,     300,   500,   1000,  1500,  2000,  2500,  3000,  3500,  4000,  4500,
    5000,  6000,  7000,  8000,  9000,  10000, 1000,  1000,  0,     0,     0,     0,     0,     0,
    0,     0,     0,     500,   500,   200,   1000,  1000,  0,     10000, 20000, 20000, 20000, 20000,
    20000, 0,     1500,  3000,  3000,  3000,  3000,  3000,  0,     10000, 0,     0,     0,     0,
    0,     0,     10000, 0,     0,     0,     0,     0,     0,     0,
};

/* each board size's resting x, by side */
static float sign_pos_x[3][2] = { { -200.0f, 248.0f }, { -235.0f, 283.0f }, { -252.0f, 300.0f } };

/* each board size's starting x by side, then its step a frame */
static float sign_pos_xx[3][3] = {
    { -428.0f, 476.0f, 76.0f },
    { -397.0f, 445.0f, 54.0f },
    { -384.0f, 432.0f, 44.0f },
};

/* each board's y */
static float sign_pos_y[3] = { 105.0f, 70.0f, 35.0f };

WORK *ctrl_work[2];
static int bonus_gp[6]; /* unused, so the link strips it */

/* Starts both sides' sign controls, each with its three boards. */
void PullSign(void)
{
    WORK *w;
    WORK *wp;

    if ((w = Pull_work(0, 6, 0)) == 0) {
        return;
    }
    ctrl_work[0] = w;
    w->jmp_addr = sign_control;
    w->master_add = (WORK *)&player_work[1];
    w->pl_no = 0;
    w->obj = pit_mdlw_ptr[0];
    if ((wp = pull_sign_sub(w, 0, 2)) == 0) {
        return;
    }
    SIGN_Q(w)->board[2] = wp;
    if ((wp = pull_sign_sub(w, 0, 1)) == 0) {
        return;
    }
    SIGN_Q(w)->board[1] = wp;
    if ((wp = pull_sign_sub(w, 0, 0)) == 0) {
        return;
    }
    SIGN_Q(w)->board[0] = wp;

    if ((w = Pull_work(0, 6, 0)) == 0) {
        return;
    }
    ctrl_work[1] = w;
    w->jmp_addr = sign_control;
    w->master_add = (WORK *)&player_work[0];
    w->pl_no = 1;
    w->obj = pit_mdlw_ptr[0];
    if ((wp = pull_sign_sub(w, 1, 2)) == 0) {
        return;
    }
    SIGN_Q(w)->board[2] = wp;
    if ((wp = pull_sign_sub(w, 1, 1)) == 0) {
        return;
    }
    SIGN_Q(w)->board[1] = wp;
    if ((wp = pull_sign_sub(w, 1, 0)) == 0) {
        return;
    }
    SIGN_Q(w)->board[0] = wp;

    player_work[0].finish_kind = -1;
    player_work[1].finish_kind = -1;
}

/* Builds one board: twelve works chained behind work, the first the board itself and the rest its pieces. */
static WORK *pull_sign_sub(WORK *work, char plno, char id)
{
    int ctr;
    WORK *w;
    WORK *mw;

    if ((w = Pull_work(work, 6, 2)) == 0) {
        return 0;
    }
    w->jmp_addr = sign_mv;
    w->master_add = (WORK *)&player_work[1 - plno];
    w->in_screen = 0;
    w->draw_type |= 1;
    w->type = 0;
    w->pl_no = plno;
    w->id = id;
    w->work_address = work;
    w->obj = pit_mdlw_ptr[0];
    mw = w;
    for (ctr = 1; ctr <= 11; ctr++) {
        if ((w = Pull_work(w, 6, 2)) == 0) {
            return 0;
        }
        w->jmp_addr = sign_mv;
        w->master_add = (WORK *)&player_work[1 - plno];
        w->in_screen = 0;
        w->draw_type |= 1;
        w->type = ctr;
        w->pl_no = plno;
        w->id = id;
        w->work_address = mw;
        w->obj = pit_mdlw_ptr[0];
    }
    return mw;
}

/* A board's frame model: the side's and piece's first model, then one for each board size. */
static inline unsigned short frame_mdl(unsigned short first, unsigned short size)
{
    return first + size;
}

/* Puts message mes on a board's piece: the board's frame and its text, sliding in from the side. */
static void sign_mess_set(WORK *w, short mes)
{
    PLW *plw;
    unsigned short pos;

    w->in_screen = 1;
    w->timer0 = 0;
    switch (w->type) {
    case 0:
    case 1:
        pos = sign_mes_mdl[mes][0];
        w->model_id = frame_mdl(w->pl_no * 6 + (w->type ^ 1) * 3 + 165, sign_mes_mdl[mes][0]);
        w->pos.x = sign_pos_xx[pos][w->pl_no];
        w->pos.y = sign_pos_y[0];
        w->pos.z = -1.0f;
        w->alpha = w->pos;
        w->cam_no = pos;
        break;
    case 2:
        pos = sign_mes_mdl[mes][0];
        w->model_id = sign_mes_mdl[mes][1];
        if (!Sys->round_clr_flag && sign_mes_mdl[mes][2]) {
            CpSnd_cm_sd_Req(sign_mes_mdl[mes][2], w->pl_no * 8 + 4);
        }
        w->pos.x = sign_pos_x[pos][w->pl_no];
        w->pos.y = sign_pos_y[0];
        w->pos.z = -1.0f;
        if (mes == 3) {
            w->pos.x += 10.0f;
        }
        w->alpha = w->pos;
        w->cam_no = pos;
        break;
    case 3:
    case 4:
    case 5:
        w->in_screen = 0;
        break;
    }
    plw = ((PLW *)w->master_add)->vs_player;
    if (w->type > 5 && plw->pl_enemy_flag) {
        w->in_screen = 0;
    }
}

/* Queues a bonus, or for a combo or a count already on a board, restarts that board with the new points. */
static void push_q(WORK *w, unsigned char code, int gp)
{
    WORK *wp;
    int wk_suu;
    int i;

    i = 0;
    wk_suu = 2;
    do {
        wp = SIGN_Q(w)->board[i];
        if (wp->be_flag && wp->obj_prio == code) {
            if (wp->obj_prio == 20 || wp->obj_prio == 21 || wp->obj_prio == 22 || wp->obj_prio == 3) {
                wp->routine_0 = 3;
                wp->rate_gx = gp;
                return;
            }
        }
        i++;
    } while (--wk_suu);
    SIGN_Q(w)->code[SIGN_Q(w)->q_put] = code;
    SIGN_Q(w)->gp[SIGN_Q(w)->q_put++] = gp;
    SIGN_Q(w)->q_put &= 15;
}

/* Watches the fighter and its opponent for bonuses and queues them. */
static void sign_control(WORK *w)
{
    PLW *plw;
    PLW *emw;
    int ctr;
    int kind;

    plw = (PLW *)w->master_add;
    emw = plw->vs_player;
    if (w->routine_0 == 0) {
        w->routine_0++;
        for (ctr = 0; ctr < 16; ctr++) {
            SIGN_Q(w)->code[ctr] = 0;
            SIGN_Q(w)->gp[ctr] = 0;
        }
        SIGN_Q(w)->q_get = SIGN_Q(w)->q_put = 0;
    }
    if (w->dir == 0 && Sys->first_attack == plw->pl_id + 1) {
        w->dir = 1;
        push_q(w, 0, bonus_gp_pts[0]);
    }
    if (plw->counter_req) {
        plw->counter_req = 0;
        push_q(w, 1, bonus_gp_pts[1]);
    }
    if (emw->grd_cancel_flag) {
        emw->grd_cancel_flag = 0;
        if (emw->routine_2 == 19) {
            push_q(w, 32, 500);
        } else if (emw->pl_game_type == 4) {
            push_q(w, 34, bonus_gp_pts[34]);
        } else if (emw->pl_game_type == 1) {
            push_q(w, 35, bonus_gp_pts[35]);
        } else {
            push_q(w, 32, bonus_gp_pts[32]);
        }
    } else if (!emw->pl_enemy_flag && emw->reversal_flag) {
        push_q(w, 2, bonus_gp_pts[2]);
    }
    if (emw->pl_blk_flag > 0) {
        emw->pl_blk_flag = 0;
#ifdef TARGET_PS2
        push_q(w, 20, bonus_gp_pts[20]);
#else
        if (!Sys->country_flag) {
            push_q(w, 20, bonus_gp_pts[20]);
        } else {
            push_q(w, 21, bonus_gp_pts[20]);
        }
#endif
    }
    if (emw->pl_blk_flag < 0) {
        emw->pl_blk_flag = 0;
    }
    if (emw->pl_tech_flag > 0) {
        emw->pl_tech_flag = 0;
        push_q(w, 31, bonus_gp_pts[31]);
    }
    if (emw->atemi_req > 0) {
        emw->atemi_req = 0;
        if (emw->pl_game_type == 4) {
            push_q(w, 33, bonus_gp_pts[33]);
        }
    }
    if (emw->atemi_req < 0) {
        emw->atemi_req = 0;
        if (emw->pl_game_type == 4) {
            push_q(w, 33, bonus_gp_pts[33]);
        }
    }
    if (plw->dm_dm_cnt > w->utimer) {
        w->utimer = plw->dm_dm_cnt;
        if (plw->dm_dm_cnt >= 2 && !w->pl_color) {
            push_q(w, 3, 0);
            w->pl_color = 1;
            w->square_flag = w->utimer = plw->dm_dm_cnt;
        }
    } else if (plw->dm_dm_cnt < w->utimer) {
        w->pl_color = 0;
        w->utimer = 0;
    }
    if (w->pl_color && w->square_flag < w->utimer) {
        w->square_flag = w->utimer;
    }
    if (emw->finish_kind == -1) {
        return;
    }
    if (emw->finish_kind == 5) {
        if (!Sys->vs_flag) {
            if (!emw->pl_enemy_flag) {
                Sys->charisma_cnt[emw->pl_id]++;
                if (Sys->charisma_cnt[emw->pl_id] > 99) {
                    Sys->charisma_cnt[emw->pl_id] = 99;
                }
            } else {
                Sys->sp_em_cnt[plw->pl_id]++;
                if (Sys->sp_em_cnt[plw->pl_id] > 99) {
                    Sys->sp_em_cnt[plw->pl_id] = 99;
                }
            }
        }
        if (Sys->cs_mode_flag == HOME_SURVIVAL) {
            Sys->finish_status = 3;
        }
    } else if (emw->finish_kind >= 2) {
        if (!Sys->vs_flag) {
            if (!emw->pl_enemy_flag) {
                Sys->sp_com_cnt[emw->pl_id]++;
                if (Sys->sp_com_cnt[emw->pl_id] > 99) {
                    Sys->sp_com_cnt[emw->pl_id] = 99;
                }
            } else {
                Sys->sp_em_cnt[plw->pl_id]++;
                if (Sys->sp_em_cnt[plw->pl_id] > 99) {
                    Sys->sp_em_cnt[plw->pl_id] = 99;
                }
            }
        }
        if (Sys->cs_mode_flag == HOME_SURVIVAL) {
            Sys->finish_status = 2;
        }
    } else if (emw->finish_kind == 1) {
        Sys->finish_status = 1;
    }
    kind = 0;
    if (emw->finish_kind == 4) {
        kind = 4;
    } else if (emw->finish_kind == 5) {
        kind = 1;
    } else if (emw->finish_kind == 2) {
        kind = 2;
        if (emw->pl_game_type == 4) {
            kind = 6;
        }
        if (emw->pl_game_type == 2) {
            kind = 5;
        }
        if (emw->pl_game_type == 3) {
            kind = 3;
        }
        switch (emw->ref_finish_kind) {
        case 1:
            kind = 6;
            break;
        case 2:
            kind = 5;
            break;
        case 3:
            kind = 3;
            break;
        case 4:
        case 5:
            kind = 2;
            break;
        }
    }
    if (emw->kezuri_finish_flag) {
        kind += 7;
    }
    if (emw->ref_finish_kind) {
        kind = 0;
    }
    push_q(w, kind + 36, bonus_gp_pts[kind + 36]);
    emw->finish_kind = -1;
}

/* A combo's points: by its hits up to 17, then 1000 more a hit up to 99. */
static void add_gp_calc(WORK *w)
{
    unsigned char prio;
    unsigned char idx;
    int dm_cnt;

    prio = w->obj_prio;
    if (prio == 3) {
        w->rate_x = 0;
    } else if (prio >= 4 && prio < 20) {
        dm_cnt = w->square_flag;
        if (dm_cnt > 17) {
            dm_cnt = 17;
        }
        if (dm_cnt > 1) {
            idx = dm_cnt + 2;
        } else {
            idx = 3;
        }
        w->rate_x = bonus_gp_pts[idx];
        if (w->square_flag > 17) {
            if (w->square_flag > 99) {
                w->rate_x += (99 - 17) * 1000;
            } else {
                w->rate_x += (w->square_flag - 17) * 1000;
            }
        }
    }
}

/* Adds pts to pw's score in a one-player game, kept to the counter's seven digits. */
static inline void score_add(PLW *pw, int pts)
{
    if (!Sys->vs_flag && !pw->pl_enemy_flag) {
        pw->score += pts;
        if (pw->score > 9999999) {
            pw->score = 9999999;
        }
        if (pw->score < 0) {
            pw->score = 0;
        }
    }
}

/* Shows the board's message and adds its points to the opponent's score. */
static void sign_type00_set(WORK *w)
{
    PLW *plw;
    WORK *wp;
    int ctr;

    w->be_flag = 1;
    w->in_screen = 1;
    w->timer0 = w->timer1 = 0;
    w->u = w->v = 0.0f;
    w->timer0 = 0;
    w->pl_color = 0;
    w->scale.x = 1.0f;
    w->scale.y = 1.0f;
    w->scale.z = 1.0f;
    w->utimer = 0;
    add_gp_calc(w);
    sign_mess_set(w, w->obj_prio);
    plw = ((PLW *)w->master_add)->vs_player;
    score_add(plw, w->rate_x);
    wp = w;
    for (ctr = 1; ctr <= 11; ctr++) {
        wp = wp->work_next;
        wp->be_flag = w->be_flag;
        wp->routine_0 = 0;
        wp->routine_1 = 0;
        wp->obj_prio = w->obj_prio;
        wp->pl_color = w->pl_color;
        wp->rate_x = w->rate_x;
        wp->utimer = 0;
        sign_mess_set(wp, wp->obj_prio);
        if (wp->type >= 3) {
            if ((wp->obj_prio >= 4 && wp->obj_prio <= 19) || Sys->vs_flag || plw->pl_enemy_flag) {
                wp->in_screen = 0;
            } else {
                wp->in_screen = 1;
            }
        }
    }
}

/* Takes the board down, with all its pieces. */
static void sign_type00_end(WORK *w, PLW *plw)
{
    WORK *wp;
    int ctr;

    w->be_flag = 0;
    w->routine_0 = 0;
    w->routine_1 = 0;
    w->in_screen = 0;
    w->scale.y = 1.0f;
    w->draw_type &= ~0x10;
    w->pl_color = 0;
    w->utimer = 0;
    wp = w;
    for (ctr = 1; ctr <= 11; ctr++) {
        wp = wp->work_next;
        wp->be_flag = w->be_flag;
        wp->in_screen = w->in_screen;
        wp->routine_0 = 0;
        wp->routine_1 = 0;
        wp->obj_prio = w->obj_prio;
        wp->pl_color = w->pl_color;
        wp->utimer = 0;
        wp->rate_x = w->rate_x;
    }
}

/* The board: takes the next bonus off the queue, slides it in, holds it, then folds it away. */
static void sign_type00(WORK *w, PLW *plw)
{
    WORK *wp;
    int ctr;

    if (w->routine_0 == 0) {
        wp = w->work_address;
        if (SIGN_Q(wp)->q_get != SIGN_Q(wp)->q_put) {
            w->routine_0++;
            w->routine_1 = 0;
            w->rate_y = 0;
            w->obj_prio = SIGN_Q(wp)->code[SIGN_Q(wp)->q_get];
            w->rate_x = SIGN_Q(wp)->gp[SIGN_Q(wp)->q_get++];
            SIGN_Q(wp)->q_get &= 15;
            w->square_flag = 0;
            sign_type00_set(w);
        } else {
            return;
        }
    }
    wp = w->work_address;
    switch (w->routine_1) {
    case 0:
        w->timer0++;
        if (w->pl_no == 0) {
            if (w->pos.x < sign_pos_x[w->cam_no][0]) {
                w->pos.x += sign_pos_xx[w->cam_no][2];
            } else {
                w->pos.x = sign_pos_x[w->cam_no][0];
            }
        } else if (w->pos.x > sign_pos_x[w->cam_no][0]) {
            w->pos.x -= sign_pos_xx[w->cam_no][2];
        } else {
            w->pos.x = sign_pos_x[w->cam_no][0];
        }
        w->pos.y = sign_pos_y[w->id];
        if ((!wp->pl_color && !w->pl_color) || (Sys->score_wait == 3 && Sys->round_clr_flag)) {
            w->pl_color = 1;
        }
        if (!w->pl_color) {
            w->square_flag = wp->square_flag;
        }
        if (w->timer0 > 3) {
            w->timer0 = 0;
            w->routine_1++;
        }
        break;
    case 1:
        if ((!wp->pl_color && !w->pl_color) || (Sys->score_wait == 3 && Sys->round_clr_flag)) {
            w->pl_color = 1;
        }
        if (!w->pl_color) {
            w->square_flag = wp->square_flag;
        }
        w->timer0++;
        if (w->timer0 > sign_mes_time[w->obj_prio]) {
            if (w->obj_prio == 3) {
                if (wp->pl_color && !w->pl_color) {
                    break;
                }
            }
            w->routine_1++;
            w->timer0 = 0;
            w->draw_type |= 0x10;
            w->scale.x = 1.0f;
            w->scale.y = 1.0f;
            w->scale.z = 1.0f;
            w->speed.x = -1.0f / 3.0f;
        }
        break;
    case 2:
        w->timer0++;
        w->scale.y += w->speed.x;
        if (w->scale.y < 0.0f) {
            w->scale.y = 0.0f;
        }
        if (w->timer0 > 3) {
            w->routine_1++;
            w->scale.y = 0.0f;
            w->timer0 = 0;
        }
        break;
    case 3:
        if (w->obj_prio == 3) {
            ctr = w->square_flag + 2;
            if (ctr >= 19) {
                ctr = 19;
            }
            w->obj_prio = ctr;
            w->routine_1 = 0;
            sign_type00_set(w);
        } else {
            sign_type00_end(w, plw);
        }
        break;
    }
}

/* The board's frame piece: follows the piece before it, nudged right for one message. */
static void sign_type01(WORK *w, PLW *plw)
{
    WORK *wp;

    if (w->be_flag) {
        wp = w->work_prev;
        w->be_flag = wp->be_flag;
        if (w->model_id == sign_mes_mdl[3][1]) {
            w->pos.x = wp->pos.x + 20.0f;
        } else {
            w->pos.x = wp->pos.x;
        }
        w->pos.y = wp->pos.y;
        w->draw_type = wp->draw_type;
        w->scale = wp->scale;
    }
}

/* The combo count's three digits, shown only for the combo message. */
static void sign_type02(WORK *w, PLW *plw)
{
    static float num_pos_tbl[3] = { -50.0f, -36.0f, -22.0f };
    WORK *wp;
    int num;

    if (w->be_flag) {
        wp = w->work_prev;
        w->be_flag = wp->be_flag;
        wp = w->work_address;
        w->pos.x = wp->pos.x + num_pos_tbl[w->type - 3];
        w->pos.y = wp->pos.y;
        w->pos.z = wp->pos.z;
        w->draw_type = wp->draw_type;
        w->scale = wp->scale;
        num = wp->square_flag;
        if (w->obj_prio != 3) {
            w->in_screen = 0;
        } else if (w->type == 3) {
            w->in_screen = num >= 100;
            w->model_id = num / 100 + 177;
        } else if (w->type == 4) {
            w->in_screen = num >= 10;
            w->model_id = num / 10 % 10 + 177;
        } else if (w->type == 5) {
            w->in_screen = num;
            w->model_id = num % 10 + 177;
        }
    }
}

static void sign_type03(WORK *w, PLW *plw)
{
    w->in_screen = 0;
}

static void sign_mv(WORK *w)
{
    static void (*sign_jmp_tbl[12])(WORK *, PLW *) = {
        sign_type00, sign_type01, sign_type01, sign_type02, sign_type02, sign_type02,
        sign_type03, sign_type03, sign_type03, sign_type03, sign_type03, sign_type03,
    };

    sign_jmp_tbl[w->type](w, (PLW *)w->master_add);
}

/* Whether the round is over with a winner (or both fighters' finish), so the score is shown next. */
int next_score_ck(void)
{
    PLW *p1 = &player_work[0];
    PLW *p2 = &player_work[1];

    if ((pl_win_ck(p1) || pl_win_ck(p2))
        && ((p1->routine_0 == 1 && p1->routine_1 == 4) || (p1->routine_0 == 1 && p1->routine_1 == 5)
            || (p2->routine_0 == 1 && p2->routine_1 == 4) || (p2->routine_0 == 1 && p2->routine_1 == 5)
            || (p1->routine_1 == 6 && p2->routine_1 == 6))) {
        return 1;
    }
    return 0;
}
