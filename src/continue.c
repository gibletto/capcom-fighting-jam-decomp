/* The continue screen: the countdown to continue a lost match, and the game over that follows when nobody does. */
#include "adxsub.h"
#include "camera.h"
#include "continue.h"
#include "draw.h"
#include "game.h"
#include "light.h"
#include "loader.h"
#include "main.h"
#include "player.h"
#include "q_sound.h"
#include "screen.h"
#include "scrdisp.h"
#include "sel.h"
#include "sound.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

/* one of the screen's pieces: each of its max works runs mov and shows model mdl + its number */
typedef struct {
    void *mov;
    unsigned char max;
    unsigned char mdl;
} CONT_TBL;

static void continue_init(void);
static void continue_move(void);
static void continue_exit(void);
static void continue_cont(void);
static void continue_load(void);
static void cont_set_init(void);
static void cont00_move(WORK *w);
static void cont01_move(WORK *w);
static void cont02_move(WORK *w);
static void cont03_move(WORK *w);
static void cont03_i(WORK *w);
static void cont03_m00(WORK *w);
static inline void cont03_m01(WORK *w);
static void cont04_move(WORK *w);
static void cont05_move(WORK *w);
static void cont06_move(WORK *w);
static void cont06_i(WORK *w);
static void cont08_move(WORK *w);
static void cont08_i(WORK *w);
static void cont09_move(WORK *w);
static void cont09_i(WORK *w);
static void cont10_move(WORK *w);
static void cont10_i(WORK *w);
static void cont10_m00(WORK *w);
static void cont11_move(WORK *w);
static void cont12_move(WORK *w);
static void cont12_i(WORK *w);
static void cont12_m00(WORK *w);

/* name entry's letters, by their place on the entry screen */
unsigned char name_cnv_tbl[72] = {
    0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
    0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34,
    0x4F, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x60,
    0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6C, 0x6D, 0x6E, 0x6B, 0x6A, 0x67, 0x6F, 0x6F, 0x6F,
};
short cont_cnt;
char cont_flag;
char name_flag;
char over_flag;

/* the player the countdown is for: player 1 or 2, or whichever has more time left when both are counting */
static inline unsigned char cont_player(void)
{
    if (Sys->cont_condition == 3) {
        if (player_work[0].pl_cnt0 > player_work[1].pl_cnt0) {
            return 0;
        }
        return 1;
    }
    return Sys->cont_condition - 1;
}

void ContinueMainMove(void)
{
    static void (*continue_main_jmp[5])(void) = {
        continue_init, continue_move, continue_exit, continue_cont, continue_load,
    };

    continue_main_jmp[Sys->r_no_3]();
    Work_move(5);
    Work_move(6);
    GameTransSet(draw_dm00);
}

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };
static CONT_TBL cont_tbl00[16] = {
    { cont02_move, 2, 1 },   { cont03_move, 2, 10 },  { cont04_move, 1, 7 },   { cont00_move, 2, 5 },
    { cont05_move, 1, 20 },  { cont06_move, 2, 3 },   { cont01_move, 1, 0 },   { cont04_move, 1, 9 },
    { cont04_move, 1, 8 },   { cont08_move, 1, 31 },  { cont08_move, 1, 21 },  { cont08_move, 1, 41 },
    { cont10_move, 4, 43 },  { cont09_move, 1, 42 },  { cont12_move, 8, 113 }, { cont11_move, 1, 112 },
};

static void continue_init(void)
{
    if (load_busy_ck()) {
        return;
    }
    if (!Sys->vs_flag) {
        Sys->r_no_3++;
        cont_flag = 1;
    } else {
        Sys->r_no_3 = 2;
        cont_flag = 0;
    }
    Sys->no_attend_flag = 0;
    Work_init_all();
    back_mdl_init(1);
    cont_set_init();
    if (Sys->cont_condition) {
        CpSnd_na_vo_Req(0x8E, 8);
        CpSnd_stream_play(4);
    }
}

static void continue_load(void)
{
    if (load_busy_ck()) {
        return;
    }
    if (!Sys->vs_flag) {
        Sys->r_no_3 = 1;
        cont_flag = 1;
    } else {
        Sys->r_no_3 = 2;
        cont_flag = 0;
    }
    Sys->no_attend_flag = 0;
    Texture_Init();
    Work_init_all();
    load_req_kill();
    camera_init(0);
    bg_set(0);
    light_set(0);
    con_load_model();
    sdContVoiceLoadN();
    back_mdl_init(1);
    cont_set_init();
    if (Sys->cont_condition) {
        CpSnd_na_vo_Req(0x8E, 8);
        CpSnd_stream_play(4);
    }
#if !defined(TARGET_JP) && !defined(TARGET_EU)
    if (Sys->easy_continue) {
        Sys->stg_load_flag = 1;
        load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
    }
#endif
}

static void continue_move(void)
{
    int pno;

    if (!Sys->cont_condition) {
        Sys->r_no_3++;
        cont_cnt = 80;
        Sys->name_entry_off = 1;
        Sys->no_attend_flag = 1;
    } else if (Sys->cont_condition == 3) {
        if (player_work[0].pl_cnt0 > player_work[1].pl_cnt0) {
            pno = 0;
        } else {
            pno = 1;
        }
    } else {
        pno = Sys->cont_condition - 1;
    }
    if (Sys->sanka_flag) {
        Sys->r_no_3 = 3;
        cont_cnt = 80;
        Sys->no_attend_flag = 1;
        sdStreamStopN();
    }
    if (Sys->cont_condition) {
        if ((Sys->continue_timer = player_work[pno].pl_cnt0 - 1) <= 0) {
            Sys->continue_timer = 0;
        }
    }
}

static void continue_exit(void)
{
    cont_cnt--;
    if (cont_cnt > 0) {
        return;
    }
    Sys->r_no_2 = 5;
    Sys->r_no_3 = 1;
    Sys->r_no_7 = 0;
    Sys->r_no_6 = 0;
    Sys->r_no_5 = 0;
    Sys->r_no_4 = 0;
    Sys->no_attend_flag = 1;
    Sys->name_entry_off = 1;
}

static void continue_cont(void)
{
    cont_cnt--;
    if (cont_cnt > 0) {
        return;
    }
    if (!Sys->easy_continue) {
        Sys->r_no_2 = 0;
        Sys->r_no_3 = 0;
        Sys->r_no_4 = 0;
        Sys->r_no_3 = 0;
        Sys->r_no_5 = 0;
        Sys->r_no_6 = 0;
        Sys->r_no_7 = 0;
        Sys->name_entry_off = 0;
    } else if (!(Sys->entry_buff & Sys->sanka_flag)) {
        Sys->r_no_2 = 0;
        Sys->r_no_3 = 0;
        Sys->r_no_4 = 0;
        Sys->r_no_3 = 0;
        Sys->r_no_5 = 0;
        Sys->r_no_6 = 0;
        Sys->r_no_7 = 0;
        Sys->name_entry_off = 0;
    } else {
        Sys->r_no_2 = 2;
        Sys->r_no_3 = 0;
        Sys->r_no_4 = 0;
        Sys->r_no_3 = 0;
        Sys->r_no_5 = 0;
        Sys->r_no_6 = 0;
        Sys->r_no_7 = 0;
        Sys->name_entry_off = 0;
        Sys->slow_busy_flag = 0;
        Sys->akebono_timer = 0;
        Sys->here_busy_flag = 0;
        Sys->here_r_no = 0;
        Sys->game_play_time = 0;
        Sys->cpu_here_flag = 0;
        Sys->boss_mode_flag = 0;
        player_work[0].now_pl_seq = 0;
        player_work[1].now_pl_seq = 0;
        player_work[0].pl_type_buff = player_work[0].keep_pl_type[0];
        player_work[1].pl_type_buff = player_work[1].keep_pl_type[0];
        Sys->entry_flag |= Sys->sanka_flag;
        Sys->sanka_flag = 0;
        Sys->here_busy_flag = 0;
        if (!Sys->cs_mode_flag) {
            Sys->nando1 = Sys->nando0;
        }
        if (Sys->entry_flag != 3) {
            next_stage_set(&player_work[1 - ((Sys->entry_flag & 1) != 0)]);
        }
        screen_fade_set(0xFF000000, 30, 6);
#if defined(TARGET_JP) || defined(TARGET_EU)
        Sys->stg_load_flag = 1; /* the stage's textures load once the continue is taken */
        load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
#endif
    }
}

void gameover_set(void)
{
    back_mdl_init(1);
    cont_set_init();
}

static void cont_set_init(void)
{
    WORK *w;
    CONT_TBL *tbl = cont_tbl00;
    short i, j;

    for (i = 0; i < sizeof(cont_tbl00) / sizeof(cont_tbl00[0]); tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 5, 1))) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = j;
            w->model_id = tbl->mdl + j;
            w->draw_type = 16;
            w->obj = win_mdlw_ptr[2];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
}

static void cont00_move(WORK *w)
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

static void cont01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (Sys->r_no_3 == 2 || name_flag || over_flag) {
            Push_work(w);
        } else {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = -333.0f;
            w->pos.y = 103.0f;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 == 40) {
                w->routine_1++;
            } else {
                w->pos.x += 26.075f;
            }
            break;
        case 1:
            if (name_flag) {
                w->routine_1++;
            }
            if (over_flag) {
                Push_work(w);
            }
            break;
        case 2:
            if (++w->timer0 == 70) {
                w->routine_1++;
                w->pos.x = -333.0f;
            }
            break;
        case 3:
            if (++w->timer0 == 110) {
                Push_work(w);
            } else {
                w->pos.x += 26.075f;
            }
            break;
        }
        break;
    }
}

static void cont02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        unsigned short tim_tbl[2] = { 14, 17 };

        if (Sys->r_no_3 == 2) {
            Push_work(w);
        } else if (++w->timer0 == tim_tbl[w->type]) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0:
            if (name_flag) {
                w->routine_1 = 1;
            }
            if (over_flag) {
                w->routine_1 = 2;
            }
            break;
        case 1: {
            unsigned short tim_tbl[2] = { 30, 50 };

            if (++w->timer0 == tim_tbl[w->type]) {
                Push_work(w);
            } else {
                w->pos.x -= 12.666f;
            }
            break;
        }
        case 2:
            if (++w->timer0 == 50) {
                Push_work(w);
            } else {
                w->pos.x += 13.66f;
            }
            break;
        }
        break;
    }
}

static void cont03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        cont03_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            cont03_m00(w);
            break;
        case 1:
            cont03_m01(w);
            break;
        case 2:
            if (++w->timer0 == 50) {
                Push_work(w);
            } else {
                w->pos.x -= 12.2f;
            }
            break;
        }
        break;
    }
}

static void cont03_i(WORK *w)
{
    unsigned short tim_tbl[2] = { 64, 67 };
    float pos_tbl[2] = { 4.0f, 73.0f };
    short mdl_tbl[2] = { 10, 19 };

    if (Sys->r_no_3 == 2) {
        Push_work(w);
        return;
    }
    if (++w->timer0 == tim_tbl[w->type]) {
        w->routine_0++;
        w->in_screen = 1;
        w->model_id = mdl_tbl[w->type];
        w->pos.x = pos_tbl[w->type];
        w->pl_type = cont_player();
        w->timer0 = 0;
        if (!w->type) {
            if (w->pl_type < 0) {
                Push_work(w);
            } else if ((player_work[w->pl_type].pl_cnt0 - 1) / 10 == 0) {
                Push_work(w);
            }
        } else {
            CpSnd_na_vo_Req(0x90, 8);
        }
    }
}

static void cont03_m00(WORK *w)
{
    if (w->type) {
        if (w->pl_type < 0) {
            w->model_id = 19;
        } else if (over_flag || name_flag || player_work[w->pl_type].pl_cnt0 - 1 < 0) {
            w->model_id = 10;
        } else if (player_work[w->pl_type].pl_r_no_0 != 1) {
            w->model_id = (player_work[w->pl_type].pl_cnt0 - 1) % 10 + 10;
        }
    } else {
        if (w->pl_type < 0) {
            Push_work(w);
            return;
        }
        w->model_id = (player_work[w->pl_type].pl_cnt0 - 1) / 10 + 10;
        if (w->model_id == 10) {
            Push_work(w);
            return;
        }
    }
    if (name_flag) {
        w->routine_1 = 1;
    }
    if (over_flag) {
        w->routine_1 = 2;
    }
}

static inline void cont03_m01(WORK *w)
{
    unsigned short tim_tbl[2] = { 64, 67 };

    if (++w->timer0 == tim_tbl[w->type]) {
        Push_work(w);
    }
}

static void cont04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0: {
        float pos_tbl[3] = { 580.0f, -517.0f, -517.0f };

        if (over_flag) {
            Push_work(w);
        } else if (++w->timer0 == 40) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = pos_tbl[w->model_id - 7];
        }
        break;
    }
    case 1:
        switch (w->routine_1) {
        case 0: {
            float spd_tbl[3] = { -19.333f, 17.233f, 17.233f };

            if (++w->timer0 == 70) {
                w->pos.x = 0.0f;
                w->routine_1++;
                w->timer0 = 0;
            } else {
                w->pos.x += spd_tbl[w->model_id - 7];
            }
            break;
        }
        case 1:
            if (over_flag) {
                w->routine_1++;
            }
            break;
        case 2: {
            float spd_tbl[3] = { 13.66f, -13.66f, -13.66f };

            if (++w->timer0 == 50) {
                Push_work(w);
            } else {
                w->pos.x += spd_tbl[w->model_id - 7];
            }
            break;
        }
        }
        break;
    }
}

static void cont05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (Sys->r_no_3 == 2) {
            Push_work(w);
        } else if (++w->timer0 == 40) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = -341.5f;
            w->pos.y = -7.0f;
            w->timer0 = 60;
            w->pl_type = cont_player();
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                if (w->pl_type < 0) {
                    Push_work(w);
                } else {
                    w->routine_1++;
                }
            } else {
                w->pos.x += 17.958f;
            }
            break;
        case 1:
            if (player_work[w->pl_type].pl_cnt1 == 24) {
                w->routine_1 = 0;
                w->timer0 = 60;
                w->pos.x = -341.5f;
            }
            if (name_flag | over_flag) {
                Push_work(w);
            }
            break;
        }
        break;
    }
}

static void cont06_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        cont06_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (over_flag) {
                w->routine_1++;
            }
            break;
        case 1:
            if (++w->timer0 == 50) {
                Push_work(w);
            } else {
                w->pos.x += 13.66f;
            }
            break;
        }
        break;
    }
}

static void cont06_i(WORK *w)
{
    unsigned short tim_tbl[2][2] = { { 13, 16 }, { 42, 46 } };
    unsigned char type;

    if (over_flag) {
        Push_work(w);
    } else if (name_flag) {
        type = cont_flag ? 1 : 0;
        if (++w->timer0 == tim_tbl[type][w->type]) {
            w->routine_0++;
            w->in_screen = 1;
            w->timer0 = 0;
            if (!w->type) {
                CpSnd_stream_play(5);
            }
        }
    }
}

static void cont08_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        cont08_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                w->routine_1++;
                w->pos.x = 0.0f;
            } else if (w->model_id == 121) {
                w->pos.x -= 16.666f;
            } else {
                w->pos.x -= 14.666f;
            }
            break;
        case 1:
            if (over_flag) {
                w->routine_1++;
            } else if (w->timer1 < 41) {
                w->model_id = w->timer1 + player_work[name_flag - 1].pl_disp_rank;
            }
            break;
        case 2:
            if (++w->timer0 == 50) {
                Push_work(w);
            } else {
                w->pos.x -= 13.66f;
            }
            break;
        }
        break;
    }
}

static void cont08_i(WORK *w)
{
    unsigned short tim_tbl[2] = { 11, 40 };
    unsigned char type;

    if (over_flag) {
        Push_work(w);
    } else if (name_flag) {
        type = cont_flag ? 1 : 0;
        if (++w->timer0 == tim_tbl[type]) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = 440.0f;
            w->timer0 = 30;
            w->timer1 = w->model_id;
            if (w->model_id < 41) {
                w->model_id += player_work[name_flag - 1].pl_disp_rank;
            } else if (w->model_id == 41 && Sys->demo_loop_cnt) {
                w->model_id = 121;
                w->pos.x = 500.0f;
            }
        }
    }
}

static void cont09_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        cont09_i(w);
        break;
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        } else {
            w->pos.x += 17.9f;
        }
        break;
    }
}

static void cont09_i(WORK *w)
{
    unsigned short tim_tbl[2] = { 6, 40 };
    unsigned char type;

    if (over_flag) {
        Push_work(w);
    } else if (name_flag) {
        type = cont_flag ? 1 : 0;
        if (++w->timer0 == tim_tbl[type]) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = -341.5f;
            w->pos.y = -7.0f;
            w->timer0 = 60;
        }
    }
}

static void cont10_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        cont10_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            cont10_m00(w);
            break;
        case 1:
            if (++w->timer0 == 50) {
                Push_work(w);
            } else {
                w->pos.x -= 13.66f;
            }
            break;
        }
        break;
    }
}

static void cont10_i(WORK *w)
{
    unsigned short tim_tbl[2][4] = { { 22, 28, 34, 39 }, { 61, 66, 70, 75 } };
    float pos_tbl[4] = { -100.0f, 13.0f, 126.0f, 239.0f };
    unsigned short mdl_tbl[4] = { 53, 103, 103, 103 };
    unsigned char type;

    if (over_flag) {
        Push_work(w);
    } else if (name_flag) {
        type = cont_flag ? 1 : 0;
        if (++w->timer0 == tim_tbl[type][w->type]) {
            w->routine_0++;
            if (w->type != 3) {
                w->in_screen = 1;
            }
            w->model_id = mdl_tbl[w->type];
            w->pos.x = pos_tbl[w->type];
            w->pos.y = -3.0f;
            w->timer0 = 0;
        }
    }
}

static void cont10_m00(WORK *w)
{
    PLW *pw;

    if (over_flag) {
        w->routine_1++;
        return;
    }
    pw = &player_work[name_flag - 1];
    if (pw->pl_r_no_2 == 5) {
        if (pw->pl_r_no_3) {
            w->src_mode = 0;
            w->dst_mode = 0;
        } else {
            w->src_mode = 1;
            w->dst_mode = 1;
        }
        if (pw->rank.name[w->type] == 60) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
            w->model_id = name_cnv_tbl[pw->rank.name[w->type]];
        }
    } else if (w->type != pw->pl_r_no_2 || pw->pl_r_no_3) {
        if (pw->rank.name[w->type] == 60) {
            w->in_screen = 0;
        } else {
            w->in_screen = 1;
            w->model_id = name_cnv_tbl[pw->rank.name[w->type]];
        }
    } else if (pw->rank.name[w->type] == 68) {
        w->in_screen = 0;
    } else {
        w->in_screen = 1;
        w->model_id = 103;
    }
}

static void cont11_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (over_flag != 0) {
            if (Sys->event_flag) {
                if (Sys->r_no_4 != 6 || Sys->cnt_0 > 78) {
                    break;
                }
            } else if (player_work[over_flag - 1].pl_r_no_0) {
                break;
            }
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = -340.0f;
            w->pos.y = -7.0f;
        }
        break;
    case 1:
        if (++w->timer0 == 60) {
            Push_work(w);
        } else {
            w->pos.x += 17.916f;
        }
        break;
    }
}

static void cont12_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        cont12_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            cont12_m00(w);
            break;
        case 1: {
            unsigned short tim_tbl[8] = { 47, 49, 52, 54, 56, 58, 59, 61 };

            if (++w->timer0 == tim_tbl[w->type]) {
                Push_work(w);
            }
            break;
        }
        }
        break;
    }
}

static void cont12_i(WORK *w)
{
    if (over_flag && ++w->timer0 == 30) {
        w->routine_0++;
        w->in_screen = 1;
        w->scale.x = 0.0f;
        w->scale.y = 0.0f;
        w->scale.z = 0.0f;
        w->pos.y = -7.0f;
        w->timer0 = 0;
        if (!w->type) {
            CpSnd_na_vo_Req(0x9A, 8);
            if (Sys->next_ending) {
                CpSnd_stream_play(0x13);
            } else {
                CpSnd_stream_play(6);
            }
        }
    }
}

static void cont12_m00(WORK *w)
{
    if (w->timer0 == 30) {
        if (Sys->event_flag) {
            if (Sys->r_no_4 != 6 || Sys->cnt_0 > 78) {
                return;
            }
        } else if (player_work[over_flag - 1].pl_r_no_0) {
            return;
        }
        w->routine_1++;
    } else if (++w->timer0 == 30) {
        w->scale.x = 1.0f;
        w->scale.y = 1.0f;
        w->scale.z = 1.0f;
    } else {
        w->scale.x += 0.0333f;
        w->scale.y = w->scale.x;
        w->scale.z = w->scale.x;
    }
}
