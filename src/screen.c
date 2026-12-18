/* The screen's fades and wipes: a colour fading in or out, held, or the wipe's model pieces sweeping across. */
#include "draw.h"
#include "loader.h"
#include "screen.h"
#include "sound.h"
#include "string.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"
#include "work.h"

/* one of a wipe's pieces: each of its max works runs mov and shows model mdl + its number */
typedef struct {
    void *mov;
    short max;
    short mdl;
} WIP_TBL;

static void wipe_in00(void);
static void wipe_in01(void);
static void wipe_in02(void);
static void wipe_out00(void);
static void wipe_out01(void);
static void wipe_out02(void);
static void wip_mdl_init(void);
static void wip00_move(WORK *w);
static void wip01_move(WORK *w);
static void wip02_move(WORK *w);
static void wip03_move(WORK *w);
static void wip04_move(WORK *w);
static void wip05_move(WORK *w);

/* wipe_in02 inlines it */
#pragma auto_inline on
void screen_init(void)
{
    memset(&ScreenWork, 0, sizeof(ScreenWork));
    Work_chain_init(10);
}
#pragma auto_inline reset

/* Starts a fade or wipe of type over count frames; the types after SCREEN_STOP_HERE need the wipe's model. */
void screen_fade_set(unsigned int color, unsigned int count, int type)
{
    ScreenWork.in_screen = 1;
    ScreenWork.color = color;
    ScreenWork.timer = count;
    ScreenWork.count = count;
    ScreenWork.type = type;
    ScreenWork.wipe_r_no = 0;
    if (type > SCREEN_STOP_HERE && !wip_mdlw_ptr[0]) {
        wip_load_model();
    }
}

void screen_fade_in(void)
{
    unsigned int color;

    if (ScreenWork.timer) ScreenWork.timer--;
    if (ScreenWork.timer == 0) {
        ScreenWork.in_screen = 0;
    } else {
        color = ScreenWork.timer * 255 / ScreenWork.count;
        ScreenWork.color &= 0xFFFFFF;
        ScreenWork.color |= (color & 0xFF) << 24;
        FadeTransSet(draw_screen);
    }
}

/* runs on once timer is out, leaving the screen covered */
void screen_fade_out(void)
{
    unsigned int color;

    if (ScreenWork.timer) ScreenWork.timer--;
    color = (ScreenWork.count - ScreenWork.timer) * 255 / ScreenWork.count;
    ScreenWork.color &= 0xFFFFFF;
    ScreenWork.color |= (color & 0xFF) << 24;
    FadeTransSet(draw_screen);
}

/* screen_fade_in's alpha, without drawing */
void screen_stop_in(void)
{
    unsigned int color;

    if (ScreenWork.timer) ScreenWork.timer--;
    if (ScreenWork.timer == 0) {
        ScreenWork.in_screen = 0;
    } else {
        color = ScreenWork.timer * 255 / ScreenWork.count;
        ScreenWork.color &= 0xFFFFFF;
        ScreenWork.color |= (color & 0xFF) << 24;
    }
}

/* screen_fade_out's alpha, without drawing, and ending with timer */
void screen_stop_out(void)
{
    unsigned int color;

    if (ScreenWork.timer) ScreenWork.timer--;
    if (ScreenWork.timer == 0) {
        ScreenWork.in_screen = 0;
    } else {
        color = (ScreenWork.count - ScreenWork.timer) * 255 / ScreenWork.count;
        ScreenWork.color &= 0xFFFFFF;
        ScreenWork.color |= (color & 0xFF) << 24;
    }
}

void screen_stop_here(void)
{
}

void screen_wipe_in(void)
{
    static void (*wipe_in_jmp[3])(void) = { wipe_in00, wipe_in01, wipe_in02 };

    Sys->no_attend_flag = 1;
    wipe_in_jmp[ScreenWork.wipe_r_no]();
    FadeTransSet(draw_wipe);
}

static void wipe_in00(void)
{
    wip_mdl_init();
    ScreenWork.timer = 30;
    ScreenWork.wipe_r_no++;
    Work_move(10);
}

static void wipe_in01(void)
{
    if (ScreenWork.timer < 2) {
        ScreenWork.wipe_r_no++;
    } else {
        ScreenWork.timer--;
    }
    Work_move(10);
}

static void wipe_in02(void)
{
    ScreenWork.wipe_r_no = 0;
    ScreenWork.timer = 0;
    ScreenWork.in_screen = 0;
    if (Sys->entry_flag) {
        Sys->no_attend_flag = 0;
    }
    screen_init();
}

void screen_wipe_out(void)
{
    static void (*wipe_out_jmp[3])(void) = { wipe_out00, wipe_out01, wipe_out02 };

    Sys->no_attend_flag = 1;
    wipe_out_jmp[ScreenWork.wipe_r_no]();
    FadeTransSet(draw_wipe);
}

static void wipe_out00(void)
{
    wip_mdl_init();
    sdAllSeOffN();
    ScreenWork.timer = 30;
    ScreenWork.wipe_r_no++;
    Work_move(10);
}

static void wipe_out01(void)
{
    if (ScreenWork.timer < 2) {
        ScreenWork.wipe_r_no++;
    } else {
        ScreenWork.timer--;
    }
    Work_move(10);
}

/* the wipe's pieces stay, covering the screen */
static void wipe_out02(void)
{
    ScreenWork.timer = 0;
    Work_move(10);
}

void screen_open(void)
{
    if (ScreenWork.timer) ScreenWork.timer--;
    if (ScreenWork.timer == 0) {
        ScreenWork.in_screen = 0;
    } else {
        FadeTransSet(draw_screen2);
    }
}

void screen_close(void)
{
    if (ScreenWork.timer) ScreenWork.timer--;
    FadeTransSet(draw_screen2);
}

void screen_move(void)
{
    static void (*screen_move_jmp[13])(void) = {
        screen_fade_in, screen_fade_out, screen_stop_in, screen_stop_out, screen_stop_here,
        screen_wipe_in, screen_wipe_out, screen_wipe_in, screen_wipe_out, screen_wipe_in,
        screen_wipe_out, screen_open, screen_close,
    };

    if (ScreenWork.in_screen) {
        screen_move_jmp[ScreenWork.type]();
    }
}

/* the frames left of the fade or wipe */
int screen_fade_ck(void)
{
    return ScreenWork.timer;
}

static Vec3 pos_tbl = { 0.0f, 0.0f, -1.0f };
static Vec3 scale_tbl = { 1.0f, 1.0f, 1.0f };
static WIP_TBL wip_tbl00[1] = { { wip00_move, 2, 2 } };
static WIP_TBL wip_tbl01[1] = { { wip01_move, 2, 0 } };
static WIP_TBL wip_tbl02[1] = { { wip02_move, 2, 0 } };
static WIP_TBL wip_tbl03[1] = { { wip03_move, 2, 0 } };
static WIP_TBL wip_tbl04[1] = { { wip04_move, 2, 4 } };
static WIP_TBL wip_tbl05[1] = { { wip05_move, 2, 4 } };
/* each wipe type's pieces, from SCREEN_WIPE_IN_A */
static WIP_TBL *wip_tbl[6] = { wip_tbl00, wip_tbl01, wip_tbl02, wip_tbl03, wip_tbl04, wip_tbl05 };

/* Sets up the wipe's pieces in chain 10. */
static void wip_mdl_init(void)
{
    WORK *w;
    WIP_TBL *tbl;
    short i;
    short j;

    tbl = wip_tbl[ScreenWork.type - SCREEN_WIPE_IN_A];
    Work_chain_init(10);
    for (i = 0; i < sizeof(wip_tbl00) / sizeof(wip_tbl00[0]); tbl++, i++) {
        for (j = 0; j < tbl->max; j++) {
            if (!(w = Pull_work(0, 10, 0))) {
                return;
            }
            w->jmp_addr = tbl->mov;
            w->type = j;
            w->type0 = i;
            w->model_id = tbl->mdl + j;
            w->draw_type = 16;
            w->obj = wip_mdlw_ptr[0];
            w->pos = pos_tbl;
            w->scale = scale_tbl;
            w->timer0 = 0;
        }
    }
}

/* each piece's velocity, by its type */
static inline void wip00_i(WORK *w)
{
    float speed_tbl[2][2] = { { -6.12f, -26.36f }, { 6.12f, 26.36f } };

    w->routine_0++;
    w->in_screen = 1;
    w->speed.x = speed_tbl[w->type][0];
    w->speed.y = speed_tbl[w->type][1];
}

/* the two pieces flying apart diagonally for 26 frames */
static void wip00_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        wip00_i(w);
        break;
    case 1:
        if (++w->timer0 == 26) {
            Push_work(w);
        } else {
            w->pos.x += w->speed.x;
            w->pos.y += w->speed.y;
        }
        break;
    case 2:
        break;
    }
}

/* each piece's start, off screen to the left or right, and speed in */
static inline void wip01_i(WORK *w)
{
    float pos_tbl[2] = { -1200.0f, 1200.0f };
    float speed_tbl[2] = { 95.5f, -95.5f };

    w->routine_0++;
    w->in_screen = 1;
    w->pos.x = pos_tbl[w->type];
    w->speed.x = speed_tbl[w->type];
}

/* slowing to meet in the middle at frame 26 */
static inline void wip01_m00(WORK *w)
{
    float accel_tbl[2] = { -3.95f, 3.95f };

    if (++w->timer0 == 26) {
        w->routine_0++;
        w->pos.x = 0.0f;
    } else {
        w->pos.x += w->speed.x;
        w->speed.x += accel_tbl[w->type];
    }
}

/* the two pieces closing in from the sides */
static void wip01_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        wip01_i(w);
        break;
    case 1:
        wip01_m00(w);
        break;
    case 2:
        break;
    }
}

/* speeding apart for 26 frames */
static inline void wip02_m00(WORK *w)
{
    float accel_tbl[2] = { 2.1f, -2.1f };

    if (++w->timer0 == 26) {
        Push_work(w);
    } else {
        w->pos.x += w->speed.x;
        w->speed.x += accel_tbl[w->type];
    }
}

/* the two pieces parting from the middle */
static void wip02_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->speed.x = 0.0f;
        break;
    case 1:
        wip02_m00(w);
        break;
    case 2:
        break;
    }
}

/* as wip01_i */
static inline void wip03_i(WORK *w)
{
    float pos_tbl[2] = { -1200.0f, 1200.0f };
    float speed_tbl[2] = { 95.5f, -95.5f };

    w->routine_0++;
    w->in_screen = 1;
    w->pos.x = pos_tbl[w->type];
    w->speed.x = speed_tbl[w->type];
}

/* as wip01_m00 */
static inline void wip03_m00(WORK *w)
{
    float accel_tbl[2] = { -3.95f, 3.95f };

    if (++w->timer0 == 26) {
        w->routine_0++;
        w->pos.x = 0.0f;
    } else {
        w->pos.x += w->speed.x;
        w->speed.x += accel_tbl[w->type];
    }
}

/* as wip01_move, for the second wipe's models */
static void wip03_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        wip03_i(w);
        break;
    case 1:
        wip03_m00(w);
        break;
    case 2:
        break;
    }
}

/* speeding apart a little faster than wip02_m00 */
static inline void wip04_m00(WORK *w)
{
    float accel_tbl[2] = { 2.2f, -2.2f };

    if (++w->timer0 == 26) {
        Push_work(w);
    } else {
        w->pos.x += w->speed.x;
        w->speed.x += accel_tbl[w->type];
    }
}

/* as wip02_move, for the third wipe's models */
static void wip04_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        w->routine_0++;
        w->in_screen = 1;
        w->speed.x = 0.0f;
        break;
    case 1:
        wip04_m00(w);
        break;
    case 2:
        break;
    }
}

/* each piece's start, nearer than wip01_i's, and speed in */
static inline void wip05_i(WORK *w)
{
    float pos_tbl[2] = { -840.0f, 840.0f };
    float speed_tbl[2] = { 67.2f, -67.2f };

    w->routine_0++;
    w->in_screen = 1;
    w->pos.x = pos_tbl[w->type];
    w->speed.x = speed_tbl[w->type];
}

/* slowing to meet in the middle at frame 26 */
static inline void wip05_m00(WORK *w)
{
    float accel_tbl[2] = { -2.8f, 2.8f };

    if (++w->timer0 == 26) {
        w->routine_0++;
        w->pos.x = 0.0f;
    } else {
        w->pos.x += w->speed.x;
        w->speed.x += accel_tbl[w->type];
    }
}

/* the two pieces closing in from the sides, for the third wipe's models */
static void wip05_move(WORK *w)
{
    switch (w->routine_0) {
    case 0:
        wip05_i(w);
        break;
    case 1:
        wip05_m00(w);
        break;
    case 2:
        break;
    }
}
