/* pit.c: the in-fight displays set up for each fighter and the bonus stage's. */
#include "pit.h"
#include "game.h"
#include "sysdemo.h"
#include "system.h"

/* a display's move routine and its model for each side */
typedef struct {
    void (*mov)(WORK *w);
    short plm[2];
} PIT_TBL;

/* a bonus display's move routine, how many objects it has and the model of the first */
typedef struct {
    void (*mov)(WORK *w);
    unsigned short max;
    unsigned short mdl;
} BONUS_TBL;

typedef struct {
    float x;
    float y;
} PIT_POS;

/* the model of the bonus score's 0 digit */
#define BONUS_NUM_MDL 0x104

static void pit00_move(WORK *w);
static void pit01_move(WORK *w);
static void pit02_move(WORK *w);
static void pit03_move(WORK *w);
static void pit04_move(WORK *w);
static void pit05_move(WORK *w);
static void pit06_move(WORK *w);
static void pit07_move(WORK *w);
static void pit08_move(WORK *w);
static void pit09_move(WORK *w);
static void pit10_move(WORK *w);
static void pitsp00_move(WORK *w);
static void pitsp01_move(WORK *w);
static void pitsp02_move(WORK *w);
static void pitsp03_move(WORK *w);
static void pitsp04_move(WORK *w);
static void pitsel00_move(WORK *w);
static void bonus00_move(WORK *w);
static void bonus01_move(WORK *w);
static void pit10_m(WORK *w);
static void pit02_m(WORK *w);
static void pit04_i(WORK *w);
static void pitsp01_m(WORK *w);
static void pitsp01_m02(WORK *w, PLW *plw);
static void pitsp01_m03(WORK *w, PLW *plw);
static void pitsp01_m04(WORK *w, PLW *plw);
static void pitsp01_m05(WORK *w, PLW *plw);
static void pitsp02_m01(WORK *w, PLW *plw);
static inline void pitsp02_m02(WORK *w, PLW *plw);
static inline void pitsp02_m04(WORK *w, PLW *plw);
static inline void pitsp03_m02(WORK *w, PLW *plw);
static void pitsp03_m03(WORK *w, PLW *plw);
static void pitsp03_m04(WORK *w, PLW *plw);
static inline void pitsp03_m05(WORK *w, PLW *plw);
static void pitsel00_i01(WORK *w);
static void pitsel00_m(WORK *w);

static Vec3 pos_tbl = {0.0f, 0.0f, -1.0f};
static Vec3 scale_tbl = {1.0f, 1.0f, 1.0f};

/* the displays every fight has */
static void (*pit_mv_tbl00[18])(WORK *w) = {
    pit00_move, pit01_move, pit09_move, pit09_move, pit02_move, pit02_move, pit03_move, pit03_move, pit04_move,
    pit04_move, pit04_move, pit04_move, pit05_move, pit05_move, pit06_move, pit06_move, pit02_move, pit02_move,
};
static short model_tbl00[18] = {0, 1, 247, 248, 13, 13, 8, 11, 66, 66, 66, 66, 7, 10, 6, 9, 249, 249};

/* each gauge type's super gauge displays */
static PIT_TBL pit_tbl00[2] = {
    {pitsp00_move, {89, 91}},
    {pitsp01_move, {90, 92}},
};
static PIT_TBL pit_tbl01[7] = {
    {pitsp00_move, {108, 112}}, {pitsp01_move, {109, 113}}, {pitsp00_move, {107, 111}}, {pitsp02_move, {110, 114}},
    {pitsp02_move, {227, 227}}, {pitsp02_move, {227, 227}}, {pitsp02_move, {259, 259}},
};
static PIT_TBL pit_tbl02[4] = {
    {pitsp00_move, {93, 100}},
    {pitsp01_move, {94, 101}},
    {pitsp03_move, {96, 103}},
    {pitsp02_move, {99, 106}},
};
static PIT_TBL pit_tbl03[3] = {
    {pitsp00_move, {117, 129}},
    {pitsp01_move, {118, 130}},
    {pitsp03_move, {123, 135}},
};
static PIT_TBL pit_tbl04[8] = {
    {pitsp00_move, {141, 143}}, {pitsp01_move, {142, 144}}, {pitsp02_move, {145, 145}}, {pitsp02_move, {145, 145}},
    {pitsp03_move, {146, 146}}, {pitsp03_move, {146, 146}}, {pitsp04_move, {240, 240}}, {pitsp04_move, {241, 241}},
};
static PIT_TBL pit_tbl05[6] = {
    {pitsp00_move, {148, 157}}, {pitsp01_move, {149, 158}}, {pitsp01_move, {149, 158}},
    {pitsp01_move, {149, 158}}, {pitsp00_move, {147, 156}}, {pitsp03_move, {152, 161}},
};
static PIT_TBL *pit_adr00[6] = {pit_tbl00, pit_tbl01, pit_tbl02, pit_tbl03, pit_tbl04, pit_tbl05};
static unsigned short pit_max00[6] = {2, 7, 4, 3, 8, 6};

/* the character select's displays */
static PIT_TBL pitsel_tbl00[10] = {
    {pitsel00_move, {37, 38}}, {pitsel00_move, {37, 38}}, {pitsel00_move, {35, 36}}, {pitsel00_move, {35, 36}},
    {pitsel00_move, {43, 43}}, {pitsel00_move, {43, 43}}, {pitsel00_move, {39, 41}}, {pitsel00_move, {40, 42}},
    {pitsel00_move, {33, 33}}, {pitsel00_move, {34, 34}},
};

/* the bonus stage's result: time, vitality and the complete bonus */
static BONUS_TBL bonus_tbl00[3] = {
    {bonus00_move, 1, 273},
    {bonus00_move, 1, 270},
    {bonus01_move, 6, BONUS_NUM_MDL},
};
static BONUS_TBL bonus_tbl01[2] = {
    {bonus00_move, 1, 271},
    {bonus01_move, 6, BONUS_NUM_MDL},
};
static BONUS_TBL bonus_tbl02[2] = {
    {bonus00_move, 1, 272},
    {bonus01_move, 6, BONUS_NUM_MDL},
};
static BONUS_TBL *bonus_tbl[3] = {bonus_tbl00, bonus_tbl01, bonus_tbl02};
static unsigned short bonus_max[3] = {3, 2, 2};

float pit_uv_wk[2];
int sel_move_ctr;
int sel_move_spd;

/* Sets up the bonus stage's result: each score's label and its six digits. */
void bonus_set_init(void)
{
    WORK *w;
    BONUS_TBL *tbl;
    short max;
    short i;
    short j;
    short k;
    int score;

    Sys->bonus_total = 0;
    for (i = 0; i < 3; i++) {
        tbl = bonus_tbl[i];
        max = bonus_max[i];
        switch (i) {
        case 0:
            score = Sys->bonus_timer;
            break;
        case 1:
            score = Sys->bonus_vital;
            break;
        case 2:
            score = 0;
            if (Sys->complete_flag) {
                score = (Sys->complete_cnt - 1) * 10000 + 30000;
            }
            break;
        }
        if (score > 999999) {
            score = 999999;
        }
        for (j = 0; j < max; j++, tbl++) {
            for (k = 0; k < tbl->max; k++) {
                w = Pull_work(0, 6, 1);
                if (!w) {
                    return;
                }
                w->jmp_addr = tbl->mov;
                w->type = i;
                w->type0 = k;
                if (tbl->mdl != BONUS_NUM_MDL) {
                    w->model_id = tbl->mdl + k;
                } else {
                    /* the digits, leading zeros hidden */
                    switch (k) {
                    case 0:
                        w->model_id = score / 100000 % 10 + BONUS_NUM_MDL;
                        if (score < 100000) {
                            w->model_id = 0;
                        }
                        break;
                    case 1:
                        w->model_id = score / 10000 % 10 + BONUS_NUM_MDL;
                        if (score < 10000) {
                            w->model_id = 0;
                        }
                        break;
                    case 2:
                        w->model_id = score / 1000 % 10 + BONUS_NUM_MDL;
                        if (score < 1000) {
                            w->model_id = 0;
                        }
                        break;
                    case 3:
                        w->model_id = score / 100 % 10 + BONUS_NUM_MDL;
                        if (score < 100) {
                            w->model_id = 0;
                        }
                        break;
                    case 4:
                        w->model_id = score / 10 % 10 + BONUS_NUM_MDL;
                        if (score < 10) {
                            w->model_id = 0;
                        }
                        break;
                    case 5:
                        w->model_id = score % 10 + BONUS_NUM_MDL;
                        break;
                    }
                }
                w->draw_type = 16;
                w->obj = pit_mdlw_ptr[0];
                w->pos = pos_tbl;
                w->scale = scale_tbl;
                w->timer0 = 0;
            }
        }
        Sys->bonus_total += score;
    }
}

/* a bonus label: slides in from the left, waits and slides back out */
static void bonus00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.x = -590.0f;
        if (w->model_id == 273) {
            w->pos.y = 0.0f;
        } else {
            w->pos.y = 50.0f - w->type * 50;
        }
        w->speed.x = 73.75f;
        break;
    case 1:
        w->pos.x += w->speed.x;
        w->speed.x -= 4.6f;
        if (w->pos.x > 0.0f) {
            w->pos.x = 0.0f;
            w->routine_0++;
            w->routine_1 = 0;
            w->timer0 = 120;
            w->speed.x = 0.0f;
        }
        break;
    case 2:
        if (w->routine_1 == 0) {
            if (--w->timer0 == 0) {
                w->routine_1++;
            }
        } else {
            w->pos.x -= w->speed.x;
            w->speed.x += 4.6f;
            if (w->pos.x < -590.0f) {
                Push_work(w);
            }
        }
        break;
    }
}

/* a bonus digit: moves as its label does (speed.y holds the label's x), 20 apart */
static void bonus01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        if (w->model_id) {
            w->in_screen = 1;
        } else {
            w->in_screen = 0;
        }
        w->pos.x = -590.0f;
        w->pos.y = 50.0f - w->type * 50;
        w->speed.y = -590.0f;
        w->speed.x = 73.75f;
        break;
    case 1:
        w->speed.y += w->speed.x;
        w->speed.x -= 4.6f;
        if (w->speed.y > 0.0f) {
            w->speed.y = 0.0f;
            w->routine_0++;
            w->routine_1 = 0;
            w->timer0 = 120;
            w->speed.x = 0.0f;
            w->speed.y = 0.0f;
        }
        w->pos.x = w->speed.y + (64.0f + w->type0 * 20);
        break;
    case 2:
        if (w->routine_1 == 0) {
            if (--w->timer0 == 0) {
                w->routine_1++;
            }
        } else {
            w->speed.y -= w->speed.x;
            w->speed.x += 4.6f;
            if (w->speed.y < -590.0f) {
                Push_work(w);
            } else {
                w->pos.x = w->speed.y + (64.0f + w->type0 * 20);
            }
        }
        break;
    }
}

/* Sets up a fight's displays: those every fight has, the win marks and win counts, then the select's. */
void PitInit(void)
{
    WORK *w;
    char i;
    char p;

    for (i = 0; i < sizeof(pit_mv_tbl00) / sizeof(pit_mv_tbl00[0]); i++) {
        w = Pull_work(0, 5, 1);
        if (!w) {
            return;
        }
        w->jmp_addr = pit_mv_tbl00[i];
        w->type = i & 1;
        w->type0 = i;
        w->model_id = model_tbl00[i];
        w->obj = pit_mdlw_ptr[0];
        w->pos = pos_tbl;
        w->scale = scale_tbl;
    }
    if (Sys->cs_mode_flag == HOME_VERSUS || Sys->cs_mode_flag == HOME_ARCADE) {
        for (i = 0; i < 3; i++) {
            for (p = 0; p < 2; p++) {
                w = Pull_work(0, 5, 1);
                if (!w) {
                    return;
                }
                w->jmp_addr = pit07_move;
                w->type = p;
                w->type0 = i;
                w->obj = pit_mdlw_ptr[0];
                w->pos = pos_tbl;
                w = Pull_work(0, 5, 1);
                if (!w) {
                    return;
                }
                w->jmp_addr = pit08_move;
                w->type = p;
                w->type0 = i;
                w->obj = pit_mdlw_ptr[0];
                w->pos = pos_tbl;
                w->scale = scale_tbl;
            }
        }
        for (p = 0; p < 2; p++) {
            if (Sys->entry_flag & (1 << p)) {
                for (i = 0; i < 3; i++) {
                    w = Pull_work(0, 5, 1);
                    if (!w) {
                        return;
                    }
                    w->jmp_addr = pit10_move;
                    w->type = p;
                    w->type0 = i;
                    w->model_id = i + 274;
                    w->obj = pit_mdlw_ptr[0];
                    w->pos = pos_tbl;
                    w->scale = scale_tbl;
                }
            }
        }
    }
    pit_sel_init();
}

/* Sets up fighter p's super gauge displays, by its gauge type. */
void pit_init_sub(char p)
{
    WORK *w;
    WORK *w1;
    char i;
    PIT_TBL *tbl;
    unsigned short max;

    tbl = pit_adr00[player_work[p].gauge_type];
    max = pit_max00[player_work[p].gauge_type];
    for (i = 0; i < max; i++) {
        w = Pull_work(0, 6, 1);
        if (!w) {
            return;
        }
        w->jmp_addr = tbl[i].mov;
        w->type = p;
        w->type0 = i;
        w->model_id = tbl[i].plm[p];
        w->obj = pit_mdlw_ptr[0];
        w->pos = pos_tbl;
        w->scale = scale_tbl;
        /* gauge type 1's percentage: its other digits and sign read the units (the fourth display) */
        if (player_work[p].gauge_type == 1) {
            if (i < 4) {
                w1 = w;
            } else {
                w->master_add = w1;
            }
        }
    }
}

/* Sets up the select's displays for each human fighter. */
void pit_sel_init(void)
{
    WORK *w;
    char i;
    char p;

    for (p = 0; p < 2; p++) {
        if (player_work[p].pl_enemy_flag == 0) {
            for (i = 0; i < sizeof(pitsel_tbl00) / sizeof(pitsel_tbl00[0]); i++) {
                w = Pull_work(0, 6, 1);
                if (!w) {
                    return;
                }
                w->jmp_addr = pitsel_tbl00[i].mov;
                w->type = p;
                w->type0 = i;
                w->model_id = pitsel_tbl00[i].plm[p];
                w->obj = pit_mdlw_ptr[0];
                w->pos = pos_tbl;
                w->scale = scale_tbl;
            }
        }
    }
    sel_move_ctr = 300;
    sel_move_spd = -8;
}

static void pit00_move(WORK *w)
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

/* the second fighter's name: gone in training and when the second fighter has none */
static void pit09_move(WORK *w)
{
    PLW *plw;

    switch (w->routine_0) {
    case 0:
        plw = &player_work[w->type0 & 1];
        if (Sys->cs_mode_flag == HOME_TRAINING) {
            Push_work(w);
        } else if (plw->keep_pl_type[1] < 0) {
            Push_work(w);
        } else {
            w->routine_0++;
            w->in_screen = 1;
        }
        break;
    case 1:
        break;
    }
}

/* a fighter's win count, by its three models */
static void pit10_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[3][2] = {{-227.5f, 246.5f}, {-257.0f, 217.0f}, {-248.0f, 226.0f}};
        PLW *plw = &player_work[w->type & 1];

        w->routine_0++;
        w->pos.x = pos_tbl[w->type0][w->type];
        w->pos.y = 0.0f;
        w->pl_no = plw->pl_win_cnt;
        break;
    }
    case 1:
        pit10_m(w);
        break;
    }
}

/* the label (its own when there's one win), the tens and the units */
static void pit10_m(WORK *w)
{
    if (w->pl_no == 0) {
        w->in_screen = 0;
    } else {
        w->in_screen = 1;
    }
    switch (w->type0) {
    case 0:
        if (w->pl_no == 1) {
            w->model_id = 285;
        } else {
            w->model_id = 274;
        }
        break;
    case 1:
        if (w->pl_no < 10) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
            w->model_id = w->pl_no / 10 + 275;
        }
        break;
    case 2:
        if (w->pl_no == 0) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
            w->model_id = w->pl_no % 10 + 275;
        }
        break;
    }
}

/* the fight's mode: shown in the arcade and versus modes, with the fixed setting's model */
static void pit01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (Sys->cs_mode_flag == HOME_VERSUS || Sys->cs_mode_flag == HOME_ARCADE) {
            w->routine_0++;
            w->in_screen = 1;
            if (Sys->fix_mode == 1) {
                w->model_id = 1;
            }
            if (Sys->fix_mode == 3) {
                w->model_id = 2;
            }
            if (Sys->fix_mode == 5) {
                w->model_id = 3;
            }
        }
        break;
    case 1:
        break;
    }
}

/* the round timer's digits */
static void pit02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[2] = {0.0f, 23.0f};

        w->pos.x = pos_tbl[w->type];
        w->routine_0++;
        if (w->type0 > 5) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
        }
        w->draw_type |= 0x420;
        w->argb.r = 1.0f;
        w->argb.g = 1.0f;
        w->argb.b = 1.0f;
        w->argb.a = 1.0f;
        break;
    }
    case 1:
        pit02_m(w);
        break;
    }
}

/* the timer's tens (type 0) and units: red under 30, and the last two (type0 6 and up) fade in red over them */
static void pit02_m(WORK *w)
{
    unsigned char time;

    if (Sys->timer_type == 3) {
        if (w->type == 0) {
            w->model_id = 12;
        } else {
            w->in_screen = 0;
        }
    } else {
        w->in_screen = 1;
        if (w->type == 1) {
            time = Sys->round_timer0 % 10;
        } else {
            time = Sys->round_timer0 / 10;
        }
        if (w->type0 > 5) {
            w->model_id = time + 249;
        } else if (Sys->round_timer0 < 30) {
            w->model_id = time + 23;
        } else {
            w->model_id = time + 13;
        }
    }
    if (w->type0 > 5) {
        if (Sys->round_timer0 > 29) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
            if (Sys->round_timer1 == round_timer_tbl[Sys->timer_level]) {
                w->argb.a = 1.0f;
            } else {
                w->argb.a -= 0.05f;
                if (w->argb.a < 0.1f) {
                    w->argb.a = 0.1f;
                }
            }
            w->argb.r = w->argb.a;
            w->argb.g = w->argb.a;
            w->argb.b = w->argb.a;
        }
    }
}

static void pit03_move(WORK *w)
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

static void pit04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        pit04_i(w);
        break;
    case 1:
        break;
    }
}

/* a fighter's name, type0 8 to 11: each side's name and its shadow (odd type0) */
static void pit04_i(WORK *w)
{
    PLW *plw = &player_work[(w->type0 - 8) >> 1 & 1];
    float pos_tbl[4][2] = {{-212.0f, 0.0f}, {-208.0f, -17.0f}, {217.0f, 0.0f}, {213.0f, -17.0f}};

    w->pos.x = pos_tbl[w->type0 - 8][0];
    w->pos.y = pos_tbl[w->type0 - 8][1];
    w->routine_0++;
    w->in_screen = 1;
    if (w->type0 & 1) {
        w->draw_type |= 0x420;
        w->argb.r = 0.8f;
        w->argb.g = 0.8f;
        w->argb.b = 0.8f;
        w->argb.a = 0.8f;
    }
    if (w->type == 0) {
        w->model_id = plw->pl_new_type + 66;
    } else if (Sys->cs_mode_flag == HOME_TRAINING) {
        Push_work(w);
    } else if (plw->keep_pl_type[1] < 0) {
        Push_work(w);
    } else if (plw->pl_new_buff[0] == plw->pl_new_type) {
        w->model_id = plw->pl_new_buff[1] + 66;
    } else {
        w->model_id = plw->pl_new_buff[0] + 66;
    }
}

/* the vitality gauge's red part, which drains to the vitality left */
static void pit05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[2] = {-40.0f, 40.0f};

        w->pos.x = pos_tbl[w->type];
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type = 0x10;
        w->scale.y = 1.0f;
        w->scale.z = 1.0f;
        break;
    }
    case 1: {
        PLW *plw = &player_work[w->type];

        if (plw->damage_old > plw->damage_max) {
            plw->damage_old = plw->damage_max;
        }
        w->scale.x = (float)plw->damage_old / plw->damage_max;
        if (plw->damage_old <= plw->damage_new) {
            plw->damage_old = plw->damage_new;
        } else {
            plw->damage_old -= 50;
        }
        break;
    }
    }
}

/* the vitality gauge, which flashes at a quarter or less */
static void pit06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[2] = {-40.0f, 40.0f};

        w->pos.x = pos_tbl[w->type];
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type = 0x4010;
        w->scale.y = 1.0f;
        w->scale.z = 1.0f;
        break;
    }
    case 1: {
        PLW *plw = &player_work[w->type];

        if (plw->damage_new > plw->damage_max) {
            plw->damage_new = plw->damage_max;
        }
        if (plw->damage_new | plw->damage_max) {
            w->scale.x = (float)plw->damage_new / plw->damage_max;
        } else {
            w->scale.x = 0.0f;
        }
        if (w->scale.x > 0.25f) {
            w->v = 0.0f;
        } else {
            w->v = 0.0078125f;
        }
        break;
    }
    }
}

/* a round won, type0 the round: shown at once, or after a while for the round just won */
static void pit07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[3][2] = {{-63.5f, 63.5f}, {-90.5f, 90.5f}, {-117.5f, 117.5f}};

        if (player_work[w->type].keep_pl_win[w->type0]) {
            w->pos.x = pos_tbl[w->type0][w->type];
            w->model_id = 4;
            w->routine_0++;
            if (Sys->round_clr_flag) {
                w->timer0 = 60;
            } else {
                w->timer0 = 0;
            }
        }
        break;
    }
    case 1:
        if (w->timer0) {
            w->timer0--;
        } else {
            w->in_screen = 1;
        }
        break;
    }
}

/* the flash over a round just won */
static void pit08_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[3][2] = {{-63.5f, 63.5f}, {-90.5f, 90.5f}, {-117.5f, 117.5f}};

        if (Sys->round > w->type0) {
            Push_work(w);
        }
        if (player_work[w->type].keep_pl_win[w->type0]) {
            w->pos.x = pos_tbl[w->type0][w->type];
            w->model_id = 5;
            w->routine_0++;
            w->routine_1 = 0;
            w->timer0 = 60;
        }
        break;
    }
    case 1:
        if (w->routine_1 == 0) {
            if (--w->timer0 == 0) {
                w->routine_1++;
                w->in_screen = 1;
                w->draw_type = 0;
            }
        } else if (w->timer0 == 80) {
            Push_work(w);
        } else {
            w->timer0++;
            w->in_screen = (w->timer0 / 5 & 1) ^ 1;
        }
        break;
    }
}

static void pitsp00_move(WORK *w)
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

/* the super gauge itself */
static void pitsp01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        PLW *plw = &player_work[w->type];
        float pos_tbl[6][2] = {{-47.0f, 47.0f}, {0.0f, 0.0f}, {-33.0f, 33.0f}, {-37.0f, 37.0f}, {0.0f, 0.0f},
                               {0.0f, 0.0f}};
        unsigned char model_tbl[6][2] = {{90, 92}, {109, 113}, {94, 101}, {118, 130}, {142, 144}, {149, 158}};

        w->routine_0++;
        w->in_screen = 1;
        w->draw_type = 0x4010;
        w->scale.y = 1.0f;
        w->scale.z = 1.0f;
        w->model_id = model_tbl[plw->gauge_type][w->type];
        w->pos.x = pos_tbl[plw->gauge_type][w->type];
        if (plw->gauge_type == 3) {
            w->draw_type |= 0x20;
            w->argb.a = 0.7f;
        }
        break;
    }
    case 1:
        pitsp01_m(w);
        break;
    }
}

static void pitsp01_m(WORK *w)
{
    PLW *plw = &player_work[w->type];

    switch (plw->gauge_type) {
    case 0:
        /* fills to 115, then flashes */
        if (plw->sp_gauge < 115) {
            w->scale.x = plw->sp_gauge / 115.0f;
            w->u = 0.0f;
        } else {
            w->scale.x = 1.0f;
            if (++w->timer0 >= 40) {
                w->timer0 = 0;
            }
            w->u = 0.192f * (w->timer0 / 5 & 1);
        }
        break;
    case 1:
        /* scrolls to 170, flashing from 85 or when a combo is stored */
        w->draw_type = 0x4000;
        w->u = (128.0f - 128.0f * (plw->sp_gauge / 170.0f)) / 256.0f;
        if (plw->oricom_flag == 0 && plw->sp_gauge < 85) {
            w->v = 0.0f;
            w->timer0 = 0;
        } else {
            if (++w->timer0 >= 40) {
                w->timer0 = 0;
            }
            w->v = -(0.004f * (w->timer0 / 5 & 1));
        }
        break;
    case 2:
        pitsp01_m02(w, plw);
        break;
    case 3:
        pitsp01_m03(w, plw);
        break;
    case 4:
        pitsp01_m04(w, plw);
        break;
    case 5:
        pitsp01_m05(w, plw);
        break;
    }
}

/* two levels of 100 */
static void pitsp01_m02(WORK *w, PLW *plw)
{
    short gauge;
    unsigned char model_tbl[2] = {94, 101};

    if (plw->sp_gauge < 200) {
        gauge = plw->sp_gauge % 100;
        w->model_id = model_tbl[w->type];
        w->scale.x = gauge / 100.0f;
        w->u = 0.0f;
        if (plw->sp_gauge >= 50) {
            if (++w->timer0 >= 40) {
                w->timer0 = 0;
            }
            w->u = 0.192f * (w->timer0 / 5 & 1);
        }
    } else {
        w->model_id = model_tbl[w->type] + 1;
        w->scale.x = 1.0f;
        if (++w->timer0 >= 40) {
            w->timer0 = 0;
        }
        w->u = 0.192f * (w->timer0 / 5 & 1);
    }
}

/* three levels of 80 */
static void pitsp01_m03(WORK *w, PLW *plw)
{
    short gauge;
    unsigned char model_tbl[2] = {118, 130};
    unsigned char lv;

    if (plw->sp_gauge < 240) {
        gauge = plw->sp_gauge % 80;
        lv = plw->sp_gauge / 80;
        if (lv) {
            lv--;
        }
        w->model_id = model_tbl[w->type] + lv;
        w->scale.x = gauge / 80.0f;
        w->u = 0.0f;
    } else {
        w->model_id = model_tbl[w->type] + 4;
        w->scale.x = 1.0f;
        if (w->u < 1.0f) {
            w->u += 0.032f;
        } else {
            w->u = 0.0f;
        }
    }
}

/* two levels of 90 that scroll */
static void pitsp01_m04(WORK *w, PLW *plw)
{
    float tmp_f;
    unsigned char model_tbl[2] = {142, 144};

    w->draw_type = 0x4000;
    if (plw->sp_gauge < 180) {
        tmp_f = (unsigned short)(plw->sp_gauge % 90);
        w->u = (128.0f - 128.0f * (tmp_f / 90.0f)) / 256.0f;
        w->v = 0.0f;
        w->model_id = model_tbl[w->type];
    } else {
        if (w->model_id >= 141) {
            w->model_id = w->type + 115;
            w->u = 0.0f;
        }
        if (w->u < 1.0f) {
            w->u += 0.032f;
        } else {
            w->u = 0.0f;
        }
    }
}

/* three gauges of 70, type0 1 to 3, the full ones scrolling together */
static void pitsp01_m05(WORK *w, PLW *plw)
{
    float pos_tbl[3][2] = {{-30.0f, 30.0f}, {-100.0f, 100.0f}, {-168.0f, 168.0f}};
    unsigned char max_tbl[3][2] = {{0, 0}, {1, 1}, {2, 2}};
    unsigned char lv = plw->sp_gauge / 70;
    short gauge;

    if (lv < max_tbl[w->type0 - 1][w->type]) {
        w->in_screen = 0;
    } else {
        w->in_screen = 1;
    }
    if (w->in_screen) {
        w->draw_type = 0x4010;
        w->scale.y = 1.0f;
        w->scale.z = 1.0f;
        w->pos.x = pos_tbl[w->type0 - 1][w->type];
        if (lv == max_tbl[w->type0 - 1][w->type]) {
            gauge = plw->sp_gauge % 70;
            w->scale.x = gauge / 70.0f;
            w->u = 0.0f;
        } else {
            w->scale.x = 1.0f;
            if (w->type0 == 1) {
                if (w->u < 1.0f) {
                    w->u += 0.032f;
                } else {
                    w->u = 0.0f;
                }
                pit_uv_wk[w->type] = w->u;
            } else {
                w->u = pit_uv_wk[w->type];
            }
        }
    }
}

/* the super gauge's level */
static void pitsp02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1: {
        PLW *plw = &player_work[w->type];

        switch (plw->gauge_type) {
        case 0:
            break;
        case 1:
            pitsp02_m01(w, plw);
            break;
        case 2:
            pitsp02_m02(w, plw);
            break;
        case 3:
            break;
        case 4:
            pitsp02_m04(w, plw);
            break;
        case 5:
            break;
        }
        break;
    }
    }
}

/* the gauge's percentage, type0 3 to 6: its digits (rate_x the units, rate_y the tens, rate_gx the hundreds) and the
   percent sign; at 170 it flashes MAX */
static void pitsp02_m01(WORK *w, PLW *plw)
{
    WORK *oya;
    float pos_tbl[4][2] = {{-257.0f, 269.0f}, {-271.0f, 255.0f}, {-282.0f, 244.0f}, {-242.5f, 283.5f}};

    if (w->type0 == 3) {
        w->in_screen = 1;
        if (plw->sp_gauge < 170) {
            w->timer0 = 0;
        } else if (++w->timer0 > 40) {
            w->timer0 = 0;
        }
        if (w->timer0 > 20) {
            if (w->type) {
                w->model_id = 114;
            } else {
                w->model_id = 110;
            }
            w->pos.x = 0.0f;
        } else {
            w->rate_x = plw->sp_gauge * 100 / 170 % 10;
            w->rate_y = plw->sp_gauge * 10 / 170 % 10;
            w->rate_gx = plw->sp_gauge / 170 % 10;
            w->model_id = w->rate_x + 227;
            w->pos.x = pos_tbl[0][w->type];
        }
    } else {
        oya = w->master_add;
        if (oya->timer0 > 20) {
            w->in_screen = 0;
        } else if (w->type0 == 4) {
            w->in_screen = 1;
            w->model_id = oya->rate_y + 227;
            w->pos.x = pos_tbl[1][w->type];
            if (oya->rate_y + oya->rate_gx == 0) {
                w->in_screen = 0;
            }
        } else if (w->type0 == 5) {
            if (oya->rate_gx) {
                w->in_screen = 1;
                w->model_id = oya->rate_gx + 227;
                w->pos.x = pos_tbl[2][w->type];
            } else {
                w->in_screen = 0;
            }
        } else {
            w->in_screen = 1;
            w->pos.x = pos_tbl[3][w->type];
        }
    }
}

/* shown when the gauge is full */
static inline void pitsp02_m02(WORK *w, PLW *plw)
{
    if (plw->sp_gauge == 200) {
        w->in_screen = 1;
    } else {
        w->in_screen = 0;
    }
}

/* the second and third level marks, type0 2 and 3 */
static inline void pitsp02_m04(WORK *w, PLW *plw)
{
    float pos_tbl[2][2] = {{-270.0f, 270.0f}, {-294.0f, 294.0f}};
    unsigned char max_tbl[2][2] = {{1, 1}, {2, 2}};
    unsigned char lv = plw->sp_gauge / 90;

    w->pos.x = pos_tbl[w->type0 - 2][w->type];
    if (lv < max_tbl[w->type0 - 2][w->type]) {
        w->in_screen = 0;
    } else {
        w->in_screen = 1;
    }
    w->model_id = 145;
}

/* the gauge's level number, or its flash */
static void pitsp03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        PLW *plw = &player_work[w->type];

        w->routine_0++;
        w->in_screen = 1;
        if (plw->gauge_type == 3) {
            w->draw_type |= 0x420;
            w->argb.r = 0.0f;
            w->argb.g = 0.0f;
            w->argb.b = 0.0f;
            w->argb.a = 0.0f;
        }
        break;
    }
    case 1: {
        PLW *plw = &player_work[w->type];

        switch (plw->gauge_type) {
        case 0:
        case 1:
            break;
        case 2:
            pitsp03_m02(w, plw);
            break;
        case 3:
            pitsp03_m03(w, plw);
            break;
        case 4:
            pitsp03_m04(w, plw);
            break;
        case 5:
            pitsp03_m05(w, plw);
            break;
        }
        break;
    }
    }
}

static inline void pitsp03_m02(WORK *w, PLW *plw)
{
    unsigned char model_tbl[2] = {96, 103};
    unsigned char lv = plw->sp_gauge / 100;

    w->model_id = model_tbl[w->type] + lv;
}

/* the level number, pulsing */
static void pitsp03_m03(WORK *w, PLW *plw)
{
    unsigned char model_tbl[2] = {123, 135};
    unsigned char lv = plw->sp_gauge / 80;

    w->model_id = model_tbl[w->type] + lv;
    w->draw_type |= 0x420;
    if (w->routine_1) {
        w->argb.a += 0.02f;
        if (w->argb.a > 1.0f) {
            w->argb.a = 1.0f;
            w->routine_1 = 0;
        }
    } else {
        w->argb.a -= 0.02f;
        if (w->argb.a < 0.7f) {
            w->argb.a = 0.7f;
            w->routine_1 = 1;
        }
    }
    w->argb.r = w->argb.a;
    w->argb.g = w->argb.a;
    w->argb.b = w->argb.a;
}

/* the level marks, type0 4 and 5: each flashes for 40 frames when reached */
static void pitsp03_m04(WORK *w, PLW *plw)
{
    float pos_tbl[2][2] = {{-270.0f, 270.0f}, {-294.0f, 294.0f}};
    unsigned short max_tbl[2][2] = {{90, 90}, {180, 180}};

    w->pos.x = pos_tbl[w->type0 - 4][w->type];
    if (plw->sp_gauge < max_tbl[w->type0 - 4][w->type]) {
        w->in_screen = 0;
        w->timer0 = 0;
    } else if (w->timer0 == 40) {
        w->in_screen = 0;
    } else {
        w->in_screen = 1;
        w->draw_type = 0;
        w->model_id = 146;
        w->timer0++;
        w->in_screen = (w->timer0 / 5 & 1) ^ 1;
    }
}

static inline void pitsp03_m05(WORK *w, PLW *plw)
{
    unsigned char model_tbl[2] = {152, 161};
    unsigned char lv;

    w->draw_type = 0;
    w->in_screen = 1;
    lv = plw->sp_gauge / 70;
    w->model_id = model_tbl[w->type] + lv;
}

/* the guard gauge's war level: its label (model 240) and its number */
static void pitsp04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[2][2] = {{-293.0f, 276.0f}, {-268.0f, 301.0f}};
        char no;

        w->routine_0++;
        w->in_screen = 1;
        no = w->model_id != 240;
        w->pos.x = pos_tbl[no][w->type];
        w->routine_1 = no;
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0:
            break;
        case 1: {
            PLW *plw = &player_work[w->type];
            unsigned char lv = plw->war_level;

            if (lv > 5) {
                lv = 5;
            }
            w->model_id = lv + 241;
            break;
        }
        }
        break;
    }
}

/* the select's displays: wait for the select, slide in, then flash once ordered */
static void pitsel00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        switch (w->routine_1) {
        case 0:
            if (Sys->cs_mode_flag == HOME_VERSUS || Sys->cs_mode_flag == HOME_ARCADE) {
                if (Sys->stage_clr_flag) {
                    Push_work(w);
                } else if (Sys->r_no_4 == 7) {
                    w->routine_1++;
                }
            }
            break;
        case 1:
            pitsel00_i01(w);
            break;
        }
        break;
    case 1:
        pitsel00_m(w);
        break;
    case 2:
        if (++w->timer0 & 8) {
            w->src_mode = 1;
            w->dst_mode = 1;
        } else {
            w->src_mode = 4;
            w->dst_mode = 5;
        }
        break;
    }
    if (w->routine_0) {
        /* speed holds the resting place; the first display steps the slide for all */
        if (w->type == 0) {
            w->pos.x = w->speed.x - sel_move_ctr;
        } else {
            w->pos.x = w->speed.x + sel_move_ctr;
        }
        if (w->type0 == 0) {
            sel_move_ctr += sel_move_spd;
            if (sel_move_ctr < 0) {
                sel_move_ctr = 0;
            } else if (sel_move_ctr > 300) {
                sel_move_ctr = 300;
            }
            if (sel_move_spd < 0.0f) {
                sel_move_spd -= 8.0f;
                if (sel_move_spd < -40.0f) {
                    sel_move_spd = -40;
                }
            } else {
                sel_move_spd += 8.0f;
                if (sel_move_spd > 40.0f) {
                    sel_move_spd = 40;
                }
            }
        }
    }
}

static void pitsel00_i01(WORK *w)
{
    PIT_POS pos_tbl[10][2] = {
        {{0.0f, 0.0f}, {0.0f, 0.0f}},          {{0.0f, -100.0f}, {0.0f, -100.0f}},
        {{0.0f, 0.0f}, {0.0f, 0.0f}},          {{0.0f, -100.0f}, {0.0f, -100.0f}},
        {{-168.0f, 0.0f}, {168.0f, 0.0f}},     {{-168.0f, -100.0f}, {168.0f, -100.0f}},
        {{0.0f, 0.0f}, {0.0f, 0.0f}},          {{0.0f, 0.0f}, {0.0f, 0.0f}},
        {{-59.0f, 0.0f}, {59.0f, 0.0f}},       {{-59.0f, 0.0f}, {59.0f, 0.0f}},
    };

    w->routine_0++;
    w->in_screen = 1;
    w->draw_type = 0x10;
    w->pos.x = pos_tbl[w->type0][w->type].x;
    w->pos.y = pos_tbl[w->type0][w->type].y;
    w->speed = w->pos;
    if (w->type & 1) {
        w->pos.x += 300.0f;
    } else {
        w->pos.x -= 300.0f;
    }
    switch (w->type0) {
    case 0:
    case 1:
    case 2:
    case 3:
        break;
    case 4:
        w->model_id = player_work[w->type].pl_new_buff[0] + 43;
        break;
    case 5:
        w->model_id = player_work[w->type].pl_new_buff[1] + 43;
        break;
    case 6:
    case 7:
    case 8:
    case 9:
        break;
    }
}

/* once in place, the last two displays (type0 8 and 9) flash when the fighter has been ordered */
static inline void pitsel00_order_ck(WORK *w, PLW *pw)
{
    if (sel_move_ctr == 0 && oder_flag[pw->pl_id] && w->type0 > 7) {
        w->routine_0++;
    }
}

static void pitsel00_m(WORK *w)
{
    PLW *pw = &player_work[w->type];

    switch (w->type0) {
    case 0:
        pitsel00_order_ck(w, pw);
        break;
    case 1:
        pitsel00_order_ck(w, pw);
        break;
    case 2:
        pitsel00_order_ck(w, pw);
        break;
    case 3:
        pitsel00_order_ck(w, pw);
        break;
    case 4:
        pitsel00_order_ck(w, pw);
        break;
    case 5:
        pitsel00_order_ck(w, pw);
        break;
    case 6:
        pitsel00_order_ck(w, pw);
        break;
    case 7:
        pitsel00_order_ck(w, pw);
        break;
    case 8:
        pitsel00_order_ck(w, pw);
        break;
    case 9:
        pitsel00_order_ck(w, pw);
        break;
    }
}
