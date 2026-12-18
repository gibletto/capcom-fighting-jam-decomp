/* The scroll in a fight: the screen follows the two fighters, between its limits, a few dots a frame. */
#include "player.h"
#include "scroll.h"
#include "work.h"

#define SCR_MARGIN 128   /* how near the screen's edge a fighter may come before it scrolls */
#define SCR_SPLIT 256    /* the furthest apart the fighters are for the screen to follow one of them */
#define SCR_HALF_W 192   /* half the screen's width: the fighters' limits either side of the scroll */
#define SCR_FLOOR_Y 88   /* the height a fighter climbs to before the screen rises with them */
#define SCR_SPEED_MAX 8  /* the most dots the screen moves a frame */

#define ABS(n) ((n) < 0 ? -(n) : (n))

static void scr_init(SCROLL_W *scw);
static void scr_main(SCROLL_W *scw);
static void scr_exit();

/* The scroll's frame, by its step. */
void ScrollMainMove(void)
{
    static void (*scr_main_jmp[3])(SCROLL_W *scw) = { scr_init, scr_main, scr_exit };

    scr_main_jmp[scroll_work.r_no[0]](&scroll_work);
}

/* The scroll set up: the screen in the middle. */
void ScrollInit(void)
{
    scroll_work.pos.xx.l = 0;
    scroll_work.pos.yy.l = 0;
    scroll_work.pos.zz.l = 0;
    scroll_work.limit_l = -SCR_HALF_W;
    scroll_work.limit_r = SCR_HALF_W;
    scroll_work.limit_u = 32;
    scroll_work.limit_d = 0;
    scroll_work.r_no[0] = 0;
    scroll_work.r_no[1] = 0;
    scroll_work.r_no[2] = 0;
    scroll_work.r_no[3] = 0;
}

/* Step 0: the same, then on to following. */
static void scr_init(SCROLL_W *scw)
{
    scw->r_no[0]++;
    scw->pos.xx.l = 0;
    scw->pos.yy.l = 0;
    scw->pos.zz.l = 0;
    scw->limit_l = -SCR_HALF_W;
    scw->limit_r = SCR_HALF_W;
    scw->limit_u = 32;
    scw->limit_d = 0;
}

/* Step 1: toward the fighters, or the one holding the other. limit_flag has 1 and 2 for the first fighter past the
   left and right margins, 4 and 8 for the second. */
static void scr_main(SCROLL_W *scw)
{
    short ps1_x;
    short ps1_y;
    short ps2_x;
    short ps2_y;
    short ans_x;
    short ans_y;
    short ck_pos;
    unsigned char limit_flag;

    if (player_work[0].scr_stop_req || player_work[1].scr_stop_req) {
        return;
    }
    if (player_work[0].catch_flag == 0 || player_work[1].catch_flag == 0) {
        ps1_x = player_work[0].disp_pos.xx.w.h;
        ps2_x = player_work[1].disp_pos.xx.w.h;
    } else if (player_work[0].catch_flag == 1) {
        ps1_x = player_work[0].disp_pos.xx.w.h;
        ps2_x = ps1_x;
    } else {
        ps1_x = player_work[1].disp_pos.xx.w.h;
        ps2_x = ps1_x;
    }
    if (player_work[0].jump_flag || player_work[1].jump_flag) {
        ps1_y = player_work[0].disp_pos.yy.w.h;
        ps2_y = player_work[1].disp_pos.yy.w.h;
    } else {
        ps1_y = player_work[0].land_pos;
        ps2_y = player_work[1].land_pos;
    }
    limit_flag = 0;
    if (ps1_x < scw->pos.xx.w.h - SCR_MARGIN) limit_flag |= 1;
    if (ps1_x > scw->pos.xx.w.h + SCR_MARGIN) limit_flag |= 2;
    if (ps2_x < scw->pos.xx.w.h - SCR_MARGIN) limit_flag |= 4;
    if (ps2_x > scw->pos.xx.w.h + SCR_MARGIN) limit_flag |= 8;
    if (ps1_x < ps2_x) {
        ck_pos = ABS(ps2_x - ps1_x);
    } else {
        ck_pos = ABS(ps1_x - ps2_x);
    }
    ans_x = scw->pos.xx.w.h;
    if (ck_pos <= SCR_SPLIT) {
        switch (limit_flag) {
        case 0:
            break;
        case 1:
            ans_x = ps1_x + SCR_MARGIN;
            if (scw->limit_l >= ans_x) ans_x = scw->limit_l;
            break;
        case 2:
            ans_x = ps1_x - SCR_MARGIN;
            scw->pos.xx.w.l = 0;
            if (scw->limit_r <= ans_x) ans_x = scw->limit_r;
            break;
        case 4:
            ans_x = ps2_x + SCR_MARGIN;
            if (scw->limit_l >= ans_x) ans_x = scw->limit_l;
            break;
        case 8:
            ans_x = ps2_x - SCR_MARGIN;
            if (scw->limit_r <= ans_x) ans_x = scw->limit_r;
            break;
        case 5:
            if (ps1_x <= ps2_x) ans_x = ps1_x + SCR_MARGIN;
            else ans_x = ps2_x + SCR_MARGIN;
            if (scw->limit_l >= ans_x) ans_x = scw->limit_l;
            break;
        case 9:
        case 6:
            ans_x = (ps1_x + ps2_x) / 2;
            if (ans_x < scw->limit_l) ans_x = scw->limit_l;
            else if (ans_x > scw->limit_r) ans_x = scw->limit_r;
            break;
        case 10:
            if (ps1_x >= ps2_x) ans_x = ps1_x - SCR_MARGIN;
            else ans_x = ps2_x - SCR_MARGIN;
            if (scw->limit_r <= ans_x) ans_x = scw->limit_r;
            break;
        default:
            for (;;) {}
        }
    } else {
        switch (limit_flag) {
        case 0:
            for (;;) {}
        case 1:
        case 2:
        case 4:
        case 8:
        case 9:
        case 6:
            ans_x = (ps1_x + ps2_x) / 2;
            if (ans_x < scw->limit_l) ans_x = scw->limit_l;
            else if (ans_x > scw->limit_r) ans_x = scw->limit_r;
            break;
        case 5:
        case 10:
        default:
            for (;;) {}
        }
    }
    if (ps1_y > ps2_y) ans_y = ps1_y;
    else ans_y = ps2_y;
    if (ans_y <= SCR_FLOOR_Y) ans_y = 0;
    else ans_y -= SCR_FLOOR_Y;
    if (ans_y < scw->limit_d) ans_y = scw->limit_d;
    if (ans_y > scw->limit_u) ans_y = scw->limit_u;
    scw->speed.xx.w.h = ans_x - scw->pos.xx.w.h;
    scw->speed.xx.w.l = 0;
    if (scw->speed.xx.w.h > 1) scw->speed.xx.l /= 4;
    scw->speed.yy.w.h = ans_y - scw->pos.yy.w.h;
    if (scw->speed.xx.w.h > 0) {
        if (scw->speed.xx.w.h > SCR_SPEED_MAX) {
            scw->speed.xx.w.h = SCR_SPEED_MAX;
            scw->speed.xx.w.l = 0;
        }
    } else if (scw->speed.xx.w.h < -SCR_SPEED_MAX) {
        scw->speed.xx.w.h = -SCR_SPEED_MAX;
        scw->speed.xx.w.l = 0;
    }
    if (scw->speed.yy.w.h < 1) {
        scw->speed.yy.w.h = ans_y - scw->pos.yy.w.h;
        scw->speed.yy.w.l = 0;
    } else if (scw->speed.yy.w.h > SCR_SPEED_MAX) {
        scw->speed.yy.w.h = SCR_SPEED_MAX;
        scw->speed.yy.w.l = 0;
    }
    scw->pos.xx.l = scw->pos.xx.l + scw->speed.xx.l;
    scw->pos.yy.l = scw->pos.yy.l + scw->speed.yy.l;
    scw->pl_limit_l = scw->pos.xx.w.h - SCR_HALF_W;
    scw->pl_limit_r = scw->pos.xx.w.h + SCR_HALF_W;
}

/* Step 2: the screen held still. */
static void scr_exit(void)
{
}
