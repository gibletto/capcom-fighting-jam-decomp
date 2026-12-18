/* plsub0: the command checks. Each check follows a command table step by step through a COM_WORK, called once
   a frame, and returns 1 for the frames the command stays out. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "o_sub0.h"
#include "plsub0.h"

/* The lever by numpad: 2 is down, 6 forward, 5 neutral. */
#define LEV_1 (KEY_DOWN | KEY_BACK)
#define LEV_2 KEY_DOWN
#define LEV_3 (KEY_DOWN | KEY_FORWARD)
#define LEV_4 KEY_BACK
#define LEV_5 0
#define LEV_6 KEY_FORWARD
#define LEV_8 KEY_UP
#define LEV_9 (KEY_UP | KEY_FORWARD)

/* Flags of a command table's step, above its keys */
#define CMD_ANY 0x1000 /* any one of the step's keys will do */
#define CMD_END 0x2000 /* the last step before the shot (or the last button) */
#define CMD_PK  0x4000 /* shot: a punch and a kick together */
#define CMD_3   0x8000 /* shot: all three punches or all three kicks */

/* frames allowed for each step after the first */
#define CMD_STEP_TIME 12

/* the work of one button group's mash check */
typedef struct {
    unsigned short sw;       /* the buttons held this frame */
    unsigned short ck_sw;    /* the buttons to mash */
    unsigned short ck_timer; /* frames allowed between presses */
    unsigned short ck_cnt;   /* presses needed */
    char *timer;
    char *cnt;
} RAPID_W;

/* buttons, one after another */
static unsigned short btn_28_tbl[2] = { CMD_ANY | LEV_2, CMD_ANY | CMD_END | LEV_8 };
static unsigned short btn_aa6dc_tbl[5] = { KEY_LP, KEY_LP, LEV_6, KEY_LK, CMD_END | KEY_HP };
static unsigned short btn_ab6ee_tbl[5] = { KEY_LP, KEY_MP, LEV_6, KEY_MK, CMD_END | KEY_MK };
static unsigned short btn_ea2db_tbl[5] = { KEY_MK, KEY_LP, LEV_2, KEY_LK, CMD_END | KEY_MP };

/* charges: the frames to hold, the lever held, the motion, the shot */
static unsigned short chg_46p_tbl[4] = { 60, CMD_ANY | LEV_4, CMD_END | LEV_6, KEY_PUNCH };
static unsigned short chg_46k_tbl[4] = { 60, CMD_ANY | LEV_4, CMD_END | LEV_6, KEY_KICK };
static unsigned short chg_28p_tbl[4] = { 60, CMD_ANY | LEV_2, CMD_ANY | CMD_END | LEV_8, KEY_PUNCH };
static unsigned short chg_28k_tbl[4] = { 60, CMD_ANY | LEV_2, CMD_ANY | CMD_END | LEV_8, KEY_KICK };
static unsigned short chg_4646p_tbl[6] = {
    60, CMD_ANY | LEV_4, CMD_ANY | LEV_6, CMD_ANY | LEV_4, CMD_END | LEV_6, KEY_PUNCH,
};
static unsigned short chg_4646k_tbl[6] = {
    60, CMD_ANY | LEV_4, CMD_ANY | LEV_6, CMD_ANY | LEV_4, CMD_END | LEV_6, KEY_KICK,
};
static unsigned short chg_1318k_tbl[6] = { 60, LEV_1, LEV_3, LEV_1, CMD_ANY | CMD_END | LEV_8, KEY_KICK };

/* motions: the lever's steps, then the shot */
static unsigned short cmd_22p_tbl[5] = { LEV_5, CMD_ANY | LEV_2, LEV_5, CMD_ANY | CMD_END | LEV_2, KEY_PUNCH };
static unsigned short cmd_22k_tbl[5] = { LEV_5, CMD_ANY | LEV_2, LEV_5, CMD_ANY | CMD_END | LEV_2, KEY_KICK };
static unsigned short cmd_236p_tbl[4] = { LEV_2, LEV_3, CMD_END | LEV_6, KEY_PUNCH };
static unsigned short cmd_684p_tbl[4] = { LEV_6, LEV_8, CMD_END | LEV_4, KEY_PUNCH };
static unsigned short cmd_896p_tbl[4] = { LEV_8, LEV_9, CMD_END | LEV_6, KEY_PUNCH };
static unsigned short cmd_236k_tbl[4] = { LEV_2, LEV_3, CMD_END | LEV_6, KEY_KICK };
static unsigned short cmd_63214k_tbl[6] = { LEV_6, LEV_3, LEV_2, LEV_1, CMD_END | LEV_4, KEY_KICK };
static unsigned short cmd_632146p_tbl[7] = { LEV_6, LEV_3, LEV_2, LEV_1, LEV_4, CMD_END | LEV_6, KEY_PUNCH };
static unsigned short cmd_632146k_tbl[7] = { LEV_6, LEV_3, LEV_2, LEV_1, LEV_4, CMD_END | LEV_6, KEY_KICK };
static unsigned short cmd_2369k_tbl[5] = { LEV_2, LEV_3, LEV_6, CMD_END | LEV_9, KEY_KICK };
static unsigned short cmd_412p_tbl[4] = { LEV_4, LEV_1, CMD_END | LEV_2, KEY_PUNCH };
static unsigned short cmd_412k_tbl[4] = { LEV_4, LEV_1, CMD_END | LEV_2, KEY_KICK };
static unsigned short cmd_623p_tbl[4] = { LEV_6, LEV_2, CMD_END | LEV_3, KEY_PUNCH };
static unsigned short cmd_263p_tbl[4] = { LEV_2, LEV_6, CMD_END | LEV_3, KEY_PUNCH };
static unsigned short cmd_46p_tbl[3] = { LEV_4, CMD_END | LEV_6, KEY_PUNCH };
static unsigned short cmd_263k_tbl[4] = { LEV_2, LEV_6, CMD_END | LEV_3, KEY_KICK };
static unsigned short cmd_623k_tbl[4] = { LEV_6, LEV_2, CMD_END | LEV_3, KEY_KICK };
static unsigned short cmd_421p_tbl[4] = { LEV_4, LEV_2, CMD_END | LEV_1, KEY_PUNCH };
static unsigned short cmd_421k_tbl[4] = { LEV_4, LEV_2, CMD_END | LEV_1, KEY_KICK };
static unsigned short cmd_41236p_tbl[6] = { LEV_4, LEV_1, LEV_2, LEV_3, CMD_END | LEV_6, KEY_PUNCH };
static unsigned short cmd_41236k_tbl[5] = { LEV_4, LEV_1, LEV_2, CMD_END | LEV_3, KEY_KICK };
static unsigned short cmd_63214p_tbl[6] = { LEV_6, LEV_3, LEV_2, LEV_1, CMD_END | LEV_4, KEY_PUNCH };
static unsigned short cmd_214p_tbl[4] = { LEV_2, LEV_1, CMD_END | LEV_4, KEY_PUNCH };
static unsigned short cmd_214k_tbl[4] = { LEV_2, LEV_1, CMD_END | LEV_4, KEY_KICK };
static unsigned short cmd_214214p_tbl[6] = { LEV_2, LEV_1, LEV_4, LEV_2, CMD_END | LEV_1, KEY_PUNCH };
static unsigned short cmd_214214k_tbl[6] = { LEV_2, LEV_1, LEV_4, LEV_2, CMD_END | LEV_1, KEY_KICK };
static unsigned short cmd_23623k_tbl[6] = { LEV_2, LEV_3, LEV_6, LEV_2, CMD_END | LEV_3, KEY_KICK };
static unsigned short cmd_236236k_tbl[6] = { LEV_2, LEV_3, LEV_6, LEV_2, CMD_END | LEV_3, KEY_KICK };
static unsigned short cmd_236236p_tbl[6] = { LEV_2, LEV_3, LEV_6, LEV_2, CMD_END | LEV_3, KEY_PUNCH };
static unsigned short cmd_23623p_tbl[6] = { LEV_2, LEV_3, LEV_6, LEV_2, CMD_END | LEV_3, KEY_PUNCH };
static unsigned short cmd_632163214p_tbl[10] = {
    LEV_6, LEV_3, LEV_2, LEV_1, LEV_4, LEV_3, LEV_2, LEV_1, CMD_END | LEV_4, KEY_PUNCH,
};
static unsigned short cmd_632163214k_tbl[10] = {
    LEV_6, LEV_3, LEV_2, LEV_1, LEV_4, LEV_3, LEV_2, LEV_1, CMD_END | LEV_4, KEY_KICK,
};

/* mashing: the buttons, then frames allowed and presses needed for the light and heavy ones */
static unsigned short rapid_k_tbl[7] = { KEY_KICK, 16, 4, 14, 4, 12, 4 };

/* lever turns: the steps to turn, the shot */
static unsigned short round1_p_tbl[2] = { 2, KEY_PUNCH };
static unsigned short round2_p_tbl[2] = { 6, KEY_PUNCH };
static unsigned short round1_k_tbl[2] = { 2, KEY_KICK };

/* the lever's way round */
static unsigned short rnd_check_tbl[4] = { LEV_8, LEV_6, LEV_2, LEV_4 };

RAPID_W rapid_w[2][2];

static int cmd_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int cmd_ck_1st(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int cmd_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int cmd_ck_shot(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int chg_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int chg_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int chg_ck_wait(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int chg_ck_levr(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int chg_ck_shot(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int rnd_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int rnd_ck_1st(PLW *pw, COM_WORK *cw);
static int rnd_ck_lev0(PLW *pw, COM_WORK *cw);
static int rnd_ck_lev1(PLW *pw, COM_WORK *cw);
static int rnd_ck_lev2(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int rnd_ck_shot(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int dash_ck_init(PLW *pw, COM_WORK *cw, unsigned short lev);
static int dash_ck_move(PLW *pw, COM_WORK *cw, unsigned short lev);
static int dash_ck_move2(PLW *pw, COM_WORK *cw, unsigned short lev);
static int dash_ck_exit(PLW *pw, COM_WORK *cw, unsigned short lev);
static int rapid_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int rapid_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int button0_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int button0_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int button1_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);
static int button1_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl);

/* A command that has come out stays out for pl_check_ok frames, which don't run down while routine_2 is 13. */
#define COM_HOLD(pw, cw) ((cw)->pl_check_ok && (pw)->routine_2 != 13 && --(cw)->pl_check_ok)

/* the buttons that fire a shot: those just pressed, or with oricom_flag those held */
static inline unsigned short shot_sw(PLW *pw)
{
    if (pw->oricom_flag == 0) {
        return pw->pl_sp_buff.trg & KEY_BUTTON;
    }
    return pw->pl_sp_buff.on & KEY_BUTTON;
}

/* the lever, turned by the fighter's facing */
static inline unsigned short sp_lever(PLW *pw)
{
    return pw->pl_sp_buff.new & KEY_LEVER;
}

/* the next step of a lever turn, the way it turns */
static inline short rnd_ck_next(COM_WORK *cw)
{
    return (cw->pl_check_ptr + cw->pl_check_dir) & 3;
}

/* a button matched: the command is out after the last one, else the next one has CMD_STEP_TIME frames */
static inline int button_ck_next(COM_WORK *cw, unsigned short tbl_buff)
{
    if (tbl_buff & CMD_END) {
        cw->pl_check_ok = 2;
        return 1;
    }
    cw->pl_check_ptr++;
    cw->pl_check_timer = CMD_STEP_TIME;
    cw->pl_sw_flag = 0;
    return 0;
}

/* a motion and a shot */
static inline int cmd_check(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    static int (*cmd_check_tbl[4])(PLW *, COM_WORK *, unsigned short *) = {
        cmd_ck_init, cmd_ck_1st, cmd_ck_move, cmd_ck_shot,
    };

    if (pw->blocking_now) {
        pl_com_clr(cw);
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return cmd_check_tbl[cw->pl_check_no](pw, cw, com_tbl);
}

/* A charge, a motion and a shot. The charge doesn't run down while routine_1 is 0 and routine_2 13. */
static inline int chg_check(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    static int (*chg_check_tbl[5])(PLW *, COM_WORK *, unsigned short *) = {
        chg_ck_init, chg_ck_move, chg_ck_wait, chg_ck_levr, chg_ck_shot,
    };

    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    if (pw->routine_1 == 0 && pw->routine_2 == 13) {
        cw->pl_check_timer++;
    }
    return chg_check_tbl[cw->pl_check_no](pw, cw, com_tbl);
}

/* a turn of the lever and a shot */
static inline int rnd_check(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    static int (*rnd_check_tbl[6])() = {
        rnd_ck_init, rnd_ck_1st, rnd_ck_lev0, rnd_ck_lev1, rnd_ck_lev2, rnd_ck_shot,
    };

    if (pw->blocking_now) {
        pl_com_clr(cw);
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return rnd_check_tbl[cw->pl_check_no](pw, cw, com_tbl);
}

/* the lever tapped twice to the side lev */
static inline int dash_check(PLW *pw, COM_WORK *cw, unsigned short lev)
{
    static int (*dash_check_tbl[4])(PLW *, COM_WORK *, unsigned short) = {
        dash_ck_init, dash_ck_move, dash_ck_move2, dash_ck_exit,
    };

    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return dash_check_tbl[cw->pl_check_no](pw, cw, lev);
}

/* a button mashed */
static inline int rapid_check(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    static int (*rapid_check_tbl[2])(PLW *, COM_WORK *, unsigned short *) = { rapid_ck_init, rapid_ck_move };

    if (pw->blocking_now) {
        pl_com_clr(cw);
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return rapid_check_tbl[cw->pl_check_no](pw, cw, com_tbl);
}

/* keys pressed one after another */
static inline int button0_check(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    static int (*button0_check_tbl[2])(PLW *, COM_WORK *, unsigned short *) = { button0_ck_init, button0_ck_move };

    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return button0_check_tbl[cw->pl_check_no](pw, cw, com_tbl);
}

/* keys held one after another */
static inline int button1_check(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    static int (*button1_check_tbl[2])(PLW *, COM_WORK *, unsigned short *) = { button1_ck_init, button1_ck_move };

    if (pw->blocking_now) {
        pl_com_clr(cw);
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return button1_check_tbl[cw->pl_check_no](pw, cw, com_tbl);
}

int fdash_check(PLW *pw)
{
    pw->sys_com_work[0].pl_sw_flag = 1;
    return dash_check(pw, &pw->sys_com_work[0], LEV_6);
}

int bdash_check(PLW *pw)
{
    pw->sys_com_work[1].pl_sw_flag = 1;
    return dash_check(pw, &pw->sys_com_work[1], LEV_4);
}

/* the super jump: down, then up */
int sjump_check(PLW *pw)
{
    return button0_check(pw, &pw->sys_com_work[2], btn_28_tbl);
}

int btn_aa6dc_check(PLW *pw, COM_WORK *cw)
{
    return button1_check(pw, cw, btn_aa6dc_tbl);
}

int btn_ab6ee_check(PLW *pw, COM_WORK *cw)
{
    return button1_check(pw, cw, btn_ab6ee_tbl);
}

int btn_ea2db_check(PLW *pw, COM_WORK *cw)
{
    return button1_check(pw, cw, btn_ea2db_tbl);
}

/* any two punches */
int cmd_PP_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[5];

    if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LP | KEY_MP)) == (KEY_LP | KEY_MP)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LP | KEY_HP)) == (KEY_LP | KEY_HP)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_MP | KEY_HP)) == (KEY_MP | KEY_HP)) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* any two kicks */
int cmd_KK_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[6];

    if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LK | KEY_MK)) == (KEY_LK | KEY_MK)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LK | KEY_HK)) == (KEY_LK | KEY_HK)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_MK | KEY_HK)) == (KEY_MK | KEY_HK)) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* any two punches */
int cmd_PPP_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[7];

    if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LP | KEY_MP)) == (KEY_LP | KEY_MP)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LP | KEY_HP)) == (KEY_LP | KEY_HP)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_MP | KEY_HP)) == (KEY_MP | KEY_HP)) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* any two kicks */
int cmd_KKK_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[8];

    if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LK | KEY_MK)) == (KEY_LK | KEY_MK)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_LK | KEY_HK)) == (KEY_LK | KEY_HK)) {
        cw->pl_check_ok = 2;
    } else if (((pw->pl_sw_buff.trg | pw->pl_sw_buff.on1) & (KEY_MK | KEY_HK)) == (KEY_MK | KEY_HK)) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* light punch and kick together; with gc_grv_flag, gc_LL_flag instead */
int cmd_LL_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[9];

    if (pw->gc_grv_flag) {
        if (pw->gc_LL_flag) {
            cw->pl_check_ok = 2;
        }
    } else if (((pw->pl_sw_buff.on | pw->pl_sw_buff.on1) & (KEY_LP | KEY_LK)) == (KEY_LP | KEY_LK)) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* medium punch and kick together; with gc_grv_flag, gc_MM_flag instead */
int cmd_MM_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[10];

    if (pw->gc_grv_flag) {
        if (pw->gc_MM_flag) {
            cw->pl_check_ok = 2;
        }
    } else if (((pw->pl_sw_buff.on | pw->pl_sw_buff.on1) & (KEY_MP | KEY_MK)) == (KEY_MP | KEY_MK)) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* heavy punch and kick together; with gc_grv_flag, gc_HH_flag instead */
int cmd_HH_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[11];

    if (pw->gc_grv_flag) {
        if (pw->gc_HH_flag) {
            cw->pl_check_ok = 2;
        }
    } else if (((pw->pl_sw_buff.on | pw->pl_sw_buff.on1) & (KEY_HP | KEY_HK)) == (KEY_HP | KEY_HK)) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* The guard cancel: forward and medium punch and kick together (or with gc_grv_flag, gc_MM_flag). The computer
   takes it by its guard type, some on the second chance at random. */
int cmd_gc_check(PLW *pw)
{
    switch (Sys->guard_type[pw->pl_id]) {
    case 6:
    case 8:
        pw->gc_1st++;
        if (pw->gc_1st == 2 && Rnd() & 1) {
            return 1;
        }
        break;
    case 7:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 9:
    case 10:
    case 11:
    case 12:
        break;
    }
    if (pw->pl_enemy_flag == 0 && (pw->pl_sp_buff.new & KEY_LEVER) == LEV_6) {
        if (pw->gc_grv_flag == 0) {
            if (((pw->pl_sw_buff.on | pw->pl_sw_buff.on1) & (KEY_MP | KEY_MK)) == (KEY_MP | KEY_MK)) {
                return 1;
            }
        } else if (pw->gc_MM_flag) {
            return 1;
        }
    }
    return 0;
}

/* the roll cancel: medium punch and kick together with the lever neither up nor down */
int cmd_gc_r_check(PLW *pw)
{
    switch (Sys->guard_type[pw->pl_id]) {
    case 6:
    case 11:
        pw->gc_1st++;
        if (pw->gc_1st == 2 && Rnd() & 1) {
            return 1;
        }
        break;
    case 9:
    case 10:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 12:
        break;
    }
    if (pw->pl_enemy_flag == 0) {
        if (pw->gc_grv_flag == 0) {
            if (((pw->pl_sw_buff.on | pw->pl_sw_buff.on1) & (KEY_MP | KEY_MK)) == (KEY_MP | KEY_MK)) {
                return !(pw->pl_sw_buff.new & (KEY_UP | KEY_DOWN));
            }
        } else if (pw->gc_MM_flag) {
            return !(pw->pl_sw_buff.new & (KEY_UP | KEY_DOWN));
        }
    }
    return 0;
}

int cmd_22p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_22p_tbl);
}

int cmd_22k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_22k_tbl);
}

int cmd_236p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_236p_tbl);
}

int cmd_684p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_684p_tbl);
}

int cmd_896p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_896p_tbl);
}

int cmd_236k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_236k_tbl);
}

int cmd_63214k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_63214k_tbl);
}

int cmd_632146p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_632146p_tbl);
}

int cmd_632146k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_632146k_tbl);
}

int cmd_2369k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_2369k_tbl);
}

int cmd_41236p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_41236p_tbl);
}

int cmd_41236k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_41236k_tbl);
}

int cmd_63214p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_63214p_tbl);
}

int cmd_623p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_623p_tbl);
}

int cmd_263p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_263p_tbl);
}

int cmd_46p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_46p_tbl);
}

int cmd_263k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_263k_tbl);
}

int cmd_623k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_623k_tbl);
}

int cmd_421p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_421p_tbl);
}

int cmd_421k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_421k_tbl);
}

int cmd_214p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_214p_tbl);
}

int cmd_214k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_214k_tbl);
}

int cmd_412p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_412p_tbl);
}

int cmd_412k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_412k_tbl);
}

int cmd_214214p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_214214p_tbl);
}

int cmd_214214k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_214214k_tbl);
}

int cmd_23623k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_23623k_tbl);
}

int cmd_236236p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_236236p_tbl);
}

int cmd_236236k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_236236k_tbl);
}

int cmd_23623p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_23623p_tbl);
}

int cmd_6321463214k_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_632163214k_tbl);
}

int cmd_632163214p_check(PLW *pw, COM_WORK *cw)
{
    return cmd_check(pw, cw, cmd_632163214p_tbl);
}

int round1_p_check(PLW *pw, COM_WORK *cw)
{
    return rnd_check(pw, cw, round1_p_tbl);
}

int round2_p_check(PLW *pw, COM_WORK *cw)
{
    return rnd_check(pw, cw, round2_p_tbl);
}

int round1_k_check(PLW *pw, COM_WORK *cw)
{
    return rnd_check(pw, cw, round1_k_tbl);
}

int chg_46p_check(PLW *pw, COM_WORK *cw)
{
    return chg_check(pw, cw, chg_46p_tbl);
}

int chg_46k_check(PLW *pw, COM_WORK *cw)
{
    return chg_check(pw, cw, chg_46k_tbl);
}

int chg_28p_check(PLW *pw, COM_WORK *cw)
{
    return chg_check(pw, cw, chg_28p_tbl);
}

int chg_28k_check(PLW *pw, COM_WORK *cw)
{
    return chg_check(pw, cw, chg_28k_tbl);
}

int chg_4646p_check(PLW *pw, COM_WORK *cw)
{
    return chg_check(pw, cw, chg_4646p_tbl);
}

int chg_4646k_check(PLW *pw, COM_WORK *cw)
{
    return chg_check(pw, cw, chg_4646k_tbl);
}

int chg_1318k_check(PLW *pw, COM_WORK *cw)
{
    return chg_check(pw, cw, chg_1318k_tbl);
}

int rapid_k_check(PLW *pw, COM_WORK *cw)
{
    return rapid_check(pw, cw, rapid_k_tbl);
}

/* the start button; with gc_grv_flag, gc_Prv_flag instead */
int cmd_start_check(PLW *pw)
{
    COM_WORK *cw = &pw->sys_com_work[12];

    if (pw->gc_grv_flag == 0) {
#ifdef TARGET_PS2
        if (pw->pl_sp_buff.on & KEY_SELECT) {
#else
        if (pw->pl_sp_buff.on & KEY_START) {
#endif
            cw->pl_check_ok = 2;
        }
    } else if (pw->gc_Prv_flag) {
        cw->pl_check_ok = 2;
    }
    if (COM_HOLD(pw, cw)) {
        return 1;
    }
    return 0;
}

/* The first lever of the motion, read from pl_sw_buff with pl_sw_flag. A one-step motion goes to its shot. */
static int cmd_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;
    unsigned short lev;

    cw->pl_check_ptr = 0;
    tbl_buff = com_tbl[0];
    lev = pw->pl_sp_buff.new & KEY_LEVER;
    if (cw->pl_sw_flag) {
        lev = pw->pl_sw_buff.new & KEY_LEVER;
    }
    if ((tbl_buff & KEY_LEVER) != lev) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    if (tbl_buff & CMD_END) {
        cw->pl_check_no = 3;
        cw->pl_check_ptr++;
        cw->pl_check_timer = CMD_STEP_TIME;
        cw->pl_sw_flag = 0;
        return cmd_ck_shot(pw, cw, com_tbl);
    }
    return cmd_ck_1st(pw, cw, com_tbl);
}

/* waits for the lever to leave the first step */
static inline int cmd_ck_1st(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    if ((com_tbl[0] & KEY_LEVER) == (sp_lever(pw) & KEY_LEVER)) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    cw->pl_check_ptr++;
    cw->pl_check_timer = CMD_STEP_TIME;
    cw->pl_sw_flag = 0;
    return cmd_ck_move(pw, cw, com_tbl);
}

static int cmd_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    tbl_buff = com_tbl[cw->pl_check_ptr];
    lev = pw->pl_sp_buff.new & KEY_LEVER;
    if (cw->pl_sw_flag) {
        lev = pw->pl_sw_buff.new & KEY_LEVER;
    }
    if ((tbl_buff & KEY_LEVER) != (lev & KEY_LEVER)) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (!(tbl_buff & CMD_END)) {
        cw->pl_check_ptr++;
        cw->pl_check_timer = CMD_STEP_TIME;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    cw->pl_check_ptr++;
    cw->pl_check_timer = CMD_STEP_TIME;
    cw->pl_sw_flag = 0;
    return cmd_ck_shot(pw, cw, com_tbl);
}

/* The shot; the command's pl_check_cnt keeps the buttons it came out with. */
static int cmd_ck_shot(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    tbl_buff = com_tbl[cw->pl_check_ptr];
    lev = shot_sw(pw);
    if (tbl_buff & CMD_PK) {
        if ((lev & KEY_KICK) >> 3 & lev & KEY_PUNCH) {
            cw->pl_check_ok = 2;
            cw->pl_check_cnt = lev;
            return 1;
        }
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (tbl_buff & CMD_3) {
        if (tbl_buff & lev) {
            if ((tbl_buff & KEY_PUNCH) == KEY_PUNCH && (lev & KEY_PUNCH) == KEY_PUNCH) {
                cw->pl_check_ok = 2;
                cw->pl_check_cnt = lev;
                return 1;
            }
            if ((tbl_buff & KEY_KICK) == KEY_KICK && (lev & KEY_KICK) == KEY_KICK) {
                cw->pl_check_ok = 2;
                cw->pl_check_cnt = lev;
                return 1;
            }
        }
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (tbl_buff & lev) {
        cw->pl_check_ok = 2;
        cw->pl_check_cnt = lev;
        return 1;
    }
    cw->pl_sw_flag = 0;
    return 0;
}

static int chg_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    cw->pl_check_ptr = 0;
    cw->pl_check_no++;
    if (pw->oricom_flag == 0) {
        cw->pl_check_timer = com_tbl[0];
    } else {
        cw->pl_check_timer = 1;
    }
    return chg_ck_move(pw, cw, com_tbl);
}

/* the charge: the lever held for the table's frames */
static inline int chg_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short lev;

    lev = pw->pl_sp_buff.new & KEY_LEVER;
    if (!(com_tbl[1] & CMD_ANY)) {
        if ((com_tbl[1] & KEY_LEVER) != (lev & KEY_LEVER)) {
            cw->pl_check_no = 0;
            cw->pl_sw_flag = 0;
            return 0;
        }
    } else if ((com_tbl[1] & lev) == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no++;
        cw->pl_check_ptr++;
    }
    cw->pl_sw_flag = 0;
    return 0;
}

/* charged: waits for the lever to leave the charge */
static int chg_ck_wait(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short lev = pw->pl_sp_buff.new & KEY_LEVER;

    if (!(com_tbl[1] & CMD_ANY)) {
        if ((com_tbl[1] & KEY_LEVER) == (lev & KEY_LEVER)) {
            cw->pl_sw_flag = 0;
            return 0;
        }
    } else if (com_tbl[1] & lev) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    cw->pl_check_ptr++;
    cw->pl_check_timer = CMD_STEP_TIME;
    cw->pl_sw_flag = 0;
    return chg_ck_levr(pw, cw, com_tbl);
}

static int chg_ck_levr(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    lev = pw->pl_sp_buff.new & KEY_LEVER;
    tbl_buff = com_tbl[cw->pl_check_ptr];
    if (!(tbl_buff & CMD_ANY)) {
        if ((tbl_buff & KEY_LEVER) != (lev & KEY_LEVER)) {
            cw->pl_sw_flag = 0;
            return 0;
        }
    } else if ((tbl_buff & lev) == 0) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (!(tbl_buff & CMD_END)) {
        cw->pl_check_ptr++;
        cw->pl_check_timer = CMD_STEP_TIME;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    cw->pl_check_ptr++;
    cw->pl_check_timer = CMD_STEP_TIME;
    return chg_ck_shot(pw, cw, com_tbl);
}

static inline int chg_ck_shot(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    tbl_buff = com_tbl[cw->pl_check_ptr];
    lev = shot_sw(pw);
    if (tbl_buff & lev) {
        if (lev & KEY_BUTTON) {
            cw->pl_check_ok = 2;
            cw->pl_check_cnt = lev;
            return 1;
        }
    } else {
        cw->pl_sw_flag = 0;
        return 0;
    }
    return 0;
}

/* The first lever of the turn, read from pl_io_buff, sets where the turn starts. */
static int rnd_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short lev = pw->pl_io_buff.new & KEY_LEVER;

    if (lev == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    cw->pl_check_cnt = com_tbl[0];
    if (lev == LEV_8) {
        cw->pl_check_ptr = 0;
    } else if (lev == LEV_6) {
        cw->pl_check_ptr = 1;
    } else if (lev == LEV_2) {
        cw->pl_check_ptr = 2;
    } else if (lev == LEV_4) {
        cw->pl_check_ptr = 3;
    } else {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    return rnd_ck_1st(pw, cw);
}

/* waits for the lever to leave where the turn starts */
static inline int rnd_ck_1st(PLW *pw, COM_WORK *cw)
{
    unsigned short tbl_buff;

    switch (cw->pl_check_ptr) {
    case 0:
        tbl_buff = LEV_8;
        break;
    case 1:
        tbl_buff = LEV_6;
        break;
    case 2:
        tbl_buff = LEV_2;
        break;
    case 3:
        tbl_buff = LEV_4;
        break;
    }
    if ((tbl_buff & KEY_LEVER) == (sp_lever(pw) & KEY_LEVER)) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    cw->pl_check_timer = CMD_STEP_TIME;
    cw->pl_sw_flag = 0;
    return 0;
}

/* the second step sets which way the lever turns */
static int rnd_ck_lev0(PLW *pw, COM_WORK *cw)
{
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    lev = pw->pl_io_buff.new & KEY_LEVER;
    if (lev) {
        if (lev == rnd_check_tbl[(cw->pl_check_ptr + 1) & 3]) {
            cw->pl_check_no++;
            cw->pl_check_cnt--;
            cw->pl_check_dir = 1;
            cw->pl_check_ptr++;
            cw->pl_check_ptr &= 3;
            cw->pl_check_timer = CMD_STEP_TIME;
        } else if (lev == rnd_check_tbl[(cw->pl_check_ptr - 1) & 3]) {
            cw->pl_check_no++;
            cw->pl_check_cnt--;
            cw->pl_check_dir = -1;
            cw->pl_check_ptr--;
            cw->pl_check_ptr &= 3;
            cw->pl_check_timer = CMD_STEP_TIME;
        }
    }
    cw->pl_sw_flag = 0;
    return 0;
}

/* the turn, for pl_check_cnt steps */
static int rnd_ck_lev1(PLW *pw, COM_WORK *cw)
{
    short rnd_ck_buff;
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if ((pw->pl_io_buff.new & KEY_LEVER) == 0) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    lev = pw->pl_io_buff.new & KEY_LEVER;
    rnd_ck_buff = rnd_ck_next(cw);
    if (lev == rnd_check_tbl[rnd_ck_buff]) {
        if (--cw->pl_check_cnt == 0) {
            cw->pl_check_no++;
        }
        cw->pl_check_ptr = rnd_ck_buff;
        cw->pl_check_timer = CMD_STEP_TIME;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_sw_flag = 0;
    return 0;
}

/* the last step, which may come with the shot */
static int rnd_ck_lev2(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if ((pw->pl_io_buff.new & KEY_LEVER) == 0) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    lev = pw->pl_io_buff.new & KEY_LEVER;
    if (lev == rnd_check_tbl[rnd_ck_next(cw)]) {
        cw->pl_check_no++;
        cw->pl_check_timer = CMD_STEP_TIME;
        cw->pl_sw_flag = 0;
        return rnd_ck_shot(pw, cw, com_tbl);
    }
    cw->pl_sw_flag = 0;
    return 0;
}

static inline int rnd_ck_shot(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;
    unsigned short lev;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    lev = shot_sw(pw);
    tbl_buff = com_tbl[1] & KEY_BUTTON;
    if ((lev & tbl_buff) == 0) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_ok = 2;
    cw->pl_check_cnt = lev;
    return 1;
}

/* the lever back to neutral */
static int dash_ck_init(PLW *pw, COM_WORK *cw, unsigned short lev)
{
    if ((pw->pl_sp_buff.new & KEY_LEVER) == 0) {
        cw->pl_check_no++;
        cw->pl_check_timer = CMD_STEP_TIME;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no = 0;
    cw->pl_sw_flag = 0;
    return 0;
}

/* the first tap */
static int dash_ck_move(PLW *pw, COM_WORK *cw, unsigned short lev)
{
    unsigned short lever = pw->pl_sp_buff.new & KEY_LEVER;

    if (cw->pl_sw_flag) {
        lever = pw->pl_sw_buff.new & KEY_LEVER;
    }
    if (lever != 0) {
        if (lever == lev) {
            cw->pl_check_no++;
            cw->pl_check_timer = CMD_STEP_TIME;
            cw->pl_sw_flag = 0;
            return 0;
        }
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_sw_flag = 0;
    return 0;
}

/* back to neutral */
static int dash_ck_move2(PLW *pw, COM_WORK *cw, unsigned short lev)
{
    unsigned short lever = pw->pl_sp_buff.new & KEY_LEVER;

    if (cw->pl_sw_flag) {
        lever = pw->pl_sw_buff.new & KEY_LEVER;
    }
    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (lever == 0) {
        cw->pl_check_no++;
        cw->pl_check_timer = CMD_STEP_TIME;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_sw_flag = 0;
    return 0;
}

/* the second tap */
static int dash_ck_exit(PLW *pw, COM_WORK *cw, unsigned short lev)
{
    unsigned short lever = pw->pl_sp_buff.new & KEY_LEVER;

    if (cw->pl_sw_flag) {
        lever = pw->pl_sw_buff.new & KEY_LEVER;
    }
    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (lever != 0) {
        if (lever == lev) {
            cw->pl_check_ok = 2;
            cw->pl_check_cnt = lev;
            return 1;
        }
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_sw_flag = 0;
    return 0;
}

/* The heavy and light buttons keep their windows and counts in the COM_WORK: pl_check_timer and pl_sw_flag,
   pl_check_ptr and pl_check_dir. */
static int rapid_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    cw->pl_check_no++;
    cw->pl_check_ptr = 1;
    cw->pl_check_dir = 0;
    cw->pl_check_timer = 1;
    cw->pl_sw_flag = 0;
    return rapid_ck_move(pw, cw, com_tbl);
}

/* One frame of a mash: each press restarts the window and counts; when the window runs out the count starts over.
   Returns 1 past the presses needed. */
static inline int rapid_ck(RAPID_W *rw)
{
    if (rw->sw & rw->ck_sw) {
        *rw->timer = rw->ck_timer;
        (*rw->cnt)++;
        if (*rw->cnt > rw->ck_cnt) {
            *rw->cnt = rw->ck_cnt;
            return 1;
        }
        return 0;
    }
    (*rw->timer)--;
    if (*rw->timer == 0) {
        *rw->timer = rw->ck_timer;
        *rw->cnt = 0;
        return 0;
    }
    return 0;
}

static int rapid_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short lev = pw->pl_sw_buff.trg;

    rapid_w[pw->pl_id][0].sw = pw->pl_sw_buff.on;
    rapid_w[pw->pl_id][0].ck_sw = com_tbl[0];
    rapid_w[pw->pl_id][0].ck_timer = com_tbl[3];
    rapid_w[pw->pl_id][0].ck_cnt = com_tbl[4];
    rapid_w[pw->pl_id][0].timer = &cw->pl_check_timer;
    rapid_w[pw->pl_id][0].cnt = &cw->pl_sw_flag;
    if (com_tbl[0] & (KEY_HP | KEY_HK) && rapid_ck(&rapid_w[pw->pl_id][0]) == 1) {
        cw->pl_check_ok = 2;
        cw->pl_check_cnt = lev;
        return 1;
    }
    rapid_w[pw->pl_id][1].sw = pw->pl_sw_buff.on;
    rapid_w[pw->pl_id][1].ck_sw = com_tbl[0];
    rapid_w[pw->pl_id][1].ck_timer = com_tbl[1];
    rapid_w[pw->pl_id][1].ck_cnt = com_tbl[2];
    rapid_w[pw->pl_id][1].timer = &cw->pl_check_ptr;
    rapid_w[pw->pl_id][1].cnt = &cw->pl_check_dir;
    if (com_tbl[0] & (KEY_LP | KEY_LK) && rapid_ck(&rapid_w[pw->pl_id][1]) == 1) {
        cw->pl_check_ok = 2;
        cw->pl_check_cnt = lev;
        return 1;
    }
    return 0;
}

/* the first key pressed; with CMD_ANY any of the step's keys, else just them */
static int button0_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;

    cw->pl_check_ptr = 0;
    tbl_buff = com_tbl[0];
    if ((pw->pl_sp_buff.on & (KEY_LEVER | KEY_BUTTON) & tbl_buff) == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (tbl_buff & CMD_ANY) {
        cw->pl_check_no++;
        return button_ck_next(cw, tbl_buff);
    }
    if ((pw->pl_sp_buff.new & (KEY_LEVER | KEY_BUTTON)) != (tbl_buff & (KEY_LEVER | KEY_BUTTON))) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    return button_ck_next(cw, tbl_buff);
}

static int button0_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;

    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    tbl_buff = com_tbl[cw->pl_check_ptr];
    if ((pw->pl_sp_buff.trg & (KEY_LEVER | KEY_BUTTON)) == 0) {
        cw->pl_sw_flag = 0;
        return 0;
    }
    if (tbl_buff & CMD_ANY) {
        if ((pw->pl_sp_buff.trg & (KEY_LEVER | KEY_BUTTON) & tbl_buff) == 0) {
            cw->pl_sw_flag = 0;
            return 0;
        }
        return button_ck_next(cw, tbl_buff);
    }
    if ((pw->pl_sp_buff.trg & (KEY_LEVER | KEY_BUTTON) & tbl_buff) == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if ((pw->pl_sp_buff.new & (KEY_LEVER | KEY_BUTTON)) != (tbl_buff & (KEY_LEVER | KEY_BUTTON))) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    return button_ck_next(cw, tbl_buff);
}

static int button1_ck_init(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    unsigned short tbl_buff;

    cw->pl_check_ptr = 0;
    tbl_buff = com_tbl[cw->pl_check_ptr];
    if ((pw->pl_sp_buff.on & (KEY_LEVER | KEY_BUTTON) & tbl_buff) == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    cw->pl_check_no++;
    return button_ck_next(cw, tbl_buff);
}

static int button1_ck_move(PLW *pw, COM_WORK *cw, unsigned short *com_tbl)
{
    if (--cw->pl_check_timer == 0) {
        cw->pl_check_no = 0;
        cw->pl_sw_flag = 0;
        return 0;
    }
    if ((pw->pl_sp_buff.on & (KEY_LEVER | KEY_BUTTON)) == (com_tbl[cw->pl_check_ptr] & (KEY_LEVER | KEY_BUTTON))) {
        return button_ck_next(cw, com_tbl[cw->pl_check_ptr]);
    }
    cw->pl_sw_flag = 0;
    return 0;
}
