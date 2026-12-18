/* Joining in: a second player's HERE COMES A NEW CHALLENGER, in a fight (HereDemoMain) and on the select and win
   screens (HereDemoMain2). */
#include "adxsub.h"
#include "game.h"
#include "here.h"
#include "player.h"
#include "q_sound.h"
#include "scrdisp.h"
#include "screen.h"
#include "sound.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "work.h"

/* one of the screen's pieces: each of its max works runs mov and shows model mdl + its number */
typedef struct {
    void *mov;
    unsigned char max;
    unsigned char mdl;
} HERE_TBL;

static void here_demo00(void);
static void here_demo01(void);
static void here_demo02(void);
static void here_demo03(void);
static void here_demo05(void);
static void here2_demo00(void);
static void here2_demo01(void);
static void here2_demo02(void);
static void here2_demo03(void);
static void here2_demo05(void);
static void here_display_control_set(unsigned char type);
static void here00_move(WORK *w);
static void here01_move(WORK *w);
static void here02_move(WORK *w);
static void here03_move(WORK *w);

char quick_flag; /* the challenge came at an easy continue: here2_demo03 fades with fade type 6 */

void HereDemoMain(void)
{
    static void (*here_demo_jmp[5])(void) = {
        here_demo00, here_demo01, here_demo02, here_demo03, here_demo05,
    };

    reload_flag = 0;
    here_demo_jmp[Sys->here_r_no]();
}

static void here_demo00(void)
{
    Sys->here_r_no++;
    Sys->slow_busy_flag = 1;
    Sys->here_timer = 60;
    sdAllSoundOffN();
    CpSnd_stream_play(20);
}

static void here_demo01(void)
{
    sdAllSoundOffN();
    if (--Sys->here_timer == 0) {
        Sys->here_r_no++;
        Sys->here_timer = 62;
        if (pit_mdlw_ptr[1]->be_flag) {
            bg_set(0);
            Work_chain_init(0);
            Work_chain_init(1);
            Work_chain_init(2);
            Work_chain_init(3);
            Work_chain_init(4);
            Work_chain_init(5);
            Work_chain_init(6);
            Hitck_init();
            Player_work_init(0);
            Player_work_init(1);
            WorkStackClear();
            here_display_control_set(0);
        }
    }
}

static void here_demo02(void)
{
    if (--Sys->here_timer == 0) {
        Sys->here_r_no++;
        Sys->here_timer = 180;
    }
}

static void here_demo03(void)
{
    if (--Sys->here_timer == 0) {
        Sys->here_r_no = 4;
        Sys->here_timer = 60;
        screen_fade_set(0xFF000000, 30, 1);
    }
}

static void here_demo05(void)
{
    if (--Sys->here_timer == 0) {
        load_req_kill();
        Sys->r_no_2 = 0;
        Sys->r_no_3 = 0;
        Sys->r_no_4 = 0;
        Sys->r_no_5 = 0;
        Sys->r_no_6 = 0;
        Sys->r_no_7 = 0;
        Sys->here_r_no = 0;
        Sys->here_busy_flag = 0;
        Sys->slow_busy_flag = 0;
        Sys->no_attend_flag = 1;
        screen_init();
    }
}

void HereDemoMain2(void)
{
    static void (*here_demo_jmp[5])(void) = {
        here2_demo00, here2_demo01, here2_demo02, here2_demo03, here2_demo05,
    };

    reload_flag = 0;
    here_demo_jmp[Sys->here_r_no]();
}

static void here2_demo00(void)
{
    sdAllSoundOffN();
    quick_flag = 0;
    if ((Sys->entry_flag & Sys->sanka_flag) && !Sys->vs_flag) {
        Sys->here_timer = 1;
        Sys->here_r_no = 3;
        if (Sys->easy_continue) {
            quick_flag = 1;
        }
    } else if (!(Sys->entry_buff & Sys->sanka_flag) && Sys->vs_flag == 1) {
        Sys->here_timer = 1;
        Sys->here_r_no = 3;
    } else if ((Sys->entry_flag | Sys->sanka_flag) != 3) {
        Sys->here_timer = 1;
        Sys->here_r_no = 3;
    } else {
        Sys->here_r_no++;
        Sys->slow_busy_flag = 1;
        Sys->here_timer = 60;
        CpSnd_stream_play(20);
    }
}

static void here2_demo01(void)
{
    if (--Sys->here_timer == 0) {
        Sys->here_r_no++;
        Sys->here_timer = 62;
        Work_chain_init(0);
        Work_chain_init(1);
        Work_chain_init(2);
        Work_chain_init(3);
        Work_chain_init(4);
        Work_chain_init(5);
        Work_chain_init(9);
        Hitck_init();
        Player_work_init(0);
        Player_work_init(1);
        WorkStackClear();
        here_display_control_set(1);
    }
}

static void here2_demo02(void)
{
    if (--Sys->here_timer == 0) {
        Sys->here_r_no++;
        Sys->here_timer = 180;
    }
}

static void here2_demo03(void)
{
    if (--Sys->here_timer == 0) {
        Sys->here_r_no = 4;
        Sys->here_timer = 60;
#ifdef TARGET_PS2
        if (Sys->easy_continue && ((Sys->entry_buff | Sys->entry_flag) & 3) != 3
            && (Sys->entry_buff & Sys->sanka_flag)) {
            quick_flag = 1;
        }
#endif
        if (quick_flag) {
            screen_fade_set(0xFF000000, 30, 6);
        } else {
            screen_fade_set(0xFF000000, 30, 1);
        }
    }
}

static void here2_demo05(void)
{
    if (--Sys->here_timer == 0) {
        quick_flag = 0;
        if (!Sys->easy_continue) {
            Sys->r_no_2 = 0;
            Sys->r_no_3 = 0;
            Sys->r_no_4 = 0;
            Sys->r_no_5 = 0;
            Sys->r_no_6 = 0;
            Sys->r_no_7 = 0;
            Sys->here_r_no = 0;
            Sys->here_busy_flag = 0;
            Sys->slow_busy_flag = 0;
            Sys->no_attend_flag = 1;
            screen_init();
#ifdef TARGET_PS2
        } else if (((Sys->entry_buff | Sys->entry_flag) & 3) == 3 || !(Sys->entry_buff & Sys->sanka_flag)) {
#else
        } else if (!(Sys->entry_buff & Sys->sanka_flag)) {
#endif
            Sys->r_no_2 = 0;
            Sys->r_no_3 = 0;
            Sys->r_no_4 = 0;
            Sys->r_no_5 = 0;
            Sys->r_no_6 = 0;
            Sys->r_no_7 = 0;
            Sys->here_r_no = 0;
            Sys->here_busy_flag = 0;
            Sys->slow_busy_flag = 0;
            Sys->no_attend_flag = 1;
            screen_init();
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
            Sys->stg_load_flag = 1;
            load_bin_req(stex_tbl[stage_type] | AFS_DATA, mdl_load_ptr);
        }
        memset(&SelectWork, 0, sizeof(SelectWork));
    }
}

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };
static HERE_TBL here_tbl00[5] = {
    { here02_move, 1, 116 }, { here00_move, 1, 110 }, { here00_move, 1, 110 }, { here01_move, 5, 111 },
    { here03_move, 1, 117 },
};
static HERE_TBL here_tbl02[5] = {
    { here02_move, 1, 15 }, { here00_move, 1, 9 }, { here00_move, 1, 9 }, { here01_move, 5, 10 },
    { here03_move, 1, 16 },
};

/* Sets up the screen's works: on the select and win screens (type 1) in chain 5 with the back's model, in a
   fight in chain 9 with the pit's. */
static void here_display_control_set(unsigned char type)
{
    WORK *w;
    HERE_TBL *tbl;
    short i;
    short j;

    if (type) {
        tbl = here_tbl02;
    } else {
        tbl = here_tbl00;
    }
    for (i = 0; i < sizeof(here_tbl00) / sizeof(here_tbl00[0]); tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (type) {
                if (!(w = Pull_work(0, 5, 1))) {
                    return;
                }
                w->obj = bak_mdlw_ptr;
            } else {
                if (!(w = Pull_work(0, 9, 1))) {
                    return;
                }
                w->obj = pit_mdlw_ptr[1];
            }
            w->jmp_addr = tbl->mov;
            w->type = j;
            w->type0 = i;
            w->model_id = tbl->mdl + j;
            w->draw_type = 16;
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
}

/* the wait before each piece slides in, and its height */
static inline void here00_i(WORK *w)
{
    unsigned short wait_tbl[2] = { 1, 21 };
    float y_tbl[2] = { 58.0f, -8.0f };

    if (++w->timer0 == wait_tbl[w->type0 - 1]) {
        w->routine_0++;
        w->in_screen = 1;
        w->timer0 = 25;
        w->pos.x = -348.0f;
        w->pos.y = y_tbl[w->type0 - 1];
    }
}

/* the two pieces (type0 1 and 2) that slide in from the left */
static void here00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        here00_i(w);
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (--w->timer0 == 0) {
                Push_work(w);
            } else {
                w->pos.x += 47.12f;
            }
            break;
        case 1:
            break;
        }
        break;
    }
}

/* each letter's frame to show, all then staying to frame 60; the first with the announcer's call */
static inline void here01_i(WORK *w)
{
    unsigned short wait_tbl[5] = { 10, 13, 28, 31, 34 };

    if (++w->timer0 == wait_tbl[w->type]) {
        w->routine_0++;
        w->in_screen = 1;
        w->timer0 = 60 - wait_tbl[w->type];
        if (w->type == 0) {
            CpSnd_na_vo_Req(0x9C, 8);
        }
    }
}

/* the five letters, each shown at its own frame */
static void here01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        here01_i(w);
        break;
    case 1:
        if (--w->timer0 == 0) {
            Push_work(w);
        }
        break;
    }
}

/* the piece that comes on at frame 47 at the right and slides off to the left */
static void here02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 47) {
            w->routine_0++;
            w->in_screen = 1;
            w->pos.x = 576.0f;
        }
        break;
    case 1:
        switch (w->routine_1) {
        case 0:
            if (++w->timer0 == 60) {
                w->routine_1++;
                w->pos.x = 0.0f;
            } else {
                w->pos.x -= 44.307f;
            }
            break;
        case 1:
            break;
        }
        break;
    }
}

/* the piece shown from frame 60 */
static void here03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        if (++w->timer0 == 60) {
            w->routine_0++;
            w->in_screen = 1;
        }
        break;
    case 1:
        break;
    }
}
