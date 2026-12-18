/* The calls shown over a fight: the round and fight calls, the win and lose messages, and the finishing
   moves' (akebono) titles. Each call is a set of works built from a table of routines and models. */
#include "demo.h"
#include "eft.h"
#include "player.h"
#include "q_sound.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

/* degrees as a turnang (65536 to a turn), rounded */
#define DEG_ANG(n) ((int)(0.5f + 65536.0f * (n) / 360.0f))

/* one row of a call: each of its max works runs mov and shows model mdl + its number (no model if mdl < 0) */
typedef struct {
    void *mov;
    short max;
    short mdl;
} DEMO_TBL;

static void result_sub(void);
static void dm00_00_move(WORK *w);
static void dm00_01_move(WORK *w);
static void dm00_02_move(WORK *w);
static void dm00_03_move(WORK *w);
static void dm00_04_move(WORK *w);
static void dm00_05_move(WORK *w);
static void dm00_06_move(WORK *w);
static void dm00_07_move(WORK *w);
static void dm03_00_move(WORK *w);
static void dm03_01_move(WORK *w);
static void dm03_02_move(WORK *w);
static void dm03_03_move(WORK *w);
static void dm07_00_move(WORK *w);
static void dm07_01_move(WORK *w);
static void dm07_02_move(WORK *w);
static void dm07_03_move(WORK *w);
static void dm07_04_move(WORK *w);
static void dm09_00_move(WORK *w);
static void dm09_01_move(WORK *w);
static void dm09_02_move(WORK *w);
static void dm09_03_move(WORK *w);
static void dm10_00_move(WORK *w);
static void dm10_01_move(WORK *w);
static void dm10_02_move(WORK *w);
static void dm10_03_move(WORK *w);
static void dm10_04_move(WORK *w);
static void dm10_05_move(WORK *w);
static void dm12_00_move(WORK *w);
static void ak00_00_move(WORK *w);
static void ak01_00_move(WORK *w);
static void ak01_01_move(WORK *w);
static void ak02_00_move(WORK *w);
static void ak02_00_m00(WORK *w);
static void ak02_01_move(WORK *w);
static void ak02_01_m00(WORK *w);
static void ak03_00_move(WORK *w);
static void ak03_00_m00(WORK *w);
static void ak03_01_move(WORK *w);
static void ak04_00_move(WORK *w);
static void ak04_01_move(WORK *w);

static Vec3 pos_tbl = { 0.0f, 0.0f, -5.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };
static DEMO_TBL demo_tbl00[8] = {
    { dm00_00_move, 1, 10 },
    { dm00_01_move, 1, 0 },
    { dm00_02_move, 5, 5 },
    { dm00_03_move, 1, 15 },
    { dm00_04_move, 1, 16 },
    { dm00_05_move, 1, 35 },
    { dm00_06_move, 1, 34 },
    { dm00_07_move, 1, 36 },
};
static DEMO_TBL demo_tbl01[6] = {
    { dm00_00_move, 1, 33 },
    { dm00_02_move, 10, 23 },
    { dm00_03_move, 1, 15 },
    { dm00_05_move, 1, 35 },
    { dm00_06_move, 1, 34 },
    { dm00_07_move, 1, 36 },
};
static DEMO_TBL demo_tbl02[6] = {
    { dm00_00_move, 1, 22 },
    { dm00_02_move, 5, 17 },
    { dm00_03_move, 1, 15 },
    { dm00_05_move, 1, 35 },
    { dm00_06_move, 1, 34 },
    { dm00_07_move, 1, 36 },
};
static DEMO_TBL demo_tbl03[4] = {
    { dm03_00_move, 1, 63 },
    { dm03_01_move, 8, 55 },
    { dm03_02_move, 1, 44 },
    { dm03_03_move, 1, 64 },
};
static DEMO_TBL demo_tbl04[4] = {
    { dm03_00_move, 1, 73 },
    { dm03_01_move, 8, 65 },
    { dm03_02_move, 1, 44 },
    { dm03_03_move, 1, 74 },
};
static DEMO_TBL demo_tbl05[4] = {
    { dm03_00_move, 1, 81 },
    { dm03_01_move, 6, 75 },
    { dm03_02_move, 1, 15 },
    { dm03_03_move, 1, 82 },
};
static DEMO_TBL demo_tbl06[4] = {
    { dm03_00_move, 1, 90 },
    { dm03_01_move, 7, 83 },
    { dm03_02_move, 1, 44 },
    { dm03_03_move, 1, 91 },
};
static DEMO_TBL demo_tbl07[5] = {
    { dm07_00_move, 1, 98 },
    { dm07_01_move, 4, 93 },
    { dm07_02_move, 1, 97 },
    { dm07_03_move, 1, 15 },
    { dm07_04_move, 1, 99 },
};
static DEMO_TBL demo_tbl09[4] = {
    { dm09_00_move, 2, 41 },
    { dm09_01_move, 2, 39 },
    { dm09_02_move, 2, 37 },
    { dm09_03_move, 1, 43 },
};
static DEMO_TBL demo_tbl10[6] = {
    { dm10_00_move, 1, 51 },
    { dm10_01_move, 6, 45 },
    { dm10_02_move, 1, 44 },
    { dm10_03_move, 1, 53 },
    { dm10_04_move, 1, 52 },
    { dm10_05_move, 1, 54 },
};
static DEMO_TBL demo_tbl11[3] = {
    { dm09_00_move, 2, 41 },
    { dm09_01_move, 2, 39 },
    { dm09_03_move, 1, 43 },
};
static DEMO_TBL demo_tbl12[2] = {
    { dm12_00_move, 1, 128 },
    { dm12_00_move, 1, 127 },
};
static DEMO_TBL *demo_tbl[13] = {
    demo_tbl00, demo_tbl01, demo_tbl02, demo_tbl03, demo_tbl04, demo_tbl05, demo_tbl06,
    demo_tbl07, demo_tbl07, demo_tbl09, demo_tbl10, demo_tbl11, demo_tbl12,
};
static short demo_max[13] = { 8, 6, 6, 4, 4, 4, 4, 5, 5, 4, 6, 3, 2 };
/* the voices each call starts with */
static unsigned char demo_snd[13][2] = {
    { 0x80, 0x00 }, { 0xA0, 0x00 }, { 0x00, 0x00 }, { 0x89, 0x00 }, { 0x8C, 0x00 }, { 0x8A, 0x00 }, { 0x8B, 0x00 },
    { 0x8A, 0x00 }, { 0x8A, 0x00 }, { 0x87, 0xC0 }, { 0x88, 0x00 }, { 0x87, 0xC2 }, { 0x8D, 0x00 },
};
static DEMO_TBL ak_tbl00[2] = {
    { ak00_00_move, 1, 102 },
    { ak00_00_move, 1, 103 },
};
static DEMO_TBL ak_tbl01[3] = {
    { ak01_01_move, 1, -1 },
    { ak01_00_move, 1, 104 },
    { ak01_00_move, 1, 105 },
};
static DEMO_TBL ak_tbl02[2] = {
    { ak02_01_move, 1, 107 },
    { ak02_00_move, 1, 106 },
};
static DEMO_TBL ak_tbl03[2] = {
    { ak02_00_move, 1, 109 },
    { ak02_01_move, 1, 108 },
};
static DEMO_TBL ak_tbl04[2] = {
    { ak03_00_move, 1, 118 },
    { ak03_01_move, 1, 119 },
};
static DEMO_TBL ak_tbl05[2] = {
    { ak03_00_move, 1, 120 },
    { ak03_01_move, 1, 121 },
};
static DEMO_TBL ak_tbl06[2] = {
    { ak03_00_move, 1, 122 },
    { ak03_01_move, 1, 123 },
};
static DEMO_TBL ak_tbl07[2] = {
    { ak03_00_move, 1, 124 },
    { ak03_01_move, 1, 126 },
};
static DEMO_TBL ak_tbl08[3] = {
    { ak04_00_move, 1, 130 },
    { ak04_00_move, 1, 130 },
    { ak04_01_move, 1, 129 },
};
static DEMO_TBL *ak_tbl[9] = {
    ak_tbl00, ak_tbl01, ak_tbl02, ak_tbl03, ak_tbl04, ak_tbl05, ak_tbl06, ak_tbl07, ak_tbl08,
};
static short ak_max[9] = { 2, 3, 2, 2, 2, 2, 2, 2, 3 };

/* sets all three of the work's scales to scale */
static inline void scale_set(WORK *w, float scale)
{
    w->scale.x = scale;
    w->scale.y = scale;
    w->scale.z = scale;
}

/* adds add to the work's scale, keeping all three the same */
static inline void scale_add(WORK *w, float add)
{
    w->scale.x += add;
    w->scale.y = w->scale.x;
    w->scale.z = w->scale.x;
}

/* takes sub from the work's scale, keeping all three the same */
static inline void scale_sub(WORK *w, float sub)
{
    w->scale.x -= sub;
    w->scale.y = w->scale.x;
    w->scale.z = w->scale.x;
}

/* counts the work's timer up: true when it reaches round_time in the round call (type 0), time in the others */
static inline int demo_timer(WORK *w, unsigned short round_time, unsigned short time)
{
    unsigned short end;

    if (w->type == 0) {
        end = round_time;
    } else {
        end = time;
    }
    return ++w->timer0 == end;
}

/* the round call, or the final round's when either fighter can win the match with it */
void round_set(void)
{
    PLW *p1 = &player_work[0];
    PLW *p2 = &player_work[1];
    char max;

#ifdef TARGET_PS2
    if (Sys->cs_mode_flag == HOME_TRAINING) {
#else
    if (Sys->cs_mode_flag == HOME_SURVIVAL) {
#endif
        demo_com_set(2);
        return;
    }
    if (Sys->fix_mode == 1) {
        max = 0;
    }
    if (Sys->fix_mode == 3) {
        max = 1;
    }
    if (Sys->fix_mode == 5) {
        max = 2;
    }
    if (p1->now_pl_seq == max && p2->now_pl_seq == max) {
        demo_com_set(1);
    } else if (Sys->round == Sys->fix_mode - 1) {
        demo_com_set(1);
    } else {
        demo_com_set(0);
    }
}

/* the call at a round's end, by how it ended */
void result_set(char type)
{
    if (Sys->akebono_type) {
        if (type == 1) {
            demo_com_set(10);
        }
    } else {
        switch (type) {
        case 0:
            demo_com_set(9);
            break;
        case 1:
            demo_com_set(10);
            break;
        case 2:
            demo_com_set(4);
            break;
        case 3:
            demo_com_set(3);
            break;
        }
    }
}

/* the finishing move's title */
void akebono_set(void)
{
    switch (Sys->akebono_type) {
    case 0:
        break;
    case 2:
        ak_com_set(2);
        break;
    case 3:
        ak_com_set(0);
        break;
    case 4:
        ef_ing_akebono_set();
        break;
    case 1:
        switch (player_work[Sys->win_player].gauge_type) {
        case 0:
            ak_com_set(0);
            break;
        case 1:
            ak_com_set(3);
            break;
        case 2:
            ak_com_set(1);
            break;
        case 3:
            demo_com_set(9);
            break;
        case 4:
            demo_com_set(9);
            break;
        case 5:
            ak_com_set(8);
            break;
        }
        break;
    }
}

/* the message once the match is won: by which side won, and whether a player or the computer */
static void result_sub(void)
{
    PLW *p1;

    if (Sys->win_player >= 0 && Sys->stage_clr_flag) {
        p1 = &player_work[0];
        switch (player_work[0].pl_enemy_flag + player_work[1].pl_enemy_flag) {
        case 0:
        case 2:
            if (p1->win_flag == 1) {
                demo_com_set(7);
            } else {
                demo_com_set(8);
            }
            break;
        case 1:
            if (p1->win_flag == 1) {
                if (p1->pl_enemy_flag) {
                    demo_com_set(6);
                } else {
                    demo_com_set(5);
                }
            } else if (p1->pl_enemy_flag) {
                demo_com_set(5);
            } else {
                demo_com_set(6);
            }
            break;
        }
    }
}

void demo_com_set(unsigned char no)
{
    WORK *w;
    DEMO_TBL *tbl = demo_tbl[no];
    short i, j;

    for (i = 0; i < demo_max[no]; tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 6, 1))) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = no;
            w->type0 = j;
            w->model_id = tbl->mdl + j;
            w->draw_type = 16;
            w->obj = pit_mdlw_ptr[1];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
    if (demo_snd[no][0]) {
        CpSnd_na_vo_Req(demo_snd[no][0], 8);
    }
    if (demo_snd[no][1]) {
        CpSnd_na_vo_Req(demo_snd[no][1], 8);
    }
}

/* no's bit 7 mirrors the title */
void ak_com_set(unsigned char no)
{
    WORK *w;
    DEMO_TBL *tbl;
    short i, j;
    unsigned char dir;

    if (no & 0x80) {
        dir = 0x80;
    } else {
        dir = 0;
    }
    no &= 0x7F;
    tbl = ak_tbl[no];
    for (i = 0; i < ak_max[no]; tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 5, 0))) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = no;
            w->type0 = i;
            if (tbl->mdl < 0) {
                w->draw_type = 0x40420;
            } else {
                w->model_id = tbl->mdl + j;
                w->draw_type = 16;
            }
            w->obj = pit_mdlw_ptr[1];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
            w->dir = dir;
        }
    }
    if (no < 4 || no == 8) {
        demo_com_set(11);
    }
}

static void dm00_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (!w->type) {
            if (++w->timer0 == 85) {
                w->routine_0++;
                w->in_screen = 1;
                w->pos.y = 57.5f;
                w->timer0 = 0;
                w->model_id = Sys->round + 10;
            }
        } else if (++w->timer0 == 55) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 57.5f;
            w->timer0 = 0;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 == 8) {
                scale_set(w, 1.25f);
                w->routine_1++;
            } else {
                scale_add(w, 0.03125f);
            }
            break;
        case 1:
            if (!Sys->game_demo_flag) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm00_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 33) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 57.5f;
            w->timer0 = 35;
            w->routine_1 = 0;
            w->model_id = Sys->round;
            CpSnd_na_vo_Req(Sys->round + 0x82, 8);
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
            }
            break;
        case 1:
            if (++w->timer0 < 20) {
                scale_sub(w, 0.02f);
            } else {
                w->routine_1++;
                w->timer0 = 0;
            }
            break;
        case 2:
            if (!Sys->game_demo_flag) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm00_02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[2][10] = {
            { 10, 11, 11, 12, 13 },
            { 8, 9, 10, 10, 11, 12, 12, 13, 14, 15 },
        };
        unsigned short end_tbl[3] = { 68, 39, 41 };

        if (++w->timer0 == tim_tbl[w->type & 1][w->type0]) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 57.5f;
            w->timer0 = end_tbl[w->type] - tim_tbl[w->type & 1][w->type0];
            w->routine_1 = 0;
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
            }
            break;
        case 1:
            if (++w->timer0 < 20) {
                scale_sub(w, 0.02f);
            } else {
                w->routine_1++;
                w->timer0 = 0;
            }
            break;
        case 2:
            if (!Sys->game_demo_flag) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm00_03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.x = -348.0f;
        w->pos.y = 57.5f;
        break;
    case 1:
        w->pos.x += 37.77f;
        if (++w->timer0 > 26) {
            Push_work(w);
        }
        break;
    }
}

static void dm00_04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 25) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
            w->pos.x = 153.0f;
            w->pos.y = 237.0f;
        }
        break;
    case 1:
        w->pos.x -= 7.18f;
        w->pos.y -= 33.75f;
        if (++w->timer0 > 22) {
            Push_work(w);
        }
        break;
    }
}

static void dm00_05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (demo_timer(w, 87, 57)) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
        }
        break;
    case 1:
        if (!Sys->game_demo_flag) {
            Push_work(w);
        }
        break;
    }
}

static void dm00_06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (demo_timer(w, 69, 41)) {
            w->routine_0++;
            w->in_screen = 1;
            scale_set(w, 10.0f);
            w->timer0 = 24;
            CpSnd_na_vo_Req(0x81, 8);
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.0f);
                w->routine_1++;
            } else {
                scale_sub(w, 0.375f);
            }
            break;
        case 1:
            if (!Sys->game_demo_flag) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm00_07_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (demo_timer(w, 93, 63)) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
        }
        break;
    case 1:
        if (!Sys->game_demo_flag) {
            Push_work(w);
        }
        break;
    }
}

static void dm03_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 20) {
            w->routine_0++;
            w->in_screen = 1;
            scale_set(w, 0.6f);
            w->pos.y = 20.0f;
            w->timer0 = 10;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.0f);
                w->routine_1++;
                if (w->type == 3) {
                    w->timer0 = 30;
                } else {
                    w->timer0 = 60;
                }
            } else {
                scale_add(w, 0.04f);
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm03_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[3][8] = {
            { 9, 9, 10, 11, 12, 12, 13, 14 },
            { 9, 10, 11, 12, 13, 13, 13, 13 },
            { 10, 10, 11, 12, 12, 13, 13, 13 },
        };
        unsigned char row;

        if (w->type == 3) {
            row = 0;
        }
        if (w->type == 4) {
            row = 0;
        }
        if (w->type == 5) {
            row = 1;
        }
        if (w->type == 6) {
            row = 2;
        }
        if (++w->timer0 == tim_tbl[row][w->type0]) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 20.0f;
            w->timer0 = 30 - tim_tbl[row][w->type0];
        }
        break;
    }
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        }
        break;
    }
}

static void dm03_02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.x = -348.0f;
        w->pos.y = 20.0f;
        break;
    case 1:
        if (++w->timer0 == 26) {
            Push_work(w);
        } else {
            w->pos.x += 37.76f;
        }
        break;
    }
}

static void dm03_03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 30) {
            w->routine_0++;
            w->in_screen = 1;
            if (w->type == 3) {
                w->timer0 = 40;
            } else {
                w->timer0 = 60;
            }
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
            if (w->type == 3) {
                result_sub();
            }
        }
        break;
    }
}

static void dm07_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 30) {
            w->routine_0++;
            w->in_screen = 1;
            scale_set(w, 0.6f);
            w->pos.y = 20.0f;
            w->timer0 = 10;
            if (w->type == 7) {
                w->model_id = 98;
            } else {
                w->model_id = 100;
            }
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.0f);
                w->routine_1++;
                w->timer0 = 60;
            } else {
                scale_add(w, 0.04f);
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm07_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[4] = { 10, 23, 23, 24 };

        if (++w->timer0 == tim_tbl[w->type0]) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 20.0f;
            w->timer0 = 40 - tim_tbl[w->type0];
            if (w->type0 == 0) {
                if (w->type == 7) {
                    w->model_id = 92;
                } else {
                    w->model_id = 93;
                }
            }
        }
        break;
    }
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        }
        break;
    }
}

static void dm07_02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.y = 237.0f;
        break;
    case 1:
        if (++w->timer0 == 23) {
            Push_work(w);
        } else {
            w->pos.x -= 6.847f;
            w->pos.y -= 32.282f;
        }
        break;
    }
}

static void dm07_03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 12) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = -348.0f;
            w->pos.y = 20.0f;
            w->timer0 = 0;
        }
        break;
    case 1:
        if (++w->timer0 == 26) {
            Push_work(w);
        } else {
            w->pos.x += 37.76f;
        }
        break;
    }
}

static void dm07_04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 40) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 20.0f;
            w->timer0 = 60;
            if (w->type == 7) {
                w->model_id = 99;
            } else {
                w->model_id = 101;
            }
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        }
        break;
    }
}

static void dm09_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 31) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 6;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.429f);
                w->routine_1++;
                w->timer0 = 60;
            } else {
                scale_add(w, 0.0715f);
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm09_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[2] = { 13, 19 };
        unsigned short time = tim_tbl[w->type0 & 1];

        if (++w->timer0 == time) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 26 - time;
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0: {
            float spd_tbl[2][2] = { { 0.136f, 2.09f }, { -0.272f, -1.636f } };
            unsigned char side = w->type0 & 1;

            if (--w->timer0 == 0) {
                w->routine_1++;
                w->timer0 = 11;
                w->speed.x = spd_tbl[side][0];
                w->speed.y = spd_tbl[side][1];
            }
            break;
        }
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            } else {
                scale_add(w, 0.018f);
                w->pos.x += w->speed.x;
                w->pos.y += w->speed.y;
            }
            break;
        }
        break;
    }
}

static void dm09_02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[2] = { 1, 5 };
        float start_tbl[2][2] = { { -97.5f, -237.5f }, { 97.0f, 237.0f } };
        float spd_tbl[2][2] = { { 6.916f, 32.6f }, { -6.933f, -32.6f } };
        int side = w->type0 & 1;

        if (++w->timer0 == tim_tbl[side]) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 32;
            w->pos.x = start_tbl[side][0];
            w->pos.y = start_tbl[side][1];
            w->speed.x = spd_tbl[side][0];
            w->speed.y = spd_tbl[side][1];
        }
        break;
    }
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        } else {
            w->pos.x += w->speed.x;
            w->pos.y += w->speed.y;
        }
        break;
    }
}

static void dm09_03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 37) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 60;
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
            result_sub();
        }
        break;
    }
}

static void dm10_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 42) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 104.0f;
            w->timer0 = 8;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.25f);
                w->routine_1++;
                w->timer0 = 60;
            } else {
                scale_add(w, 0.03125f);
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm10_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[6] = { 13, 14, 15, 16, 17, 18 };

        if (++w->timer0 == tim_tbl[w->type0]) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.y = 104.0f;
            w->timer0 = 37 - tim_tbl[w->type0];
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
            }
            break;
        case 1:
            if (++w->timer0 == 13) {
                Push_work(w);
            } else {
                scale_sub(w, 0.0307f);
            }
            break;
        }
        break;
    }
}

static void dm10_02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.x = -348.0f;
        w->pos.y = 104.0f;
        break;
    case 1:
        if (++w->timer0 == 26) {
            Push_work(w);
        } else {
            w->pos.x += 37.76f;
        }
        break;
    }
}

static void dm10_03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 42) {
            w->routine_0++;
            w->in_screen = 1;
            scale_set(w, 0.6f);
            w->timer0 = 8;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.0f);
                w->routine_1++;
                w->timer0 = 60;
            } else {
                scale_add(w, 0.005f);
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm10_04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 37) {
            w->routine_0++;
            w->in_screen = 1;
            scale_set(w, 0.6f);
            w->timer0 = 13;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.0f);
                w->routine_1++;
                w->timer0 = 60;
            } else {
                scale_add(w, 0.03076f);
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void dm10_05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 50) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 60;
        }
        break;
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        }
        break;
    }
}

static void dm12_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        scale_set(w, 0.4f);
        w->timer0 = 8;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                scale_set(w, 1.0f);
                w->routine_1++;
                w->timer0 = 60;
            } else {
                scale_add(w, 0.075f);
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void ak00_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        switch (w->routine_1) {
        case 0: {
            unsigned short tim_tbl[3] = { 25, 25, 50 };
            float scl_tbl[3] = { 0.06f, 0.06f, 0.07f };

            if (++w->timer0 == tim_tbl[w->timer1]) {
                if (w->timer1 == 2) {
                    w->routine_1++;
                    w->timer0 = 60;
                } else {
                    w->timer0 = 0;
                    w->timer1 = (w->timer1 + 1) % 3;
                    w->scale = scale_tbl;
                }
            } else {
                scale_add(w, scl_tbl[w->timer1]);
            }
            break;
        }
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            } else if (!Sys->akebono_timer) {
                Sys->akebono_timer = 1;
            }
            break;
        }
        break;
    }
}

static void ak01_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        scale_set(w, 0.6f);
        break;
    case 1:
        switch (w->routine_1) {
        case 0: {
            unsigned short tim_tbl[3] = { 10, 70, 20 };
            float scl_tbl[3] = { 0.04f, 0.0f, 0.1f };

            if (++w->timer0 == tim_tbl[w->timer1]) {
                if (w->timer1 == 2) {
                    w->routine_1++;
                    w->timer0 = 60;
                } else {
                    w->timer0 = 0;
                    w->timer1 = (w->timer1 + 1) % 3;
                    w->scale = scale_tbl;
                }
            } else {
                scale_add(w, scl_tbl[w->timer1]);
            }
            break;
        }
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            } else if (!Sys->akebono_timer) {
                Sys->akebono_timer = 1;
            }
            break;
        }
        break;
    }
}

static void ak01_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 80) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.z += 0.01f;
            w->argb.a = 0.0f;
            w->argb.r = 0.0f;
            w->argb.g = 0.0f;
            w->argb.b = 0.0f;
            w->timer0 = 20;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
                w->timer0 = 60;
            } else {
                w->argb.a += 0.05f;
                w->argb.r = w->argb.a;
                w->argb.g = w->argb.a;
                w->argb.b = w->argb.a;
            }
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            } else if (!Sys->akebono_timer) {
                Sys->akebono_timer = 1;
            }
            break;
        }
        break;
    }
}

static void ak02_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->pos.z = -0.15f + pos_tbl.z;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            ak02_00_m00(w);
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            } else if (!Sys->akebono_timer) {
                Sys->akebono_timer = 1;
            }
            break;
        }
        break;
    }
}

static void ak02_00_m00(WORK *w)
{
    unsigned short tim_tbl[3] = { 30, 30, 30 };
    float scl_tbl[3] = { 1.0f, 0.0f, 1.0f };
    float spd_tbl[3] = { 0.05f, 0.033f, 0.05f };
    float psz_tbl[3] = { -0.15f, -0.05f, -0.05f };

    if (++w->timer0 == tim_tbl[w->timer1]) {
        if (w->timer1 == 2) {
            w->routine_1++;
            w->timer0 = 90;
        } else {
            w->timer0 = 0;
            w->timer1 = (w->timer1 + 1) % 3;
            w->scale.x = scl_tbl[w->timer1];
            w->scale.y = scl_tbl[w->timer1];
            w->scale.z = scl_tbl[w->timer1];
            w->pos.z = pos_tbl.z + psz_tbl[w->timer1];
        }
    } else {
        scale_add(w, spd_tbl[w->timer1]);
    }
}

static void ak02_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        scale_set(w, 0.0f);
        w->pos.z = -0.1f + pos_tbl.z;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            ak02_01_m00(w);
            break;
        case 1:
            if (--w->timer0 == 0) {
                Push_work(w);
            } else if (!Sys->akebono_timer) {
                Sys->akebono_timer = 1;
            }
            break;
        }
        break;
    }
}

static void ak02_01_m00(WORK *w)
{
    unsigned short tim_tbl[4] = { 30, 30, 30, 30 };
    float scl_tbl[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
    float spd_tbl[4] = { 0.033f, 0.05f, 0.033f, 0.05f };
    float psz_tbl[4] = { -0.1f, -0.1f, 0.0f, 0.0f };

    if (++w->timer0 == tim_tbl[w->timer1]) {
        if (w->timer1 == 3) {
            w->routine_1++;
            w->timer0 = 60;
        } else {
            w->timer0 = 0;
            w->timer1 = (w->timer1 + 1) % 4;
            w->scale.x = scl_tbl[w->timer1];
            w->scale.y = scl_tbl[w->timer1];
            w->scale.z = scl_tbl[w->timer1];
            w->pos.z = pos_tbl.z + psz_tbl[w->timer1];
        }
    } else {
        scale_add(w, spd_tbl[w->timer1]);
    }
}

static void ak03_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type = 0x430;
        w->scale.x = 0.3f;
        w->scale.y = 0.3f;
        w->argb.r = 0.0f;
        w->argb.g = 0.0f;
        w->argb.b = 0.0f;
        w->argb.a = 0.0f;
        if (w->dir) {
            w->draw_type |= 4;
            w->ang.y = 180.0f;
        }
        if (w->type == 7) {
            w->pos.y = -240.0f;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            ak03_00_m00(w);
            break;
        case 1:
            break;
        }
        break;
    }
    if (!Sys->special_req) {
        Push_work(w);
    }
}

static void ak03_00_m00(WORK *w)
{
    if (++w->timer0 == 60) {
        w->routine_1++;
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->argb.r = 1.0f;
        w->argb.g = 1.0f;
        w->argb.b = 1.0f;
        w->argb.a = 1.0f;
    } else {
        w->scale.x += 0.0117f;
        w->scale.y = w->scale.x;
        w->argb.r += 0.0167f;
        w->argb.g = w->argb.r;
        w->argb.b = w->argb.r;
        w->argb.a = w->argb.r;
    }
}

static void ak03_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->draw_type = 0x4010;
        w->u = 0.0f;
        w->v = 0.0f;
        if (w->dir) {
            w->draw_type |= 4;
            w->ang.y = 180.0f;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (w->type == 7) {
                w->u -= 0.032f;
                if (w->u < 0.0f) {
                    w->u = 1.0f;
                }
            } else {
                w->u += 0.032f;
                if (w->u > 1.0f) {
                    w->u = 0.0f;
                }
            }
            break;
        case 1:
            break;
        }
        break;
    }
    if (!Sys->special_req) {
        Push_work(w);
    }
}

static void ak04_00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[2] = { 40, 60 };

        if (++w->timer0 == tim_tbl[w->type0]) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
        }
        break;
    }
    case 1:
        if (++w->timer0 == 40) {
            Push_work(w);
        } else {
            scale_add(w, 1.0f);
        }
        break;
    }
}

static void ak04_01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            w->timer0++;
            w->turnang = DEG_ANG(w->timer0 * 6);
            if (w->timer0 == 60) {
                w->routine_1++;
                w->timer0 = 0;
            }
            break;
        case 1:
            w->timer0++;
            w->turnang = DEG_ANG(w->timer0 * 9);
            if (w->timer0 == 40) {
                if (Sys->akebono_timer) {
                    Sys->akebono_timer = 1;
                }
                Push_work(w);
            } else {
                scale_add(w, 0.175f);
            }
            break;
        }
        break;
    }
}
