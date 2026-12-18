/* The console's training mode: its settings given to the fight, the dummy's stance, the recording of a dummy's
   moves and their playing back, the damage shown, and each side's buttons listed. */
#include "cs_mode3.h"
#include "font.h"
#include "game.h"
#include "key.h"
#include "nando.h"
#include "pause.h"
#include "player.h"
#include "string.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"

/* a line of the buttons listed: the frames they were held, and them */
typedef struct {
    short tm;           /* 0x0 */
    unsigned short cmd; /* 0x2 */
} CMD_BUFF;

unsigned int rec_buff[601]; /* the dummy's recorded buttons, a frame each, ended by 0x8000 */
CMD_BUFF cmd_buff[10];      /* the buttons listed, the newest first */
FONT_PRINT print;
static unsigned short osl; /* the left trigger's press listed, until it is let go */
static unsigned short osr; /* the right trigger's */

static void cmddraw(unsigned char *buff, short sx, short sy, char id);
static void cmd_buff_set2(PLW *pw);
static void cmd_buff_set(PLW *pw);
static void cmdbuffsubput(PLW *pw);
static void draw_cmdbuff(void);
static void training_disp(void);

/* the training's recording and figures cleared, as it starts */
void TrainingInit(void)
{
    CS_TrainInit();
    CS_Train_Work.rep_r_no = 0;
    CS_Train_Work.rep_flag = 0;
    CS_Train_Work.rep_timer = 0;
    CS_Train_Work.record_flag = 0;
    CS_Train_Work.key_cng_flag = 0;
    CS_Train_Work.rep_ctr0 = 0;
    CS_Train_Work.rep_ctr1 = 0;
    CS_Train_Work.dm_new[0] = 0;
    CS_Train_Work.dm_new[1] = 0;
    CS_Train_Work.dm_total[0] = 0;
    CS_Train_Work.dm_total[1] = 0;
    CS_Train_Work.dm_max[0] = 0;
    CS_Train_Work.dm_max[1] = 0;
    CS_Train_Work.cmb_max[0] = 0;
    CS_Train_Work.cmb_max[1] = 0;
    CS_Train_Work.piyo_pnt[0] = 0;
    CS_Train_Work.piyo_pnt[1] = 0;
    CS_Train_Work.piyo_max[0] = 0;
    CS_Train_Work.piyo_max[1] = 0;
    TrainingWorkSet();
}

/* a side's analog stick and triggers read as let go */
static inline void analog_clear(PLW *pw)
{
    pw->s0_x = 0;
    pw->s0_y = 0;
    pw->s0_ang = 0;
    pw->s0_pow = 0;
    pw->s1_ang = 0;
    pw->s1_pow = 0;
    pw->r_pow = 0;
    pw->l_pow = 0;
    if (pw->gc_grv_flag) {
        pw->l_lev = 0;
        pw->r_lev = 0;
        pw->gc_jump_lev = 1;
        pw->s1_dir = 0;
        pw->s1_lev = 0;
    }
}

/* Each frame of the fight: each side's figures kept, then the dummy's buttons, as it stands, records the other
   side's moves or plays them back. */
void TrainingControll(void)
{
    PLW *emw;
    TRAIN_WORK *tp;
    int ctr;
    unsigned int sw;
    unsigned int sw0;
    unsigned int a_work;

    tp = &CS_Train_Work;
    if (tp->key_cng_flag) {
        player_work[0].sys_sw_buff = &Psw[1];
        player_work[1].sys_sw_buff = &Psw[0];
    }
    if (Sys->cs_mode_flag != HOME_TRAINING) {
        return;
    }
    if (Sys->r_no_0 != 2 || Sys->r_no_1 != 1 || Sys->r_no_2 != 2 || Sys->r_no_3 != 2) {
        return;
    }
    if (CS_Pause_Work.pause_flag) {
        return;
    }
    for (ctr = 0; ctr < 2; ctr++) {
        emw = player_work[ctr].vs_player;
        player_work[ctr].pl_enemy_flag = 0;
        if (vital_buff0[player_work[ctr].pl_id]) {
            tp->dm_new[player_work[ctr].pl_id] = vital_buff0[player_work[ctr].pl_id];
        }
        if (vital_total[player_work[ctr].pl_id]) {
            tp->dm_total[player_work[ctr].pl_id] = vital_total[player_work[ctr].pl_id];
        }
        if (tp->dm_max[player_work[ctr].pl_id] < vital_total[player_work[ctr].pl_id]) {
            tp->dm_max[player_work[ctr].pl_id] = vital_total[player_work[ctr].pl_id];
        }
        if (tp->cmb_max[player_work[ctr].pl_id] < player_work[ctr].dm_dm_cnt) {
            tp->cmb_max[player_work[ctr].pl_id] = player_work[ctr].dm_dm_cnt;
        }
        tp->piyo_pnt[player_work[ctr].pl_id] = player_work[ctr].pl_piyo_pnt;
        tp->piyo_max[player_work[ctr].pl_id] = player_work[ctr].pl_piyo_max;
        if (Sys->cs_player_flag & (1 << ctr)) {
            continue;
        }
        switch (tp->dummy[1]) {
        case 0:
            player_work[ctr].sw_buff->new = 0;
            tp->rep_flag = 0;
            analog_clear(&player_work[ctr]);
            break;
        case 1:
            player_work[ctr].sw_buff->new = KEY_DOWN;
            tp->rep_flag = 0;
            analog_clear(&player_work[ctr]);
            break;
        case 2:
            player_work[ctr].sw_buff->new = KEY_UP;
            tp->rep_flag = 0;
            analog_clear(&player_work[ctr]);
            break;
        case 3:
            player_work[ctr].pl_enemy_flag = 1;
            tp->rep_flag = 0;
            break;
        case 4:
            tp->rep_flag = 0;
            break;
        case 5:
            switch (tp->rep_r_no) {
            case 0:
                player_work[ctr].sw_buff->new = 0;
                player_work[ctr].sw_buff->old = 0;
                player_work[ctr].l_lev = 0;
                player_work[ctr].r_lev = 0;
                player_work[ctr].gc_jump_lev = 1;
                player_work[ctr].s1_dir = 0;
                player_work[ctr].s1_lev = 0;
                emw->sw_buff->new = 0;
                emw->sw_buff->old = 0;
                emw->l_lev = 0;
                emw->r_lev = 0;
                emw->gc_jump_lev = 1;
                emw->s1_dir = 0;
                emw->s1_lev = 0;
                if (Sys->game_demo_flag) {
                    break;
                }
                tp->rep_r_no++;
                tp->rep_ctr0 = 600;
                tp->rep_ctr1 = 0;
                tp->rep_flag = 1;
                tp->record_flag = 1;
                break;
            case 1:
                player_work[ctr].sw_buff->new = emw->sw_buff->new;
                player_work[ctr].sw_buff->old = emw->sw_buff->old;
                if (player_work[ctr].gc_grv_flag) {
                    player_work[ctr].l_lev = emw->l_lev;
                    player_work[ctr].r_lev = emw->r_lev;
                    player_work[ctr].gc_jump_lev = emw->gc_jump_lev;
                    player_work[ctr].s1_lev = emw->s1_lev;
                    player_work[ctr].s1_dir = (emw->s1_ang + 11) % 360 / 22.5f;
                    if (!player_work[ctr].pl_chr_dir) {
                        player_work[ctr].s1_dir = (32 - (player_work[ctr].s1_dir + 8)) % 16;
                    }
                }
                emw->l_lev = 0;
                emw->r_lev = 0;
                emw->gc_jump_lev = 1;
                emw->s1_dir = 0;
                emw->s1_lev = 0;
                switch (tp->player[1]) {
                case 0:
                    emw->sw_buff->new = 0;
                    break;
                case 1:
                    emw->sw_buff->new = KEY_DOWN;
                    break;
                case 2:
                    emw->sw_buff->new = KEY_UP;
                    break;
                }
                sw = 0;
                sw0 = player_work[ctr].sw_buff->new;
                if (sw0 & KEY_UP) {
                    sw |= 0x1;
                }
                if (sw0 & KEY_DOWN) {
                    sw |= 0x2;
                }
                if (sw0 & KEY_LEFT) {
                    sw |= 0x4;
                }
                if (sw0 & KEY_RIGHT) {
                    sw |= 0x8;
                }
                if (sw0 & KEY_LP) {
                    sw |= 0x10;
                }
                if (sw0 & KEY_MP) {
                    sw |= 0x20;
                }
                if (sw0 & KEY_HP) {
                    sw |= 0x40;
                }
                if (sw0 & KEY_LK) {
                    sw |= 0x80;
                }
                if (sw0 & KEY_MK) {
                    sw |= 0x100;
                }
                if (sw0 & KEY_HK) {
                    sw |= 0x200;
                }
                if (sw0 & KEY_L1) {
                    sw |= 0x400;
                }
                if (sw0 & KEY_L2) {
                    sw |= 0x800;
                }
                if (sw0 & KEY_START) {
                    sw |= 0x1000;
                }
                if (sw0 & KEY_SELECT) {
                    sw |= 0x2000;
                }
                if (player_work[ctr].gc_grv_flag) {
                    sw0 = player_work[ctr].l_lev;
                    if (sw0 & 1) {
                        sw |= 0x10000;
                    }
                    if (sw0 & 2) {
                        sw |= 0x20000;
                    }
                    sw0 = player_work[ctr].r_lev;
                    if (sw0 & 1) {
                        sw |= 0x40000;
                    }
                    if (sw0 & 2) {
                        sw |= 0x80000;
                    }
                    sw0 = player_work[ctr].gc_jump_lev;
                    if (sw0 & 1) {
                        sw |= 0x100000;
                    }
                    if (sw0 & 2) {
                        sw |= 0x200000;
                    }
                    sw0 = player_work[ctr].s1_dir;
                    if (sw0 & 1) {
                        sw |= 0x400000;
                    }
                    if (sw0 & 2) {
                        sw |= 0x800000;
                    }
                    if (sw0 & 4) {
                        sw |= 0x1000000;
                    }
                    if (sw0 & 8) {
                        sw |= 0x2000000;
                    }
                    sw0 = player_work[ctr].s1_lev;
                    if (sw0 & 1) {
                        sw |= 0x4000000;
                    }
                    if (sw0 & 2) {
                        sw |= 0x8000000;
                    }
                }
                if ((player_work[ctr].chr_dir && player_work[ctr].pl_id) ||
                    (!player_work[ctr].chr_dir && !player_work[ctr].pl_id)) {
                    a_work = sw;
                    sw &= ~(KEY_LEFT | KEY_RIGHT);
                    if (a_work & KEY_LEFT) {
                        sw |= KEY_RIGHT;
                    }
                    if (a_work & KEY_RIGHT) {
                        sw |= KEY_LEFT;
                    }
                }
                rec_buff[tp->rep_ctr1++] = sw;
                tp->rep_ctr0--;
                if (tp->rep_ctr0 > 0) {
                    break;
                }
                rec_buff[tp->rep_ctr1] = 0x8000;
                tp->rep_flag = 0;
                tp->rep_r_no++;
                tp->rep_timer = 60;
                break;
            case 2:
                player_work[ctr].sw_buff->new = 0;
                player_work[ctr].l_lev = 0;
                player_work[ctr].r_lev = 0;
                player_work[ctr].gc_jump_lev = 1;
                player_work[ctr].s1_dir = 0;
                player_work[ctr].s1_lev = 0;
                emw->sw_buff->new = 0;
                emw->l_lev = 0;
                emw->r_lev = 0;
                emw->gc_jump_lev = 1;
                emw->s1_dir = 0;
                emw->s1_lev = 0;
                if (--tp->rep_timer < 0) {
                    tp->rep_r_no++;
                    tp->rep_timer = 0;
                    tp->record_flag = 1;
                }
                break;
            case 3:
                player_work[ctr].sw_buff->new = 0;
                player_work[ctr].l_lev = 0;
                player_work[ctr].r_lev = 0;
                player_work[ctr].gc_jump_lev = 1;
                player_work[ctr].s1_dir = 0;
                player_work[ctr].s1_lev = 0;
                emw->sw_buff->new = 0;
                emw->l_lev = 0;
                emw->r_lev = 0;
                emw->gc_jump_lev = 1;
                emw->s1_dir = 0;
                emw->s1_lev = 0;
                break;
            }
            break;
        case 6:
            if (!tp->record_flag) {
                player_work[ctr].sw_buff->new = 0;
                player_work[ctr].sw_buff->old = 0;
                player_work[ctr].l_lev = 0;
                player_work[ctr].r_lev = 0;
                player_work[ctr].gc_jump_lev = 1;
                player_work[ctr].s1_dir = 0;
                player_work[ctr].s1_lev = 0;
                player_work[ctr].gc_lev_keep = 0;
                break;
            }
            player_work[ctr].l_lev = 0;
            player_work[ctr].r_lev = 0;
            player_work[ctr].s1_dir = 0;
            player_work[ctr].s1_lev = 0;
            player_work[ctr].gc_lev_keep = 0;
            switch (tp->rep_r_no) {
            case 0:
                tp->rep_r_no++;
                if (tp->rep_flag) {
                    rec_buff[tp->rep_ctr1] = 0x8000;
                    tp->rep_flag = 0;
                }
                tp->rep_ctr0 = tp->rep_ctr1 = 0;
                break;
            case 1:
                player_work[ctr].sw_buff->new = 0;
                if (Sys->game_demo_flag) {
                    break;
                }
                sw = rec_buff[tp->rep_ctr1++];
                if (sw & 0x8000) {
                    tp->rep_ctr1 = 0;
                    tp->rep_ctr0 = 30;
                    tp->rep_r_no = 2;
                    break;
                }
                if ((player_work[ctr].chr_dir && player_work[ctr].pl_id) ||
                    (!player_work[ctr].chr_dir && !player_work[ctr].pl_id)) {
                    a_work = sw;
                    sw &= ~(KEY_LEFT | KEY_RIGHT);
                    if (a_work & KEY_LEFT) {
                        sw |= KEY_RIGHT;
                    }
                    if (a_work & KEY_RIGHT) {
                        sw |= KEY_LEFT;
                    }
                }
                if (sw & 0x1) {
                    player_work[ctr].sw_buff->new |= KEY_UP;
                }
                if (sw & 0x2) {
                    player_work[ctr].sw_buff->new |= KEY_DOWN;
                }
                if (sw & 0x4) {
                    player_work[ctr].sw_buff->new |= KEY_LEFT;
                }
                if (sw & 0x8) {
                    player_work[ctr].sw_buff->new |= KEY_RIGHT;
                }
                if (sw & 0x10) {
                    player_work[ctr].sw_buff->new |= KEY_LP;
                }
                if (sw & 0x20) {
                    player_work[ctr].sw_buff->new |= KEY_MP;
                }
                if (sw & 0x40) {
                    player_work[ctr].sw_buff->new |= KEY_HP;
                }
                if (sw & 0x80) {
                    player_work[ctr].sw_buff->new |= KEY_LK;
                }
                if (sw & 0x100) {
                    player_work[ctr].sw_buff->new |= KEY_MK;
                }
                if (sw & 0x200) {
                    player_work[ctr].sw_buff->new |= KEY_HK;
                }
                if (sw & 0x400) {
                    player_work[ctr].sw_buff->new |= KEY_L1;
                }
                if (sw & 0x800) {
                    player_work[ctr].sw_buff->new |= KEY_L2;
                }
                if (sw & 0x1000) {
                    player_work[ctr].sw_buff->new |= KEY_START;
                }
                if (sw & 0x2000) {
                    player_work[ctr].sw_buff->new |= KEY_SELECT;
                }
                if (player_work[ctr].gc_grv_flag) {
                    if (sw & 0x10000) {
                        player_work[ctr].l_lev |= 1;
                    }
                    if (sw & 0x20000) {
                        player_work[ctr].l_lev |= 2;
                    }
                    if (sw & 0x40000) {
                        player_work[ctr].r_lev |= 1;
                    }
                    if (sw & 0x80000) {
                        player_work[ctr].r_lev |= 2;
                    }
                    if (sw & 0x100000) {
                        player_work[ctr].gc_jump_lev |= 1;
                    }
                    if (sw & 0x200000) {
                        player_work[ctr].gc_jump_lev |= 2;
                    }
                    if (sw & 0x400000) {
                        player_work[ctr].s1_dir |= 1;
                    }
                    if (sw & 0x800000) {
                        player_work[ctr].s1_dir |= 2;
                    }
                    if (sw & 0x1000000) {
                        player_work[ctr].s1_dir |= 4;
                    }
                    if (sw & 0x2000000) {
                        player_work[ctr].s1_dir |= 8;
                    }
                    if (sw & 0x4000000) {
                        player_work[ctr].s1_lev |= 1;
                    }
                    if (sw & 0x8000000) {
                        player_work[ctr].s1_lev |= 2;
                    }
                }
                break;
            case 2:
                if (--tp->rep_ctr0 < 0) {
                    tp->rep_ctr0 = 0;
                    tp->rep_r_no = 1;
                }
                player_work[ctr].sw_buff->new = 0;
                player_work[ctr].gc_jump_lev = 1;
                break;
            }
            break;
        }
    }
    training_disp();
}

/* the damage's level from the training's option */
static inline void TrainingTurboSet(void)
{
    static char turbo_tbl[5] = { 0, 3, 5, 6, 7 };

    if (Sys->cs_mode_flag == HOME_TRAINING) {
        Sys->turbo_mode = CS_Train_Work.option[4];
        Sys->turbo_speed = turbo_tbl[CS_Train_Work.option[4]];
        turbo_init();
    }
}

/* the buttons listed, emptied */
static inline void CmdBuffInit(void)
{
    memset(cmd_buff, 0, sizeof(cmd_buff));
}

/* the training's settings given to each side and to the fight */
void TrainingWorkSet(void)
{
    char id;

    if (Sys->cs_mode_flag != HOME_TRAINING) {
        return;
    }
    id = (Sys->cs_player_flag & 1) != 0;
    if (CS_Train_Work.dummy[5] == 0) {
        Sys->life_type[id] = 2;
    } else {
        CS_Train_Work.dummy[5] = 0;
        Sys->life_type[id] = 2;
    }
    Sys->super_type[id] = CS_Train_Work.dummy[0];
    Sys->act_type[id] = CS_Train_Work.dummy[1];
    Sys->guard_type[id] = CS_Train_Work.dummy[2];
    Sys->gc_min[id] = CS_Train_Work.dummy[6];
    Sys->sit_up_type[id] = CS_Train_Work.dummy[4];
    Sys->counter_ok[id] = CS_Train_Work.dummy[3];
    if (CS_Train_Work.player[5] == 0) {
        Sys->life_type[id ^ 1] = 2;
    } else {
        CS_Train_Work.player[5] = 0;
        Sys->life_type[id ^ 1] = 2;
    }
    Sys->super_type[id ^ 1] = CS_Train_Work.player[0];
    Sys->act_type[id ^ 1] = CS_Train_Work.player[1];
    Sys->guard_type[id ^ 1] = CS_Train_Work.player[2];
    Sys->gc_min[id ^ 1] = CS_Train_Work.player[6];
    Sys->sit_up_type[id ^ 1] = 0;
    Sys->counter_ok[id ^ 1] = 0;
    CS_Train_Work.rep_r_no = 0;
    TrainingTurboSet();
    Sys->nando1 = CS_Train_Work.option[2];
    Sys->damage_level = CS_Train_Work.option[3];
    nando_init();
    CmdBuffInit();
    if (CS_Train_Work.option[0]) {
        return;
    }
    CS_Train_Work.dm_new[0] = 0;
    CS_Train_Work.dm_new[1] = 0;
    CS_Train_Work.dm_total[0] = 0;
    CS_Train_Work.dm_total[1] = 0;
    CS_Train_Work.dm_max[0] = 0;
    CS_Train_Work.dm_max[1] = 0;
    CS_Train_Work.cmb_max[0] = 0;
    CS_Train_Work.cmb_max[1] = 0;
    CS_Train_Work.piyo_pnt[0] = 0;
    CS_Train_Work.piyo_pnt[1] = 0;
    CS_Train_Work.piyo_max[0] = 0;
    CS_Train_Work.piyo_max[1] = 0;
    vital_buff0[0] = 0;
    vital_total[0] = 0;
    vital_buff0[1] = 0;
    vital_total[1] = 0;
}

/* the players' buttons listed, unless the option hides them */
static inline void CmdBuffPut(void)
{
    if (CS_Train_Work.option[1] == 0) {
        if (Sys->cs_player_flag & 1) {
            if (player_work[0].gc_grv_flag == 0) {
                cmd_buff_set(&player_work[0]);
            } else {
                cmd_buff_set2(&player_work[0]);
            }
        }
        if (Sys->cs_player_flag & 2) {
            if (player_work[1].gc_grv_flag == 0) {
                cmd_buff_set(&player_work[1]);
            } else {
                cmd_buff_set2(&player_work[1]);
            }
        }
        SysTransSet(draw_cmdbuff);
    }
}

/* the player's damage, combo and stun shown, the recording's time, and the buttons listed */
static void training_disp(void)
{
    int x;
    int id;

    if (CS_Pause_Work.pause_flag) {
        return;
    }
    if (CS_Train_Work.option[0] == 0) {
        if (Sys->cs_player_flag == 1) {
            x = 366;
            id = 1;
        } else {
            x = 22;
            id = 0;
        }
        GTrPrint((unsigned short)x, 80, 8, "DAMAGE       %5d", (unsigned short)CS_Train_Work.dm_new[id]);
        GTrPrint((unsigned short)x, 96, 8, "COMBO DAMAGE %5d", (unsigned short)CS_Train_Work.dm_total[id]);
        GTrPrint((unsigned short)x, 112, 8, "MAX DAMAGE   %5d", CS_Train_Work.dm_max[id]);
        GTrPrint((unsigned short)x, 128, 8, "MAX COMBO     %4d", CS_Train_Work.cmb_max[id]);
        GTrPrint((unsigned short)x, 144, 8, "STUN       %3d/%3d", player_work[id].pl_piyo_pnt, player_work[id].pl_piyo_max);
    }
    if (CS_Train_Work.dummy[1] == 5) {
        if (!Sys->game_demo_flag) {
            switch (CS_Train_Work.rep_r_no) {
            case 0:
            case 1:
                GTrPrint(208, 160, 16, "RECORDING...%2d", CS_Train_Work.rep_ctr0 / 60);
                break;
            case 2:
            case 3:
                GTrPrint(208, 160, 16, "RECORDING FINISH");
                break;
            }
        }
    } else {
        CmdBuffPut();
    }
}

/* the list drawn for the players */
static void draw_cmdbuff(void)
{
    if (Sys->cs_player_flag & 1) {
        cmdbuffsubput(&player_work[0]);
    }
    if (Sys->cs_player_flag & 2) {
        cmdbuffsubput(&player_work[1]);
    }
}

/* the list's ten lines, each its stick's arrow and its buttons */
static void cmdbuffsubput(PLW *pw)
{
    char buff[16];
    unsigned short cmd;
    char i;
    char num;
    short cmd_posx_tbl[2] = { 16, 592 };
    CMD_BUFF *cbp;
    int y;

    for (i = 0, cbp = cmd_buff, y = 90; i < 10; i++, cbp++) {
        cmd = cbp->cmd;
        memset(buff, -1, sizeof(buff));
        num = 0;
        if (cmd != 0) {
            if ((cmd & (KEY_UP | KEY_LEFT)) == (KEY_UP | KEY_LEFT)) {
                buff[num] = 0x95;
                num++;
            } else if ((cmd & (KEY_UP | KEY_RIGHT)) == (KEY_UP | KEY_RIGHT)) {
                buff[num] = 0x97;
                num++;
            } else if ((cmd & (KEY_DOWN | KEY_LEFT)) == (KEY_DOWN | KEY_LEFT)) {
                buff[num] = 0x93;
                num++;
            } else if ((cmd & (KEY_DOWN | KEY_RIGHT)) == (KEY_DOWN | KEY_RIGHT)) {
                buff[num] = 0x91;
                num++;
            } else if ((cmd & KEY_UP) == KEY_UP) {
                buff[num] = 0x96;
                num++;
            } else if ((cmd & KEY_DOWN) == KEY_DOWN) {
                buff[num] = 0x92;
                num++;
            } else if ((cmd & KEY_LEFT) == KEY_LEFT) {
                buff[num] = 0x94;
                num++;
            } else if ((cmd & KEY_RIGHT) == KEY_RIGHT) {
                buff[num] = 0x90;
                num++;
            }
            if ((cmd & KEY_LP) == KEY_LP) {
                buff[num] = 0x98;
                num++;
            }
            if ((cmd & KEY_MP) == KEY_MP) {
                buff[num] = 0x9A;
                num++;
            }
            if ((cmd & KEY_HP) == KEY_HP) {
                buff[num] = 0x9C;
                num++;
            }
            if ((cmd & KEY_LK) == KEY_LK) {
                buff[num] = 0x99;
                num++;
            }
            if ((cmd & KEY_MK) == KEY_MK) {
                buff[num] = 0x9B;
                num++;
            }
            if ((cmd & KEY_HK) == KEY_HK) {
                buff[num] = 0x9D;
                num++;
            }
            if ((cmd & KEY_START) == KEY_START) {
                buff[num] = 0x9E;
                num++;
            }
            if ((cmd & KEY_SELECT) == KEY_SELECT) {
                buff[num] = 0x9F;
                num++;
            }
            cmddraw((unsigned char *)buff, cmd_posx_tbl[pw->pl_id], y, pw->pl_id);
            y += 32;
        }
    }
}

/* a side's buttons this frame put on the list: a line counted on while they stay the same */
static void cmd_buff_set(PLW *pw)
{
    int i;
    unsigned short sw;

    sw = pw->sw_buff->new & KEY_LEVER;
    sw |= pw->sw_buff->on & (KEY_SELECT | KEY_BUTTON);
    if ((pw->sw_buff->old & KEY_LEVER) && sw == cmd_buff[0].cmd) {
        if (cmd_buff[0].tm < 999) {
            cmd_buff[0].tm++;
        }
        return;
    }
    if (sw) {
        for (i = 9; i > 0; i--) {
            cmd_buff[i] = cmd_buff[i - 1];
        }
        cmd_buff[0].cmd = sw;
        cmd_buff[0].tm = 1;
    }
}

/* The same for the analog mode: a trigger's press listed once, as its level's kick or punch, and the face buttons
   it reads as the lever. */
static void cmd_buff_set2(PLW *pw)
{
    int i;
    unsigned short sw = 0;

    if (osr == 0) {
        switch (pw->r_lev) {
        case 0:
            break;
        case 1:
            sw |= KEY_LK;
            break;
        case 2:
            sw |= KEY_MK;
            break;
        case 3:
            sw |= KEY_HK;
            break;
        }
        if (sw) {
            osr = 1;
        }
    } else if (pw->r_lev == 0) {
        osr = 0;
    }
    if (osl == 0) {
        switch (pw->l_lev) {
        case 0:
            break;
        case 1:
            sw |= KEY_LP;
            break;
        case 2:
            sw |= KEY_MP;
            break;
        case 3:
            sw |= KEY_HP;
            break;
        }
        if (sw) {
            osl = 1;
        }
    } else if (pw->l_lev == 0) {
        osl = 0;
    }
    if (pw->sw_buff->on & KEY_LP) {
        sw |= KEY_RIGHT;
    }
    if (pw->sw_buff->on & KEY_MP) {
        sw |= KEY_LEFT;
    }
    if (pw->sw_buff->on & KEY_LK) {
        sw |= KEY_DOWN;
    }
    if (pw->sw_buff->on & KEY_MK) {
        sw |= KEY_UP;
    }
    if (pw->sw_buff->on & KEY_L1) {
        sw |= KEY_START;
    }
    if (sw) {
        for (i = 9; i > 0; i--) {
            cmd_buff[i] = cmd_buff[i - 1];
        }
        cmd_buff[0].cmd = sw;
        cmd_buff[0].tm = 1;
    }
}

/* a line's icons, to the right for the left side and to the left for the right */
static void cmddraw(unsigned char *buff, short sx, short sy, char id)
{
    int i;

    print.type = 16;
    print.cx = (float)sx;
    print.cy = (float)sy;
    print.str[1] = 0;
    i = 0;
    while (buff[i] != 0xFF) {
        print.str[0] = buff[i];
        FontPut(&print, 10.0f);
        i++;
        if (id == 0) {
            print.cx += 32;
        } else {
            print.cx -= 32;
        }
    }
}
