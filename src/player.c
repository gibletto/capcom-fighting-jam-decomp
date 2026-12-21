/* player: the fighters' shared state machine: moves, attacks, jumps, damage and the checks between them. */
#include "player.h"
#include "key.h"
#include "o_sub0.h"
#include "plsub1.h"
#include "scroll.h"
#include "system.h"
#include "nando.h"
#include "eft.h"
#include "q_sound.h"
#include "o_sub2.h"
#include "pldef.h"
#include "emdef.h"
#include "plsub0.h"
#include "pit.h"
#include "check.h"
#include "sysdemo.h"
#include "chrdef.h"
#include "pl18.h"
#include "pl2d.h"
#include "pl19.h"
#include "set.h"
#include "set05.h"
#include "emsub1.h"
#include "enemy.h"
#include "pls18.h"
#include "camera.h"
#include "softdip.h"
#include "stdlib.h"
#include "string.h"

/* the button that cuts the fighters' entrance short */
#ifdef TARGET_PS2
#define SKIP_KEY KEY_SELECT
#else
#define SKIP_KEY KEY_START
#endif

#pragma inline_depth(4)

short vit_rcv_timer[2];
char vit_rcv_ok[2];
unsigned char analog_l_shot_on[2];
unsigned char analog_r_shot_on[2];
unsigned short analog_l_shot_keep[2];
unsigned short analog_r_shot_keep[2];
unsigned char nage_flag[2];
short chr_dir_buff;
short pl_x_buff;
short em_x_buff;
unsigned char pl_action_flag[2];

static void vit_rcv_sub(PLW *pw);
static void pl_mv000(PLW *pw);
static void pl_mv001(PLW *pw);
static void pl_mv002(PLW *pw);
static void pl_mv003(PLW *pw);
static void pl_mv010(PLW *pw);
static void pl_mv011(PLW *pw);
static void pl_mv012(PLW *pw);
static void pl_mv013(PLW *pw);
static void pl_mv020(PLW *pw);
static void pl_mv021(PLW *pw);
static void pl_mv022(PLW *pw);
static void pl_mv023(PLW *pw);
static void pl_mv030(PLW *pw);
static void pl_mv031(PLW *pw);
static void pl_mv032(PLW *pw);
static void pl_mv033(PLW *pw);
static void pl_mv034(PLW *pw);
static void pl_mv035(PLW *pw);
static void pl_mv036(PLW *pw);
static void pl_mv037(PLW *pw);
static void pl_mv038(PLW *pw);
static void pl_mv039(PLW *pw);
static void pl_mv03a(PLW *pw);
static void pl_mv03b(PLW *pw);
static void ana_jump(PLW *pw);
static void pl_walk_move(PLW *pw);
static void ana_ujp0(PLW *pw);
static void ana_ujp1(PLW *pw);
static void ana_ujp10(PLW *pw);
static void ana_ujp11(PLW *pw);
static void ana_ujp12(PLW *pw);
static void ana_ujp13(PLW *pw);
static void ana_ujp14(PLW *pw);
static void ana_ujp15(PLW *pw);
static void ana_ujp16(PLW *pw);
static void ana_ujp17(PLW *pw);
static void ana_ujp18(PLW *pw);
static void ana_ujp19(PLW *pw);
static void ana_ujp1a(PLW *pw);
static void ana_ujp1b(PLW *pw);
static void ana_ujp2(PLW *pw);
static void ana_ujp3(PLW *pw);
static void ana_njp_sub(PLW *pw);
static void ana_ujp_now(PLW *pw);
static void ana_njp0(PLW *pw);
static void ana_njp1(PLW *pw);
static void ana_njp2(PLW *pw);
static void ana_njp3(PLW *pw);
static void pl_mv040(PLW *pw);
static void pl_mv041(PLW *pw);
static void pl_mv060(PLW *pw);
static void pl_mv061(PLW *pw);
static void pl_mv062(PLW *pw);
static void pl_mv063(PLW *pw);
static void pl_mv064(PLW *pw);
static void pl_mv0C0(PLW *pw);
static void pl_mv0C1(PLW *pw);
static void pl_mv0C2(PLW *pw);
static void pl_mv0C3(PLW *pw);
static void pl_mv0D0(PLW *pw);
static void pl_mv0E0(PLW *pw);
static void pl_mv0E1(PLW *pw);
static void pl_mv0E2(PLW *pw);
static void pl_mv0F0(PLW *pw);
static void pl_mv0F1(PLW *pw);
static void pl_mv0F2(PLW *pw);
static void pl_mv100(PLW *pw);
static void pl_mv101(PLW *pw);
static void pl_mv102(PLW *pw);
static void pl_mv110(PLW *pw);
static void pl_mv111(PLW *pw);
static void pl_mv112(PLW *pw);
static void pl_mv113(PLW *pw);
static void pl_mv114(PLW *pw);
static void pl_mv130(PLW *pw);
static void pl_mv131(PLW *pw);
static void pl_mv140(PLW *pw);
static void pl_dm00(PLW *pw);
static void pl_dm01(PLW *pw);
static void pl_dm02(PLW *pw);
static void pl_dm03(PLW *pw);
static void pl_dm10(PLW *pw);
static void pl_dm11(PLW *pw);
static void pl_dm12(PLW *pw);
static void pl_dm13(PLW *pw);
static void pl_dm14(PLW *pw);
static void pl_dm20(PLW *pw);
static void pl_dm21(PLW *pw);
static void pl_dm22(PLW *pw);
static void pl_dm23(PLW *pw);
static void pl_dm24(PLW *pw);
static void pl_dm25(PLW *pw);
static void pl_dm30(PLW *pw);
static void pl_dm31(PLW *pw);
static void pl_dm40(PLW *pw);
static void pl_dm41(PLW *pw);
static void pl_dm42(PLW *pw);
static void pl_dm43(PLW *pw);
static void pl_dm44(PLW *pw);
static void pl_dm46(PLW *pw);
static void pl_dm47(PLW *pw);
static void pl_dm51(PLW *pw);
static void pl_dm52(PLW *pw);
static void pl_dm70(PLW *pw);
static void pl_dm71(PLW *pw);
static void pl_dm90(PLW *pw);
static void pl_dm91(PLW *pw);
static void pl_dmA0(PLW *pw);
static void pl_dmA1(PLW *pw);
static void pl_dmA2(PLW *pw);
static void pl_dmA20(PLW *pw);
static void pl_dmA200(PLW *pw);
static void pl_dmA201(PLW *pw);
static void pl_dmA202(PLW *pw);
static void pl_dmA203(PLW *pw);
static void pl_dmA21(PLW *pw);
static void pl_dmA22(PLW *pw);
static void pl_dmA220(PLW *pw);
static void pl_dmA221(PLW *pw);
static void pl_dmA222(PLW *pw);
static void pl_dmA23(PLW *pw);
static void pl_dmA24(PLW *pw);
static void pl_dmA240(PLW *pw);
static void pl_dmA241(PLW *pw);
static void pl_dmB0(PLW *pw);
static void pl_dmB1(PLW *pw);
static void pl_dmA_walk_set(PLW *pw);
static void pl_dmA_jump_set(PLW *pw);
static void pl_dmC0(PLW *pw);
static void pl_dmC1(PLW *pw);
static void pl_move20(PLW *pw);
static void pl_move21(PLW *pw);
static void pl_move22(PLW *pw);
static void pl_move23(PLW *pw);
static void pl_move30(PLW *pw);
static void pl_move31(PLW *pw);
static void pl_move32(PLW *pw);
static void pl_move40(PLW *pw);
static void pl_move41(PLW *pw);
static void pl_move42(PLW *pw);
static void pl_move43(PLW *pw);
static void plxx_lost0(PLW *pw);
static void plxx_lost1(PLW *pw);
static void plxx_lost2(PLW *pw);
static void plxx_lost3(PLW *pw);
static void pl_move60(PLW *pw);
static void pl_move61(PLW *pw);
static void pl_move70(PLW *pw);
static void pl_move71(PLW *pw);
static void pl_move72(PLW *pw);
static void down_esc_set(PLW *pw);
static int jgrd_esc_ck(PLW *pw);
static int sf3_down_esc_ck(PLW *pw);
static int sfz_down_esc_ck(PLW *pw);
static void catch_range(PLW *pw);

void (*pl_move_tbl[8])(PLW *) = { pl_move0, pl_move1, pl_move2, pl_move3, pl_move4, pl_move5, pl_move6, pl_move7 };
static void (*pl_move0_tbl[21])(PLW *) = {
    pl_mv00, pl_mv01, pl_mv02, pl_mv03, pl_mv04, pl_mv05, pl_mv06, pl_mv07, pl_mv08, pl_mv09, pl_mv0A, pl_mv0B,
    pl_mv0C, pl_mv0D, pl_mv0E, pl_mv0F, pl_mv10, pl_mv11, pl_mv00, pl_mv13, pl_mv14,
};

/* the animation of each damage_type, and of a fighter felled by each damage_vec */
const unsigned char damage_tbl[59] = {
    1,  2,  3,  1,  2,  3,  4,  5,  6,  7,  8,  9,  24, 19, 23, 19, 3,  6,  34, 3,
    6,  19, 3,  6,  19, 19, 33, 19, 29, 32, 46, 33, 27, 19, 19, 3,  6,  6,  19, 1,
    3,  6,  19, 1,  1,  1,  1,  1,  6,  3,  61, 61, 3,  3,  3,  3,  3,  6,  19,
};
const unsigned char dm_down0_tbl[16] = { 38, 39, 39, 38, 38, 38, 38, 38, 37, 37, 37, 36, 36, 36, 36, 36 };
const short hover_pos_tbl[16] = { 0, 1, 0, 1, 0, 1, 0, 1, 0, -1, 0, -1, 0, -1, 0, -1 };

/* the damage is over: pl_move1_exit runs next */
static inline void pl_move1_exit_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 1;
    pw->routine_2 = 2;
    pw->routine_3 = 0;
    pw->reversal_ok = 1;
    pl_piyo_stop(pw);
}

/* knocked out: down for good (pl_move6) */
static inline void pl_dm_ko_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 6;
    pw->routine_2 = 0;
    pw->routine_3 = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    pw->pl_sleep_flag = 1;
    pl_char_set(pw, 1, 27);
}

/* flung into the air, counted as a hit there, with damage_type's animation */
static inline void dm_tobi_set(PLW *pw)
{
    pw->jump_flag = -1;
    pw->tobi_dm_cnt++;
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
    }
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
}

/* the roll command, from the ground */
static inline int roll_cmd_ck(PLW *pw)
{
    if (pw->roll_flag && pw->pl_enemy_flag == 0 && pw->jump_flag == 0) {
        return cmd_MM_check(pw);
    }
    return 0;
}

/* an attack button pressed while blocking: it stays in chain_sw_buff */
static inline int pl_atck_buff_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && (pw->chain_sw_buff & KEY_BUTTON)) {
        return 1;
    }
    return 0;
}

/* a player's jump, not in a demo or once the game has stopped */
static inline int pl_jump_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && Sys->game_demo_flag == 0 && Sys->here_busy_flag == 0 && Sys->time_over_flag == 0
        && (pw->pl_sw_buff.new & KEY_UP)) {
        return 1;
    }
    return 0;
}

static inline void pl_sit_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 1;
    pw->routine_3 = 0;
    pl_char_set(pw, 0, 7);
}

/* the lever sideways, and not up or down */
static inline int pl_walk_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && !(pw->pl_sw_buff.new & (KEY_UP | KEY_DOWN))
        && (pw->pl_sw_buff.new & (KEY_FORWARD | KEY_BACK))) {
        return 1;
    }
    return 0;
}

/* the walk speed: dir 0 forward, else back */
static inline void pl_walk_rate_set(PLW *pw)
{
    if (pw->dir == 0) {
        pw->rate_x = pw->walk_rate_ptr->front;
    } else {
        pw->rate_x = pw->walk_rate_ptr->back;
    }
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
    }
}

/* facing the opponent, walking the way dir says */
static inline void pl_walk_char_set(PLW *pw)
{
    pw->chr_dir = pw->pl_chr_dir;
    if (pw->dir == 0) {
        pl_char_set(pw, 0, 2);
    } else {
        pl_char_set(pw, 0, 3);
    }
    pl_walk_rate_set(pw);
}

/* the round's start or end is being shown: the fighter waits, out of reach */
static inline int pl_here_busy_ck(PLW *pw)
{
    if (Sys->here_busy_flag) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 3;
        pw->muteki_flag = 1;
        pl_char_set(pw, 0, 42);
        return 1;
    }
    return 0;
}

/* walking forward, or back if the lever isn't forward */
static inline void pl_walk_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 2;
    pw->routine_3 = 1;
    pw->pl_stand_flag = 0;
    if (pw->pl_sp_buff.new & KEY_FORWARD) {
        pw->dir = 0;
        pl_char_set(pw, 0, 2);
    } else {
        pw->dir = 1;
        pl_char_set(pw, 0, 3);
    }
    pl_walk_rate_set(pw);
}

/* the dashes of a run_dash_flag character, entered as commands */
static inline int pl_fdash_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && pw->run_dash_flag) {
        return pw->fdash_flag;
    }
    return 0;
}

static inline int pl_bdash_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && pw->run_dash_flag) {
        return pw->bdash_flag;
    }
    return 0;
}

/* the triangle jump: a character with pl_delta_tbl kicks off the wall it jumped at, with up and toward it held */
static inline int pl_delta_ck(PLW *pw)
{
    if (pl_delta_tbl[pw->pl_type] == 1 && pw->disp_pos.yy.w.h > pw->land_pos + 32 && pw->dir
        && (pw->pl_sw_buff.new & KEY_UP) && pw->pl_kabe_flag != 0) {
        if (pw->rate_x > 0) {
            if (pw->pl_kabe_flag == 2 && (pw->pl_io_buff.new & KEY_LEFT)) {
                return 1;
            }
        } else if (pw->rate_x < 0) {
            if (pw->pl_kabe_flag == 1 && (pw->pl_io_buff.new & KEY_RIGHT)) {
                return 1;
            }
        }
    }
    return 0;
}

static inline void pl_delta_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 3;
    pw->routine_3 = 5;
    pw->dir = 1;
    if (pw->pl_kabe_flag == 1) {
        pw->chr_dir = 0;
    } else {
        pw->chr_dir = 1;
    }
    pl_char_set(pw, 0, 60);
}

/* the dashes in the air, entered as commands */
static inline int pl_jfdash_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && pw->j_fdash_flag) {
        return pw->fdash_flag;
    }
    return 0;
}

static inline int pl_jbdash_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && pw->j_bdash_flag) {
        return pw->bdash_flag;
    }
    return 0;
}

/* a character with jump_2nd_flag jumps once more in the air, on the way up, with the lever up */
static inline int pl_jump_2nd_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && Sys->game_demo_flag == 0 && Sys->here_busy_flag == 0 && Sys->time_over_flag == 0
        && pw->jump_2nd_flag == 1 && pw->jump_2nd_ok == 0 && pw->rate_y < 0 && (pw->pl_sw_buff.new & KEY_UP)) {
        return 1;
    }
    return 0;
}

/* the frames a move may still be cancelled in run down */
static inline void cancel_cnt_dec(PLW *pw)
{
    if (pw->esc_cancel_cnt) {
        pw->esc_cancel_cnt--;
    }
    if (pw->cancel_cnt) {
        pw->cancel_cnt--;
    }
    if (pw->sp_cancel_cnt) {
        pw->sp_cancel_cnt--;
    }
}

/* a new jump attack may be made */
static inline void jatck_reset(PLW *pw)
{
    pw->chain_sw_buff = 0;
    pw->hit_flag = 0;
    pw->pl_touroku_flag = 0;
    pw->jatck_shot = 0;
}

/* a short hop: three quarters as high */
static inline void sjump_set(PLW *pw)
{
    pw->rate_y = pw->rate_y * 75 / 100;
    pw->timer = 0;
    pw->sjump_flag = -1;
}

/* a player's jump is a short hop when the lever is let go before take-off; with gc_grv_flag, also when it is not
   held hard */
static inline void sjump_ck(PLW *pw)
{
    if (pw->small_jump_flag == 1 && pw->pl_enemy_flag == 0) {
        if (pw->gc_grv_flag == 0) {
            if ((pw->pl_sw_buff.new & KEY_UP) == 0) {
                sjump_set(pw);
            }
        } else if ((pw->pl_sw_buff.new & KEY_UP) == 0) {
            sjump_set(pw);
        } else if (pw->gc_jump_lev == 0) {
            sjump_set(pw);
        }
    }
}

/* turned to face the attacker, unless its attack keeps the direction */
static inline void dm_dir_set(PLW *pw)
{
    if (pw->vs_player->dm_chr_dir_fix == 0) {
        pw->chr_dir = pw->pl_chr_dir;
    }
}

/* burning, shocked, frozen ...: the status starts its colour and its effect */
static inline void dm_status_set(PLW *pw, int status, int color, int type)
{
    if (pw->pl_dm_status != status) {
        pw->pl_dm_status = status;
        pw->pl_color_chg = color;
        ef_fire_set(pw, type);
    }
}

/* the damage begins at once, unless the hit stop holds it */
static inline void dm_start(PLW *pw)
{
    if (pw->hs_timer == 0 && pw->hs_timer2 == 0) {
        pl_dm_init1(pw);
    }
}

/* the SD form's action with the region's own character number */
static inline void sd_char_set(PLW *pw, short loca_no, short no)
{
#ifdef TARGET_PS2
    pl_char_set(pw, 1, pw->loca_sabaki_chr + loca_no);
#else
    if (Sys->loca_flag) {
        pl_char_set(pw, 1, loca_no);
    } else {
        pl_char_set(pw, 1, no);
    }
#endif
}

/* flung at the speeds of dm_vector_tbl's row no: away from the attacker, or toward it on a shock */
static inline void dm_rate_set(PLW *pw, int no)
{
    const int *vec = &dm_vector_tbl[no * 4];

    if (pw->shock == 0) {
        pw->rate_x = -vec[0];
        pw->rate_gx = -vec[1];
    } else {
        pw->rate_x = vec[0];
        pw->rate_gx = vec[1];
    }
    pw->rate_y = vec[2];
    pw->rate_gy = vec[3];
}

/* into damage8: invincible, playing animation 47 to its end */
static inline void pl_dm8_set(PLW *pw)
{
    pw->damage_r_no = 8;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    dm_dir_set(pw);
    pw->hs_timer = 0;
    pw->hs_timer2 = 0;
    pw->muteki_flag = 1;
    pl_char_set(pw, 1, 47);
}

/* faces the opponent, once more than 8 dots away */
static inline void pl_chr_dir_set(PLW *pw, PLW *em)
{
    short dist = pw->disp_pos.xx.w.h - em->disp_pos.xx.w.h;
    unsigned char dir;

    if (dist < 0) {
        dist = -dist;
        dir = 1;
    } else {
        dir = 0;
    }
    dist += 8;
    if (dist > 16) {
        pw->pl_chr_dir = dir;
    }
}

/* the fighter's frame, or its start */
static inline void player_move_sub(PLW *pw)
{
    if (pw->routine_0 == 0) {
        pl_init(pw);
        pw->in_screen = 1;
        pw->chr_dir = pw->pl_id ^ 1;
    } else {
        target_dist(pw);
        vit_rcv_sub(pw);
        pl_move_2(pw);
    }
}

/* Both fighters' frame: which way they face, their levers and moves, then which of them is drawn in front. */
void player_move(void)
{
    pl_chr_dir_set(&player_work[0], &player_work[1]);
    pl_chr_dir_set(&player_work[1], &player_work[0]);
    player_work[0].old_jump_flag = player_work[0].jump_flag;
    player_work[1].old_jump_flag = player_work[1].jump_flag;
    player_work[0].reversal_flag = 0;
    player_work[1].reversal_flag = 0;
    nage_flag[0] = 0;
    nage_flag[1] = 0;
    if (Sys->slow_busy_flag == 0) {
        pl_lever_set(&player_work[0]);
        pl_lever_set(&player_work[1]);
        player_move_main();
    }
    if (player_work[0].yusen_flag || player_work[1].yusen_flag) {
        player_work[0].pl_chr_prio = 0;
        player_work[1].pl_chr_prio = 0;
        if (player_work[0].yusen_flag != 0) {
            if (player_work[0].yusen_flag < 0) {
                if (player_work[1].yusen_flag < 0) {
                    player_work[1].pl_chr_prio += 8;
                } else {
                    player_work[0].pl_chr_prio += 8;
                }
            } else {
                player_work[1].pl_chr_prio += 8;
            }
        } else if (player_work[1].yusen_flag < 0) {
            player_work[1].pl_chr_prio += 8;
        } else {
            player_work[0].pl_chr_prio += 8;
        }
        if (player_work[0].pl_chr_prio < player_work[1].pl_chr_prio) {
            player_work[0].obj_prio = 3;
            player_work[1].obj_prio = 4;
        } else {
            player_work[0].obj_prio = 4;
            player_work[1].obj_prio = 3;
        }
    } else {
        pl_yusen_set(&player_work[0]);
        pl_yusen_set(&player_work[1]);
        if (player_work[0].catch_flag == 0 && player_work[1].catch_flag == 0) {
            if (player_work[0].pl_chr_prio < player_work[1].pl_chr_prio) {
                player_work[0].obj_prio = 3;
                player_work[1].obj_prio = 4;
            } else {
                player_work[0].obj_prio = 4;
                player_work[1].obj_prio = 3;
            }
        } else if (player_work[0].catch_flag == 1) {
            if (player_work[1].pl_catch_prio == 0) {
                player_work[0].obj_prio = 4;
                player_work[1].obj_prio = 3;
            } else {
                player_work[0].obj_prio = 3;
                player_work[1].obj_prio = 4;
            }
        } else if (player_work[0].pl_catch_prio == 0) {
            player_work[1].obj_prio = 4;
            player_work[0].obj_prio = 3;
        } else {
            player_work[1].obj_prio = 3;
            player_work[0].obj_prio = 4;
        }
    }
}

/* Both fighters move, the one catching first; with no catch, either may go first. */
void player_move_main(void)
{
    if (player_work[0].catch_flag != 0 || player_work[1].catch_flag != 0) {
        if (player_work[0].catch_flag > 0) {
            player_move_sub(&player_work[0]);
            player_move_sub(&player_work[1]);
        } else {
            player_move_sub(&player_work[1]);
            player_move_sub(&player_work[0]);
        }
    } else if ((Rnd() & 1) == 0) {
        player_move_sub(&player_work[0]);
        player_move_sub(&player_work[1]);
        if (player_work[0].catch_flag < 0) {
            player_move_sub(&player_work[0]);
        }
    } else {
        player_move_sub(&player_work[1]);
        player_move_sub(&player_work[0]);
        if (player_work[1].catch_flag < 0) {
            player_move_sub(&player_work[1]);
        }
    }
}

/* Reads the fighter's lever and buttons into pl_io_buff, then pl_sw_buff and pl_sp_buff, the left and right of
 * pl_sw_buff and atck_lever turned to the way it faces. The analog shots hold their strength while pressed. */
void pl_lever_set(PLW *pw)
{
    unsigned short sw;
    unsigned short a_shot_buff;

    if (pw->pl_enemy_flag == 0) {
        pw->pl_io_buff.old = pw->pl_io_buff.new;
        pw->pl_io_buff.on1 = pw->pl_io_buff.on;
        if (pw->gc_grv_flag == 0) {
            pw->pl_io_buff.new = pw->sw_buff->new;
        } else {
            if (analog_l_shot_on[pw->pl_id] == 0) {
                if (pw->l_lev) {
                    analog_l_shot_on[pw->pl_id] = 1;
                    switch (pw->l_lev) {
                    case 1:
                        a_shot_buff = KEY_LP;
                        break;
                    case 2:
                        a_shot_buff = KEY_MP;
                        break;
                    case 3:
                    default:
                        a_shot_buff = KEY_HP;
                        break;
                    }
                    analog_l_shot_keep[pw->pl_id] = a_shot_buff;
                }
            } else if (pw->l_lev == 0) {
                analog_l_shot_on[pw->pl_id] = 0;
                analog_l_shot_keep[pw->pl_id] = 0;
            }
            if (analog_r_shot_on[pw->pl_id] == 0) {
                if (pw->r_lev) {
                    analog_r_shot_on[pw->pl_id] = 1;
                    switch (pw->r_lev) {
                    case 1:
                        a_shot_buff = KEY_LK;
                        break;
                    case 2:
                        a_shot_buff = KEY_MK;
                        break;
                    case 3:
                    default:
                        a_shot_buff = KEY_HK;
                        break;
                    }
                    analog_r_shot_keep[pw->pl_id] = a_shot_buff;
                }
            } else if (pw->r_lev == 0) {
                analog_r_shot_on[pw->pl_id] = 0;
                analog_r_shot_keep[pw->pl_id] = 0;
            }
            sw = pw->sw_buff->new & (KEY_START | KEY_SELECT | KEY_L1 | KEY_L2 | KEY_LEVER);
            if (pw->sw_buff->new & KEY_LK) {
                pw->gc_LL_flag = 1;
            } else {
                pw->gc_LL_flag = 0;
            }
            if (pw->sw_buff->new & KEY_MK) {
                pw->gc_MM_flag = 1;
            } else {
                pw->gc_MM_flag = 0;
            }
            if (pw->sw_buff->new & KEY_MP) {
                pw->gc_HH_flag = 1;
            } else {
                pw->gc_HH_flag = 0;
            }
            if (pw->sw_buff->new & KEY_LP) {
                pw->gc_PPP_flag = 1;
            } else {
                pw->gc_PPP_flag = 0;
            }
            if (pw->sw_buff->new & KEY_L1) {
                pw->gc_Prv_flag = 1;
            } else {
                pw->gc_Prv_flag = 0;
            }
            pw->pl_io_buff.new = sw | analog_l_shot_keep[pw->pl_id] | analog_r_shot_keep[pw->pl_id];
        }
        pw->pl_io_buff.on = pw->pl_io_buff.new & ~pw->pl_io_buff.old;
        pw->pl_io_buff.off = pw->pl_io_buff.old & ~pw->pl_io_buff.new;
        pw->pl_io_buff.trg = pw->pl_io_buff.new ^ pw->pl_io_buff.old;
        pw->pl_sw_buff.old = pw->pl_sw_buff.new;
        pw->pl_sw_buff.on1 = pw->pl_sw_buff.on;
        pw->pl_sw_buff.new = pw->pl_io_buff.new;
        pw->pl_sw_buff.on = pw->pl_io_buff.on;
        pw->pl_sw_buff.off = pw->pl_io_buff.off;
        pw->atck_lever = pw->pl_sw_buff.new;
        if (pw->pl_chr_dir) {
            sw = pw->atck_lever & (KEY_LEFT | KEY_RIGHT);
            if (sw && sw != (KEY_LEFT | KEY_RIGHT)) {
                pw->atck_lever ^= KEY_LEFT | KEY_RIGHT;
            }
        }
        if (pw->chr_dir) {
            sw = pw->pl_sw_buff.new & (KEY_LEFT | KEY_RIGHT);
            if (sw && sw != (KEY_LEFT | KEY_RIGHT)) {
                pw->pl_sw_buff.new ^= KEY_LEFT | KEY_RIGHT;
            }
            sw = pw->pl_sw_buff.on & (KEY_LEFT | KEY_RIGHT);
            if (sw && sw != (KEY_LEFT | KEY_RIGHT)) {
                pw->pl_sw_buff.on ^= KEY_LEFT | KEY_RIGHT;
            }
            sw = pw->pl_sw_buff.off & (KEY_LEFT | KEY_RIGHT);
            if (sw && sw != (KEY_LEFT | KEY_RIGHT)) {
                pw->pl_sw_buff.off ^= KEY_LEFT | KEY_RIGHT;
            }
        }
        pw->pl_sw_buff.trg = pw->pl_sw_buff.new ^ pw->pl_sw_buff.old;
        pw->pl_sp_buff.old = pw->pl_sp_buff.new;
        pw->pl_sp_buff.on1 = pw->pl_sp_buff.on;
        pw->pl_sp_buff.new = pw->pl_io_buff.new;
        pw->pl_sp_buff.on = pw->pl_io_buff.on;
        pw->pl_sp_buff.off = pw->pl_io_buff.off;
        if (pw->pl_chr_dir) {
            sw = pw->pl_sp_buff.new & (KEY_LEFT | KEY_RIGHT);
            if (sw && sw != (KEY_LEFT | KEY_RIGHT)) {
                pw->pl_sp_buff.new ^= KEY_LEFT | KEY_RIGHT;
            }
            sw = pw->pl_sp_buff.on & (KEY_LEFT | KEY_RIGHT);
            if (sw && sw != (KEY_LEFT | KEY_RIGHT)) {
                pw->pl_sp_buff.on ^= KEY_LEFT | KEY_RIGHT;
            }
            sw = pw->pl_sp_buff.off & (KEY_LEFT | KEY_RIGHT);
            if (sw && sw != (KEY_LEFT | KEY_RIGHT)) {
                pw->pl_sp_buff.off ^= KEY_LEFT | KEY_RIGHT;
            }
        }
        pw->pl_sp_buff.trg = pw->pl_sp_buff.new ^ pw->pl_sp_buff.old;
        if (pl_win_ck(pw) == 1) {
            pw->atck_lever = 0;
            /* the arcade's test is always true */
            if (pw->routine_1 != 4 || pw->routine_1 != 6) {
                memset(&pw->pl_sw_buff, 0, sizeof(PL_SW) * 3);
            }
        }
    } else {
        memset(&pw->pl_sw_buff, 0, sizeof(PL_SW) * 3);
    }
}

/* puts the fighter at its start, at full vitality (or the vitality it kept, or its handicap) */
void pl_init(PLW *pw)
{
    land_pos_set(pw);
    pl_to_clr(pw);
    pw->be_flag = 1;
    pw->routine_0++;
    pw->routine_1 = 7;
    pw->routine_2 = 0;
    pw->routine_3 = 0;
    pw->level_up_dis_time = 0;
    pw->disp_pos = pl_init_pos_tbl[pw->pl_id];
    pw->land_pos = pw->disp_pos.yy.w.h;
    pl_type_set(pw);
    oni_tbl_set();
    pl_action_flag[pw->pl_id] = 0;
    if (pw->gc_grv_flag == 1) {
        analog_l_shot_on[pw->pl_id] = 0;
        analog_l_shot_keep[pw->pl_id] = 0;
        analog_r_shot_on[pw->pl_id] = 0;
        analog_r_shot_keep[pw->pl_id] = 0;
    }
    pw->pl_piyo_flag = 0;
    pw->dm_dm_cnt = 0;
    pw->win_flag = 0;
    pw->ref_finish_kind = 0;
    pw->damage_new = pw->damage_max;
    pw->damage_old = pw->damage_max;
    if (Sys->battle_type == 1) {
        pw->damage_new = pw->damage_max;
        pw->damage_old = pw->damage_max;
    }
    if (Sys->cs_mode_flag == HOME_SURVIVAL) {
        if (pw->pl_demo_bit & 0x10) {
            pw->damage_new = pw->keep_damage_new;
            pw->damage_old = pw->keep_damage_new;
        } else {
            pw->damage_new = pw->damage_max;
            pw->damage_old = pw->damage_max;
        }
    }
    if (Sys->cs_mode_flag == HOME_VERSUS || Sys->cs_mode_flag == HOME_REPLAY) {
        pw->damage_old = pw->damage_new = pw->damage_max / 8 * Sys->handicap[pw->pl_id];
        pw->vs_damage_max = pw->damage_new;
    }
    pl_char_set(pw, 0, 0);
    if (Sys->appear_skip) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        land_pos_set(pw);
        pl_to_clr(pw);
        pw->pl_stand_flag = 0;
        pl_char_set(pw, 0, 0);
    }
}

/* clears the system commands and the fighter's own */
void pl_com_all_clr(PLW *pw)
{
    int i;

    for (i = 0; i < 12; i++) {
        pl_com_clr(&pw->sys_com_work[i]);
    }
    pl_sp_clr_jmp[pw->pl_type](pw);
}

void pl_command_clr(PLW *pw)
{
    int i;

    for (i = 0; i < 24; i++) {
        pl_com_clr(&pw->command_work[i]);
    }
}

/* also inlined in pl_special_ck */
#pragma auto_inline on
void pl_com_clr(COM_WORK *cw)
{
    cw->pl_check_no = 0;
    cw->pl_check_ptr = 0;
    cw->pl_check_cnt = 0;
    cw->pl_check_dir = 0;
    cw->pl_check_timer = 0;
    cw->pl_sw_flag = 0;
    cw->pl_check_ok = 0;
}
#pragma auto_inline reset

/* A fighter's frame: its specials checked, then its timers and the move of its routine_1. */
void pl_move_2(PLW *pw)
{
    PLW *em = pw->vs_player;

    if ((pw->pl_special_req | em->pl_special_req) == 0) {
        if (pw->pl_enemy_flag) {
            if (em_eye_ck(pw) == 1) {
                em_eye_set(pw);
            }
        } else {
            pl_special_ck(pw);
        }
        timer_dec_sub(pw);
        pl_move_tbl[pw->routine_1](pw);
    } else if (pw->pl_special_req) {
        if (pw->pl_enemy_flag) {
            if (em_eye_ck(pw) == 1) {
                em_eye_set(pw);
            }
        } else {
            pl_special_ck(pw);
        }
        timer_dec_sub(pw);
        pl_move_tbl[pw->routine_1](pw);
    }
    if (pw->pl_dead_vc == 2) {
        pw->pl_dead_vc = 3;
        pw->pl_dead_vc_time = 3;
        slow_time_set(pw, 0);
    }
    if (pw->pl_dead_vc == 3 && --pw->pl_dead_vc_time == 0) {
        pw->pl_dead_vc = 4;
        if (pw->damage_type != 34) {
            /* the arcade reads the flag from the fighter KO'd, not from Shin Akuma */
            if (em->pl_type != PL_SHIN_GOUKI || PL2D_LW(pw)->ko_mute_flag == 0) {
                CpSnd_pl_vo_Req(pw, 0);
            }
        } else {
            CpSnd_pl_vo_Req(pw, 23);
        }
    }
    if (pw->be_flag && pw->code_ptr->atck_hit == 0) {
        pw->vs_player->hit_type = 0;
    }
}

/* With life_type 1 or 2 the vitality comes back 200 a frame, once vit_rcv_timer runs out. */
static void vit_rcv_sub(PLW *pw)
{
    if (pw->routine_1 != 0 || special_req_ck() == 1) {
        return;
    }
    switch (Sys->life_type[pw->pl_id]) {
    case 2:
    case 1:
        break;
    case 0:
    case 3:
        return;
    }
    if (vit_rcv_ok[pw->pl_id]) {
        if (Sys->cs_mode_flag == HOME_VERSUS || Sys->cs_mode_flag == HOME_REPLAY) {
            if (pw->damage_new == pw->vs_damage_max) {
                vit_rcv_ok[pw->pl_id] = 0;
            } else {
                pw->damage_new += 200;
                if (pw->damage_new > pw->vs_damage_max) {
                    pw->damage_new = pw->vs_damage_max;
                }
            }
        } else if (pw->damage_new == pw->damage_max) {
            vit_rcv_ok[pw->pl_id] = 0;
        } else {
            pw->damage_new += 200;
            if (pw->damage_new > pw->damage_max) {
                pw->damage_new = pw->damage_max;
            }
        }
    } else if (vit_rcv_timer[pw->pl_id]) {
        if (--vit_rcv_timer[pw->pl_id] == 0) {
            vit_rcv_ok[pw->pl_id] = 1;
        }
    } else {
        vit_rcv_ok[pw->pl_id] = 1;
    }
}

/* counts the fighter's timers down a frame; the block timers stop in the hit stop */
void timer_dec_sub(PLW *pw)
{
    if (pw->pl_shl_cnt < 0) {
        pw->pl_shl_cnt = 0;
    }
    if (special_req_ck() == 0 && pw->hs_timer == 0 && pw->hs_timer2 == 0) {
        if (pw->level_up_dis_time) {
            pw->level_up_dis_time--;
        }
        if (pw->block_extra) {
            pw->block_extra--;
        }
        if (pw->block_f_timer) {
            pw->block_f_timer--;
        }
        if (pw->block_f_disable) {
            pw->block_f_disable--;
        }
        if (pw->block_d_timer) {
            pw->block_d_timer--;
        }
        if (pw->block_d_disable) {
            pw->block_d_disable--;
        }
        if (pw->block_j_timer) {
            pw->block_j_timer--;
        }
        if (pw->block_j_disable) {
            pw->block_j_disable--;
        }
    }
    if (pw->j_grd_disable) {
        pw->j_grd_disable--;
    }
    if (pw->oricom_flag) {
        if (pw->routine_1 == 0 && pw->routine_2 == 8) {
            pw->sp_gauge = 0;
        } else if (--pw->oricom_timer == 0) {
            pw->oricom_timer = 2;
            pw->oricom_flag--;
            if (pw->oricom_flag <= 0) {
                pw->chain_sw_buff = 0;
                pw->oricom_flag = 0;
            }
            pw->sp_gauge = pw->oricom_flag;
            if (pw->sp_gauge > 170) {
                pw->sp_gauge = 170;
            }
        }
    }
    if (pw->muteki_timer) {
        pw->muteki_timer--;
    }
    if (pw->ori_muteki_timer) {
        pw->ori_muteki_timer--;
    }
    if (pw->hit_muteki_timer) {
        pw->hit_muteki_timer--;
    }
    if (pw->reversal_ok) {
        pw->reversal_ok--;
    }
    if (pw->hs_timer == 0 && pw->hs_timer2 == 0) {
        if (pw->aerial_timer) {
            pw->aerial_timer--;
        }
        if (pw->no_catch_cnt) {
            pw->no_catch_cnt--;
        }
    } else {
        if (pw->hs_timer2) {
            pw->hs_timer2--;
        }
        if (pw->hs_timer) {
            pw->hs_timer--;
        }
    }
    if (pw->pl_piyo_ctr && --pw->pl_piyo_ctr <= 0) {
        pw->pl_piyo_pnt = 0;
    }
    pw->pl_yure_x = 0;
    if (pw->pl_yure_timer) {
        pw->pl_yure_timer--;
        if (pw->pl_yure_timer & 1) {
            pw->pl_yure_x = 1;
        } else {
            pw->pl_yure_x = -1;
        }
    }
}

/* how far the opponent's push box is from this fighter */
void target_dist(PLW *pw)
{
    HIT_RANGE range;
    short d0;
    short d1;
    PLW *em = pw->vs_player;

    if (pw->be_flag) {
        if (em->pat_tbl_ptr->oshi) {
            range = em->oshi_tbl_ptr[em->pat_tbl_ptr->oshi];
            d0 = range.atari_dx;
            d1 = -range.atari_lx;
            if (pw->pl_chr_dir != 1) {
                d0 = -d0;
                d1 = -d1;
            }
            d1 = d0 + d1;
            d1 += em->disp_pos.xx.w.h;
            d0 = d1 - pw->disp_pos.xx.w.h;
            if (d0 < 0) {
                d0 = -d0;
            }
            pw->em_target_dist = d0;
        } else {
            d0 = em->disp_pos.xx.w.h - pw->disp_pos.xx.w.h;
            if (d0 < 0) {
                d0 = -d0;
            }
            pw->em_target_dist = d0;
        }
    }
}

/* A fighter's move, by routine_2; the hit stop only animates it. The computer reads its next move first. */
void pl_move0(PLW *pw)
{
    if (pw->hs_timer || pw->hs_timer2) {
        if (pw->hs_timer2) {
            hs_char_move2(pw);
        } else if (pw->hs_timer) {
            hs_char_move(pw);
        }
        pw->chain_sw_buff |= pw->pl_sw_buff.on;
    } else {
        if (pw->pl_enemy_flag && (Sys->game_demo_flag == 0 || Sys->time_over_flag == 0 || Sys->here_busy_flag == 0)
            && !(pw->routine_2 == 9 || pw->routine_2 == 10 || pw->routine_2 == 19 || pw->routine_2 == 12
                 || pw->routine_2 == 13 || pw->routine_2 == 14 || pw->routine_2 == 15 || pw->routine_2 == 17)) {
            enemy_read(pw);
            if (pw->routine_0 == 1 && pw->routine_1 == 2) {
                pl_move_2(pw);
                return;
            }
        }
        pl_move0_tbl[pw->routine_2](pw);
    }
    pl_range_ck(pw);
}

/* standing */
void pl_mv00(PLW *pw)
{
    static void (*pl_mv00_tbl[4])(PLW *) = { pl_mv000, pl_mv001, pl_mv002, pl_mv003 };

    pw->ukemi_disable = 0;
    pl_mv00_tbl[pw->routine_3](pw);
}

/* the computer's fighter may stay crouched */
static void pl_mv000(PLW *pw)
{
    pw->routine_3++;
    pw->pl_appear_end = 0;
    if (pw->pl_enemy_flag && pw->pl_stand_flag) {
        pw->routine_3++;
        pl_char_set(pw, 0, 1);
        pl_mv002(pw);
    } else {
        if (pw->chrno != 1 || pw->tblno != 75) {
            pl_char_set(pw, 0, 0);
        }
        pl_mv001(pw);
    }
}

/* standing */
static void pl_mv001(PLW *pw)
{
    pw->pl_stand_flag = 0;
    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pl_here_busy_ck(pw) == 1 || Sys->game_demo_flag) {
        pl_char_move(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (pl_turn_ck(pw)) {
            pl_turn_set(pw);
        } else {
            pl_char_move(pw);
        }
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else if (pl_sit_ck(pw) == 1) {
        pl_sit_set(pw);
    } else if (pl_walk_ck(pw) == 1) {
        pl_walk_set(pw);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_turn_ck(pw)) {
        pl_turn_set(pw);
    } else {
        pl_char_move(pw);
    }
}

/* crouched: up once the lever is let go */
static void pl_mv002(PLW *pw)
{
    pw->pl_stand_flag = 1;
    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pl_here_busy_ck(pw) == 1) {
        pl_char_move(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (pl_turn_ck(pw)) {
            pl_turn_set(pw);
        } else {
            pl_char_move(pw);
        }
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else if (pl_sit_ck(pw) == 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 1;
        pw->routine_3 = 2;
        pl_char_set(pw, 0, 4);
    } else if (pl_turn_ck(pw)) {
        pl_turn_set(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl_mv003(PLW *pw)
{
    pl_char_move(pw);
}

/* crouching */
void pl_mv01(PLW *pw)
{
    static void (*pl_mv01_tbl[4])(PLW *) = { pl_mv010, pl_mv011, pl_mv012, pl_mv013 };

    pw->ukemi_disable = 0;
    pl_mv01_tbl[pw->routine_3](pw);
}

static void pl_mv010(PLW *pw)
{
    pw->routine_3++;
    if (pw->pl_enemy_flag) {
        pl_char_set(pw, 0, 7);
    }
    pl_mv011(pw);
}

/* crouching: up again once the lever is let go */
static void pl_mv011(PLW *pw)
{
    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (pl_turn_ck(pw)) {
            pl_turn_set(pw);
        } else if (pw->trans.seq_type < 0) {
            pl_to_sit(pw);
        } else {
            pl_char_move(pw);
        }
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else if (pl_sit_ck(pw) == 0) {
        if (pl_walk_ck(pw) == 1) {
            pl_walk_set(pw);
        } else if (pl_fdash_ck(pw) == 1) {
            pl_fdash_set(pw);
        } else if (pl_bdash_ck(pw) == 1) {
            pl_bdash_set(pw);
        } else {
            pw->routine_3++;
            pl_char_set(pw, 0, (unsigned char)pw->trans.chr01 + 4);
        }
    } else if (pl_turn_ck(pw)) {
        pl_turn_set(pw);
    } else if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl_mv012(PLW *pw)
{
    pw->routine_3++;
    if (pw->pl_enemy_flag) {
        pl_char_set(pw, 0, 4);
    }
    pl_mv013(pw);
}

/* standing up: down again with the lever down */
static void pl_mv013(PLW *pw)
{
    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (pl_turn_ck(pw)) {
            pl_turn_set(pw);
        } else if (pw->trans.seq_type < 0) {
            pl_to_normal(pw);
        } else {
            pl_char_move(pw);
        }
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else if (pl_sit_ck(pw) == 1) {
        pw->routine_3 = 0;
        pl_char_set(pw, 0, (unsigned char)pw->trans.chr01 + 7);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_turn_ck(pw)) {
        pl_turn_set(pw);
    } else if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* walking */
void pl_mv02(PLW *pw)
{
    static void (*pl_mv02_tbl[4])(PLW *) = { pl_mv020, pl_mv021, pl_mv022, pl_mv023 };

    pw->ukemi_disable = 0;
    pl_mv02_tbl[pw->routine_3](pw);
}

static void pl_mv020(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pl_walk_char_set(pw);
    pl_mv021(pw);
}

/* walking: the computer's fighter turns the way em_dir says */
static void pl_mv021(PLW *pw)
{
    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pl_here_busy_ck(pw) == 1) {
        pl_char_move(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (pl_turn_ck(pw)) {
            pl_walk_char_set(pw);
            pl_mv021(pw);
        } else if (pw->em_dir != pw->dir) {
            pw->dir = pw->em_dir;
            pl_walk_char_set(pw);
            pl_mv021(pw);
        } else {
            pl_walk_move(pw);
        }
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else if (pl_sit_ck(pw) == 1) {
        pl_sit_set(pw);
    } else if (pl_walk_ck(pw) == 0) {
        pl_to_normal(pw);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_turn_ck(pw)) {
        pl_turn_set(pw);
    } else {
        pl_walk_sub(pw);
    }
}

static void pl_mv022(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pl_walk_rate_set(pw);
    pl_mv023(pw);
}

/* the computer's fighter walking crouched; a player's stays crouched */
static void pl_mv023(PLW *pw)
{
    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pl_here_busy_ck(pw) == 1) {
        pl_char_move(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (pl_turn_ck(pw)) {
            pw->chr_dir = pw->pl_chr_dir;
            pl_walk_rate_set(pw);
            pl_mv023(pw);
        } else if (pw->em_dir != pw->dir) {
            pw->dir = pw->em_dir;
            pw->chr_dir = pw->pl_chr_dir;
            pl_walk_rate_set(pw);
            pl_mv023(pw);
        } else {
            pw->disp_pos.xx.l += pw->rate_x;
            pl_char_move(pw);
        }
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else {
        pl_to_sit(pw);
    }
}

/* jumping */
void pl_mv03(PLW *pw)
{
    static void (*pl_mv03_tbl[12])(PLW *) = {
        pl_mv030, pl_mv031, pl_mv032, pl_mv033, pl_mv034, pl_mv035,
        pl_mv036, pl_mv037, pl_mv038, pl_mv039, pl_mv03a, pl_mv03b,
    };

    pw->ukemi_disable = 0;
    if (pw->pl_type == PL_ANAKARIS) {
        ana_jump(pw);
    } else {
        pl_mv03_tbl[pw->routine_3](pw);
    }
}

/* taking off */
static void pl_mv030(PLW *pw)
{
    if (--pw->timer <= 0) {
        pw->routine_3++;
        pw->pl_stand_flag = 0;
        pw->jump_flag = 1;
        pw->no_catch_cnt = 0;
        pw->j_grd_disable = 0;
        sjump_ck(pw);
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 19);
        } else if (pw->dir == -1) {
            pl_char_set(pw, 0, 20);
        } else {
            pl_char_set(pw, 0, 18);
        }
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        if (pw->pl_type == PL_HYDRON) {
            pw->disp_pos.yy.w.h += 32;
        }
    }
    pl_char_move(pw);
}

/* in the air */
static void pl_mv031(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (pw->land_pos > pw->disp_pos.yy.w.h) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pw->chain_sw_buff = 0;
        pw->pl_touroku_flag = 0;
        pl_com_clr(&pw->sys_com_work[2]);
        pl_to_clr(pw);
        if (pw->pl_enemy_flag == 0) {
            if (pw->sjump_flag == -1) {
                pw->routine_3++;
                pw->sjump_flag = 0;
                pw->timer = 5;
                pl_char_set(pw, 0, 17);
            } else {
                pw->sjump_flag = 0;
                if (pl_nage_ck(pw) == 1) {
                    pl_nage_set(pw);
                } else if (pl_atck_ck(pw) == 1) {
                    pl_atck_set(pw);
                } else if (pl_turn_ck(pw)) {
                    pl_turn_set(pw);
                } else {
                    pw->routine_3++;
                    pw->timer = 0;
                    pl_char_set(pw, 0, 17);
                }
            }
        } else {
            pw->routine_3++;
            if (pw->sjump_flag == -1) {
                pw->sjump_flag = 0;
                pw->timer = 5;
                pl_char_set(pw, 0, 17);
            } else {
                pw->sjump_flag = 0;
                pw->timer = 0;
                pl_char_set(pw, 0, 17);
            }
        }
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else if (pw->pl_enemy_flag == 0) {
        if (pl_nage_ck(pw) == 1) {
            pl_nage_set(pw);
        } else if (pl_atck_ck(pw) == 1) {
            pl_jatck_set(pw);
        } else if (pl_hover_ck(pw) == 1) {
            pl_hover_set(pw);
        } else if (pl_jump_2nd_ck(pw) == 1) {
            pl_jump_2nd_set(pw);
        } else if (pl_guard_ck(pw) == 1) {
            pl_guard_set(pw);
        } else if (pl_jfdash_ck(pw) == 1 || pl_jbdash_ck(pw) == 1) {
            pl_jdash_set(pw);
        } else if (pl_delta_ck(pw) == 1) {
            pl_delta_set(pw);
        } else {
            pl_char_move(pw);
        }
    } else if (em_jatck_ck(pw) != 1) {
        if (em_delta_ck(pw) == 1) {
            pl_delta_set(pw);
        } else {
            pl_char_move(pw);
        }
    }
}

/* landed */
static void pl_mv032(PLW *pw)
{
    if (--pw->timer >= 0) {
        pl_char_move(pw);
    } else if (pw->pl_enemy_flag != 0) {
        enemy_reset(pw);
        pl_to_normal(pw);
    } else if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_turn_ck(pw)) {
        pl_turn_set(pw);
    } else {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 1;
        land_pos_set(pw);
        pl_to_clr(pw);
        pw->pl_stand_flag = 0;
    }
}

/* a jump attack */
static void pl_mv033(PLW *pw)
{
    cancel_cnt_dec(pw);
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (pw->land_pos > pw->disp_pos.yy.w.h && pw->rate_y < 0) {
        pw->pl_atck_flag = 0;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->chain_sw_buff = 0;
        pw->chain_flag = 0;
        pw->pl_touroku_flag = 0;
        pw->routine_3 = 2;
        if (pw->sjump_flag == -1) {
            pw->timer = 7;
            pl_char_set(pw, 0, 17);
        } else {
            pw->timer = 1;
            pl_char_set(pw, 0, 17);
        }
        pw->sjump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else if (pl_touroku(pw) == 1) {
        pw->chain_flag = 1;
        pw->pl_touroku_flag = 1;
        pl_jatck_set(pw);
        touroku_nando(pw);
        return;
    } else if (vampire_air_atck(pw) == 1) {
        pw->chain_flag = 1;
        pw->pl_touroku_flag = 1;
        pl_jatck_set(pw);
        touroku_nando(pw);
        return;
    }
    pl_char_move(pw);
    oricom_jatck_ck(pw);
}

/* guarding in the air */
static void pl_mv034(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        if (pw->pl_enemy_flag == 0) {
            if (pl_nage_ck(pw) == 1) {
                pl_nage_set(pw);
            } else if (pl_atck_ck(pw) == 1) {
                pl_atck_set(pw);
            } else if (pl_guard_ck(pw) == 1) {
                pl_guard_set(pw);
            } else if (pl_turn_ck(pw)) {
                pl_turn_set(pw);
            } else {
                pw->routine_3 = 2;
                pw->timer = 0;
                pl_char_set(pw, 0, 17);
            }
        } else {
            pw->routine_3 = 2;
            pw->timer = 0;
            pl_char_set(pw, 0, 17);
        }
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else if (pw->pl_enemy_flag == 0) {
        if (pl_nage_ck(pw) == 1) {
            pl_nage_set(pw);
        } else if (pl_atck_ck(pw) == 1) {
            pl_jatck_set(pw);
        } else if (pl_delta_ck(pw) == 1) {
            pl_delta_set(pw);
        } else {
            pl_char_move(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

/* bouncing off the wall: away, facing the other way */
static void pl_mv035(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3 = 1;
        pw->sjump_flag = 0;
        pw->rate_x = pw->jp_rate_ptr->f_rate_x;
        pw->rate_y = pw->jp_rate_ptr->f_rate_y;
        pw->rate_gx = pw->jp_rate_ptr->f_rate_gx;
        pw->rate_gy = pw->jp_rate_ptr->f_rate_gy;
        pw->chr_dir ^= 1;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        pl_char_set(pw, 0, 19);
        pl_trijump_sd(pw);
    } else {
        pl_char_move(pw);
    }
}

static void pl_mv036(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        if (pw->pl_enemy_flag == 0) {
            if (pl_nage_ck(pw) == 1) {
                pl_nage_set(pw);
            } else if (pl_atck_ck(pw) == 1) {
                pl_atck_set(pw);
            } else if (pl_guard_ck(pw) == 1) {
                pl_guard_set(pw);
            } else if (pl_turn_ck(pw)) {
                pl_turn_set(pw);
            } else {
                pw->routine_3 = 2;
                pw->timer = 0;
                pl_char_set(pw, 0, 17);
            }
        } else {
            pw->routine_3 = 2;
            pw->timer = 0;
            pl_char_set(pw, 0, 17);
        }
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else {
        if (--pw->timer0 <= 0) {
            pw->routine_3 = 1;
            pw->pl_atck_flag = 0;
        }
        pl_char_move(pw);
    }
}

/* the computer's jump, the way em_dir says */
static void pl_mv037(PLW *pw)
{
    pw->routine_3 = 0;
    pw->chr_dir = pw->pl_chr_dir;
    pw->em_no_guard = 0;
    pw->dir = pw->em_dir;
    pw->no_catch_cnt = 8;
    pw->pl_stand_flag = 0;
    if (pw->small_jump_flag == 1) {
        pw->timer = 6;
    } else if (pw->pl_type == PL_ZANGIEF || pw->pl_type == PL_HAUZER
               || pw->pl_type == PL_ALEX || pw->pl_type == PL_LEO) {
        pw->timer = 5;
    } else {
        pw->timer = 2;
    }
    pl_char_set(pw, 0, 16);
    pl_jump_rate(pw);
}

static void pl_mv038(PLW *pw)
{
    pl_to_ochi(pw);
}

/* taking off on a high jump: further, and straight up higher */
static void pl_mv039(PLW *pw)
{
    if (--pw->timer <= 0) {
        pw->routine_3 = 1;
        pw->pl_stand_flag = 0;
        pw->no_catch_cnt = 0;
        pw->jump_flag = 1;
        pw->j_grd_disable = 0;
        pw->rate_x = pw->rate_x * 15 / 10;
        pw->rate_gx = pw->rate_gx * 15 / 10;
        if (pw->dir == 0) {
            pw->rate_y = pw->rate_y * 115 / 100;
        }
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 19);
        } else if (pw->dir == -1) {
            pl_char_set(pw, 0, 20);
        } else {
            pl_char_set(pw, 0, 18);
        }
        ef_zanzo_set(pw, 1);
        pl_jump_sd(pw);
        ef_jmp_set(pw);
        if (pw->pl_type == PL_HYDRON) {
            pw->disp_pos.yy.w.h += 32;
        }
    } else {
        pl_char_move(pw);
    }
}

/* the computer's high jump, the way em_dir says */
static void pl_mv03a(PLW *pw)
{
    pw->routine_3 = 9;
    pw->chr_dir = pw->pl_chr_dir;
    pw->em_no_guard = 0;
    pw->dir = pw->em_dir;
    pw->no_catch_cnt = 8;
    pw->pl_stand_flag = 0;
    pw->sjump_flag = 1;
    if (pw->small_jump_flag == 1) {
        pw->timer = 6;
    } else if (pw->pl_type == PL_ZANGIEF || pw->pl_type == PL_HAUZER
               || pw->pl_type == PL_ALEX || pw->pl_type == PL_LEO) {
        pw->timer = 5;
    } else {
        pw->timer = 2;
    }
    pl_char_set(pw, 0, 16);
    pl_jump_rate(pw);
}

/* Jedah's hover: it bobs up and down until up is let go, or the time is up */
static void pl_mv03b(PLW *pw)
{
    if (pw->timer0 < 90) {
        if (pw->pl_enemy_flag == 0) {
            if ((pw->pl_sw_buff.new & KEY_UP) == 0) {
                pw->timer0 = 0;
            }
        } else {
            pw->timer0 = 0;
        }
    }
    if (--pw->timer0 < 0) {
        pl_char_set(pw, 0, 51);
        pw->routine_3 = 1;
    } else {
        pw->disp_pos.yy.w.h += hover_pos_tbl[pw->timer1 & 0xF];
        pw->timer1++;
        if (pw->pl_enemy_flag == 0) {
            if (pl_nage_ck(pw) == 1) {
                pl_nage_set(pw);
            } else if (pl_atck_ck(pw) == 1) {
                pl_jatck_set(pw);
            } else if (pl_jfdash_ck(pw) == 1 || pl_jbdash_ck(pw) == 1) {
                pl_jdash_set(pw);
            } else {
                pl_char_move(pw);
            }
        } else if (em_jatck_ck(pw) != 1) {
            if (em_delta_ck(pw) == 1) {
                pl_delta_set(pw);
            } else {
                pl_char_move(pw);
            }
        }
    }
}

/* Character 24's jumps */
static inline void ana_jump(PLW *pw)
{
    static void (*ana_ujp_tbl[12])(PLW *) = {
        ana_ujp0, ana_ujp1, ana_ujp2, ana_ujp3, pl_mv034, pl_mv035,
        pl_mv036, pl_mv037, pl_mv038, pl_mv039, pl_mv03a, pl_mv03b,
    };
    static void (*ana_njp_tbl[12])(PLW *) = {
        ana_njp0, ana_njp1, ana_njp2, ana_njp3, pl_mv034, pl_mv035,
        pl_mv036, pl_mv037, pl_mv038, pl_mv039, pl_mv03a, pl_mv03b,
    };

    pw->ukemi_disable = 0;
    if (pw->pl_damage_flag && pw->damage_type != -1) {
        pl_to_ochi(pw);
    }
    if (pw->dir) {
        ana_njp_tbl[pw->routine_3](pw);
    } else {
        ana_ujp_tbl[pw->routine_3](pw);
    }
}

/* an attack in the air, unless the round is over */
static inline void ana_jatck_ck(PLW *pw)
{
    if (Sys->time_over_flag == 0 && Sys->here_busy_flag == 0 && pl_atck_ck(pw) == 1) {
        pl_jatck_set(pw);
    }
}

/* the animation moves it up or down as it floats */
static inline void ana_float_move(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr00) {
        pw->disp_pos.yy.w.h += pw->trans.chr00;
        pw->trans.chr00 = 0;
    }
}

/* the lever while it floats: -1 to drop, 1 to rise once more, if it still may */
static inline int ana_float_lever_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0) {
        if (pw->pl_sp_buff.on & KEY_DOWN) {
            return -1;
        }
        if (PL18_LW(pw)->air_jump == 0) {
            return 0;
        }
        if (pw->pl_sp_buff.on & KEY_UP) {
            return 1;
        }
    }
    return 0;
}

/* Character 24's jump straight up: it floats a while, rising once more with the lever up, dropping with it down. */
static void ana_ujp0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->jump_flag = 1;
    PL18_LW(pw)->air_jump = 1;
    PL18_LW(pw)->float_timer = 119;
    PL18_LW(pw)->float_no = 0;
    pw->no_catch_cnt = 0;
    pw->j_grd_disable = 0;
    pl_char_set(pw, 0, 80);
    pl_jump_sd(pw);
    ef_jmp_set(pw);
}

static void ana_ujp1(PLW *pw)
{
    static void (*ana_ujp1_tbl[12])(PLW *) = {
        ana_ujp10, ana_ujp11, ana_ujp12, ana_ujp13, ana_ujp14, ana_ujp15,
        ana_ujp16, ana_ujp17, ana_ujp18, ana_ujp19, ana_ujp1a, ana_ujp1b,
    };

    if (pw->pl_enemy_flag == 0 && pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    }
    ana_ujp1_tbl[PL18_LW(pw)->float_no](pw);
}

/* rising */
static void ana_ujp10(PLW *pw)
{
    if (pw->trans.seq_type) {
        PL18_LW(pw)->float_no++;
    }
    ana_float_move(pw);
}

/* floating */
static void ana_ujp11(PLW *pw)
{
    if (--PL18_LW(pw)->float_timer < 0) {
        PL18_LW(pw)->float_no = 2;
        pl_char_set(pw, 0, 81);
    } else {
        switch (ana_float_lever_ck(pw)) {
        case -1:
            PL18_LW(pw)->float_no = 2;
            pl_char_set(pw, 0, 81);
            break;
        case 0:
        default:
            ana_ujp_now(pw);
            break;
        case 1:
            PL18_LW(pw)->float_no = 3;
            PL18_LW(pw)->float_timer = 119;
            PL18_LW(pw)->air_jump = 0;
            pl_char_set(pw, 0, 82);
            break;
        }
    }
}

/* dropping */
static void ana_ujp12(PLW *pw)
{
    if (pw->trans.seq_type) {
        pw->routine_3++;
        PL18_LW(pw)->float_no = 0;
    }
    ana_float_move(pw);
}

/* rising once more */
static void ana_ujp13(PLW *pw)
{
    if (pw->trans.seq_type) {
        PL18_LW(pw)->float_no++;
    }
    ana_float_move(pw);
    ana_jatck_ck(pw);
}

/* floating, the rise used up */
static void ana_ujp14(PLW *pw)
{
    if (--PL18_LW(pw)->float_timer < 0) {
        PL18_LW(pw)->float_no = 5;
        pl_char_set(pw, 0, 84);
    } else {
        switch (ana_float_lever_ck(pw)) {
        case -1:
            PL18_LW(pw)->float_no = 5;
            pl_char_set(pw, 0, 84);
            break;
        case 0:
        case 1:
        default:
            ana_ujp_now(pw);
            break;
        }
    }
}

static void ana_ujp15(PLW *pw)
{
    if (pw->trans.seq_type) {
        pw->routine_3++;
        PL18_LW(pw)->float_no = 0;
    }
    ana_float_move(pw);
    ana_jatck_ck(pw);
}

/* after an attack in the air: dropping */
static void ana_ujp16(PLW *pw)
{
    PL18_LW(pw)->float_no = 2;
    pl_char_set(pw, 0, 81);
}

/* after an attack in the air: floating on */
static void ana_ujp17(PLW *pw)
{
    PL18_LW(pw)->float_no = 1;
    if (--PL18_LW(pw)->float_timer < 0) {
        PL18_LW(pw)->float_no = 2;
        pl_char_set(pw, 0, 81);
    } else {
        switch (ana_float_lever_ck(pw)) {
        case -1:
            PL18_LW(pw)->float_no = 2;
            pl_char_set(pw, 0, 81);
            break;
        case 0:
        default:
            ana_ujp_now(pw);
            break;
        case 1:
            PL18_LW(pw)->float_no = 3;
            PL18_LW(pw)->float_timer = 119;
            PL18_LW(pw)->air_jump = 0;
            pl_char_set(pw, 0, 82);
            break;
        }
    }
}

static void ana_ujp18(PLW *pw)
{
    pw->routine_3++;
    PL18_LW(pw)->float_no = 0;
}

/* after an attack in the air: rising back to the float's height */
static void ana_ujp19(PLW *pw)
{
    pw->disp_pos.yy.w.h += 3;
    if (pw->land_pos + 57 < pw->disp_pos.yy.w.h) {
        PL18_LW(pw)->float_no = 4;
        pw->disp_pos.yy.w.h = pw->land_pos + 57;
        PL18_LW(pw)->float_timer = 119;
        PL18_LW(pw)->air_jump = 0;
    }
    pl_char_move(pw);
    ana_jatck_ck(pw);
}

/* after an attack in the air: floating on, the rise used up */
static void ana_ujp1a(PLW *pw)
{
    PL18_LW(pw)->float_no = 4;
    if (--PL18_LW(pw)->float_timer < 0) {
        PL18_LW(pw)->float_no = 5;
        pl_char_set(pw, 0, 84);
    } else {
        switch (ana_float_lever_ck(pw)) {
        case -1:
            PL18_LW(pw)->float_no = 5;
            pl_char_set(pw, 0, 84);
            break;
        case 0:
        case 1:
        default:
            ana_ujp_now(pw);
            break;
        }
    }
}

/* after an attack in the air: sinking to the ground */
static void ana_ujp1b(PLW *pw)
{
    pw->disp_pos.yy.w.h -= 3;
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
        PL18_LW(pw)->float_no = 2;
        pl_char_set(pw, 0, 81);
    } else {
        pl_char_move(pw);
        ana_jatck_ck(pw);
    }
}

/* landed */
static void ana_ujp2(PLW *pw)
{
    land_pos_set(pw);
    pw->jump_flag = 0;
    if (pw->pl_enemy_flag == 0) {
        if (pl_win_ck(pw) == 1) {
            pl_win_set(pw);
        } else if (pl_atck_ck(pw) == 1) {
            pl_atck_set(pw);
        } else if (pl_guard_ck(pw) == 1) {
            pl_guard_set(pw);
        } else if (pl_turn_ck(pw)) {
            pl_turn_set(pw);
        } else if (pw->trans.seq_type < 0) {
            if (pl_sit_ck(pw) == 1) {
                pl_to_sit(pw);
            } else {
                pl_to_normal(pw);
            }
        } else {
            pl_char_move(pw);
        }
    } else if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* after an attack in the air */
static void ana_ujp3(PLW *pw)
{
    cancel_cnt_dec(pw);
    if (--PL18_LW(pw)->float_timer < 0) {
        PL18_LW(pw)->float_timer = 0;
    }
    if (pw->trans.seq_type < 0) {
        pw->routine_3 = 1;
        pl_to_ochi(pw);
    } else {
        pl_char_move(pw);
    }
}

/* a second jump in the air, on the way down, with the lever up; the lever back turns it round */
static void ana_njp_sub(PLW *pw)
{
    if (PL18_LW(pw)->air_jump && pw->rate_y < -0x10000 && (pw->pl_sp_buff.on & KEY_UP)) {
        PL18_LW(pw)->air_jump--;
        jatck_reset(pw);
        pw->rate_y = -pw->rate_y;
        if (pw->dir < 0) {
            if (pw->atck_lever & KEY_FORWARD) {
                pw->dir = 1;
                pw->rate_x = -pw->rate_x;
            }
        } else if (pw->atck_lever & KEY_BACK) {
            pw->dir = -1;
            pw->rate_x = -pw->rate_x;
        }
    }
}

/* floating: drifting the way the lever says */
static void ana_ujp_now(PLW *pw)
{
    int ujp_rate;

    if (pw->pl_enemy_flag == 0 && (pw->atck_lever & (KEY_FORWARD | KEY_BACK))) {
        ujp_rate = 0x38000;
        if (pw->chr_dir == 0) {
            ujp_rate = -0x38000;
        }
        if (pw->atck_lever & KEY_FORWARD) {
            pw->disp_pos.xx.l += ujp_rate;
        } else {
            pw->disp_pos.xx.l -= ujp_rate;
        }
    }
    pl_char_move(pw);
    if (pw->trans.chr01) {
        if (pl_turn_ck(pw)) {
            pw->chr_dir = pw->pl_chr_dir;
            pl_char_set(pw, 0, 83);
        }
        ana_jatck_ck(pw);
    }
}

/* Character 24's jump forward or back: it may jump once more in the air. */
static void ana_njp0(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->pl_stand_flag = 0;
        pw->jump_flag = 1;
        PL18_LW(pw)->air_jump = 1;
        PL18_LW(pw)->float_timer = 119;
        PL18_LW(pw)->float_no = 0;
        pw->no_catch_cnt = 0;
        pw->j_grd_disable = 0;
        sjump_ck(pw);
        if (pw->dir == 1) {
            pl_char_set(pw, 0, 19);
        } else {
            pl_char_set(pw, 0, 20);
        }
        pl_jump_sd(pw);
        ef_jmp_set(pw);
    }
    pl_char_move(pw);
}

static void ana_njp1(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (pw->land_pos > pw->disp_pos.yy.w.h) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pw->chain_sw_buff = 0;
        pw->pl_touroku_flag = 0;
        pl_com_clr(&pw->sys_com_work[2]);
        pl_to_clr(pw);
        if (pw->pl_enemy_flag == 0) {
            if (pw->sjump_flag == -1) {
                pw->routine_3++;
                pw->sjump_flag = 0;
                pw->timer = 5;
                pl_char_set(pw, 0, 17);
            } else {
                pw->sjump_flag = 0;
                if (pl_atck_ck(pw) == 1) {
                    pl_atck_set(pw);
                } else if (pl_guard_ck(pw) == 1) {
                    pl_guard_set(pw);
                } else if (pl_turn_ck(pw)) {
                    pl_turn_set(pw);
                } else {
                    pw->routine_3++;
                    pw->timer = 0;
                    pl_char_set(pw, 0, 17);
                }
            }
        } else {
            pw->routine_3++;
            if (pw->sjump_flag == -1) {
                pw->sjump_flag = 0;
                pw->timer = 5;
                pl_char_set(pw, 0, 17);
            } else {
                pw->sjump_flag = 0;
                pw->timer = 0;
                pl_char_set(pw, 0, 17);
            }
        }
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else if (pl_turn_ck(pw)) {
        if (pw->dir == 1) {
            pw->dir = -1;
        } else {
            pw->dir = 1;
        }
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 0, 85);
    }
    if (pw->pl_enemy_flag == 0) {
        ana_njp_sub(pw);
        if (pw->land_pos + 28 <= pw->disp_pos.yy.w.h && pl_atck_ck(pw) == 1) {
            pl_jatck_set(pw);
        } else if (pl_guard_ck(pw) == 1) {
            pl_guard_set(pw);
        } else if (pl_delta_ck(pw) == 1) {
            pl_delta_set(pw);
        } else {
            pl_char_move(pw);
        }
    } else if (em_jatck_ck(pw) != 1) {
        if (em_delta_ck(pw) == 1) {
            pl_delta_set(pw);
        } else {
            pl_char_move(pw);
        }
    }
}

/* landed */
static void ana_njp2(PLW *pw)
{
    if (--pw->timer >= 0) {
        pl_char_move(pw);
    } else if (pw->pl_enemy_flag) {
        if (pw->trans.seq_type < 0) {
            pl_to_normal(pw);
        } else {
            pl_char_move(pw);
        }
    } else if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else if (pl_turn_ck(pw)) {
        pl_turn_set(pw);
    } else if (pw->trans.seq_type < 0) {
        if (pl_sit_ck(pw) == 1) {
            pl_to_sit(pw);
        } else {
            pl_to_normal(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

/* after the second jump */
static void ana_njp3(PLW *pw)
{
    cancel_cnt_dec(pw);
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1) {
        pw->pl_atck_flag = 0;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->chain_sw_buff = 0;
        pw->pl_touroku_flag = 0;
        pw->routine_3 = 2;
        if (pw->sjump_flag == -1) {
            pw->timer = 7;
            pl_char_set(pw, 0, 17);
        } else {
            pw->timer = 1;
            pl_char_set(pw, 0, 17);
        }
        pw->sjump_flag = 0;
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    } else {
        if (pw->trans.chr01) {
            pw->routine_3 = 1;
            jatck_reset(pw);
        }
        pl_char_move(pw);
    }
}

/* turning round */
void pl_mv04(PLW *pw)
{
    static void (*pl_mv04_tbl[2])(PLW *) = { pl_mv040, pl_mv041 };

    pw->ukemi_disable = 0;
    pl_mv04_tbl[pw->routine_3](pw);
}

/* turning round standing */
static void pl_mv040(PLW *pw)
{
    if (pw->pl_enemy_flag != 0) {
        if (pw->trans.seq_type < 0) {
            if (pw->pl_stand_flag == 0) {
                pl_to_normal(pw);
            } else {
                pl_to_sit(pw);
            }
        } else {
            pl_char_move(pw);
        }
    } else if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_walk_ck(pw) == 1) {
        pl_walk_set(pw);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_sit_ck(pw) == 1) {
        pw->routine_3++;
        if (pw->trans.chr01 == 3) {
            pl_to_sit(pw);
        } else {
            pl_char_set(pw, 0, (unsigned char)pw->trans.chr01 + 13);
        }
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else {
        pl_char_move(pw);
    }
}

/* turning round crouched */
static void pl_mv041(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pl_guard_set(pw);
    } else if (pl_walk_ck(pw) == 1) {
        pl_walk_set(pw);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_sit_ck(pw) == 0) {
        pw->routine_3 = 0;
        if (pw->trans.chr01 == 3) {
            pl_to_normal(pw);
        } else {
            pl_char_set(pw, 0, (unsigned char)pw->trans.chr01 + 10);
        }
    } else {
        pl_char_move(pw);
    }
}

/* attacking: a roll may cancel it, or a buffered attack follow on */
void pl_mv05(PLW *pw)
{
    pw->ukemi_disable = 0;
    if (pw->esc_cancel_cnt) {
        pw->esc_cancel_cnt--;
        if (roll_cmd_ck(pw) == 1) {
            pl_escape_set(pw);
            return;
        }
    }
    if (pw->cancel_cnt) {
        pw->cancel_cnt--;
    }
    if (pw->sp_cancel_cnt) {
        pw->sp_cancel_cnt--;
    }
    if (pw->jump_flag == 0) {
        if (pl_touroku(pw) == 1) {
            pw->routine_3 = 0;
            pw->chain_flag = 1;
            pw->pl_touroku_flag = 1;
            pl_atck_set(pw);
            touroku_nando(pw);
        } else {
            pl_mv05_jmp[pw->pl_type](pw);
        }
    } else if (pw->atck_status >= 2) {
        if (pl_touroku(pw) == 1) {
            pw->chain_flag = 1;
            pw->pl_touroku_flag = 1;
            pl_jatck_set(pw);
            touroku_nando(pw);
        } else {
            pl_mv05_jmp[pw->pl_type](pw);
        }
    } else {
        pl_mv05_jmp[pw->pl_type](pw);
    }
    oricom_atck_ck(pw);
}

/* guarding */
void pl_mv06(PLW *pw)
{
    static void (*pl_mv06_jmp[5])(PLW *) = { pl_mv060, pl_mv061, pl_mv062, pl_mv063, pl_mv064 };

    pw->ukemi_disable = 0;
    pl_mv06_jmp[pw->routine_3](pw);
}

/* guarding standing: crouching with the lever down, up again once the guard is let go */
static void pl_mv060(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (em_guard_ck(pw) == 1) {
            if (em->sit_grd_req == 0
                && (em->jump_flag || em->pl_stand_flag == 0)) {
                pw->chr_dir = pw->pl_chr_dir;
                pl_char_move(pw);
            } else {
                pw->routine_3 = 2;
                pw->pl_stand_flag = 1;
                pw->chr_dir = pw->pl_chr_dir;
                pl_char_set(pw, 0, 25);
            }
        } else {
            pl_to_normal(pw);
        }
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 0) {
        pw->routine_3++;
        if (pw->pl_chr_dir != pw->chr_dir) {
            pw->chr_dir = pw->pl_chr_dir;
        }
        pl_char_set(pw, 0, 23);
    } else if (pw->pl_sw_buff.new & KEY_DOWN) {
        pw->routine_3 = 2;
        pw->pl_stand_flag = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 0, 25);
    } else {
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_move(pw);
    }
}

/* guarding standing: the computer's fighter stays up until the animation ends */
static void pl_mv061(PLW *pw)
{
    if (pw->pl_enemy_flag != 0) {
        if (pw->trans.seq_type < 0) {
            pl_to_normal(pw);
        } else {
            pw->chr_dir = pw->pl_chr_dir;
            pl_char_move(pw);
        }
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pw->routine_3 = 0;
        pw->pl_stand_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 0, 22);
    } else if (pl_walk_ck(pw) == 1) {
        pl_walk_set(pw);
    } else if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_move(pw);
    }
}

/* guarding crouched: up again once the guard is let go */
static void pl_mv062(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pl_win_ck(pw) == 1) {
        pl_win_set(pw);
    } else if (pw->pl_enemy_flag != 0) {
        if (em_guard_ck(pw) == 1) {
            if (em->sit_grd_req) {
                pw->chr_dir = pw->pl_chr_dir;
                pl_char_move(pw);
            } else if (em->pl_stand_flag && em->jump_flag == 0) {
                pw->chr_dir = pw->pl_chr_dir;
                pl_char_move(pw);
            } else {
                pw->routine_3 = 0;
                pw->pl_stand_flag = 0;
                pw->chr_dir = pw->pl_chr_dir;
                pl_char_set(pw, 0, 22);
            }
        } else {
            pl_to_sit(pw);
        }
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_guard_ck(pw) == 0) {
        pw->routine_3++;
        if (pw->pl_chr_dir != pw->chr_dir) {
            pw->chr_dir = pw->pl_chr_dir;
        }
        pl_char_set(pw, 0, 26);
    } else if (pl_sit_ck(pw) == 0) {
        pw->routine_3 = 0;
        pw->pl_stand_flag = 0;
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 0, 22);
    } else {
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_move(pw);
    }
}

/* guarding crouched: the computer's fighter stays down until the animation ends */
static void pl_mv063(PLW *pw)
{
    if (pw->pl_enemy_flag != 0) {
        if (pw->trans.seq_type < 0) {
            pl_to_sit(pw);
        } else {
            pw->chr_dir = pw->pl_chr_dir;
            pl_char_move(pw);
        }
    } else if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_jump_ck(pw) == 1) {
        pl_jump_set(pw);
    } else if (pl_fdash_ck(pw) == 1) {
        pl_fdash_set(pw);
    } else if (pl_bdash_ck(pw) == 1) {
        pl_bdash_set(pw);
    } else if (pl_guard_ck(pw) == 1) {
        pw->routine_3 = 2;
        pw->pl_stand_flag = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 0, 25);
    } else if (pl_walk_ck(pw) == 1) {
        pl_walk_set(pw);
    } else if (pw->trans.seq_type < 0) {
        pl_to_sit(pw);
    } else {
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_move(pw);
    }
}

/* guarding: as the opponent stands, crouches or jumps */
static void pl_mv064(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->chr_dir = pw->pl_chr_dir;
    pw->pl_stand_flag = 0;
    if (em->sit_grd_req) {
        pw->pl_stand_flag = 1;
        pw->routine_3 = 2;
        pl_char_set(pw, 0, 24);
    } else if (em->jump_flag == 0 && em->pl_stand_flag) {
        pw->routine_3 = 2;
        pw->pl_stand_flag = 1;
        pl_char_set(pw, 0, 24);
    } else {
        pw->routine_3 = 0;
        pl_char_set(pw, 0, 21);
    }
}

void pl_mv07(PLW *pw)
{
    pl_mv08(pw);
}

/* attacking. Also inlined in pl_mv07 and pl_mv0B. */
#pragma auto_inline on
void pl_mv08(PLW *pw)
{
    pw->ukemi_disable = 1;
    pw->pl_rensya_flag = 0;
    pw->pl_damage_flag = 0;
    if (pw->pl_enemy_flag == 0) {
        pl_mv08_jmp[pw->pl_type](pw);
        oricom_atck_ck(pw);
    } else {
        em_mv8_jmp[pw->pl_type](pw);
    }
}
#pragma auto_inline reset

void pl_mv09(PLW *pw)
{
    pw->ukemi_disable = 1;
    pl_mv09_jmp[pw->pl_type](pw);
}

void pl_mv0A(PLW *pw)
{
    pw->vs_player->pl_oshi_prio = 1;
    pw->ukemi_disable = 1;
    if (pw->cancel_cnt) {
        pw->cancel_cnt--;
    }
    if (pw->sp_cancel_cnt) {
        pw->sp_cancel_cnt--;
    }
    rate_escape(pw);
}

void pl_mv0B(PLW *pw)
{
    pl_mv08(pw);
}

void pl_mv0C(PLW *pw)
{
    static void (*pl_mv0C_tbl[4])(PLW *) = { pl_mv0C0, pl_mv0C1, pl_mv0C2, pl_mv0C3 };

    pw->ukemi_disable = 1;
    pl_mv0C_tbl[pw->routine_3](pw);
}

/* falling: on landing it slides away, or forward for pl_game_type 1 */
static void pl_mv0C0(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        land_pos_set(pw);
        pw->chr_dir = pw->pl_chr_dir;
        pw->pl_down_flag = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
        pw->jump_flag = 0;
        pw->muteki_flag = 0;
        pw->muteki_timer = 16;
        pw->no_hit_back = 1;
        pw->timer0 = 2;
        pw->timer1 = 2;
        if (pw->pl_game_type == 1) {
            pw->routine_3 = 3;
            pw->rate_x = 0x40000;
            pw->rate_y = 0;
        } else {
            pw->routine_3++;
            pw->rate_x = -0x40000;
            pw->rate_y = 0;
        }
        pw->rate_gx = 0;
        pw->rate_gy = 0;
        rate_x_dir(pw);
        pl_down_vc(pw);
        pl_char_set(pw, 0, 62);
    }
    pl_char_move(pw);
}

/* sliding along the ground */
static void pl_mv0C1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->pl_down_flag = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->pl_stand_flag = 0;
        pw->muteki_timer = 0;
        pw->muteki_flag = 0;
        pw->timer0 = 6;
    } else {
        pl_char_move(pw);
        if (pw->trans.chr01 == 0) {
            pw->disp_pos.xx.l += pw->rate_x;
        } else {
            if (pw->chr_dir == 0) {
                pw->disp_pos.xx.w.h -= pw->trans.chr00;
            } else {
                pw->disp_pos.xx.w.h += pw->trans.chr00;
            }
            pw->trans.chr00 = 0;
        }
    }
}

static void pl_mv0C2(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 <= 0) {
        pl_move1_exit_set(pw);
    }
}

/* lying down: up again when the time is up, or, for a player, once the lever lets go */
static void pl_mv0C3(PLW *pw)
{
    char next;

    if (pw->trans.chr01) {
        pw->trans.chr01 = 0;
        next = 0;
        if (pw->timer0 == 0) {
            if (--pw->timer1 < 0) {
                next++;
            } else if (pw->pl_enemy_flag == 0) {
                if (!(pw->pl_sw_buff.new & KEY_FORWARD)) {
                    next++;
                }
            } else {
                next++;
            }
        } else {
            pw->timer0--;
        }
        if (next) {
            pw->routine_3 = 2;
            pw->pl_down_flag = 0;
            pw->hit_back_flag = 0;
            pw->pl_damage_flag = 0;
            pw->pl_stand_flag = 0;
            pw->muteki_timer = 0;
            pw->muteki_flag = 0;
            pw->timer0 = 6;
            pl_char_set(pw, 0, 63);
        }
    } else {
        pl_char_move(pw);
        pw->disp_pos.xx.l += pw->rate_x;
    }
}

void pl_mv0D(PLW *pw)
{
    static void (*pl_mv0D_tbl[1])(PLW *) = { pl_mv0D0 };

    pw->ukemi_disable = 0;
    pl_mv0D_tbl[pw->routine_3](pw);
}

/* Blocking: when the time is up the fighter can act at once, with the buttons pressed meanwhile; until then it can
   only guard. */
static void pl_mv0D0(PLW *pw)
{
    unsigned short chain_sw_buffer;
    char sjump_buff;

    pl_char_move(pw);
    pw->blocking_now = 0;
    pw->chain_sw_buff = (pw->pl_sw_buff.new & KEY_LEVER) | (pw->chain_sw_buff | pw->pl_sw_buff.on);
    cmd_PP_check(pw);
    cmd_KK_check(pw);
    cmd_PPP_check(pw);
    cmd_KKK_check(pw);
    cmd_LL_check(pw);
    cmd_MM_check(pw);
    cmd_HH_check(pw);
    if (pw->pl_enemy_flag != 0) {
        pw->block_extra = 5;
    }
    if (--pw->timer <= 0) {
        chain_sw_buffer = pw->chain_sw_buff;
        if (pw->jump_flag == 0) {
            sjump_buff = pw->sjump_flag;
            if (pw->pl_stand_flag == 0) {
                pl_to_normal(pw);
            } else {
                pl_to_sit(pw);
            }
            pw->sjump_flag = sjump_buff;
            pl_special_ck(pw);
            if (pw->routine_2 != 0) {
                pl_move0_tbl[pw->routine_2](pw);
            } else {
            pw->chain_sw_buff = chain_sw_buffer;
            if (pl_turn_ck(pw)) {
                pl_turn_set(pw);
            } else if (pw->pl_enemy_flag != 0) {
                pl_char_move(pw);
            } else if (roll_cmd_ck(pw) == 1) {
                pl_escape_set(pw);
            } else if (pl_nage_ck(pw) == 1) {
                pl_nage_set(pw);
            } else if (pl_atck_buff_ck(pw) == 1) {
                pl_atck_set(pw);
            } else if (pl_jump_ck(pw) == 1) {
                pl_jump_set(pw);
            } else if (pl_guard_ck(pw) == 1) {
                pl_guard_set(pw);
            } else if (pl_sit_ck(pw) == 1) {
                pl_sit_set(pw);
            } else if (pl_walk_ck(pw) == 1) {
                pl_walk_set(pw);
            } else if (pl_fdash_ck(pw) == 1) {
                pl_fdash_set(pw);
            } else if (pl_bdash_ck(pw) == 1) {
                pl_bdash_set(pw);
            } else {
                pl_char_move(pw);
            }
            }
        } else {
            pl_to_ochi(pw);
            pw->routine_3 = 1;
            if (pw->pl_enemy_flag == 0) {
                pl_special_ck(pw);
                if (pw->routine_2 != 3 || pw->routine_3 != 1) {
                    pl_move0_tbl[pw->routine_2](pw);
                } else {
                pw->chain_sw_buff = chain_sw_buffer;
                if (pl_nage_ck(pw) == 1) {
                    pl_nage_set(pw);
                } else if (pl_atck_buff_ck(pw) == 1) {
                    pl_jatck_set(pw);
                } else if (pl_guard_ck(pw) == 1) {
                    pl_guard_set(pw);
                } else if (pl_delta_ck(pw) == 1) {
                    pl_delta_set(pw);
                } else {
                    pl_char_move(pw);
                }
                }
            } else if (em_jatck_ck(pw) != 1) {
                if (em_delta_ck(pw) == 1) {
                    pl_delta_set(pw);
                } else {
                    pl_char_move(pw);
                }
            }
        }
    } else if (pw->pl_enemy_flag == 0) {
        if (pl_guard_ck(pw) == 1) {
            pl_guard_set(pw);
        }
    }
}

void pl_mv0E(PLW *pw)
{
    static void (*pl_mv0E_tbl[3])(PLW *) = { pl_mv0E0, pl_mv0E1, pl_mv0E2 };

    pw->ukemi_disable = 1;
    pl_mv0E_tbl[pw->routine_3](pw);
}

static void pl_mv0E0(PLW *pw)
{
    pw->routine_3++;
    pw->power_up_flag = 1;
    pw->timer0 = 7;
    pl_char_move(pw);
}

/* the level up: war_level rises and the vitality recovers */
static void pl_mv0E1(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->timer0 = 12;
        pl_n_max_sd(pw);
        ef_lvup_set(pw);
        pl_adv_vc(pw);
        pw->war_level++;
        pw->level_up_dis_time = 120;
        super_calc(pw, -90);
        pw->damage_new += 1200;
        if (pw->damage_new > pw->damage_max) {
            pw->damage_new = pw->damage_max;
        }
    }
}

static void pl_mv0E2(PLW *pw)
{
    pl_char_move(pw);
    if (--pw->timer0 <= 0) {
        pl_to_normal(pw);
        pl_char_set(pw, 0, 70);
        pw->routine_3++;
    }
}

/* the original combo */
void pl_mv0F(PLW *pw)
{
    static void (*pl_mv0F_tbl[3])(PLW *) = { pl_mv0F0, pl_mv0F1, pl_mv0F2 };

    pw->ukemi_disable = 1;
    pl_mv0F_tbl[pw->routine_3](pw);
}

static void pl_mv0F0(PLW *pw)
{
    pw->routine_3++;
    if (pw->jump_flag == 0) {
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_set(pw, 0, 67);
    } else {
        pl_char_set(pw, 0, 68);
    }
}

/* the original combo's flash, where each character's body is */
static void pl_mv0F1(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01) {
        pw->routine_3++;
        pw->pl_special_req = 1;
        pw->timer0 = 28;
        switch (pw->pl_type) {
        case PL_SAKURA:
        default:
            if (pw->jump_flag == 0) {
                pl_oricom_ef(pw, 9, 71);
            } else {
                pl_oricom_ef(pw, -4, 78);
            }
            break;
        case PL_GUY:
            if (pw->jump_flag == 0) {
                pl_oricom_ef(pw, -29, 80);
            } else {
                pl_oricom_ef(pw, -7, 65);
            }
            break;
        case PL_ROSE:
            if (pw->jump_flag == 0) {
                pl_oricom_ef(pw, -1, 65);
            } else {
                pl_oricom_ef(pw, -11, 71);
            }
            break;
        case PL_KARIN:
            if (pw->jump_flag == 0) {
                pl_oricom_ef(pw, -7, 73);
            } else {
                pl_oricom_ef(pw, -4, 80);
            }
            break;
        }
        pl_sd_stop(pw);
    }
}

/* the original combo starts: the fuller the super gauge, the longer it lasts and the longer the opponent stops */
static void pl_mv0F2(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_char_move(pw);
    if (--pw->timer0 < 0) {
        if (pw->jump_flag == 0) {
            pl_to_normal(pw);
        } else {
            pl_to_ochi(pw);
            pw->routine_3 = 1;
        }
        pw->pl_special_req = 0;
        ef_zanzo_set(pw, 5);
        pw->oricom_flag = pw->sp_gauge;
        if (pw->sp_gauge == 170) {
            pw->ori_muteki_timer = 14;
            em->hs_timer2 = 8;
            pw->oricom_flag += 14;
        } else if (pw->sp_gauge >= 170 * 0.9f) {
            pw->ori_muteki_timer = 12;
            em->hs_timer2 = 5;
        } else if (pw->sp_gauge >= 170 * 0.8f) {
            pw->ori_muteki_timer = 10;
            em->hs_timer2 = 4;
        } else if (pw->sp_gauge >= 170 * 0.7f) {
            pw->ori_muteki_timer = 8;
            em->hs_timer2 = 3;
        } else if (pw->sp_gauge >= 170 * 0.6f) {
            pw->ori_muteki_timer = 6;
            em->hs_timer2 = 2;
        } else {
            pw->ori_muteki_timer = 4;
            em->hs_timer2 = 1;
        }
        pw->oricom_timer = 2;
        super_calc(pw, -170);
    }
}

void pl_mv10(PLW *pw)
{
    static void (*pl_mv10_tbl[3])(PLW *) = { pl_mv100, pl_mv101, pl_mv102 };

    pw->ukemi_disable = 1;
    pl_mv10_tbl[pw->routine_3](pw);
}

/* a hop backwards */
static void pl_mv100(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.chr01 == 0) {
        pw->routine_3++;
        pw->rate_x = -0x1C000;
        pw->rate_y = 0x3A800;
        pw->rate_gx = 0x500;
        pw->rate_gy = -0x5000;
        if (pw->chr_dir) {
            pw->rate_x = -pw->rate_x;
            pw->rate_gx = -pw->rate_gx;
        }
        pw->jump_flag = 1;
        pl_char_move(pw);
    }
}

/* in the air, until it lands */
static void pl_mv101(PLW *pw)
{
    pl_rate_add(pw);
    pl_char_move(pw);
    if (land_pos_ck(pw) == 1) {
        pw->routine_3++;
        pw->jump_flag = 0;
        land_pos_set(pw);
        pw->pl_atck_flag = 0;
        ef_gr_set(pw, 0, 0);
        pl_char_set(pw, 0, 74);
    }
    pl_char_move(pw);
}

static void pl_mv102(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
}

void pl_mv11(PLW *pw)
{
    static void (*pl_mv11_tbl[5])(PLW *) = { pl_mv110, pl_mv111, pl_mv112, pl_mv113, pl_mv114 };

    pw->ukemi_disable = 1;
    pl_mv11_tbl[pw->routine_3](pw);
}

static void pl_mv110(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 50;
    pl_char_set(pw, 0, 75);
}

static void pl_mv111(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->timer0 = 30;
        pl_char_set(pw, 0, 77);
    } else {
        pl_char_move(pw);
    }
}

static void pl_mv112(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* pushed back once */
static void pl_mv113(PLW *pw)
{
    if (pw->timer1 == 0) {
        if (hit_back_sub(pw, 1) == 1) {
            pw->timer1++;
        }
    }
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->timer0 = 20;
        pl_char_set(pw, 0, 78);
    } else {
        pl_char_move(pw);
    }
}

static void pl_mv114(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* rolling */
void pl_mv13(PLW *pw)
{
    static void (*pl_mv13_tbl[4])(PLW *) = { pl_mv130, pl_mv131, rate_escape0, rate_escape1 };

    pw->ukemi_disable = 1;
    pl_mv13_tbl[pw->routine_3](pw);
}

/* the roll: a back dash if dir says so */
static void pl_mv130(PLW *pw)
{
    if (pw->dir == -1) {
        pl_bdash_set(pw);
        ef_zanzo_set(pw, 9);
    } else {
        pw->muteki_flag = 0;
        pw->routine_3++;
        ef_zanzo_set(pw, 10);
        pw->hit_muteki_timer = 27;
        pl_escape_vc(pw);
        pl_char_set(pw, 0, 30);
    }
}

static void pl_mv131(PLW *pw)
{
    pw->vs_player->pl_oshi_prio = 1;
    rate_escape0(pw);
}

void pl_mv14(PLW *pw)
{
    static void (*pl_mv14_tbl[1])(PLW *) = { pl_mv140 };

    pw->ukemi_disable = 1;
    pl_mv14_tbl[pw->routine_3](pw);
}

/* pushing the opponent along for timer1 frames, then back to normal */
static void pl_mv140(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (em->jump_flag == 0
        && em->pl_oshi_flag == 0
        && pw->em_target_dist <= 128) {
        if (pw->disp_pos.xx.w.h < em->disp_pos.xx.w.h) {
            em->disp_pos.xx.w.h -= pw->timer1;
        } else {
            em->disp_pos.xx.w.h += pw->timer1;
        }
    }
    pl_char_move(pw);
    if (--pw->timer1 < 0) {
        pl_to_normal(pw);
    }
}

/* being hit: the hit stop, the damage, then back to normal */
void pl_move1(PLW *pw)
{
    static void (*pl_move1_jmp[3])(PLW *) = { pl_move1_init, pl_move1_move, pl_move1_exit };

    pl_move1_jmp[pw->routine_2](pw);
    pl_range_ck(pw);
}

void pl_move1_init(PLW *pw)
{
    static void (*pl_dm_init_jmp[3])(PLW *) = { pl_dm_init0, pl_dm_init1, pl_dm_init2 };

    pl_dm_init_jmp[pw->routine_3](pw);
}

/* the damage of each damage_type; -1 is a guarded hit */
void pl_dm_init0(PLW *pw)
{
    static void (*pl_dm_init0_jmp[59])(PLW *) = {
        dm_normal, dm_normal, dm_normal, dm_normal, dm_normal, dm_normal, dm_normal, dm_normal, dm_normal,
        dm_normal, dm_normal, dm_normal, dm_tobi, dm_down0, dm_ashi, dm_nage, dm_normal, dm_normal, dm_down,
        dm_fire, dm_fire, dm_dfire, dm_psy, dm_psy, dm_dpsy, dm_goro, dm_guru, dm_delec, dm_nage, dm_nage,
        dm_sleep, dm_guru, dm_sleep, dm_down, dm_normal, dm_elec, dm_elec, dm_poison, dm_down0, dm_ranbu,
        dm_pois, dm_pois, dm_dpois, dm_vec0, dm_vec1, dm_vec2, dm_vec3, dm_vec4, dm_land, dm_seiou, dm_sd,
        dm_tobi_sd, dm_turn, dm_fire_ranbu, dm_elec_ranbu, dm_ice_ranbu, dm_ice, dm_ice, dm_dice,
    };

    pw->routine_3++;
    pl_dm_to_clr(pw);
    if (pw->damage_type == -1) {
        dm_grd_init(pw);
    } else {
        pl_dm_init0_jmp[pw->damage_type](pw);
    }
}

void dm_normal(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_start(pw);
}

/* spun round */
void dm_turn(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pw->chr_dir ^= 1;
    pl_char_set(pw, 1, 6);
    dm_start(pw);
}

void dm_seiou(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pl_char_set(pw, 1, 3);
    dm_start(pw);
}

/* knocked into the air, or down if the hit knocks out. Also inlined in dm_ranbu. */
#pragma auto_inline on
void dm_tobi(PLW *pw)
{
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    if (pw->damage_new < 0) {
        dm_down0(pw);
    } else {
        pw->damage_r_no = 3;
        dm_dir_set(pw);
        dm_tobi_set(pw);
    }
}
#pragma auto_inline reset

void dm_ashi(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_tobi_set(pw);
}

void dm_down(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_tobi_set(pw);
}

/* knocked down: by damage_vec, flung (16 up) or felled where it stands. Also inlined in pl_dm91 and dm_tobi. */
#pragma auto_inline on
void dm_down0(PLW *pw)
{
    pw->damage_r_no = 4;
    pw->jump_flag = -1;
    if (pw->damage_vec > 15) {
        dm_tobi_set(pw);
    } else {
        if (land_pos_ck(pw) == 1) {
            land_pos_set(pw);
        }
        pw->tobi_dm_cnt++;
        pl_char_set(pw, 1, dm_down0_tbl[pw->damage_vec]);
    }
}
#pragma auto_inline reset

void dm_vec0(PLW *pw)
{
    pw->damage_r_no = 4;
    pw->jump_flag = -1;
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
    }
    pw->tobi_dm_cnt++;
    pl_char_set(pw, 1, 36);
}

void dm_vec1(PLW *pw)
{
    pw->damage_r_no = 4;
    pw->jump_flag = -1;
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
    }
    pw->tobi_dm_cnt++;
    pl_char_set(pw, 1, 37);
}

void dm_vec2(PLW *pw)
{
    pw->damage_r_no = 4;
    pw->jump_flag = -1;
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
    }
    pw->tobi_dm_cnt++;
    pl_char_set(pw, 1, 39);
}

void dm_vec3(PLW *pw)
{
    pw->damage_r_no = 4;
    pw->jump_flag = -1;
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
    }
    pw->tobi_dm_cnt++;
    pl_char_set(pw, 1, 41);
}

void dm_vec4(PLW *pw)
{
    pw->damage_r_no = 4;
    pw->jump_flag = -1;
    if (land_pos_ck(pw) == 1) {
        land_pos_set(pw);
    }
    pw->tobi_dm_cnt++;
    pl_char_set(pw, 1, 42);
}

/* put back on the ground */
void dm_land(PLW *pw)
{
    pw->damage_r_no = 0;
    pw->jump_flag = 0;
    land_pos_set(pw);
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_start(pw);
}

/* the SD curse: invincible while it takes hold */
void dm_sd(PLW *pw)
{
    pw->damage_r_no = 10;
    pw->muteki_flag = 1;
    if (pw->jump_flag) {
        pw->jump_flag = -1;
        pw->tobi_dm_cnt++;
        if (land_pos_ck(pw) == 1) {
            land_pos_set(pw);
        }
        pl_char_set(pw, 1, 19);
    } else {
        pl_char_set(pw, 1, 3);
        land_pos_set(pw);
    }
    dm_start(pw);
}

/* hit in the SD form */
void dm_tobi_sd(PLW *pw)
{
    pw->damage_r_no = 11;
    pw->muteki_flag = 1;
    dm_dir_set(pw);
    pw->jump_flag = -1;
    sd_char_set(pw, 61, 72);
}

/* thrown */
void dm_nage(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_tobi_set(pw);
}

/* burnt; the d... versions knock down */
void dm_fire(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_status_set(pw, 1, 3, 1);
    dm_start(pw);
}

void dm_dfire(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_status_set(pw, 1, 3, 1);
    dm_tobi_set(pw);
}

/* frozen */
void dm_ice(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_status_set(pw, 7, 5, 4);
    dm_start(pw);
}

void dm_dice(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_status_set(pw, 7, 5, 4);
    dm_tobi_set(pw);
}

/* psychic */
void dm_psy(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_status_set(pw, 2, 6, 2);
    dm_start(pw);
}

void dm_dpsy(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_status_set(pw, 2, 6, 2);
    dm_tobi_set(pw);
}

void dm_delec(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_status_set(pw, 3, 4, 3);
    dm_tobi_set(pw);
}

/* shocked */
void dm_elec(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_status_set(pw, 3, 4, 3);
    dm_start(pw);
}

void dm_dpois(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_status_set(pw, 4, 4, 3);
    dm_tobi_set(pw);
}

/* poisoned */
void dm_pois(PLW *pw)
{
    pw->damage_r_no = 0;
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_status_set(pw, 4, 4, 3);
    dm_start(pw);
}

/* poisoned, and held as in a throw */
void dm_poison(PLW *pw)
{
    pw->damage_r_no = 9;
    dm_dir_set(pw);
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
    dm_status_set(pw, 2, 6, 2);
    dm_start(pw);
}

/* sent rolling */
void dm_goro(PLW *pw)
{
    pw->damage_r_no = 5;
    dm_tobi_set(pw);
}

void dm_guru(PLW *pw)
{
    pw->damage_r_no = 4;
    dm_tobi_set(pw);
}

/* put to sleep */
void dm_sleep(PLW *pw)
{
    pw->damage_r_no = 7;
    pw->jump_flag = 0;
    if (pw->damage_new > 0) {
        pw->pl_sleep_flag = 1;
    }
    pl_char_set(pw, 1, damage_tbl[pw->damage_type]);
}

/* caught in a flurry: flung if the attacker has been hit meanwhile, else reeling at the head or the body */
void dm_ranbu(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->damage_r_no = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    if (em->routine_0 == 1 && em->routine_1 == 1) {
        pw->damage_type = 13;
        pw->pl_down_flag = 1;
        dm_tobi(pw);
    } else {
        pw->jump_flag = 0;
        if (pw->head_dist < pw->body_dist) {
            pl_char_set(pw, 1, 3);
        } else {
            pl_char_set(pw, 1, 6);
        }
    }
}

/* held in a flurry (damageC) */
static inline void dm_ranbu_set(PLW *pw)
{
    pw->damage_r_no = 12;
    pw->pl_stand_flag = 0;
    pw->tobi_dm_cnt = 0;
    pw->muteki_flag = 0;
    pw->ukemi_disable = 1;
    pw->timer = 480;
    pl_char_set(pw, 1, 3);
}

/* a burning, shocking or freezing flurry */
void dm_fire_ranbu(PLW *pw)
{
    dm_status_set(pw, 1, 3, 1);
    dm_ranbu_set(pw);
}

void dm_elec_ranbu(PLW *pw)
{
    dm_status_set(pw, 3, 4, 3);
    dm_ranbu_set(pw);
}

void dm_ice_ranbu(PLW *pw)
{
    dm_status_set(pw, 7, 5, 4);
    dm_ranbu_set(pw);
}

/* a guard's animation, unless it is already playing */
static inline void grd_char_set(PLW *pw, int no)
{
    if (pw->chrno != 1 || pw->tblno != no) {
        pl_char_set(pw, 1, no);
    }
}

/* a guarded hit: guarding standing or crouching as the opponent or the lever says, or in the air */
void dm_grd_init(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->hs_timer) {
        hs_char_move(pw);
    } else {
        pl_char_move(pw);
    }
    pw->routine_3 = 2;
    dm_dir_set(pw);
    if (pw->jump_flag == 0) {
        pw->damage_r_no = 1;
        pw->timer0 = 0;
        pw->timer1 = 0;
        if (pw->pl_enemy_flag == 0) {
            if (pw->pl_stand_flag == 0) {
                grd_char_set(pw, 12);
            } else {
                grd_char_set(pw, 15);
            }
        } else {
            if (em->sit_grd_req) {
                pw->pl_stand_flag = 1;
                grd_char_set(pw, 15);
            } else if (em->jump_flag || em->pl_stand_flag == 0) {
                pw->pl_stand_flag = 0;
                grd_char_set(pw, 12);
            } else {
                pw->pl_stand_flag = 1;
                grd_char_set(pw, 15);
            }
            dm_start(pw);
        }
    } else {
        pw->damage_r_no = 2;
        pw->jump_flag = -1;
        pw->no_catch_cnt = 10;
        grd_char_set(pw, 18);
        dm_start(pw);
    }
}

/* the hit stop: shaking, then into the damage */
static inline void pl_hs_move(PLW *pw)
{
    if (pw->hs_timer <= 0 && pw->hs_timer2 <= 0) {
        pw->routine_2++;
        pw->routine_3 = 0;
        pw->hs_timer = 0;
        pw->hs_timer2 = 0;
        pl_move1_move(pw);
    } else if (pw->damage_r_no != 1) {
        pw->pl_yure_x = pl_yure_tbl[pw->hs_timer];
        if (pw->shock == 0) {
            pw->pl_yure_x = -pw->pl_yure_x;
        }
        hs_char_move(pw);
    }
    if (pw->damage_r_no == 1) {
        if (pw->hs_timer) {
            hs_char_move(pw);
        } else {
            pl_char_move(pw);
        }
    }
}

void pl_dm_init1(PLW *pw)
{
    if (pw->hs_timer) {
        hs_char_move(pw);
    } else {
        pl_char_move(pw);
    }
    pl_hs_move(pw);
}

void pl_dm_init2(PLW *pw)
{
    pl_hs_move(pw);
}

/* the damage, by damage_r_no. Also inlined in pl_dm_init1 and pl_dm_init2. */
#pragma auto_inline on
void pl_move1_move(PLW *pw)
{
    static void (*damage_jmp_tbl[13])(PLW *) = {
        damage0, damage1, damage2, damage3, damage4, damage5, damage6,
        damage7, damage8, damage9, damageA, damageB, damageC,
    };

    damage_jmp_tbl[pw->damage_r_no](pw);
}
#pragma auto_inline reset

/* hit */
void damage0(PLW *pw)
{
    static void (*dm0_jmp_tbl[4])(PLW *) = { pl_dm00, pl_dm01, pl_dm02, pl_dm03 };

    dm0_jmp_tbl[pw->routine_3](pw);
}

static void pl_dm00(PLW *pw)
{
    pw->routine_3++;
    pl_dm01(pw);
}

/* the pushback of a hit: then up again, knocked down if in the air, or out */
static void pl_dm01(PLW *pw)
{
    pl_char_move(pw);
    if (hit_back_sub(pw, 0) == 1) {
        if (pw->damage_type == 49) {
            if (pw->damage_new < 0) {
                pw->routine_3 = 3;
                pl_char_set(pw, 1, 48);
            } else {
                pl_dm8_set(pw);
            }
            return;
        }
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
        if (pw->disp_pos.yy.w.h != pw->land_pos) {
            pw->routine_0 = 1;
            pw->routine_1 = 1;
            pw->routine_2 = 1;
            pw->routine_3 = 0;
            pw->damage_type = 13;
            dm_down0(pw);
            return;
        }
        pw->routine_3++;
    } else if (pw->damage_new < 0 && pw->damage_type == 34) {
        pw->routine_3 = 3;
        pl_char_set(pw, 1, 48);
    }
}

static void pl_dm02(PLW *pw)
{
    if (pw->damage_new < 0) {
        pl_dm_ko_set(pw);
    } else {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
    }
}

static void pl_dm03(PLW *pw)
{
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 6;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
        pw->pl_sleep_flag = 1;
    }
}

/* hit while guarding unable */
void damage1(PLW *pw)
{
    static void (*dm1_jmp_tbl[5])(PLW *) = { pl_dm10, pl_dm11, pl_dm12, pl_dm13, pl_dm14 };

    if (pw->hs_timer) {
        hs_char_move(pw);
    } else {
        pl_char_move(pw);
    }
    dm1_jmp_tbl[pw->routine_3](pw);
}

static void pl_dm10(PLW *pw)
{
    pw->routine_3++;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    if (pw->grd_disable == 0) {
        pl_dm11(pw);
    } else {
        pw->routine_3 = 3;
        pw->ukemi_disable = 1;
        if (pw->pl_stand_flag == 0) {
            pl_char_set(pw, 1, 43);
        } else {
            pl_char_set(pw, 1, 44);
        }
        pl_dm13(pw);
    }
}

/* the pushback of a hit while guarding unable: it guards as the opponent stands, or as the lever says */
static void pl_dm11(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (hit_back_sub(pw, 1) == 1) {
        pw->routine_3++;
        pw->chr_dir = pw->pl_chr_dir;
        pl_dm12(pw);
    } else if (pw->damage_new < 0) {
        pl_char_move(pw);
    } else if (pw->grd_disable) {
        pl_char_move(pw);
    } else if (pw->pl_enemy_flag) {
        if (em->sit_grd_req) {
            pw->pl_stand_flag = 1;
            pl_char_set(pw, 1, 15);
        } else if (em->jump_flag || em->pl_stand_flag == 0) {
            pw->pl_stand_flag = 0;
            pl_char_set(pw, 1, 12);
        } else {
            pw->pl_stand_flag = 1;
            pl_char_set(pw, 1, 15);
        }
    } else if (!(pw->pl_sp_buff.new & KEY_BACK)) {
        pl_char_move(pw);
    } else if (!(pw->pl_sp_buff.new & KEY_DOWN)) {
        pw->pl_stand_flag = 0;
        pl_char_set(pw, 1, 12);
    } else {
        pw->pl_stand_flag = 1;
        pl_char_set(pw, 1, 15);
    }
}

/* also inlined in pl_dm11 */
#pragma auto_inline on
static void pl_dm12(PLW *pw)
{
    if (pw->damage_new < 0) {
        pl_dm_ko_set(pw);
    } else {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->hit_back_flag = 0;
    }
}
#pragma auto_inline reset

/* also inlined in pl_dm10 */
#pragma auto_inline on
static void pl_dm13(PLW *pw)
{
    if (pw->grd_disable == 0) {
        pw->routine_3 = 2;
        pw->hit_back_timer = 10;
    }
}
#pragma auto_inline reset

static void pl_dm14(PLW *pw)
{
    if (pw->grd_disable == 0) {
        pw->routine_3 = 2;
        pw->hit_back_timer = 10;
    }
}

/* hit in the air */
void damage2(PLW *pw)
{
    static void (*dm2_jmp_tbl[6])(PLW *) = { pl_dm20, pl_dm21, pl_dm22, pl_dm23, pl_dm24, pl_dm25 };

    pl_char_move(pw);
    dm2_jmp_tbl[pw->routine_3](pw);
}

/* hit in the air: knocked back by the attack's level */
static void pl_dm20(PLW *pw)
{
    ATCK_TBL *at_tbl = hit_keeper[pw->pl_id];
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    pw->dir = -1;
    pw->jump_flag = -1;
    if (pw->grd_disable == 0) {
        if (at_tbl->waz_kind == WAZA_NORMAL) {
            switch (em->atck_level) {
            case 0:
                pw->timer0 = 11;
                pw->rate_x = -0x40000;
                pw->rate_gx = 0;
                break;
            case 1:
                pw->timer0 = 15;
                pw->rate_x = -0x50000;
                pw->rate_gx = 0;
                break;
            case 2:
                pw->timer0 = 19;
                pw->rate_x = -0x60000;
                pw->rate_gx = 0;
                break;
            default:
                pw->timer0 = 19;
                pw->rate_x = -0x60000;
                pw->rate_gx = 0;
                break;
            }
            rate_x_dir(pw);
        } else {
            pw->timer0 = 19;
            pw->rate_x = -0x60000;
            pw->rate_gx = 0;
            rate_x_dir(pw);
        }
        pw->rate_y = 0x10000;
        pw->rate_gy = -0x6800;
        pl_dm21(pw);
    } else {
        pw->routine_3 = 3;
        pw->timer0 = 19;
        pw->rate_x = -0x60000;
        pw->rate_gx = 0;
        pw->rate_y = 0x10000;
        pw->rate_gy = -0x6800;
        pw->ukemi_disable = 1;
        rate_x_dir(pw);
        pl_char_set(pw, 1, 45);
        pl_dm23(pw);
    }
}

/* also inlined in pl_dm20 */
#pragma auto_inline on
static void pl_dm21(PLW *pw)
{
    pw->hit_back_flag = 0;
    if (pw->pl_kabe_flag && hit_back_sub(pw, 1) == 1) {
        pw->routine_3++;
    }
    pl_dm22(pw);
}
#pragma auto_inline reset

/* in the air: the guard escape, or a landing */
static void pl_dm22(PLW *pw)
{
    if (jgrd_esc_ck(pw) == 1) {
        pw->routine_3 = 5;
        pl_dm25(pw);
    } else {
        pl_rate_add(pw);
        land_pos_ck(pw);
        if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 3;
            pw->routine_3 = 2;
            land_pos_set(pw);
            pw->jump_flag = 0;
            pw->pl_atck_flag = 0;
            pl_char_set(pw, 0, 17);
            pl_land_sd(pw);
            ef_gr_set(pw, 0, 0);
        }
    }
}

/* also inlined in pl_dm20 */
#pragma auto_inline on
static void pl_dm23(PLW *pw)
{
    pw->routine_3++;
    pw->hit_back_timer = 10;
    pl_dm24(pw);
}
#pragma auto_inline reset

/* landed while guarding unable: it stands, still unable to guard for a while */
static void pl_dm24(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        pw->routine_3 = 3;
        pw->damage_r_no = 1;
        pw->ukemi_disable = 1;
        land_pos_set(pw);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pw->pl_stand_flag = 1;
        pw->grd_disable = 60;
        pw->timer0 = 0;
        pl_char_set(pw, 1, 35);
        if (pw->grd_disable == 0) {
            pw->routine_3 = 2;
            pw->hit_back_timer = 10;
        }
    } else {
        pl_char_move(pw);
    }
}

/* also inlined in pl_dm22 */
#pragma auto_inline on
static void pl_dm25(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        down_esc_set(pw);
    }
}
#pragma auto_inline reset

/* knocked into the air, landing on its feet */
void damage3(PLW *pw)
{
    static void (*dm3_jmp_tbl[2])(PLW *) = { pl_dm30, pl_dm31 };

    dm3_jmp_tbl[pw->routine_3](pw);
}

static void pl_dm30(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pw->hit_back_flag = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    dm_rate_set(pw, dm_bound_tbl[pw->damage_vec * 2]);
    pw->jump_flag = -1;
    pw->trans.chr_cnt = 1;
    pl_dm31(pw);
}

/* in the air: lands back on its feet. Also inlined in pl_dm30. */
static inline void pl_dm31(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        land_pos_set(pw);
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->jump_flag = 0;
        pl_land_sd(pw);
    }
    if (pw->rate_y < 0) {
        pw->muteki_flag = 1;
        pw->no_catch_cnt = 2;
        pl_char_move(pw);
    }
}

/* knocked down, then up again */
void damage4(PLW *pw)
{
    static void (*dm4_jmp_tbl[8])(PLW *) = { pl_dm40, pl_dm41, pl_dm42, pl_dm43, pl_dm44, pl_dm45, pl_dm46, pl_dm47 };

    dm4_jmp_tbl[pw->routine_3](pw);
}

/* knocked down: flung as dm_bound_tbl's first bounce */
static void pl_dm40(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pw->hit_back_flag = 0;
    dm_rate_set(pw, dm_bound_tbl[pw->damage_vec * 2]);
    pw->jump_flag = -1;
    if (pw->pl_piyo_flag && pw->damage_new >= 0) {
        pw->ukemi_disable = 1;
        pw->down_esc_disable = 1;
        ef_piyo_set(pw);
    }
    pl_dm41(pw);
}

/* falling: hits the ground, or the SFZ quick rise */
static void pl_dm41(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1) {
        if (pw->rate_y < 0) {
            pw->routine_3++;
            pw->timer0 = 6;
            land_pos_set(pw);
            pw->tobi_dm_cnt = 0;
            pw->pl_down_flag = 0;
            pw->hit_back_flag = 0;
            pw->pl_damage_flag = 0;
            pw->pl_dm_status = 0;
            pw->pl_color_chg = 0;
            pw->jump_flag = 0;
            if (pw->damage_new > 0) {
                pw->pl_sleep_flag = 1;
            }
            pl_dm0_sd(pw);
            ef_gr_hit_set(pw, 0, 0);
            cam_shake_set(0);
            pl_down1_sd(pw);
            pl_char_set(pw, 1, 20);
        }
    } else if (sfz_down_esc_ck(pw) == 1) {
        pw->routine_3 = 7;
    }
    pl_char_move(pw);
}

/* bouncing off the ground: the SF3 quick rise, or up again as dm_bound_tbl's second bounce */
static void pl_dm42(PLW *pw)
{
    if (sf3_down_esc_ck(pw) == 1) {
        down_esc_set(pw);
        return;
    }
    pl_char_move(pw);
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->jump_flag = -1;
        dm_rate_set(pw, dm_bound_tbl[pw->damage_vec * 2 + 1]);
        pl_char_set(pw, 1, 21);
    }
}

/* falling to the ground: the down lasts longer for a player who holds two buttons on landing, or as sit_up_type
   says */
static void pl_dm43(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        pw->routine_3++;
        if (pw->damage_new >= 0 && pw->pl_piyo_flag == 0 && pw->down_delay_flag == 1) {
            switch (Sys->sit_up_type[pw->pl_id]) {
            case 0:
                if (pw->pl_enemy_flag == 0) {
                    if (pw->gc_grv_flag == 0) {
                        if ((pw->pl_sw_buff.new & (KEY_LP | KEY_MP)) == (KEY_LP | KEY_MP)
                            || (pw->pl_sw_buff.new & (KEY_LP | KEY_HP)) == (KEY_LP | KEY_HP)
                            || (pw->pl_sw_buff.new & (KEY_MP | KEY_HP)) == (KEY_MP | KEY_HP)) {
                            pw->pl_sleep_timer += 15;
                            ef_zanzo_set(pw, 4);
                        }
                    } else if (pw->gc_PPP_flag) {
                        pw->pl_sleep_timer += 15;
                        ef_zanzo_set(pw, 4);
                    }
                } else if ((Rnd() & 0x3F) < pw->pl_nando && (Rnd() & 1) == 0) {
                    pw->pl_sleep_timer += 15;
                    ef_zanzo_set(pw, 4);
                }
                break;
            case 1:
                pw->pl_sleep_timer += 15;
                ef_zanzo_set(pw, 4);
                break;
            case 2:
            case 8:
                if (Rnd() & 1) {
                    pw->pl_sleep_timer += 15;
                    ef_zanzo_set(pw, 4);
                }
                break;
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
                break;
            }
        }
        pw->pl_sleep_timer += 38;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pl_down2_sd(pw);
        pl_char_set(pw, 1, 22);
    }
    pl_char_move(pw);
}

/* lying down: then knocked out, or up again, rolling the way the lever, the computer or sit_up_type says */
static void pl_dm44(PLW *pw)
{
    if (--pw->pl_sleep_timer <= 0) {
        if (pw->damage_new < 0) {
            pl_dm_ko_set(pw);
        } else {
            pw->routine_3++;
            pw->pl_sleep_flag = 0;
            if (pw->down_trans_flag == 1) {
                pw->routine_3++;
                pw->down_trans_r_no = 0;
                pw->dir = 0;
                if (pw->pl_piyo_flag == 0) {
                    switch (Sys->sit_up_type[pw->pl_id]) {
                    case 0:
                        if (pw->pl_enemy_flag == 0) {
                            if (pw->pl_sw_buff.new & (KEY_FORWARD | KEY_BACK)) {
                                if (pw->pl_sw_buff.new & KEY_FORWARD) {
                                    pw->dir = 1;
                                } else {
                                    pw->dir = -1;
                                }
                            }
                        } else {
                            switch (Rnd() & 3) {
                            case 1:
                                pw->dir = 1;
                                break;
                            case 2:
                                pw->dir = -1;
                                break;
                            }
                        }
                        break;
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                        break;
                    case 5:
                        pw->dir = 1;
                        break;
                    case 6:
                        pw->dir = -1;
                        break;
                    case 7:
                    case 8:
                        switch (Rnd() & 3) {
                        case 1:
                            pw->dir = 1;
                            break;
                        case 2:
                            pw->dir = -1;
                            break;
                        }
                        break;
                    }
                }
                pl_dm46(pw);
            } else {
                pl_char_set(pw, 1, 25);
            }
        }
    } else {
        pl_char_move(pw);
    }
}

void pl_dm45(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_dm45_sub(pw);
    }
    pl_char_move(pw);
}

/* up again, or stunned if the stun gauge filled */
void pl_dm45_sub(PLW *pw)
{
    static const short pl_piyori_tbl[16] = {
        120, 120, 120, 120, 120, 180, 180, 180, 180, 180, 180, 180, 180, 180, 300, 300,
    };

    if (pw->pl_piyo_flag) {
        pw->damage_r_no = 6;
        pw->routine_3 = 0;
        pw->pl_piyo_ctr = 0;
        pw->pl_piyo_pnt = 0;
        pw->pl_piyo_flag = 0;
        pw->pl_stand_flag = 0;
        pw->tobi_dm_cnt = 0;
        pw->muteki_flag = 0;
        pw->muteki_timer = 0;
        pw->ukemi_disable = 1;
        pw->timer = pl_piyori_tbl[Rnd() & 0xF];
        pw->timer = pw->timer + pl_piyo_time_tbl[pw->pl_type];
        pl_char_set(pw, 1, 26);
        pl_piyo_sd(pw);
        if (pw->pl_type == PL_SHIN_GOUKI && pw->pl_enemy_flag) {
            pl_move1_exit_set(pw);
            pw->pl_stand_flag = 0;
            pw->muteki_flag = 0;
            pw->pl_down_flag = 0;
            pw->tobi_dm_cnt = 0;
            pw->hit_back_flag = 0;
            pw->pl_damage_flag = 0;
            pw->timer = 0;
            pw->pl_dm_status = 0;
            pw->pl_color_chg = 0;
        }
    } else {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->pl_stand_flag = 0;
        pw->muteki_flag = 0;
        pw->muteki_timer = 0;
    }
}

/* also inlined in pl_dm44 */
#pragma auto_inline on
static void pl_dm46(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->no_hit_back = 1;
    em->no_hit_back = 1;
    pl_dm46_jmp[pw->pl_type](pw);
}
#pragma auto_inline reset

static void pl_dm47(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        down_esc_set(pw);
    }
}

/* getting up from a knockdown */
void plxx_oki(PLW *pw)
{
    static void (*plxx_oki_tbl[4])(PLW *) = { plxx_oki0, plxx_oki1, plxx_oki2, plxx_oki3 };

    plxx_oki_tbl[pw->down_trans_r_no](pw);
}

/* getting up: in place, or rolling the way dir says */
void plxx_oki0(PLW *pw)
{
    switch (pw->dir) {
    case 0:
    default:
        pw->down_trans_r_no++;
        pw->rate_x = 0;
        pw->rate_gx = 0;
        pl_char_set(pw, 1, 25);
        break;
    case 1:
        pw->down_trans_r_no = 2;
        pw->rate_x = -0x60000;
        pw->rate_gx = 0;
        pl_char_set(pw, 1, 49);
        break;
    case -1:
        pw->down_trans_r_no = 2;
        pw->rate_x = 0x60000;
        pw->rate_gx = 0;
        pl_char_set(pw, 1, 51);
        break;
    }
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
    }
}

void plxx_oki1(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_dm45_sub(pw);
    } else {
        pl_char_move(pw);
    }
}

void plxx_oki2(PLW *pw)
{
    if (pw->trans.seq_type == 0) {
        pw->down_trans_r_no++;
    } else {
        pl_char_move(pw);
    }
}

void plxx_oki3(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->down_trans_r_no = 1;
        if (pw->dir > 0) {
            pl_char_set(pw, 1, 50);
        } else {
            pl_char_set(pw, 1, 52);
        }
    } else {
        pl_rate_add_x(pw);
        pl_char_move(pw);
    }
}

void damage5(PLW *pw)
{
    static void (*dm5_jmp_tbl[3])(PLW *) = { pl_dm40, pl_dm51, pl_dm52 };

    dm5_jmp_tbl[pw->routine_3](pw);
}

/* flung: lands sliding away */
static void pl_dm51(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (land_pos_ck(pw) == 1 && pw->rate_y < 0) {
        pw->routine_3++;
        land_pos_set(pw);
        pw->jump_flag = 0;
        pw->timer0 = 4;
        pw->muteki_flag = 1;
        if (pw->rate_x < 0) {
            pw->chr_dir = 1;
            pw->rate_x = -0x60000;
        } else {
            pw->chr_dir = 0;
            pw->rate_x = 0x60000;
        }
        pl_char_set(pw, 1, 31);
    } else if (pw->rate_y < 0) {
        pl_char_move(pw);
    }
}

/* sliding on the ground, then up again, stunned, or out */
static void pl_dm52(PLW *pw)
{
    pw->disp_pos.xx.l += pw->rate_x;
    if (pw->trans.seq_type < 0) {
        if (--pw->timer0 == 0) {
            if (pw->damage_new < 0) {
                pl_dm_ko_set(pw);
            } else if (pw->pl_piyo_flag) {
                pw->damage_r_no = 4;
                pw->routine_3 = 5;
                pl_char_set(pw, 1, 25);
            } else {
                pl_move1_exit_set(pw);
                pw->pl_down_flag = 0;
                pw->hit_back_flag = 0;
                pw->pl_damage_flag = 0;
                dm_dir_set(pw);
                pw->pl_stand_flag = 1;
            }
        } else {
            pl_char_move(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

/* how hard a held fighter struggles: 2 for the lever, 1 for a button */
static inline unsigned char dm_mash_ck(PLW *pw)
{
    unsigned char mash = 0;

    if (pw->pl_sw_buff.trg & KEY_LEVER) {
        mash += 2;
    }
    if (pw->pl_sw_buff.on & KEY_BUTTON) {
        mash += 1;
    }
    return mash;
}

/* stunned: struggling shakes it off sooner, unless the round is over */
void damage6(PLW *pw)
{
    unsigned char mash;

    if (Sys->time_over_flag == 0 || pl_win_ck(pw) == 0) {
        mash = dm_mash_ck(pw);
        switch (mash) {
        case 2:
            pl_char_move(pw);
        case 1:
            pl_char_move(pw);
            break;
        case 3:
            pw->trans.chr_cnt = 1;
            pl_char_move(pw);
            break;
        }
        pw->timer = pw->timer - mash;
    }
    if (--pw->timer < 0) {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->tobi_dm_cnt = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->timer = 0;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
    } else {
        pl_char_move(pw);
    }
}

void damage7(PLW *pw)
{
    static void (*dm7_jmp_tbl[2])(PLW *) = { pl_dm70, pl_dm71 };

    dm7_jmp_tbl[pw->routine_3](pw);
}

static void pl_dm70(PLW *pw)
{
    pw->routine_3++;
    pw->timer0 = 30;
    if (pw->pl_piyo_flag && pw->damage_new >= 0) {
        ef_piyo_set(pw);
    }
}

static void pl_dm71(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        if (pw->damage_new >= 0) {
            land_pos_set(pw);
            pw->damage_r_no = 4;
            if (pw->pl_piyo_flag == 0) {
                pw->routine_3 = 4;
                pw->pl_sleep_timer += 8;
                pl_char_set(pw, 1, 27);
            } else {
                pw->routine_3 = 5;
                pl_char_set(pw, 1, 25);
            }
        } else {
            pl_dm_ko_set(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

void damage8(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->tobi_dm_cnt = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->timer = 0;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
    } else {
        pl_char_move(pw);
    }
}

void damage9(PLW *pw)
{
    static void (*dm9_jmp_tbl[2])(PLW *) = { pl_dm90, pl_dm91 };

    dm9_jmp_tbl[pw->routine_3](pw);
}

static void pl_dm90(PLW *pw)
{
    if (hit_back_sub(pw, 0) == 1) {
        pw->routine_3++;
        pw->timer0 = 60;
    }
    pl_char_move(pw);
}

/* held: mashing breaks free sooner; the hold ends when the time runs out, the damage would knock out, or the round
   is over */
static void pl_dm91(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->pl_enemy_flag) {
        pw->pl_yure_timer = 2;
        if ((Rnd() & 0x3F) < pw->pl_nando) {
            pw->timer0 -= 3;
        }
        if ((Rnd() & 0x3F) < pw->pl_nando) {
            pw->timer0 -= 1;
        }
    } else if (pw->pl_sw_buff.trg) {
        pw->pl_yure_timer = 2;
        if (pw->pl_sw_buff.trg & KEY_LEVER) {
            pw->timer0 -= 3;
        }
        if (pw->pl_sw_buff.trg & KEY_BUTTON) {
            pw->timer0 -= 1;
        }
    }
    if (--pw->timer0 <= 0) {
        pw->timer0 = 60;
        catch_dm_calc(em, pw->damage_pow);
        if (Sys->training && pw->damage_new < 0) {
            pw->damage_new = 0;
        }
        if (pw->damage_new < 0 || Sys->time_over_flag || pl_win_ck(pw) == 1 || --pw->timer1 == 0) {
            if (pw->damage_new < 0) {
                pw->damage_new = -1;
            }
            pw->poison_dm_flag = 0;
            pw->pl_dm_status = 0;
            pw->pl_color_chg = 0;
            pw->routine_0 = 1;
            pw->routine_1 = 1;
            pw->routine_2 = 1;
            pw->routine_3 = 0;
            pw->damage_type = 24;
            dm_down0(pw);
        }
    }
    pl_char_move(pw);
}

/* the SD curse: the fighter shrinks to its SD form, which only walks, crouches and jumps until sd_dm_timer runs
   out. sd_r_no0 picks the action: 0 stand, 1 crouch, 2 jump, 3 walk, 4 the curse wears off */

/* the curse is over */
static inline void sd_end_set(PLW *pw)
{
    pw->sd_r_no0 = 4;
    pw->sd_r_no1 = 0;
    pw->timer0 = 12;
    pw->muteki_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
}

static inline void sd_stand_set(PLW *pw)
{
    pw->sd_r_no0 = 0;
    pw->sd_r_no1 = 0;
    pw->chr_dir = pw->pl_chr_dir;
    sd_char_set(pw, 53, 64);
}

static inline void sd_rise_set(PLW *pw)
{
    pw->sd_r_no0 = 0;
    pw->sd_r_no1 = 2;
    pw->chr_dir = pw->pl_chr_dir;
    sd_char_set(pw, 62, 73);
}

static inline void sd_sit_set(PLW *pw)
{
    pw->sd_r_no0 = 0;
    pw->sd_r_no1 = 3;
    pw->chr_dir = pw->pl_chr_dir;
    sd_char_set(pw, 63, 74);
}

void damageA(PLW *pw)
{
    static void (*dmA_jmp_tbl[3])(PLW *) = { pl_dmA0, pl_dmA1, pl_dmA2 };

    dmA_jmp_tbl[pw->routine_3](pw);
}

/* cursed by Anakaris */
static void pl_dmA0(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pw->timer0 = 30;
    pw->sd_r_no0 = 0;
    pw->sd_r_no1 = 2;
    pw->disp_pos.yy.w.h = pw->land_pos + pl_sd_dm_pos_tbl[pw->pl_type * 2];
    if (em->pl_type == PL_ANAKARIS) {
        pls18_noroi_set(em);
    } else {
        pls18_noroi2_set(pw);
    }
    pl_smoke_sd(pw);
    sd_char_set(pw, 53, 64);
}

static void pl_dmA1(PLW *pw)
{
    static short sd_time_tbl[4] = { 60, 156, 236, 316 };

    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->sd_dm_timer = sd_time_tbl[pw->pl_sleep_timer];
        pw->muteki_flag = 0;
        pw->muteki_timer = 0;
        pw->tobi_dm_cnt = 0;
        if (pw->pl_enemy_flag) {
            pw->timer1 = pw->pl_nando + (Rnd() & 0x3F);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl_dmA2(PLW *pw)
{
    static void (*dmA2_jmp_tbl[5])(PLW *) = { pl_dmA20, pl_dmA21, pl_dmA22, pl_dmA23, pl_dmA24 };

    pw->sd_dm_timer--;
    if (Sys->game_demo_flag || Sys->time_over_flag || Sys->here_busy_flag) {
        pw->sd_dm_timer = 0;
    }
    dmA2_jmp_tbl[pw->sd_r_no0](pw);
}

static void pl_dmA20(PLW *pw)
{
    static void (*dmA20_jmp_tbl[4])(PLW *) = { pl_dmA200, pl_dmA201, pl_dmA202, pl_dmA203 };

    dmA20_jmp_tbl[pw->sd_r_no1](pw);
}

static void pl_dmA200(PLW *pw)
{
    pw->sd_r_no1++;
    pw->chr_dir = pw->pl_chr_dir;
    pw->disp_pos.yy.w.h = pw->land_pos + pl_sd_dm_pos_tbl[pw->pl_type * 2];
    pl_dmA201(pw);
}

static void pl_dmA201(PLW *pw)
{
    if (pw->pl_enemy_flag == 0) {
        if (pw->sd_dm_timer <= 0) {
            sd_end_set(pw);
        } else if (pl_jump_ck(pw) == 1) {
            pl_dmA_jump_set(pw);
        } else if (pl_sit_ck(pw) == 1) {
            sd_sit_set(pw);
        } else if (pl_walk_ck(pw) == 1) {
            pl_dmA_walk_set(pw);
        } else {
            pw->chr_dir = pw->pl_chr_dir;
            pl_char_move(pw);
        }
    } else if (pw->sd_dm_timer <= 0) {
        sd_end_set(pw);
    } else {
        if (--pw->timer1 < 0) {
            pw->timer1 = pw->pl_nando + (Rnd() & 0x3F);
            switch (Rnd() & 3) {
            case 0:
            default:
                pl_dmA_jump_set(pw);
                break;
            case 1:
                sd_sit_set(pw);
                break;
            case 2:
                pl_dmA_walk_set(pw);
                break;
            case 3:
                break;
            }
        }
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_move(pw);
    }
}

/* standing up */
static void pl_dmA202(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && pl_sit_ck(pw) == 1) {
        sd_sit_set(pw);
        return;
    }
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->sd_r_no1 = 0;
        sd_char_set(pw, 53, 64);
    }
}

/* crouching down */
static void pl_dmA203(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && pl_sit_ck(pw) == 0) {
        sd_rise_set(pw);
        return;
    }
    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pw->sd_r_no0 = 1;
        pw->sd_r_no1 = 0;
        sd_char_set(pw, 54, 65);
    }
}

/* crouched */
static void pl_dmA21(PLW *pw)
{
    if (pw->pl_enemy_flag == 0) {
        if (pw->sd_dm_timer <= 0) {
            sd_end_set(pw);
        } else if (pl_sit_ck(pw) == 0) {
            sd_rise_set(pw);
        } else {
            pw->chr_dir = pw->pl_chr_dir;
            pl_char_move(pw);
        }
    } else if (pw->sd_dm_timer <= 0) {
        sd_end_set(pw);
    } else {
        if (--pw->timer1 < 0) {
            pw->timer1 = pw->pl_nando + (Rnd() & 0x3F);
            switch (Rnd() & 3) {
            case 0:
            case 1:
            default:
                sd_rise_set(pw);
                break;
            case 2:
            case 3:
                break;
            }
        }
        pw->chr_dir = pw->pl_chr_dir;
        pl_char_move(pw);
    }
}

static void pl_dmA22(PLW *pw)
{
    static void (*dmA22_jmp_tbl[3])(PLW *) = { pl_dmA220, pl_dmA221, pl_dmA222 };

    dmA22_jmp_tbl[pw->sd_r_no1](pw);
}

static void pl_dmA220(PLW *pw)
{
    pw->sd_r_no1++;
    pw->jump_flag = 1;
}

static void pl_dmA221(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    pl_char_move(pw);
    if (pw->land_pos + pl_sd_dm_pos_tbl[pw->pl_type * 2] > pw->disp_pos.yy.w.h) {
        pw->sd_r_no1++;
        land_pos_set(pw);
        pw->disp_pos.yy.w.h = pw->land_pos + pl_sd_dm_pos_tbl[pw->pl_type * 2];
        pw->jump_flag = 0;
        pw->pl_atck_flag = 0;
        pw->chain_sw_buff = 0;
        pw->pl_touroku_flag = 0;
        pl_to_clr(pw);
        sd_char_set(pw, 60, 71);
        pl_land_sd(pw);
        ef_gr_set(pw, 0, 0);
    }
}

/* landed */
static void pl_dmA222(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->sd_dm_timer <= 0) {
            sd_end_set(pw);
        } else {
            sd_stand_set(pw);
        }
    } else {
        pl_char_move(pw);
    }
}

/* walking */
static void pl_dmA23(PLW *pw)
{
    if (pw->pl_enemy_flag == 0) {
        if (pw->sd_dm_timer <= 0) {
            sd_end_set(pw);
        } else if (pl_jump_ck(pw) == 1) {
            pl_dmA_jump_set(pw);
        } else if (pl_sit_ck(pw) == 1) {
            sd_sit_set(pw);
        } else if (pl_walk_ck(pw) == 0) {
            sd_stand_set(pw);
        } else {
            pw->chr_dir = pw->pl_chr_dir;
            if (pw->dir == 0) {
                if (pw->pl_sp_buff.new & KEY_BACK) {
                    pl_dmA_walk_set(pw);
                }
            } else if (pw->pl_sp_buff.new & KEY_FORWARD) {
                pl_dmA_walk_set(pw);
            }
            pw->disp_pos.xx.l += pw->rate_x;
            pl_char_move(pw);
        }
    } else if (pw->sd_dm_timer <= 0) {
        sd_end_set(pw);
    } else {
        if (--pw->timer1 < 0) {
            pw->timer1 = pw->pl_nando + (Rnd() & 0x3F);
            switch (Rnd() & 3) {
            case 0:
            default:
                pl_dmA_jump_set(pw);
                break;
            case 1:
                sd_sit_set(pw);
                break;
            case 2:
                sd_stand_set(pw);
                break;
            case 3:
                break;
            }
        }
        pw->chr_dir = pw->pl_chr_dir;
        pw->disp_pos.xx.l += pw->rate_x;
        pl_char_move(pw);
    }
}

static void pl_dmA24(PLW *pw)
{
    static void (*dmA24_jmp_tbl[2])(PLW *) = { pl_dmA240, pl_dmA241 };

    dmA24_jmp_tbl[pw->sd_r_no1](pw);
}

/* Anakaris's curse wears off */
static void pl_dmA240(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (--pw->timer0 <= 0) {
        pw->sd_r_no1++;
        pw->chr_dir = pw->pl_chr_dir;
        if (em->pl_type == PL_ANAKARIS) {
            pls18_noroi_set(em);
        } else {
            pls18_noroi2_set(pw);
        }
        pl_smoke_sd(pw);
        pw->timer0 = 12;
        land_pos_set(pw);
        pl_char_set(pw, 0, 0);
    }
}

static void pl_dmA241(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->tobi_dm_cnt = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->timer = 0;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
        pw->muteki_flag = 0;
        pw->muteki_timer = 2;
        pw->pl_sd_flag = 0;
    } else {
        pl_char_move(pw);
    }
}

static void pl_dmA_jump_set(PLW *pw)
{
    pw->sd_r_no0 = 2;
    pw->sd_r_no1 = 0;
    pw->pl_stand_flag = 0;
    pw->chain_sw_buff = 0;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->pl_touroku_flag = 0;
    pw->jatck_shot = 0;
    if (pw->pl_enemy_flag == 0) {
        if (pw->pl_sp_buff.new & KEY_FORWARD) {
            sd_char_set(pw, 58, 69);
            pw->dir = 1;
        } else if (pw->pl_sp_buff.new & KEY_BACK) {
            pw->dir = -1;
            sd_char_set(pw, 59, 70);
        } else {
            pw->dir = 0;
            sd_char_set(pw, 57, 68);
        }
    } else {
        switch (Rnd() % 3) {
        case 0:
            sd_char_set(pw, 58, 69);
            pw->dir = 1;
            break;
        case 1:
            pw->dir = -1;
#ifdef TARGET_PS2
            sd_char_set(pw, 58, 69); /* the console's computer takes case 0's action here */
#else
            sd_char_set(pw, 59, 70);
#endif
            break;
        case 2:
        default:
            pw->dir = 0;
            sd_char_set(pw, 57, 68);
            break;
        }
    }
    pl_jump_rate(pw);
    pw->rate_x >>= 1;
    pw->rate_gx >>= 1;
    pw->rate_y >>= 1;
    pw->rate_gy >>= 1;
}

static void pl_dmA_walk_set(PLW *pw)
{
    pw->sd_r_no0 = 3;
    pw->sd_r_no1 = 0;
    pw->pl_stand_flag = 0;
    if (pw->pl_enemy_flag == 0) {
        if (pw->pl_sp_buff.new & KEY_FORWARD) {
            pw->dir = 0;
            sd_char_set(pw, 55, 66);
        } else {
            pw->dir = 1;
            sd_char_set(pw, 56, 67);
        }
    } else if (Rnd() & 1) {
        pw->dir = 0;
        sd_char_set(pw, 55, 66);
    } else {
        pw->dir = 1;
        sd_char_set(pw, 56, 67);
    }
    if (pw->dir == 0) {
        pw->rate_x = pw->walk_rate_ptr->front;
    } else {
        pw->rate_x = pw->walk_rate_ptr->back;
    }
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
    }
    pw->rate_x >>= 1;
}

void damageB(PLW *pw)
{
    static void (*dmB_jmp_tbl[2])(PLW *) = { pl_dmB0, pl_dmB1 };

    pw->sd_dm_timer--;
    dmB_jmp_tbl[pw->routine_3](pw);
}

static void pl_dmB0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_atck_flag = 0;
    pw->pl_stand_flag = 0;
    pw->hit_back_flag = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    dm_rate_set(pw, dm_bound_tbl[pw->damage_vec * 2]);
    pw->jump_flag = -1;
    pw->trans.chr_cnt = 1;
    pl_dmB1(pw);
}

/* knocked into the air: the landing, at the character's own height */
static void pl_dmB1(PLW *pw)
{
    pl_rate_add(pw);
    land_pos_ck(pw);
    if (pw->rate_y < 0) {
        pw->muteki_flag = 1;
        pw->no_catch_cnt = 2;
        pl_char_move(pw);
    }
    if (pw->land_pos + pl_sd_dm_pos_tbl[pw->pl_type * 2 + 1] > pw->disp_pos.yy.w.h && pw->rate_y < 0) {
        land_pos_set(pw);
        pw->disp_pos.yy.w.h = pw->land_pos + pl_sd_dm_pos_tbl[pw->pl_type * 2 + 1];
        pw->pl_down_flag = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->jump_flag = 0;
        pl_land_sd(pw);
        pw->sd_r_no0 = 0;
        pw->sd_r_no1 = 0;
        pw->chr_dir = pw->pl_chr_dir;
        sd_char_set(pw, 53, 64);
        pw->routine_3 = 2;
        pw->damage_r_no = 10;
        pw->muteki_flag = 0;
        pw->muteki_timer = 3;
    }
}

void damageC(PLW *pw)
{
    static void (*dmC_jmp_tbl[2])(PLW *) = { pl_dmC0, pl_dmC1 };

    if (pw->hs_timer) {
        hs_char_move(pw);
    } else {
        pl_char_move(pw);
    }
    dmC_jmp_tbl[pw->routine_3](pw);
}

static void pl_dmC0(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pw->routine_3++;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
        pl_char_set(pw, 1, 26);
    } else {
        pl_char_move(pw);
    }
}

static void pl_dmC1(PLW *pw)
{
    if (--pw->timer < 0) {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->tobi_dm_cnt = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->timer = 0;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
    } else {
        pl_char_move(pw);
    }
}

/* the end of the damage: the computer's fighter guards or stands; a player's may roll, throw, attack or guard
   straight away */
void pl_move1_exit(PLW *pw)
{
    pw->d_atck_ok = 0;
    pw->no_catch_cnt = 6;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    pw->piyo_dis_flag = 0;
    pw->dm_dm_cnt = 0;
    pw->hs_timer = 0;
    pw->hs_timer2 = 0;
    pw->muteki_flag = 0;
    pw->catch_dm_flag = 0;
    pw->pl_damage_flag = 0;
    pw->pl_piyo_flag = 0;
    pw->poison_dm_flag = 0;
    if (Sys->life_type[pw->pl_id] == 2) {
        vit_rcv_timer[pw->atari_flag] = 60;
        vit_rcv_ok[pw->pl_id] = 0;
    }
    auto_grd_time_set(pw);
    land_pos_set(pw);
    pl_to_clr(pw);
    if (pw->pl_enemy_flag) {
        pw->em_routine_1 = 0;
        pw->em_routine_2 = 0;
        pw->em_routine_3 = 0;
        pw->pl_damage_flag = 0;
        pw->muteki_flag = 0;
        pw->reversal_ok = 0;
        if (pw->em_tbl_status) {
            enemy_reset(pw);
        }
        if (em_guard_ck(pw) == 1) {
            em_guard_set(pw);
        } else if (pw->pl_stand_flag == 0) {
            pl_to_normal(pw);
        } else {
            pl_to_sit(pw);
        }
        return;
    }
    pw->reversal_ok = 1;
    if (roll_cmd_ck(pw) == 1) {
        pl_escape_set(pw);
        return;
    }
    pw->reversal_ok = 0;
    if (pl_nage_ck(pw) == 1) {
        pl_nage_set(pw);
    } else if (pl_atck_ck(pw) == 1) {
        pl_atck_set(pw);
    } else if (pl_guard_ck2(pw) == 1) {
        pl_guard_set(pw);
    } else if (!(pw->pl_sw_buff.new & KEY_DOWN)) {
        pl_to_normal(pw);
        pl_char_set(pw, 1, 75);
    } else {
        pl_to_sit(pw);
    }
}

/* the pushback of a hit, a step a frame, halved for a normal attack in a grounded original combo; 1 once over */
int hit_back_sub(PLW *pw, unsigned char hit_info)
{
    char d0;
    short hb_add;
    PLW *em = pw->vs_player;
    ATCK_TBL *at_tbl = hit_keeper[pw->pl_id];

    pw->hit_back_flag = 0;
    d0 = hit_info + pw->damage_back * 2;
#ifdef HOST_PORT
    /* an original bug: d0 is a char, so a damage_back of 64 to 127 makes it negative (Sakura's shot, 70), and the
       arcade and the PS2 read pl_yure_tbl, the table linked before hit_back_kind; a host reads it the same way */
    d0 = d0 < 0 ? ((const char *)pl_yure_tbl)[sizeof pl_yure_tbl + d0] : hit_back_kind[d0];
#else
    d0 = hit_back_kind[d0];
#endif
    hb_add = hit_back_tbl[d0][pw->hit_back_timer];
    if (em->oricom_flag && em->jump_flag == 0 && at_tbl->waz_kind == WAZA_NORMAL && hb_add >= 0) {
        hb_add = hb_add / 2;
    }
    if (hb_add >= 0) {
        if (hb_add != 0 && (pw->hit_back_timer & 3) == 0 && pw->jump_flag == 0) {
            ef_back_dust_set(pw);
        }
        pw->hit_back_timer++;
        pw->hit_back_flag = 1;
        if (pw->shock == 0) {
            hb_add = -hb_add;
        }
        if (pw->damage_new < 0) {
            hb_add = hb_add * 2;
        }
        pw->disp_pos.xx.w.h += hb_add;
        return 0;
    }
    return 1;
}

/* clears what the damage left set */
void pl_dm_to_clr(PLW *pw)
{
    if (pw->oricom_flag) {
        pw->sp_gauge = 0;
        pw->oricom_flag = 0;
    }
    pw->argb.a = 1.0f;
    if (Sys->life_type[pw->pl_id] == 2) {
        vit_rcv_timer[pw->atari_flag] = 60;
        vit_rcv_ok[pw->pl_id] = 0;
    }
    pw->sp_ok_flag = 0;
    pw->pl_atck_flag = 0;
    pw->hit_back_flag = 0;
    pw->hit_back_timer = 0;
    pw->pl_guard_req = 0;
    pw->sit_grd_req = 0;
    if (pw->catch_out_flag == 0) {
        pw->muteki_flag = 0;
        pw->muteki_timer = 0;
        pw->hit_muteki_timer = 0;
        pw->ori_muteki_timer = 0;
    }
    pw->catch_out_flag = 0;
    pw->reversal_flag = 0;
    pw->scr_stop_req = 0;
    pw->no_hit_back = 0;
    pw->no_hit_flag = 0;
    pw->out_range_flag = 0;
    pw->hit_back_req = 0;
    pw->rate_x = 0;
    pw->rate_y = 0;
    pw->rate_gx = 0;
    pw->rate_gy = 0;
    pw->pl_touroku_flag = 0;
    pw->grd_disable = 0;
    pw->chain_flag = 0;
    pw->yusen_flag = 0;
    pw->dm_chr_dir_fix = 0;
    pw->chain_sw_buff = 0;
    pw->sp_chain_flag = 0;
    pw->atemi_disable = 0;
    pw->jatck_shot = 0;
    pw->ori_cancel_disable = 0;
    pw->chain_disable = 0;
    pw->ex_chain_flag = 0;
    pw->rapid_same = 0;
    pw->super_cancel_disable = 0;
    if (pw->pl_color_chg == 1 || pw->pl_color_chg == 2) {
        pw->pl_color_chg = 0;
    }
    if (pw->pl_type == PL_HAUZER || pw->pl_type == PL_JEDAH || pw->pl_type == PL_ANAKARIS) {
        pl_sd_stop(pw);
    }
    pl_piyo_stop(pw);
}

/* the throw; also inlined in pl_nage_set */
#pragma auto_inline on
void pl_move2(PLW *pw)
{
    static void (*pl_mv02_jmp[4])(PLW *) = { pl_move20, pl_move21, pl_move22, pl_move23 };

    pl_mv02_jmp[pw->routine_2](pw);
    if (pw->catch_flag == 0) {
        pl_range_ck(pw);
    }
}
#pragma auto_inline reset

static void pl_move20(PLW *pw)
{
    if (pw->atck_status == 0) {
        pw->routine_2++;
        if (pw->nage_status == 0) {
            pw->timer0 = 3;
            pl_char_set(pw, 0, 54);
        } else {
            pw->timer0 = 5;
            pl_char_set(pw, 0, 55);
        }
        pl_move21(pw);
    } else {
        pw->routine_2 = 3;
        pw->ukemi_disable = 1;
        pl_catch_sd(pw);
        pw->atck_level = 0;
        pl_move2_jmp[pw->pl_type](pw);
        super_add(pw, 4);
    }
}

/* the reach: the throw takes hold or misses */
static void pl_move21(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_2++;
        if (pw->nage_status == 0) {
            if (catch_check(pw, pw->nage_no_P) == 1) {
                pw->routine_2 = 3;
                super_add(pw, 4);
                nage_dir_set(pw);
                pw->atck_level = 0;
                pl_move2_jmp[pw->pl_type](pw);
            } else {
                pl_suka_vc(pw);
                pl_char_set(pw, 0, 56);
            }
        } else if (catch_check(pw, pw->nage_no_K) == 1) {
            pw->routine_2 = 3;
            super_add(pw, 4);
            nage_dir_set(pw);
            pw->atck_level = 0;
            pl_move2_jmp[pw->pl_type](pw);
        } else {
            pl_suka_vc(pw);
            pl_char_set(pw, 0, 57);
        }
    } else {
        pl_char_move(pw);
    }
}

static void pl_move22(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    }
    pl_char_move(pw);
}

static void pl_move23(PLW *pw)
{
    pl_move2_jmp[pw->pl_type](pw);
}

/* where both fighters stand when the throw takes hold, and the way it throws: the lever's, or toward the middle of
   the stage for the computer */
void nage_dir_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    chr_dir_buff = pw->chr_dir;
    pl_x_buff = pw->disp_pos.xx.w.h;
    em_x_buff = em->disp_pos.xx.w.h;
    if (pw->pl_enemy_flag == 0) {
        if (pw->pl_io_buff.new & (KEY_LEFT | KEY_RIGHT)) {
            if (pw->pl_io_buff.new & KEY_LEFT) {
                pw->chr_dir = 0;
            } else {
                pw->chr_dir = 1;
            }
        }
    } else if (scroll_work.pos.xx.w.h > 0) {
        pw->chr_dir = 0;
    } else {
        pw->chr_dir = 1;
    }
    pl_catch_sd(pw);
    ok_catch(pw);
}

/* thrown */
void pl_move3(PLW *pw)
{
    static void (*pl_move3_jmp[3])(PLW *) = { pl_move30, pl_move31, pl_move32 };

    pl_move3_jmp[pw->routine_3](pw);
    catch_range(pw);
}

static void pl_move30(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_3++;
    pl_piyo_stop(pw);
    pw->muteki_flag = 0;
    pw->muteki_timer = 0;
    pw->hit_muteki_timer = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    if (em->nage_status == 0) {
        pw->timer0 = 7;
    } else {
        pw->timer0 = 3;
    }
    pl_move31(pw);
}

/* held by a throw: the throw command escapes it, early enough */
static void pl_move31(PLW *pw)
{
    PLW *em = pw->vs_player;
    char ukemi_ok = 0;

    if (pw->ukemi_disable == 0 && pw->damage_new >= 0 && pw->timer0) {
        pw->timer0--;
        if (em->atck_status == 0 && em->routine_0 == 1 && em->routine_1 == 2) {
            if (_isdip(2, 4)) {
                ukemi_ok++;
            }
            if (pw->pl_enemy_flag == 0) {
                if (cmd_LL_check(pw) == 1) {
                    ukemi_ok++;
                }
            } else if (pw->timer0 == 1 && (Rnd() & 0x3F) < pw->pl_nando) {
                ukemi_ok++;
            }
        }
    }
    if (ukemi_ok) {
        pl_ukemi_set(pw);
    }
}

/* sliding apart from the escaped throw, then back to neutral */
static void pl_move32(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (--pw->timer1 == 0) {
        pl_move1_exit_set(pw);
        pw->pl_down_flag = 0;
        pw->tobi_dm_cnt = 0;
        pw->hit_back_flag = 0;
        pw->pl_damage_flag = 0;
        pw->timer = 0;
        pw->pl_dm_status = 0;
        pw->pl_color_chg = 0;
        pw->no_catch_cnt = 6;
        pw->catch_flag = 0;
        em->catch_flag = 0;
        pw->muteki_flag = 0;
        em->muteki_flag = 0;
        pw->muteki_timer = 2;
        em->muteki_timer = 2;
        return;
    }
    if (--pw->timer0) {
        pw->disp_pos.xx.l -= pw->rate_x;
    }
    pl_char_move(pw);
}

/* the throw is escaped: both fighters spring apart, back to where they stood when it started */
void pl_ukemi_set(PLW *pw)
{
    PLW *em = pw->vs_player;
    short x;

    pw->pl_tech_flag = 1;
    pw->ukemi_disable = 1;
    em->ukemi_disable = 1;
    pw->muteki_flag = 1;
    em->muteki_flag = 1;
    pw->dm_dm_cnt = 0;
    em->dm_dm_cnt = 0;
    pw->routine_0 = 1;
    pw->routine_1 = 3;
    pw->routine_2 = 0;
    pw->routine_3 = 2;
    em->routine_0 = 1;
    em->routine_1 = 3;
    em->routine_2 = 0;
    em->routine_3 = 2;
    pw->jump_flag = 0;
    em->jump_flag = 0;
    land_pos_set(pw);
    land_pos_set(em);
    pw->timer1 = 32;
    em->timer1 = 32;
    em->chr_dir = chr_dir_buff;
    pw->chr_dir = em->chr_dir ^ 1;
    pw->disp_pos.xx.w.h = em_x_buff;
    em->disp_pos.xx.w.h = pl_x_buff;
    if (pw->chr_dir) {
        pw->disp_pos.xx.w.h += 32;
        em->disp_pos.xx.w.h -= 32;
        pw->rate_x = 0x20000;
        em->rate_x = -0x20000;
    } else {
        pw->disp_pos.xx.w.h -= 32;
        em->disp_pos.xx.w.h += 32;
        pw->rate_x = -0x20000;
        em->rate_x = 0x20000;
    }
    pw->timer0 = 30;
    em->timer0 = 30;
    pw->kaiten = 0;
    em->kaiten = 0;
    pw->turnang = 0;
    em->turnang = 0;
    pl_char_set(pw, 0, 52);
    pl_char_set(em, 0, 53);
    pl_nuke_sd(pw);
    pl_all_stop(pw);
    pl_all_stop(em);
    x = abs((pw->disp_pos.xx.w.h - em->disp_pos.xx.w.h) / 2);
    ef_nagenuke_set(pw, x, 48);
}

/* the won round */
void pl_move4(PLW *pw)
{
    static void (*pl_mv04_jmp[4])(PLW *) = { pl_move40, pl_move41, pl_move42, pl_move43 };

    pl_mv04_jmp[pw->routine_2](pw);
}

static void pl_move40(PLW *pw)
{
    pw->routine_2++;
    pw->timer0 = 10;
    pl_move4_gauge_sub(pw);
    pl_char_move(pw);
}

static void pl_move41(PLW *pw)
{
    if (--pw->timer0 == 0) {
        pw->routine_2++;
        pw->win_cancel_timer = 10;
    }
    pl_char_move(pw);
}

static void pl_move42(PLW *pw)
{
    if (--pw->win_cancel_timer == 0) {
        pw->routine_2++;
    }
    pl_move4_jmp[pw->pl_type](pw);
}

static void pl_move43(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->pl_enemy_flag == 0 && (pw->pl_sw_buff.on & KEY_BUTTON)
        && (em->routine_1 == 4 || em->routine_1 == 6 || em->routine_1 == 5)) {
        score_wait_set(pw);
    }
    pl_move4_jmp[pw->pl_type](pw);
}

/* the round is over: an origin combo still running ends, and its gauge with it. Also inlined. */
#pragma auto_inline on
void pl_move4_gauge_sub(PLW *pw)
{
    if (pw->gauge_type == 1 && pw->oricom_flag) {
        pw->sp_gauge = 0;
        pw->oricom_flag = 0;
    }
}
#pragma auto_inline reset

void pl_move5(PLW *pw)
{
    pl_move5_jmp[pw->pl_type](pw);
}

/* the lost round */
void plxx_lost(PLW *pw)
{
    static void (*plxx_lost_tbl[4])(PLW *) = { plxx_lost0, plxx_lost1, plxx_lost2, plxx_lost3 };

    plxx_lost_tbl[pw->routine_3](pw);
}

static void plxx_lost0(PLW *pw)
{
    pw->routine_3++;
    pw->chr_dir = pw->pl_chr_dir;
    pl_move4_gauge_sub(pw);
    pl_char_set(pw, 0, 0);
}

static void plxx_lost1(PLW *pw)
{
    if (Sys->slow_timer0 == 0) {
        pw->routine_3++;
    }
    pl_char_move(pw);
}

static void plxx_lost2(PLW *pw)
{
    pw->routine_3++;
    if (pw->win_flag == 2) {
        pl_char_set(pw, 0, 43);
    } else {
        pl_char_set(pw, 0, 42);
    }
}

static void plxx_lost3(PLW *pw)
{
    score_wait_wait(pw);
}

/* knocked out */
void pl_move6(PLW *pw)
{
    static void (*pl_move6_jmp[2])(PLW *) = { pl_move60, pl_move61 };

    pl_move6_jmp[pw->routine_2](pw);
}

static void pl_move60(PLW *pw)
{
    pw->routine_2++;
    pw->timer0 = 10;
    pl_move4_gauge_sub(pw);
}

static void pl_move61(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->timer0 == 0) {
        score_wait_set(pw);
        if (pw->pl_enemy_flag == 0 && (em->routine_1 == 4 || em->routine_1 == 6 || em->routine_1 == 5)
            && (pw->pl_sw_buff.on & KEY_BUTTON)) {
            score_wait_set(em);
        }
    } else {
        pw->timer0--;
    }
    pl_char_move(pw);
    pl_range_ck(pw);
}

/* the entrance */
void pl_move7(PLW *pw)
{
    static void (*pl_move7_jmp[3])(PLW *) = { pl_move70, pl_move71, pl_move72 };

    pl_move7_jmp[pw->routine_2](pw);
}

/* the entrance, skipped back to the start position when both fighters are the computer's, either player presses
   start, or the round isn't the first */
static void pl_move70(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->routine_2++;
    if (pw->pl_enemy_flag != 0 && em->pl_enemy_flag != 0) {
        pw->routine_2 = 2;
        pl_move72(pw);
    } else if ((pw->pl_enemy_flag == 0 && (pw->pl_sp_buff.new & SKIP_KEY))
               || (em->pl_enemy_flag == 0 && (em->pl_sp_buff.new & SKIP_KEY))) {
        pw->routine_2 = 2;
        pl_move72(pw);
    } else if (Sys->cs_mode_flag == HOME_SURVIVAL || ((Sys->battle_type & 1) && Sys->round)) {
        pw->routine_2 = 2;
        pl_move72(pw);
    } else {
        pl_move7_jmp[pw->pl_type](pw);
    }
}

static void pl_move71(PLW *pw)
{
    pl_move7_jmp[pw->pl_type](pw);
}

/* also inlined in pl_move70 */
#pragma auto_inline on
static void pl_move72(PLW *pw)
{
    pw->disp_pos = pl_init_pos_tbl[pw->pl_id];
    pw->land_pos = pw->disp_pos.yy.w.h;
    pl_to_normal(pw);
}
#pragma auto_inline reset

/* also inlined in pl_mv0D0 */
#pragma auto_inline on
int pl_turn_ck(PLW *pw)
{
    return pw->chr_dir != pw->pl_chr_dir;
}
#pragma auto_inline reset

/* also inlined in pl_mv0D0 */
#pragma auto_inline on
void pl_turn_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 4;
    pw->chr_dir = pw->pl_chr_dir;
    if (pw->pl_stand_flag == 0) {
        pw->routine_3 = 0;
        pl_char_set(pw, 0, 10);
    } else {
        pw->routine_3 = 1;
        pl_char_set(pw, 0, 13);
    }
}
#pragma auto_inline reset

/* also inlined in pl_atck_set */
#pragma auto_inline on
int pl_sit_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && (pw->pl_sw_buff.new & KEY_DOWN)) {
        return 1;
    }
    return 0;
}
#pragma auto_inline reset

/* Jedah can hover once a jump starts coming down, while up is held. Also inlined in pl_mv031. */
#pragma auto_inline on
int pl_hover_ck(PLW *pw)
{
    if (pw->pl_enemy_flag == 0 && Sys->game_demo_flag == 0 && Sys->here_busy_flag == 0 && Sys->time_over_flag == 0
        && pw->pl_type == PL_JEDAH && PL19_LW(pw)->hover_used == 0 && pw->rate_y < 0 && (pw->pl_sw_buff.new & KEY_UP)) {
        return 1;
    }
    return 0;
}
#pragma auto_inline reset

/* also inlined in pl_mv031 */
#pragma auto_inline on
void pl_hover_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 3;
    pw->routine_3 = 11;
    pw->timer0 = 60;
    pw->timer1 = 0;
    PL19_LW(pw)->hover_used = 1;
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = -1;
    pw->rate_gy = -0x5400;
    pl_char_set(pw, 0, 79);
}
#pragma auto_inline reset

/* the jump in the air */
void pl_jump_2nd_set(PLW *pw)
{
    pw->jump_2nd_ok++;
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 3;
    pw->pl_stand_flag = 0;
    pw->no_catch_cnt = 8;
    pw->chain_sw_buff = 0;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->pl_touroku_flag = 0;
    pw->jatck_shot = 0;
    if (pw->sjump_flag == 1) {
        pw->routine_3 = 9;
    } else {
        pw->routine_3 = 0;
    }
    pl_com_clr(&pw->sys_com_work[2]);
    if (pw->pl_sw_buff.new & KEY_FORWARD) {
        pw->dir = 1;
    } else if (pw->pl_sw_buff.new & KEY_BACK) {
        pw->dir = -1;
    } else {
        pw->dir = 0;
    }
    if (pw->small_jump_flag == 1) {
        pw->timer = 6;
    } else if (pw->pl_type == PL_ZANGIEF || pw->pl_type == PL_HAUZER
               || pw->pl_type == PL_ALEX || pw->pl_type == PL_LEO) {
        pw->timer = 5;
    } else {
        pw->timer = 2;
    }
    if (pw->pl_type == PL_JEDAH) {
        PL19_LW(pw)->hover_used = 0;
    }
    pl_char_set(pw, 0, 16);
    pl_jump_rate(pw);
}

void pl_jump_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 3;
    pw->pl_stand_flag = 0;
    pw->no_catch_cnt = 8;
    pw->chain_sw_buff = 0;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->pl_touroku_flag = 0;
    pw->jatck_shot = 0;
    pw->chr_dir = pw->pl_chr_dir;
    if (pw->sjump_flag == 1) {
        pw->routine_3 = 9;
    } else {
        pw->routine_3 = 0;
    }
    pl_com_clr(&pw->sys_com_work[2]);
    if (pw->pl_sp_buff.new & KEY_FORWARD) {
        pw->dir = 1;
    } else if (pw->pl_sp_buff.new & KEY_BACK) {
        pw->dir = -1;
    } else {
        pw->dir = 0;
    }
    if (pw->small_jump_flag == 1) {
        pw->timer = 6;
    } else if (pw->pl_type == PL_ZANGIEF || pw->pl_type == PL_HAUZER
               || pw->pl_type == PL_ALEX || pw->pl_type == PL_LEO) {
        pw->timer = 5;
    } else {
        pw->timer = 2;
    }
    if (pw->pl_type == PL_JEDAH) {
        PL19_LW(pw)->hover_used = 0;
    }
    pl_char_set(pw, 0, 16);
    pl_jump_rate(pw);
}

/* the jump's speeds, straight up, forward or back */
void pl_jump_rate(PLW *pw)
{
    switch (pw->dir) {
    case 0:
        pw->rate_x = pw->jp_rate_ptr->v_rate_x;
        pw->rate_y = pw->jp_rate_ptr->v_rate_y;
        pw->rate_gx = pw->jp_rate_ptr->v_rate_gx;
        pw->rate_gy = pw->jp_rate_ptr->v_rate_gy;
        break;
    case 1:
        pw->rate_x = pw->jp_rate_ptr->f_rate_x;
        pw->rate_y = pw->jp_rate_ptr->f_rate_y;
        pw->rate_gx = pw->jp_rate_ptr->f_rate_gx;
        pw->rate_gy = pw->jp_rate_ptr->f_rate_gy;
        break;
    case -1:
        pw->rate_x = pw->jp_rate_ptr->b_rate_x;
        pw->rate_y = pw->jp_rate_ptr->b_rate_y;
        pw->rate_gx = pw->jp_rate_ptr->b_rate_gx;
        pw->rate_gy = pw->jp_rate_ptr->b_rate_gy;
        break;
    }
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
}

void pl_land_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 3;
    pw->routine_3 = 2;
    pw->pl_stand_flag = 0;
    land_pos_set(pw);
    pw->jump_flag = 0;
    pw->pl_atck_flag = 0;
    pw->chain_sw_buff = 0;
    pw->pl_touroku_flag = 0;
    pl_com_clr(&pw->sys_com_work[2]);
    if (pw->sjump_flag == -1) {
        pw->sjump_flag = 0;
        pw->timer = 7;
        pl_char_set(pw, 0, 17);
    } else {
        pw->sjump_flag = 0;
        pw->timer = 0;
        pl_char_set(pw, 0, 17);
    }
    pl_to_clr(pw);
}

/* a throw, when the throw command was entered: the lever picks the punch or the kick throw */
int pl_nage_ck(PLW *pw)
{
    if (nage_flag[pw->pl_id] == 0) {
        return 0;
    }
    if (pw->pl_enemy_flag || Sys->game_demo_flag || Sys->time_over_flag || Sys->here_busy_flag) {
        return 0;
    }
    if (pw->jump_flag) {
        if (pw->atck_lever & (KEY_FORWARD | KEY_BACK)) {
            pw->nage_status = 0;
        } else {
            pw->nage_status = 1;
        }
        return pl_nage_on(pw);
    }
    if (pw->atck_lever & (KEY_FORWARD | KEY_BACK)) {
        pw->nage_status = 0;
    } else {
        pw->nage_status = 1;
    }
    return pl_nage_on(pw);
}

int pl_nage_on(PLW *pw)
{
    if (pw->jump_flag == 0) {
        if (pw->nage_status == 0) {
            if (pw->nage_no_P) {
                return 1;
            }
        } else if (pw->nage_no_K) {
            return 1;
        }
    } else if (pw->nage_status == 0) {
        if (pw->nage_no_AP != 0) {
            if (jp_catch_check(pw, pw->nage_no_AP) == 1) {
                pl_char_set(pw, 0, 58);
                ok_catch(pw);
                return 1;
            }
        }
    } else if (pw->nage_no_AK != 0) {
        if (jp_catch_check(pw, pw->nage_no_AK) == 1) {
            pl_char_set(pw, 0, 59);
            ok_catch(pw);
            return 1;
        }
    }
    return 0;
}

/* also inlined in pl_move1_exit */
#pragma auto_inline on
void pl_nage_set(PLW *pw)
{
    pl_action_flag[pw->pl_id] = 1;
    pw->routine_0 = 1;
    pw->routine_1 = 2;
    pw->routine_2 = 0;
    pw->routine_3 = 0;
    pw->chr_dir = pw->pl_chr_dir;
    pw->draw_type = 0;
    pw->argb.a = 1.0f;
    if (pw->jump_flag == 0) {
        pw->atck_status = 0;
    } else {
        pw->atck_status = 1;
        pl_move2(pw);
    }
    nage_nando(pw);
}
#pragma auto_inline reset

/* whether an attack button was pressed, or a chain attack is buffered */
int pl_atck_ck(PLW *pw)
{
    unsigned short sw;

    if (pw->pl_enemy_flag == 0) {
        sw = pw->pl_sw_buff.on;
        if (sw & KEY_BUTTON) {
            pw->chain_sw_buff = sw;
            return 1;
        }
        if (pw->oricom_flag == 0) {
            if (pw->chain_combo_flag == 1 && pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 5
                && pw->chain_disable == 0 && (pw->chain_sw_buff & KEY_BUTTON)) {
                pw->chain_sw_buff = sw;
                return 1;
            }
            if (pw->air_chain_flag == 1 && pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3
                && pw->chain_disable == 0 && (pw->chain_sw_buff & KEY_BUTTON)) {
                pw->chain_sw_buff = sw;
                return 1;
            }
        }
    }
    return 0;
}

void pl_atck_set(PLW *pw)
{
    pl_action_flag[pw->pl_id] = 1;
    cancel_time_set(pw);
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 5;
    pw->routine_3 = 0;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->pl_atck_flag = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->sit_grd_req = 0;
    pw->atemi_disable = 0;
    pw->no_catch_cnt = 0;
    pw->no_hit_flag = 0;
    pw->draw_type = 0;
    pw->argb.a = 1.0f;
    pl_atck_sub(pw);
    if (pl_sit_ck(pw) == 0) {
        pw->pl_stand_flag = 0;
        pw->atck_status = 0;
    } else {
        pw->pl_stand_flag = 1;
        pw->atck_status = 1;
    }
    pl_mv05(pw);
}

void pl_jatck_set(PLW *pw)
{
    pl_action_flag[pw->pl_id] = 1;
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 3;
    cancel_time_set(pw);
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->pl_atck_flag = 1;
    pw->down_esc_disable = 0;
    pw->sit_grd_req = 0;
    pw->atemi_disable = 0;
    pw->no_catch_cnt = 0;
    pw->no_hit_flag = 0;
    pw->draw_type = 0;
    pw->argb.a = 1.0f;
    pl_atck_sub(pw);
    pw->chain_sw_buff = 0;
    pl_jatck_jmp[pw->pl_type](pw);
}

/* the button pressed sets the attack's strength and whether it is a kick; the gauge charges with it */
void pl_atck_sub(PLW *pw)
{
    short buff;

    if (pw->pl_enemy_flag) {
        return;
    }
    if (pw->chain_sw_buff != 0) {
        buff = pw->chain_sw_buff & KEY_BUTTON;
        pw->chain_sw_buff = 0;
    } else {
        buff = pw->pl_sw_buff.on & KEY_BUTTON;
    }
    if (buff != 0) {
        if (buff & 0x40) {
            pw->jatck_shot |= 0x40;
            pw->atck_level = 2;
            pw->atck_kind = 1;
        } else if (buff & 0x400) {
            pw->jatck_shot |= 0x400;
            pw->atck_level = 2;
            pw->atck_kind = 0;
        } else if (buff & 0x20) {
            pw->jatck_shot |= 0x20;
            pw->atck_level = 1;
            pw->atck_kind = 1;
        } else if (buff & 0x200) {
            pw->jatck_shot |= 0x200;
            pw->atck_level = 1;
            pw->atck_kind = 0;
        } else if (buff & 0x10) {
            pw->jatck_shot |= 0x10;
            pw->atck_level = 0;
            pw->atck_kind = 1;
        } else if (buff & 0x100) {
            pw->jatck_shot |= 0x100;
            pw->atck_level = 0;
            pw->atck_kind = 0;
        }
    }
    switch (pw->gauge_type + 1) {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        switch (pw->atck_level) {
        case 1:
            super_calc(pw, 1);
            break;
        case 2:
            super_calc(pw, 1);
            break;
        case 0:
            break;
        }
        break;
    }
}

/* also inlined in pl_mv0D0 */
#pragma auto_inline on
void pl_fdash_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 9;
    pw->routine_3 = 0;
    pw->pl_stand_flag = 0;
    pw->dir = 1;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 32);
    pl_com_clr(&pw->sys_com_work[0]);
    ef_smoke_dash_set(pw, pw->chr_dir);
}
#pragma auto_inline reset

/* also inlined in pl_mv130 */
#pragma auto_inline on
void pl_bdash_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 9;
    pw->routine_3 = 0;
    pw->pl_stand_flag = 0;
    ef_smoke_dash_set(pw, pw->chr_dir ^ 1);
    pw->dir = -1;
    pw->chr_dir = pw->pl_chr_dir;
    pl_char_set(pw, 0, 33);
    pl_com_clr(&pw->sys_com_work[1]);
}
#pragma auto_inline reset

/* also inlined in pl_mv031 and pl_mv03b */
#pragma auto_inline on
void pl_jdash_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 9;
    pw->routine_3 = 0;
    pw->pl_stand_flag = 0;
    if (pw->fdash_flag) {
        pw->dir = 1;
    } else {
        pw->dir = -1;
    }
    pl_char_set(pw, 0, 37);
    pl_com_clr(&pw->sys_com_work[0]);
}
#pragma auto_inline reset

/* the roll: the fighter can't be thrown and can't be hit for a while */
void pl_escape_set(PLW *pw)
{
    if (pw->reversal_ok) {
        pw->reversal_flag = 1;
        pw->reversal_ok = 0;
    }
    pw->no_catch_cnt = 0;
    pw->muteki_timer = 0;
    pw->muteki_flag = 0;
    pw->hit_muteki_timer = 0;
    pw->pl_stand_flag = 0;
    pw->chr_dir = pw->pl_chr_dir;
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 10;
    pw->routine_3 = 0;
    pw->pl_stand_flag = 0;
    pw->pl_oshi_prio = 1;
    pw->esc_cancel_cnt = 0;
    pw->cancel_cnt = 3;
    pw->sp_cancel_cnt = 3;
    pw->hit_muteki_timer = 27;
    pw->dir = 1;
    pl_escape_vc(pw);
    pl_char_set(pw, 0, 30);
    ef_zanzo_set(pw, 2);
}

static int sfz_down_esc_ck(PLW *pw)
{
    if (pw->down_esc_flag == 1 && pw->damage_new >= 0 && pw->pl_piyo_flag == 0 && pw->down_esc_disable == 0) {
        switch (Sys->sit_up_type[pw->pl_id]) {
        case 0:
            if (pw->pl_enemy_flag == 0) {
                if (pw->pl_game_type == 1 || pw->pl_game_type == 6) {
                    if (pw->gc_grv_flag == 0) {
                        return cmd_PP_check(pw);
                    }
                    return pw->gc_PPP_flag;
                }
                return 0;
            }
            if (pw->timer0 == 1 && (Rnd() & 0x3F) < pw->pl_nando && (Rnd() & 1) == 0) {
                return 1;
            }
            break;
        case 1:
        case 2:
        case 5:
        case 6:
        case 7:
            return 0;
        case 3:
            return 1;
        case 4:
        case 8:
            if (pw->timer0 == 6 && (Rnd() & 1)) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

static int sf3_down_esc_ck(PLW *pw)
{
    if (pw->down_esc_flag == 1 && pw->damage_new >= 0 && pw->pl_piyo_flag == 0 && pw->down_esc_disable == 0) {
        switch (Sys->sit_up_type[pw->pl_id]) {
        case 0:
            if (pw->pl_enemy_flag == 0) {
                if (pw->pl_game_type == 2 || pw->pl_game_type == 6) {
                    if (pw->pl_sw_buff.on & KEY_DOWN) {
                        return 1;
                    }
                    return 0;
                }
                return 0;
            }
            if (pw->timer0 == 1 && (Rnd() & 0x3F) < pw->pl_nando && (Rnd() & 1) == 0) {
                return 1;
            }
            break;
        case 1:
        case 2:
        case 5:
        case 6:
        case 7:
            return 0;
        case 3:
            return 1;
        case 4:
        case 8:
            if (pw->timer0 == 6 && (Rnd() & 1)) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

/* whether a knocked down fighter gets up quickly, by the sit up type of the game's setting */
static int jgrd_esc_ck(PLW *pw)
{
    if (pw->down_esc_flag == 1 && pw->damage_new >= 0 && pw->pl_piyo_flag == 0 && pw->down_esc_disable == 0) {
        switch (Sys->sit_up_type[pw->pl_id]) {
        case 0:
            if (pw->pl_enemy_flag == 0) {
                if (pw->pl_game_type == 1 || pw->pl_game_type == 6) {
                    if (pw->gc_grv_flag == 0) {
                        return cmd_PP_check(pw);
                    }
                    return pw->gc_PPP_flag;
                }
                return 0;
            }
            if (pw->timer0 == 1 && (Rnd() & 0x3F) < pw->pl_nando && (Rnd() & 1) == 0) {
                return 1;
            }
            break;
        case 1:
        case 2:
        case 5:
        case 6:
        case 7:
            return 0;
        case 3:
            return 1;
        case 4:
        case 8:
            if (pw->timer0 == 6 && (Rnd() & 1)) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

/* getting up quickly from a knockdown */
static void down_esc_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 12;
    pw->routine_3 = 0;
    pl_to_clr(pw);
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    pw->dm_dm_cnt = 0;
    pw->hs_timer = 0;
    pw->hs_timer2 = 0;
    pw->muteki_flag = 1;
    pw->catch_dm_flag = 0;
    pw->pl_damage_flag = 0;
    pw->pl_piyo_flag = 0;
    pw->poison_dm_flag = 0;
    pw->pl_tech_flag = 1;
    pl_dm_stop(pw);
    auto_grd_time_set(pw);
}

int pl_guard_ck(PLW *pw)
{
    PLW *em = pw->vs_player;
    HITW *work;

    if (pw->grd_disable) {
        return 0;
    }
    if (pw->oricom_flag) {
        return 0;
    }
    if (Sys->guard_type[pw->pl_id] == 12) {
        return 0;
    }
    if (pw->pl_enemy_flag == 0 && pw->gc_grv_flag == 0 && (pw->pl_sp_buff.new & KEY_BACK)) {
        if (pw->jump_flag) {
            return 0;
        }
        for (work = Hitck_chain_top[0]; work; work = work->work_next) {
            if (work->in_screen && work->be_flag == 1 && work->no_hit_flag == 0 && work->atari_flag != pw->atari_flag
                && work->code_ptr->atck_hit) {
                return 1;
            }
        }
        if (em->pl_atck_flag && em->zip_adrs->zip3 >= 0) {
            return 1;
        }
    }
    return 0;
}

/* whether holding back guards: an attack is on its way, from a shot or from the opponent */
int pl_guard_ck2(PLW *pw)
{
    PLW *em = pw->vs_player;
    HITW *work;

    if (pw->grd_disable) {
        return 0;
    }
    if (pw->oricom_flag) {
        return 0;
    }
    if (Sys->guard_type[pw->pl_id] == 12) {
        return 0;
    }
    if (pw->pl_enemy_flag == 0 && pw->gc_grv_flag == 0 && (pw->pl_sp_buff.new & KEY_BACK)) {
        if (pw->jump_flag) {
            return 0;
        }
        for (work = Hitck_chain_top[0]; work; work = work->work_next) {
            if (work->in_screen && work->be_flag == 1 && work->no_hit_flag == 0 && work->atari_flag != pw->atari_flag
                && work->code_ptr->atck_hit) {
                return 1;
            }
        }
        if (em->pl_atck_flag && em->zip_adrs->zip3 >= 0) {
            return 1;
        }
    }
    return 0;
}

void pl_guard_set(PLW *pw)
{
    pl_action_flag[pw->pl_id] = 1;
    if (pw->jump_flag == 0) {
        pw->chr_dir = pw->pl_chr_dir;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 6;
        if (!(pw->pl_sw_buff.new & KEY_DOWN)) {
            pw->pl_stand_flag = 0;
            pw->routine_3 = 0;
            pl_char_set(pw, 0, 21);
        } else {
            pw->pl_stand_flag = 1;
            pw->routine_3 = 2;
            pl_char_set(pw, 0, 24);
        }
    } else {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 3;
        pw->routine_3 = 4;
        pl_char_set(pw, 0, 27);
    }
}

/* whether the round is over: the opponent is down for good, or time ran out. Also inlined where it is called. */
#pragma auto_inline on
int pl_win_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    if ((em->routine_0 == 1 && em->routine_1 == 6 && em->routine_2 == 1) || Sys->time_over_flag) {
        return 1;
    }
    return 0;
}
#pragma auto_inline reset

/* the round is won: the fighter turns to face the other way first, then poses */
void pl_win_set(PLW *pw)
{
    if (pw->chr_dir != pw->pl_chr_dir) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 4;
        pw->chr_dir = pw->pl_chr_dir;
        if (pw->pl_stand_flag == 0) {
            pw->routine_3 = 0;
            pl_char_set(pw, 0, 10);
        } else {
            pw->routine_3 = 1;
            pl_char_set(pw, 0, 13);
        }
        return;
    }
    pw->scr_stop_req = 1;
    pw->pl_color_chg = 0;
    if (pw->oricom_flag) {
        pw->oricom_flag = 0;
        pw->sp_gauge = 0;
    }
    if (!(pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 0 && pw->routine_3 == 1)) {
        pl_char_set(pw, 0, 0);
    }
    if (pw->win_flag == 1) {
        pw->routine_0 = 1;
        pw->routine_1 = 4;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->muteki_flag = 1;
        pw->chr_dir = pw->pl_chr_dir;
        pw->win_pause_no = Rnd() % 6;
        if (pw->pl_enemy_flag == 0) {
            short sw = pw->sys_sw_buff->new & KEY_BUTTON;

            if (sw & KEY_LP) {
                pw->win_pause_no = 0;
            } else if (sw & KEY_MP) {
                pw->win_pause_no = 1;
            } else if (sw & KEY_HP) {
                pw->win_pause_no = 2;
            } else if (sw & KEY_LK) {
                pw->win_pause_no = 3;
            } else if (sw & KEY_MK) {
                pw->win_pause_no = 4;
            } else if (sw & KEY_HK) {
                pw->win_pause_no = 5;
            }
        }
    } else {
        pw->routine_0 = 1;
        pw->routine_1 = 5;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pw->muteki_flag = 1;
        pw->chr_dir = pw->pl_chr_dir;
    }
}

/* also inlined in pl_to_clr */
#pragma auto_inline on
void pl_to_normal(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 0;
    pw->routine_3 = 0;
    land_pos_set(pw);
    pl_to_clr(pw);
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 0, 0);
}
#pragma auto_inline reset

/* also inlined in pl_move1_exit */
#pragma auto_inline on
void pl_to_sit(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 0;
    pw->routine_3 = 2;
    land_pos_set(pw);
    pl_to_clr(pw);
    pw->pl_stand_flag = 1;
    pl_char_set(pw, 0, 1);
}
#pragma auto_inline reset

/* falling: what a move left set is cleared, and a fighter held by this one falls too */
void pl_to_ochi(PLW *pw)
{
    PLW *em = pw->vs_player;
    static const unsigned char next_r_no_tbl[12] = { 6, 7, 8, 9, 10, 11, 6, 7, 8, 9, 10, 11 };

    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 3;
    pw->routine_3 = 3;
    pw->fdash_flag = 0;
    pw->bdash_flag = 0;
    pw->sjump_flag = 0;
    pw->pl_down_flag = 0;
    pw->pl_special_req = 0;
    pw->shl_hit_flag = 0;
    pw->hit_flag = 0;
    pw->hit_back_flag = 0;
    pw->cancel_cnt = 0;
    pw->sp_cancel_cnt = 0;
    pw->esc_cancel_cnt = 0;
    pw->pl_rensya_flag = 0;
    pw->chain_flag = 0;
    pw->muteki_flag = 0;
    pw->muteki_timer = 0;
    pw->hit_muteki_timer = 0;
    pw->scr_stop_req = 0;
    pw->pl_damage_flag = 0;
    pw->no_hit_flag = 0;
    pw->no_hit_back = 0;
    pw->out_range_flag = 0;
    pw->catch_dm_flag = 0;
    pw->pl_yure_x = 0;
    pw->sit_grd_req = 0;
    pw->hit_back_req = 0;
    pw->pl_appear_end = 0;
    pw->pl_atck_flag = 0;
    pw->pl_touroku_flag = 0;
    pw->chain_sw_buff = 0;
    pw->tobi_dm_cnt = 0;
    pw->ukemi_disable = 0;
    pw->down_esc_disable = 0;
    pw->catch_flag = 0;
    pw->grd_disable = 0;
    pw->poison_dm_flag = 0;
    pw->reversal_ok = 0;
    pw->atemi_disable = 0;
    pw->chain_disable = 0;
    pw->ori_cancel_disable = 0;
    pw->ex_chain_flag = 0;
    pw->rapid_same = 0;
    pw->super_cancel_disable = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    if (em->catch_flag) {
        em->catch_flag = 0;
        pl_to_ochi(em);
        em->dir = 0;
        em->rate_x = 0;
        em->rate_gx = 0;
        em->rate_y = 0;
        em->rate_gy = -0x5000;
    }
    pw->pl_stand_flag = 0;
    pl_char_set(pw, 0, 51);
    if (pw->pl_type == PL_ANAKARIS) {
        pw->routine_3 = 1;
        if (pw->dir) {
            pl_char_set(pw, 0, 87);
        } else {
            pl_char_set(pw, 0, 86);
            PL18_LW(pw)->float_no = next_r_no_tbl[PL18_LW(pw)->float_no];
        }
    }
}

/* clears what a move left set; a fighter held by this one is let go, onto its feet */
void pl_to_clr(PLW *pw)
{
    PLW *em = pw->vs_player;

    pw->sp_ok_flag = 0;
    pw->fdash_flag = 0;
    pw->bdash_flag = 0;
    pw->sjump_flag = 0;
    pw->jump_flag = 0;
    pw->pl_down_flag = 0;
    pw->power_up_flag = 0;
    pw->pl_sleep_flag = 0;
    pw->pl_special_req = 0;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->hit_back_flag = 0;
    pw->cancel_cnt = 0;
    pw->sp_cancel_cnt = 0;
    pw->esc_cancel_cnt = 0;
    pw->pl_rensya_flag = 0;
    pw->chain_flag = 0;
    pw->muteki_flag = 0;
    pw->muteki_timer = 0;
    pw->hit_muteki_timer = 0;
    pw->scr_stop_req = 0;
    pw->pl_damage_flag = 0;
    pw->no_hit_flag = 0;
    pw->no_hit_back = 0;
    pw->out_range_flag = 0;
    pw->catch_dm_flag = 0;
    pw->pl_yure_x = 0;
    pw->pl_guard_req = 0;
    pw->sit_grd_req = 0;
    pw->hit_back_req = 0;
    pw->pl_appear_end = 0;
    pw->pl_atck_flag = 0;
    pw->pl_touroku_flag = 0;
    pw->tobi_dm_cnt = 0;
    pw->down_esc_disable = 0;
    pw->ukemi_disable = 0;
    pw->catch_flag = 0;
    pw->grd_disable = 0;
    pw->oiuchi_flag = 0;
    pw->catch_prio_keep = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    pw->poison_dm_flag = 0;
    pw->no_piyo_flag = 0;
    pw->reversal_ok = 0;
    pw->yusen_flag = 0;
    pw->dm_chr_dir_fix = 0;
    pw->rapid_same = 0;
    pw->jump_2nd_ok = 0;
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    pw->chain_sw_buff = 0;
    pw->sp_chain_flag = 0;
    pw->atemi_disable = 0;
    pw->chain_disable = 0;
    pw->ori_cancel_disable = 0;
    pw->ex_chain_flag = 0;
    pw->jatck_shot = 0;
    pw->super_cancel_disable = 0;
    pw->timer = 0;
    if (em->catch_flag) {
        em->catch_flag = 0;
        pl_to_normal(em);
        land_pos_set(em);
    }
}

/* sets a fighter up for a round from its character's tables */
void pl_type_set(PLW *pw)
{
    HIT_DATA_TBL *hit_data_tbl;
    HIT_TBL_TBL *hit_tbl_tbl;
    int i;

    pw->pl_ism_flag = pw->keep_pl_mode;
    hit_tbl_tbl = (HIT_TBL_TBL *)pw->table_bin->bin_hit;
    hit_data_tbl = (HIT_DATA_TBL *)(pw->table_bin->bin_hit + hit_tbl_tbl->tbl_hit_tbl);
    pw->head_tbl_ptr = (HIT_RANGE *)(pw->table_bin->bin_hit + hit_data_tbl->head_tbl);
    pw->body_tbl_ptr = (HIT_RANGE *)(pw->table_bin->bin_hit + hit_data_tbl->body_tbl);
    pw->foot_tbl_ptr = (HIT_RANGE *)(pw->table_bin->bin_hit + hit_data_tbl->foot_tbl);
    pw->oshi_tbl_ptr = (HIT_RANGE *)(pw->table_bin->bin_hit + hit_data_tbl->oshi_tbl);
    pw->atck_tbl_ptr = (ATCK_TBL *)(pw->table_bin->bin_hit + hit_data_tbl->atck_tbl);
    pw->pat_tbl_top = (PAT_TBL *)(pw->table_bin->bin_hit + hit_tbl_tbl->tbl_pat_tbl);
    pw->pat_tbl_ptr = (PAT_TBL *)(pw->table_bin->bin_hit + hit_tbl_tbl->tbl_pat_tbl);
    pw->char_tbl = (CHAR_TBL *)TBL_BIN_TOP(pw->table_bin, 0);
    pw->square_flag = pl_square_tbl[pw->pl_type];
    pw->scale.x = pw->scale.y = pw->scale.z = 1.0f;
    pw->jp_rate_ptr = (JUMP_RATE *)jump_rate_tbl[pw->pl_type];
    pw->walk_rate_ptr = (WALK_RATE *)walk_rate_tbl[pw->pl_type];
    pw->dash_rate_ptr = (DASH_RATE *)dash_rate_tbl[pw->pl_type];
    pw->escape_rate_ptr = (WALK_RATE *)escape_rate_tbl[pw->pl_type];
    pw->run_rate_ptr = (RUN_RATE *)run_rate_tbl[pw->pl_type];
    pw->zip_adrs_top = (ZIP_ADRS *)(pw->table_bin->bin_hit + hit_tbl_tbl->tbl_zip_tbl);
    pw->zip_adrs = (ZIP_ADRS *)(pw->table_bin->bin_hit + hit_tbl_tbl->tbl_zip_tbl);
    pw->hit_adrs_buff = 0;
    hit_keeper[pw->pl_id] = pw->atck_tbl_ptr;
    pw->em_status = 0;
    pw->em_routine_0 = 0;
    pw->em_routine_1 = 0;
    pw->em_routine_2 = 0;
    pw->em_routine_3 = 0;
    if (pw->pl_id == 0) {
        keep_p1.routine_1 = 0;
        keep_p1.routine_2 = 0;
        keep_p1.routine_3 = 0;
        keep_p1.atck_level = 0;
        keep_p1.atck_hit = 0;
        keep_p1.guard_buff = 0;
    } else {
        keep_p2.routine_1 = 0;
        keep_p2.routine_2 = 0;
        keep_p2.routine_3 = 0;
        keep_p2.atck_level = 0;
        keep_p2.atck_hit = 0;
        keep_p2.guard_buff = 0;
    }
    pw->em_taiki_ptr = (unsigned short *)pw->table_bin->bin_emt;
    pw->em_atck_ptr = (unsigned short *)pw->table_bin->bin_ema;
    pw->em_yoke_ptr = (unsigned short *)pw->table_bin->bin_emy;
    pw->em_eye_ptr = (unsigned short *)pw->table_bin->bin_eme;
    land_pos_set(pw);
    pl_to_clr(pw);
    pw->blade_use = 0;
    pw->pl_dead_vc = 0;
    pw->pl_dead_vc_time = 0;
    pw->pl_stand_flag = 0;
    pw->kaiten = 0;
    pw->pl_no = pw->pl_id;
    pw->atari_flag = pw->pl_id;
    pw->pl_chr_dir = pw->pl_id ^ 1;
    pw->chr_dir = pw->pl_chr_dir;
    pw->color_flag = 1;
    pw->atck_status = 0;
    pw->atck_level = 0;
    pw->atck_kind = 0;
    pw->atck_lever = 0;
    pw->tblno = 0;
    pw->chrno = 0;
    pw->finish_kind = -1;
    pw->kezuri_finish_flag = 0;
    pw->turnang = 0;
    pw->draw_type = 9;
    pw->argb.a = pw->argb.r = pw->argb.g = pw->argb.b = 1.0f;
    for (i = 0; i < 12; i++) {
        pl_com_clr(&pw->sys_com_work[i]);
    }
    pl_sp_clr_jmp[pw->pl_type](pw);
    pw->fdash_flag = 0;
    pw->bdash_flag = 0;
    pw->sjump_flag = 0;
    pw->d_atck_ok = 0;
    pl_ism_set(pw);
    if (pw->pl_enemy_flag == 0 || Sys->training) {
        pw->gc_grv_flag = gcgrv_work.grv[pw->pl_id] ^ 1;
    } else {
        pw->gc_grv_flag = 0;
    }
    if (Sys->training && Sys->super_type[pw->pl_id] == 0) {
        pw->keep_sp_gauge = 0;
        pw->sp_gauge = 0;
        pw->power_up_flag = 0;
    }
    if (Sys->super_type[pw->pl_id] == 3) {
        switch (pw->gauge_type + 1) {
        case 1:
            pw->keep_sp_gauge = 115;
            break;
        case 2:
            pw->keep_sp_gauge = 170;
            break;
        case 3:
            pw->keep_sp_gauge = 200;
            break;
        case 4:
            pw->keep_sp_gauge = 240;
            break;
        case 5:
            pw->keep_sp_gauge = 180;
            break;
        case 6:
            pw->keep_sp_gauge = 210;
            break;
        case 0:
            pw->sp_gauge = 0;
            break;
        }
    }
    switch (pw->gauge_type + 1) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        pw->sp_gauge = pw->keep_sp_gauge;
        break;
    case 0:
    default:
        pw->sp_gauge = 0;
        break;
    }
    pw->power_up_flag = 0;
    if (Sys->super_type[pw->pl_id] == 1) {
        switch (pw->gauge_type + 1) {
        case 0:
            break;
        case 1:
            super_calc(pw, 115);
            break;
        case 2:
            super_calc(pw, 170);
            break;
        case 3:
            super_calc(pw, 200);
            break;
        case 4:
            super_calc(pw, 240);
            break;
        case 5:
            super_calc(pw, 180);
            break;
        case 6:
            super_calc(pw, 210);
            break;
        }
    }
    pw->pl_dm_status = 0;
    pw->pl_color_chg = 0;
    pw->damage_status = 0;
    pw->reversal_ok = 0;
    pw->reversal_flag = 0;
    if (Sys->game_status == PLAY_DEMO) {
        switch (pw->gauge_type + 1) {
        case 0:
            break;
        case 1:
            super_calc(pw, 115);
            break;
        case 2:
            super_calc(pw, 170);
            break;
        case 3:
            super_calc(pw, 200);
            break;
        case 4:
            super_calc(pw, 240);
            break;
        case 5:
            super_calc(pw, 180);
            break;
        case 6:
            super_calc(pw, 210);
            break;
        }
    }
    pw->pl_appear_end = 1;
    pw->pl_piyo_max = pl_piyo_tbl[pw->pl_type];
    pw->pl_sex_flag = pl_sex_tbl[pw->pl_type];
    pw->damage_max = pl_vital_tbl[pw->pl_type];
    if (pw->pl_type == PL_SHIN_GOUKI && pw->pl_enemy_flag == 0) {
        pw->damage_max = pw->damage_max * 50 / 100;
    }
    pw->damage_new = pw->damage_max;
    pw->damage_old = pw->damage_max;
    pw->pl_touroku_flag = 0;
    pw->nage_no_P = nage_no_tbl[pw->pl_type * 4];
    pw->nage_no_K = nage_no_tbl[pw->pl_type * 4 + 1];
    pw->nage_no_AP = nage_no_tbl[pw->pl_type * 4 + 2];
    pw->nage_no_AK = nage_no_tbl[pw->pl_type * 4 + 3];
    pw->pl_dm_cnt = 0;
    pw->pl_shl_cnt = 0;
    pl_init_jmp[pw->pl_type](pw);
}

/* what the fighter's game style (pl_game_type, from its character) allows: gauge, dashes, jumps, guards and cancels */
void pl_ism_set(PLW *pw)
{
    pw->pl_game_type = game_type_tbl[pw->pl_type];
    switch (pw->pl_game_type) {
    case 0:
        pw->gauge_type = 0;
        break;
    case 1:
        pw->gauge_type = 1;
        break;
    case 2:
        pw->gauge_type = 2;
        break;
    case 3:
        pw->gauge_type = 3;
        break;
    case 4:
        pw->gauge_type = 4;
        break;
    case 5:
        pw->gauge_type = 5;
        break;
    case 6:
        pw->gauge_type = 0;
        break;
    }
    switch (pw->pl_game_type) {
    case 2:
    case 3:
    case 4:
    case 5:
        pw->run_dash_flag = 1;
        break;
    case 0:
    case 1:
        pw->run_dash_flag = 0;
        break;
    case 6:
        pw->run_dash_flag = -1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        pw->small_jump_flag = 0;
        break;
    case 6:
        pw->small_jump_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 3:
        pw->high_jump_flag = 0;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
        pw->high_jump_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
        pw->air_guard_flag = 1;
        break;
    case 0:
    case 2:
        pw->air_guard_flag = 0;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 3:
    case 4:
    case 5:
        pw->down_esc_flag = 0;
        break;
    case 1:
    case 2:
    case 6:
        pw->down_esc_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 6:
        pw->down_delay_flag = 1;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        pw->down_delay_flag = 0;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 2:
    case 6:
        pw->down_trans_flag = 0;
        break;
    case 3:
    case 4:
    case 5:
        pw->down_trans_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        pw->roll_flag = 0;
        break;
    case 5:
    case 6:
        pw->roll_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 2:
    case 4:
    case 5:
        pw->chain_combo_flag = 0;
        break;
    case 3:
    case 6:
        pw->chain_combo_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        pw->air_chain_flag = 0;
        break;
    case 6:
        pw->air_chain_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
        pw->blocking_flag = 0;
        break;
    case 2:
    case 6:
        pw->blocking_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
        pw->super_cancel_flag = 0;
        break;
    case 2:
    case 6:
        pw->super_cancel_flag = 1;
        break;
    }
    switch (pw->pl_game_type) {
    case 1:
    case 3:
    case 4:
    case 6:
        pw->gc_atck_flag = 1;
        break;
    case 0:
    case 2:
    case 5:
        pw->gc_atck_flag = 0;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        pw->gc_roll_flag = 0;
        break;
    case 5:
    case 6:
        pw->gc_roll_flag = 1;
        break;
    }
    switch (pw->pl_type) {
    case PL_JEDAH:
        pw->j_fdash_flag = 1;
        break;
    default:
        pw->j_fdash_flag = 0;
        break;
    }
    pw->j_bdash_flag = 0;
    switch (pw->pl_type) {
    case PL_KENJI:
        pw->jump_2nd_flag = 1;
        break;
    default:
        pw->jump_2nd_flag = 0;
        break;
    }
    switch (pw->pl_game_type) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
        pw->leap_atck_flag = 0;
        break;
    case 2:
        pw->leap_atck_flag = 1;
        break;
    }
    pit_init_sub(pw->pl_id);
}

/* a step: Anakaris's steps follow its animation */
static inline void pl_walk_move(PLW *pw)
{
    static int rate_char_move_tbl[35] = {
        0x00000, 0x04000, 0x08000, 0x0C000, 0x10000, 0x14000, 0x18000, 0x1C000, 0x20000, 0x24000, 0x28000, 0x2C000,
        0x30000, 0x34000, 0x38000, 0x3C000, 0x00000, 0x03333, 0x06666, 0x09999, 0x0CCCC, 0x10000, 0x13333, 0x16666,
        0x19999, 0x1CCCC, 0x20000, 0x23333, 0x26666, 0x29999, 0x2CCCC, 0x30000, 0x0C000, 0x18000, 0x30000,
    };

    pl_char_move(pw);
    if (pw->pl_type == PL_ANAKARIS) {
        pw->rate_x = 0;
        if (pw->trans.chr00) {
            pw->rate_x = rate_char_move_tbl[pw->trans.chr00];
            if ((pw->dir ^ pw->chr_dir) == 0) {
                pw->rate_x = -pw->rate_x;
            }
        }
    }
    pw->disp_pos.xx.l += pw->rate_x;
}

/* Walking: the lever turns it around between forward and back. */
void pl_walk_sub(PLW *pw)
{
    if (pw->dir == 0) {
        if (pw->pl_sp_buff.new & KEY_BACK) {
            pl_walk_set(pw);
        }
    } else if (pw->pl_sp_buff.new & KEY_FORWARD) {
        pl_walk_set(pw);
    }
    pl_walk_move(pw);
}

int pl_jump_sub(PLW *pw)
{
    pl_rate_add(pw);
    return land_pos_ck(pw);
}

/* The gauge moves' commands: each is entered, then checked against the gauge and what the fighter is doing. */
static inline int oricom_cmd_ck(PLW *pw)
{
    if (pw->gauge_type == 1 && pw->pl_enemy_flag == 0 && cmd_HH_check(pw) == 1 && pw->sp_gauge >= 85) {
        return oricom_ok_ck(pw);
    }
    return 0;
}

static inline int u_guard_cmd_ck(PLW *pw)
{
    if (pw->gauge_type == 4 && pw->pl_enemy_flag == 0 && cmd_HH_check(pw) == 1) {
        return u_guard_ok_ck(pw);
    }
    return 0;
}

static inline int level_up_cmd_ck(PLW *pw)
{
    if (pw->gauge_type == 4 && pw->pl_enemy_flag == 0 && pw->level_up_dis_time == 0 && pw->war_level <= 4
        && cmd_MM_check(pw) == 1 && pw->sp_gauge >= 90) {
        return level_up_ok_ck(pw);
    }
    return 0;
}

static inline int leap_cmd_ck(PLW *pw)
{
    if (pw->leap_atck_flag == 1 && pw->pl_enemy_flag == 0 && cmd_MM_check(pw) == 1) {
        return level_up_ok_ck(pw);
    }
    return 0;
}

static inline int gc_roll_cmd_ck(PLW *pw)
{
    if (pw->gc_roll_flag == 1 && cmd_gc_r_check(pw) == 1 && pl_sp_ok_ck3(pw) == 1) {
        return 1;
    }
    return 0;
}

/* The commands a fighter can enter from neutral: specials and supers (the guard cancel ones too), the gauge moves,
   rolls, dashes and the super jump. */
void pl_special_ck(PLW *pw)
{
    unsigned short kind_keeper;
    unsigned short sp_ok = 0;

    if (pw->pl_enemy_flag) {
        return;
    }
    pl_sp_ck_jmp[pw->pl_type](pw);
    if (cmd_LL_check(pw) == 1) {
        nage_flag[pw->pl_id] = 1;
    }
    if (pw->gc_grv_flag) {
        pw->gc_kind_keep = 0xFFFF;
        pw->gc_lev_keep = 0;
        if (pw->s1_lev) {
            unsigned short gc_kind = (pw->jump_flag == 0 ? gc_sp_lnd[pw->pl_type] : gc_sp_jmp[pw->pl_type])[pw->s1_dir];

            pw->gc_kind_keep = gc_kind & 0x7FFF;
            pw->gc_lev_keep = pw->s1_lev - 1;
            if (gc_kind != 0xFFFF) {
                kind_keeper = pw->pl_sp_kind;
                pw->pl_sp_kind = gc_kind & 0x1F;
                if (em_sp_ck_jmp[pw->pl_type](pw) == 1) {
                    if ((gc_kind & 0x8000) == 0) {
                        if (pw->jump_flag == 0) {
                            if (pl_sp_ok_ck(pw) == 1) {
                                pl_special_set(pw);
                                sp_ok = 1;
                                pw->chr_dir = pw->pl_chr_dir;
                                pw->atck_level = pw->gc_lev_keep;
                            }
                        } else if (!(pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2)
                                   && pl_sp_ok_ck2(pw) == 1) {
                            pl_special_set(pw);
                            sp_ok = 1;
                            pw->atck_level = pw->gc_lev_keep;
                        }
                    } else if ((gc_kind & 0x4000) == 0) {
                        if (pw->jump_flag == 0) {
                            if (super_ok_ck(pw) == 1) {
                                pl_super_set(pw);
                                pw->chr_dir = pw->pl_chr_dir;
                                sp_ok = 1;
                                combo_last_ck(pw, pw->gc_lev_keep);
                                pw->atck_level = pw->gc_lev_keep;
                            }
                        } else if (!(pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2)
                                   && super_ok_ck2(pw) == 1) {
                            pl_super_set(pw);
                            sp_ok = 1;
                            combo_last_ck(pw, pw->gc_lev_keep);
                            pw->atck_level = pw->gc_lev_keep;
                        }
                    } else if (super3_ck(pw) == 1) {
                        if (pw->jump_flag == 0) {
                            if (pl_btn_ck(pw) == 1) {
                                pl_super_set(pw);
                                pw->chr_dir = pw->pl_chr_dir;
                                sp_ok = 1;
                                combo_last_ck(pw, pw->gc_lev_keep);
                                pw->atck_level = pw->gc_lev_keep;
                            }
                        } else if (!(pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2)
                                   && pl_btn_ck2(pw) == 1) {
                            pl_super_set(pw);
                            sp_ok = 1;
                            combo_last_ck(pw, pw->gc_lev_keep);
                            pw->atck_level = pw->gc_lev_keep;
                        }
                    }
                }
                if (sp_ok == 0) {
                    pw->pl_sp_kind = kind_keeper;
                }
            }
        }
    }
    if (special_req_ck() == 0 && pw->hs_timer == 0 && pw->hs_timer2 == 0) {
        if (oricom_cmd_ck(pw) == 1) {
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 15;
            pw->routine_3 = 0;
            if (pw->sp_gauge == 170) {
                pw->ori_sp_ok_flag = 1;
            } else {
                pw->ori_sp_ok_flag = 0;
            }
            pw->pl_stand_flag = 0;
            pw->pl_oshi_prio = 1;
            pw->pl_atck_flag = 1;
            return;
        }
        if (u_guard_cmd_ck(pw) == 1) {
            pl_u_guard_set(pw);
            return;
        }
        if (level_up_cmd_ck(pw) == 1) {
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 14;
            pw->routine_3 = 0;
            pw->pl_stand_flag = 0;
            pw->pl_oshi_prio = 1;
            pw->dir = 1;
            pl_char_set(pw, 0, 69);
            return;
        }
        if (leap_cmd_ck(pw) == 1) {
            pw->routine_0 = 1;
            pw->routine_1 = 0;
            pw->routine_2 = 16;
            pw->routine_3 = 0;
            pw->pl_stand_flag = 0;
            pw->pl_atck_flag = 1;
            pw->pl_oshi_prio = 1;
            pw->dir = 1;
            pw->chr_dir = pw->pl_chr_dir;
            pl_char_set(pw, 0, 73);
            return;
        }
        blocking_ck(pw);
    }
    if (gc_roll_cmd_ck(pw) == 1) {
        pl_gc_roll_set(pw);
        return;
    }
    if (fdash_check(pw) == 1) {
        pw->fdash_flag = 1;
    } else {
        pw->fdash_flag = 0;
    }
    if (bdash_check(pw) == 1) {
        pw->bdash_flag = 1;
    } else {
        pw->bdash_flag = 0;
    }
    if (pw->gc_grv_flag == 0) {
        if (sjump_check(pw) == 1) {
            pl_com_clr(&pw->sys_com_work[2]);
            if ((pw->routine_1 != 0 || pw->routine_2 != 3) && pw->high_jump_flag == 1) {
                pw->sjump_flag = 1;
            }
        }
    } else if ((pw->pl_sw_buff.new & KEY_UP) && pw->gc_jump_lev == 2) {
        pl_com_clr(&pw->sys_com_work[2]);
        if ((pw->routine_1 != 0 || pw->routine_2 != 3) && pw->high_jump_flag == 1) {
            pw->sjump_flag = 1;
        }
    }
}

/* also inlined in pl_special_ck */
#pragma auto_inline on
void pl_u_guard_set(PLW *pw)
{
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 17;
    pw->routine_3 = 0;
    pw->pl_stand_flag = 0;
    pw->pl_oshi_prio = 1;
    pw->pl_atck_flag = 1;
    pl_char_set(pw, 0, 75);
}
#pragma auto_inline reset

/* Blocking: a tap forward (high), down (low) or forward in the air opens a short window. Holding, or tapping again
   too soon, closes it. */
void blocking_ck(PLW *pw)
{
    if (pw->blocking_flag == 0) {
        pw->block_f_timer = 0;
        pw->block_d_timer = 0;
        pw->block_j_timer = 0;
    } else if ((pw->pl_sp_buff.trg & KEY_BUTTON) == 0) {
        if (pw->block_f_disable == 0) {
            if (pw->block_f_timer == 0 && (pw->pl_sp_buff.on & (KEY_BUTTON | KEY_LEVER)) == KEY_FORWARD
                && (pw->pl_sp_buff.old & (KEY_BUTTON | KEY_LEVER)) == 0) {
                pw->block_f_timer = 6;
                pw->block_f_disable = 24;
            }
        } else if (pw->block_f_timer) {
            if ((pw->pl_sp_buff.on & (KEY_BUTTON | KEY_LEVER)) == KEY_FORWARD || (pw->pl_sp_buff.new & KEY_BACK)) {
                pw->block_f_timer = 0;
            } else if ((pw->pl_sp_buff.off & (KEY_BUTTON | KEY_LEVER)) == KEY_FORWARD
                && (pw->pl_sp_buff.new & (KEY_BUTTON | KEY_LEVER)) == 0) {
                pw->block_f_timer += 5;
            }
            if ((pw->pl_sp_buff.new & KEY_LEVER) != 0 && (pw->pl_sp_buff.new & KEY_LEVER) != KEY_FORWARD) {
                pw->block_f_timer = 0;
            }
        }
        if (pw->block_d_disable == 0) {
            if (pw->block_d_timer == 0 && (pw->pl_sp_buff.on & (KEY_BUTTON | KEY_LEVER)) == KEY_DOWN
                && (pw->pl_sp_buff.old & (KEY_BUTTON | KEY_LEVER)) == 0) {
                pw->block_d_timer = 6;
                pw->block_d_disable = 24;
            }
        } else if (pw->block_d_timer) {
            if ((pw->pl_sp_buff.on & (KEY_BUTTON | KEY_LEVER)) == KEY_DOWN || (pw->pl_sp_buff.new & KEY_BACK)) {
                pw->block_d_timer = 0;
            } else if ((pw->pl_sp_buff.off & (KEY_BUTTON | KEY_LEVER)) == KEY_DOWN
                && (pw->pl_sp_buff.new & (KEY_BUTTON | KEY_LEVER)) == 0) {
                pw->block_d_timer += 5;
            }
            if ((pw->pl_sp_buff.new & KEY_LEVER) != 0 && (pw->pl_sp_buff.new & KEY_LEVER) != KEY_DOWN) {
                pw->block_d_timer = 0;
            }
        }
        if (pw->block_j_disable == 0) {
            if (pw->block_j_timer == 0 && (pw->pl_sp_buff.on & (KEY_BUTTON | KEY_LEVER)) == KEY_FORWARD
                && (pw->pl_sp_buff.old & (KEY_BUTTON | KEY_LEVER)) == 0) {
                pw->block_j_timer = 6;
                pw->block_j_disable = 24;
            }
        } else if (pw->block_j_timer) {
            if ((pw->pl_sp_buff.on & (KEY_BUTTON | KEY_LEVER)) == KEY_FORWARD || (pw->pl_sp_buff.new & KEY_BACK)) {
                pw->block_j_timer = 0;
            } else if ((pw->pl_sp_buff.off & (KEY_BUTTON | KEY_LEVER)) == KEY_FORWARD
                && (pw->pl_sp_buff.new & (KEY_BUTTON | KEY_LEVER)) == 0) {
                pw->block_j_timer += 3;
            }
            if ((pw->pl_sp_buff.new & KEY_LEVER) != 0 && (pw->pl_sp_buff.new & KEY_LEVER) != KEY_FORWARD) {
                pw->block_j_timer = 0;
            }
        }
    } else {
        pw->block_f_timer = 0;
        pw->block_d_timer = 0;
        pw->block_j_timer = 0;
    }
}

void pl_special_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_action_flag[pw->pl_id] = 1;
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 7;
    pw->routine_3 = 0;
    pw->reversal_ok = 0;
    pw->atemi_disable = 0;
    pw->no_catch_cnt = 0;
    pw->no_hit_flag = 0;
    pw->hit_muteki_timer = 0;
    pw->draw_type = 0;
    pw->argb.a = 1.0f;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->chain_sw_buff = 0;
    pw->pl_stand_flag = 0;
    pw->pl_atck_flag = 1;
    pw->out_range_flag = 0;
    pw->pl_color_chg = 0;
    if (pw->sp_chain_flag) {
        em->tobi_dm_cnt = 0;
        pl_all_stop(pw);
        pl_sd_stop(pw);
    }
    special_nando(pw);
}

void pl_super_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_action_flag[pw->pl_id] = 1;
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 8;
    pw->routine_3 = 0;
    pw->reversal_ok = 0;
    pw->atemi_disable = 0;
    pw->no_catch_cnt = 0;
    pw->no_hit_flag = 0;
    pw->hit_muteki_timer = 0;
    pw->ori_cancel_disable = 1;
    pw->draw_type = 0;
    pw->argb.a = 1.0f;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->chain_sw_buff = 0;
    pw->pl_stand_flag = 0;
    pw->pl_atck_flag = 1;
    pw->out_range_flag = 0;
    pw->pl_color_chg = 0;
    if (pw->sp_chain_flag) {
        em->tobi_dm_cnt = 0;
        pl_all_stop(pw);
        pl_sd_stop(pw);
    }
    super_nando(pw);
}

/* a guard cancel attack */
void pl_gc_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_action_flag[pw->pl_id] = 1;
    pw->grd_cancel_flag = 1;
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 7;
    pw->routine_3 = 0;
    pw->muteki_timer = 18;
    pw->reversal_ok = 0;
    pw->atemi_disable = 0;
    pw->no_catch_cnt = 0;
    pw->no_hit_flag = 0;
    pw->hit_flag = 0;
    pw->pl_stand_flag = 0;
    pw->chain_sw_buff = 0;
    pw->pl_atck_flag = 1;
    pw->out_range_flag = 0;
    atemi_nando(pw);
    pw->hs_timer2 = 16;
    em->hs_timer2 = 8;
    gc_calc(pw);
    ef_gcancel_set(pw);
}

/* a guard cancel roll: the way it goes comes from the guard type, or the lever */
void pl_gc_roll_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    pl_action_flag[pw->pl_id] = 1;
    pw->grd_cancel_flag = 1;
    pw->routine_0 = 1;
    pw->routine_1 = 0;
    pw->routine_2 = 19;
    pw->routine_3 = 0;
    if (pw->pl_enemy_flag == 0) {
        pw->dir = 0;
        switch (Sys->guard_type[pw->pl_id]) {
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
        case 9:
            if (pw->chr_dir == pw->pl_chr_dir) {
                pw->dir = 1;
            } else {
                pw->dir = -1;
            }
            break;
        case 10:
            if (pw->chr_dir == pw->pl_chr_dir) {
                pw->dir = -1;
            } else {
                pw->dir = 1;
            }
            break;
        case 6:
        case 11:
            if (Rnd() & 1) {
                pw->dir = -1;
            } else {
                pw->dir = 1;
            }
            break;
        }
        if (pw->dir == 0) {
            if (pw->pl_sp_buff.new & KEY_BACK) {
                pw->dir = -1;
            } else {
                pw->dir = 1;
            }
        }
    } else if (Rnd() & 1) {
        pw->dir = -1;
    } else {
        pw->dir = 1;
    }
    pw->pl_stand_flag = 0;
    pw->pl_oshi_prio = 1;
    pw->esc_cancel_cnt = 0;
    pw->cancel_cnt = 0;
    pw->sp_cancel_cnt = 0;
    pw->hit_muteki_timer = 27;
    pw->hs_timer2 = 16;
    em->hs_timer2 = 16;
    gc_calc(pw);
    ef_gcancel_set(pw);
}

/* Keeps the fighter on the screen. A fighter knocked back into the edge pushes the opponent away instead. */
void pl_range_ck(PLW *pw)
{
    short hb_pos;
    PLW *em = pw->vs_player;

    if (pw->out_range_flag) {
        return;
    }
    pl_screen_ck();
    pw->pl_kabe_flag = 0;
    if (pw->disp_pos.xx.w.h <= scroll_work.pos.xx.w.h - 160) {
        hb_pos = pw->disp_pos.xx.w.h - (scroll_work.pos.xx.w.h - 160);
        if (pw->catch_flag > 0) {
            em->disp_pos.xx.w.h -= hb_pos;
        }
        pw->disp_pos.xx.w.h -= hb_pos;
        pw->pl_kabe_flag = 1;
    } else if (pw->disp_pos.xx.w.h >= scroll_work.pos.xx.w.h + 160) {
        hb_pos = pw->disp_pos.xx.w.h - (scroll_work.pos.xx.w.h + 160);
        if (pw->catch_flag > 0) {
            em->disp_pos.xx.w.h -= hb_pos;
        }
        pw->disp_pos.xx.w.h -= hb_pos;
        pw->pl_kabe_flag = 2;
    } else {
        return;
    }
    if (pw->routine_0 == 1 && (pw->routine_1 == 1 || (pw->routine_1 == 0 && pw->routine_2 == 17))
        && pw->shl_hit_flag == 0 && (pw->jump_flag == 0 || pw->hit_back_req)
        && (pw->no_hit_back == 0 || em->no_hit_back == 0)) {
        if (em->pl_kabe_flag) {
            if (pw->pl_kabe_flag != em->pl_kabe_flag) {
                return;
            }
        }
        em->disp_pos.xx.w.h -= hb_pos;
    }
}

/* keeps a held pair on the screen: both are pushed back from the edge */
static void catch_range(PLW *pw)
{
    short hb_pos;
    PLW *em = pw->vs_player;
    PLW *r_pw;
    PLW *l_pw;

    if (pw->disp_pos.xx.w.h < em->disp_pos.xx.w.h) {
        l_pw = pw;
        r_pw = em;
    } else {
        l_pw = em;
        r_pw = pw;
    }
    if (pw->out_range_flag) {
        return;
    }
    l_pw->pl_kabe_flag = 0;
    r_pw->pl_kabe_flag = 0;
    if (l_pw->disp_pos.xx.w.h <= scroll_work.pos.xx.w.h - 160) {
        hb_pos = l_pw->disp_pos.xx.w.h - (scroll_work.pos.xx.w.h - 160);
        pw->disp_pos.xx.w.h -= hb_pos;
        em->disp_pos.xx.w.h -= hb_pos;
        l_pw->pl_kabe_flag = 1;
    }
    if (r_pw->disp_pos.xx.w.h >= scroll_work.pos.xx.w.h + 160) {
        hb_pos = r_pw->disp_pos.xx.w.h - (scroll_work.pos.xx.w.h + 160);
        pw->disp_pos.xx.w.h -= hb_pos;
        em->disp_pos.xx.w.h -= hb_pos;
        r_pw->pl_kabe_flag = 2;
    }
}

/* the fighter's drawing priority, from what it is doing, its character and its side */
void pl_yusen_set(PLW *pw)
{
    if (pw->catch_prio_keep) {
        return;
    }
    switch (pw->routine_1) {
    case 0:
        switch (pw->routine_2) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 9:
            if (pw->jump_flag == 0) {
                if (pw->pl_stand_flag == 0) {
                    pw->pl_chr_prio = 0xD000;
                } else if (pw->pl_type == PL_HAUZER) {
                    pw->pl_chr_prio = 0xCFF6;
                } else {
                    pw->pl_chr_prio = 0xC000;
                }
            } else {
                pw->pl_chr_prio = 0xB000;
            }
            break;
        case 5:
            if (pw->jump_flag == 0) {
                if (pw->pl_stand_flag == 0) {
                    pw->pl_chr_prio = 0xA000;
                } else {
                    pw->pl_chr_prio = 0x9000;
                }
            } else {
                pw->pl_chr_prio = 0x8000;
            }
            break;
        case 6:
        case 19:
            pw->pl_chr_prio = 0xE000;
            break;
        case 13:
            pw->pl_chr_prio = 0x1000;
            break;
        case 10:
        case 12:
            pw->pl_chr_prio = 0;
            break;
        case 8:
        case 14:
        case 15:
        case 17:
            if (pw->jump_flag == 0) {
                if (pw->pl_stand_flag == 0) {
                    pw->pl_chr_prio = 0x4000;
                } else {
                    pw->pl_chr_prio = 0x3000;
                }
            } else {
                pw->pl_chr_prio = 0x2000;
            }
            break;
        case 7:
        case 11:
            if (pw->jump_flag == 0) {
                if (pw->pl_stand_flag == 0) {
                    pw->pl_chr_prio = 0x7000;
                } else {
                    pw->pl_chr_prio = 0x6000;
                }
            } else {
                pw->pl_chr_prio = 0x5000;
            }
            break;
        }
        break;
    case 4:
    case 7:
        if (pw->jump_flag == 0) {
            if (pw->pl_stand_flag == 0) {
                pw->pl_chr_prio = 0xD000;
            } else {
                pw->pl_chr_prio = 0xC000;
            }
        } else {
            pw->pl_chr_prio = 0xB000;
        }
        break;
    case 1:
    case 5:
    case 6:
        pw->pl_chr_prio = 0xE000;
        break;
    }
    switch (pw->pl_type) {
    case PL_KARIN:
        break;
    case PL_SAKURA:
        pw->pl_chr_prio += 0x10;
        break;
    case PL_GUILE:
        pw->pl_chr_prio += 0x20;
        break;
    case PL_GUY:
        pw->pl_chr_prio += 0x30;
        break;
    case PL_YUN:
        pw->pl_chr_prio += 0x40;
        break;
    case PL_CHUN_LI:
        pw->pl_chr_prio += 0x50;
        break;
    case PL_KENJI:
        pw->pl_chr_prio += 0x60;
        break;
    case PL_ROSE:
        pw->pl_chr_prio += 0x70;
        break;
    case PL_DEMITRI:
        pw->pl_chr_prio += 0x80;
        break;
    case PL_RYU:
        pw->pl_chr_prio += 0x90;
        break;
    case PL_SHIN_GOUKI:
        pw->pl_chr_prio += 0xA0;
        break;
    case PL_LEO:
        pw->pl_chr_prio += 0xB0;
        break;
    case PL_ALEX:
        pw->pl_chr_prio += 0xC0;
        break;
    case PL_BISON:
        pw->pl_chr_prio += 0xD0;
        break;
    case PL_ZANGIEF:
        pw->pl_chr_prio += 0xE0;
        break;
    case PL_JEDAH:
        pw->pl_chr_prio += 0xF0;
        break;
    case PL_URIEN:
        pw->pl_chr_prio += 0x100;
        break;
    case PL_ANAKARIS:
        pw->pl_chr_prio += 0x110;
        break;
    case PL_PYRON:
        pw->pl_chr_prio += 0x120;
        break;
    case PL_HYDRON:
        pw->pl_chr_prio += 0x130;
        break;
    case PL_HAUZER:
        pw->pl_chr_prio += 0x140;
        break;
    default:
        pw->pl_chr_prio += 0x100;
        break;
    }
    if (pw->pl_id) {
        pw->pl_chr_prio += 8;
    }
}

/* an original combo's ground attack */
void oricom_atck_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->pl_enemy_flag == 0 && pw->oricom_flag > 1 && pw->ori_cancel_disable == 0 && pw->routine_2 != 9
        && pw->jump_flag == 0 && special_req_ck() == 0 && pw->argb.a == 1.0f && pw->catch_flag == 0
        && em->catch_flag == 0 && (pw->hit_flag || pw->shl_hit_flag || pw->code_ptr->atck_hit)
        && pl_atck_ck(pw) == 1) {
        if (pw->shl_hit_flag) {
            pw->chain_sw_buff = pw->pl_sw_buff.on;
        }
        if (pw->jump_flag == 0) {
            pl_atck_set(pw);
        }
    }
}

/* an original combo's air attack: cancels into the next hit while the last one connects */
void oricom_jatck_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->pl_enemy_flag == 0 && pw->oricom_flag > 1 && pw->ori_cancel_disable == 0 && special_req_ck() == 0
        && pw->argb.a == 1.0f && pw->catch_flag == 0 && em->catch_flag == 0
        && (pw->hit_flag || pw->shl_hit_flag || pw->code_ptr->atck_hit) && pl_atck_ck(pw) == 1) {
        if (pw->shl_hit_flag) {
            pw->chain_sw_buff = pw->pl_sw_buff.on;
        }
        pl_jatck_set(pw);
    }
}
