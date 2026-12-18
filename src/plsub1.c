/* plsub1: the fighters' shared moves: the throws, the gauge's checks, the special moves and supers started,
   the attacks, the dashes and rolls, and the moves by speed. */
#include "player.h"
#include "system.h"
#include "key.h"
#include "camera.h"
#include "check.h"
#include "chrdef.h"
#include "eft.h"
#include "o_sub0.h"
#include "o_sub2.h"
#include "q_sound.h"
#include "sub0.h"
#include "sysdemo.h"
#include "plsub1.h"

/* the size of x */
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Where a throw puts the one thrown, by the thrower's code_ptr catch_no. */
typedef struct {
    short add_x;         /* 0x0 */
    short add_y;         /* 0x2 */
    char dir;            /* 0x4: turns the one thrown round */
    char prio;           /* 0x5: draws it in front of the thrower */
    unsigned char chrno; /* 0x6 */
    char angle;          /* 0x7 */
} CATCH_TBL;

/* A shot's tables, by its kind: offsets into its bin_hit. */
typedef struct {
    int pat;  /* 0x0 */
    int hit;  /* 0x4: its body and push boxes */
    int atck; /* 0x8 */
} SHL_KIND;

/* the state of the one thrown when it was grabbed, for the score */
HIT_ST keep_pw;

static int jp_nage_range_ck(PLW *pw, PLW *em, int atck_hit, HIT_RANGE *range);

/* A move has started: what held the fighter is cleared. reversal is 0 for a move started as a reversal. */
static inline void pl_sp_ok(PLW *pw, int reversal)
{
    if (reversal == 0) {
        pw->reversal_flag = 1;
        pw->reversal_ok = 0;
    }
    pw->pl_stand_flag = 0;
    pw->muteki_flag = 0;
    pw->sit_grd_req = 0;
}

/* the last checks before any special move or super starts */
static inline int pl_sp_ok_ck_1(PLW *pw, int reversal)
{
    pw->tobi_dm_cnt = 0;
    pw->dm_dm_cnt = 0;
    if (pw->sjump_flag == -1) {
        return 0;
    }
    if (Sys->time_over_flag || Sys->game_demo_flag || Sys->here_busy_flag || pw->win_flag) {
        return 0;
    }
    pl_sp_ok(pw, reversal);
    return 1;
}

/* the gauge holds enough for a guard cancel */
static inline int gc_ck(PLW *pw)
{
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
        break;
    case GAUGE(1):
        if (pw->sp_gauge >= 85) {
            return 1;
        }
        break;
    case GAUGE(2):
        break;
    case GAUGE(3):
        return 1;
    case GAUGE(4):
        return 1;
    case GAUGE(5):
        if (pw->sp_gauge >= 70) {
            return 1;
        }
        break;
    case GAUGE(-1):
        break;
    }
    return 0;
}

/* the throw's box against the opponent's grab box, across */
static inline int nage_hit_ck(PLW *pw, PLW *em, int atck_hit)
{
    unsigned char catch_no = em->pat_tbl_ptr->catch;
    HIT_RANGE *range = &em->oshi_tbl_ptr[catch_no];
    ATCK_TBL *atck_ptr;
    short d0;
    short d1;

    if (catch_no == 0) {
        return 0;
    }
    atck_ptr = &pw->atck_tbl_ptr[atck_hit];
    d0 = atck_ptr->atari_dx;
    d1 = range->atari_dx;
    if (pw->chr_dir) {
        d0 = -d0;
    }
    if (em->chr_dir) {
        d1 = -d1;
    }
    d0 = d0 + pw->disp_pos.xx.w.h;
    d1 = d1 + em->disp_pos.xx.w.h;
    d1 = d1 - d0;
    if (d1 < 0) {
        d1 = -d1;
    }
    if ((unsigned short)(short)(atck_ptr->atari_lx + range->atari_lx) < (unsigned short)d1) {
        return 0;
    }
    return 1;
}

/* ef_nage_range_ck against the opponent's grab box, when it has one */
static inline int ef_nage_hit_ck(PLW *pw, PLW *em, WORK *wp, int atck_hit)
{
    unsigned char catch_no = em->pat_tbl_ptr->catch;
    HIT_RANGE *range = &em->oshi_tbl_ptr[catch_no];

    if (catch_no == 0) {
        return 0;
    }
    if (ef_nage_range_ck(pw, em, wp, atck_hit, range) == 0) {
        return 0;
    }
    return 1;
}

/* jp_nage_range_ck against the opponent's grab box, when it has one */
static inline int jp_nage_hit_ck(PLW *pw, PLW *em, int atck_hit)
{
    unsigned char catch_no = em->pat_tbl_ptr->catch;
    HIT_RANGE *range = &em->oshi_tbl_ptr[catch_no];

    if (catch_no == 0) {
        return 0;
    }
    if (jp_nage_range_ck(pw, em, atck_hit, range) == 0) {
        return 0;
    }
    return 1;
}

/* the vibration of a hit, by its kind */
static inline void hit_vib_req(PLW *em, ATCK_TBL *atck_ptr)
{
    em->pl_damage_flag = 0;
    if (atck_ptr->waz_kind == WAZA_SUPER) {
        Vib_req(em->pl_id, 5);
    }
    if (atck_ptr->waz_kind == WAZA_SUPER2) {
        Vib_req(em->pl_id, 5);
    }
    if (atck_ptr->waz_kind == WAZA_SPECIAL) {
        Vib_req(em->pl_id, 4);
    }
    if (atck_ptr->waz_kind == WAZA_NODEATH) {
        Vib_req(em->pl_id, 4);
    }
    if (atck_ptr->waz_kind == WAZA_NORMAL) {
        Vib_req(em->pl_id, 3);
    }
}

/* the opponent in the air, thrown */
int jp_catch_check(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;

    if (em->jump_flag == 0) {
        return 0;
    }
    return jp_catch_ck0(pw, em, atck_hit);
}

int jp_catch_check4(PLW *pw, int atck_hit)
{
    return jp_catch_ck0(pw, pw->vs_player, atck_hit);
}

/* em, on the ground or in the air, thrown if it can be: standing or crouching, out of guard, or in a hit
   that lets it be */
int jp_catch_ck0(PLW *pw, PLW *em, int atck_hit)
{
    if (em->no_catch_cnt || em->muteki_timer || em->muteki_flag || em->ori_muteki_timer || em->catch_flag ||
        Sys->game_demo_flag) {
        return 0;
    }
    if (em->routine_0 == 1 && (em->routine_1 == 0 || em->routine_1 == 2)) {
        return jp_nage_hit_ck(pw, em, atck_hit);
    }
    if (em->grd_disable) {
        return jp_nage_hit_ck(pw, em, atck_hit);
    }
    if (em->routine_1 != 1) {
        return 0;
    }
    if (em->damage_r_no != 6) {
        if (pw->oricom_flag == 0) {
            return 0;
        }
        if (em->damage_type == -1) {
            return 0;
        }
    }
    return jp_nage_hit_ck(pw, em, atck_hit);
}

/* the opponent on the ground thrown if it can be */
int catch_check(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;

    if (em->no_catch_cnt || em->muteki_timer || em->muteki_flag || em->ori_muteki_timer || em->catch_flag ||
        em->jump_flag || Sys->game_demo_flag) {
        return 0;
    }
    if (em->routine_0 == 1 && (em->routine_1 == 0 || em->routine_1 == 2)) {
        return nage_hit_ck(pw, em, atck_hit);
    }
    if (em->grd_disable) {
        return nage_hit_ck(pw, em, atck_hit);
    }
    if (em->routine_1 != 1) {
        return 0;
    }
    if (em->damage_type != 52 && em->damage_r_no != 6) {
        if (pw->oricom_flag == 0) {
            return 0;
        }
        if (em->damage_type == -1) {
            return 0;
        }
    }
    return nage_hit_ck(pw, em, atck_hit);
}

/* the opponent on the ground thrown out of anything but a guard or a stun */
int dm_catch_check(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;

    if (em->code_ptr->guard_hit) {
        return 0;
    }
    if (em->pat_tbl_ptr->catch == 0) {
        return 0;
    }
    if (em->pl_piyo_flag) {
        return 0;
    }
    if (em->no_catch_cnt || em->muteki_timer || em->muteki_flag || em->ori_muteki_timer || em->catch_flag ||
        em->jump_flag || Sys->game_demo_flag) {
        return 0;
    }
    return nage_hit_ck(pw, em, atck_hit);
}

/* the same on the ground or in the air */
int dm_catch_check1(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;

    if (em->code_ptr->guard_hit) {
        return 0;
    }
    if (em->pat_tbl_ptr->catch == 0) {
        return 0;
    }
    if (em->pl_piyo_flag) {
        return 0;
    }
    if (em->no_catch_cnt || em->muteki_timer || em->muteki_flag || em->ori_muteki_timer || em->catch_flag ||
        Sys->game_demo_flag) {
        return 0;
    }
    return jp_nage_hit_ck(pw, em, atck_hit);
}

static int jp_nage_range_ck(PLW *pw, PLW *em, int atck_hit, HIT_RANGE *range)
{
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[atck_hit];
    short d0 = atck_ptr->atari_dx;
    short d1 = range->atari_dx;

    if (pw->chr_dir) {
        d0 = -d0;
    }
    if (em->chr_dir) {
        d1 = -d1;
    }
    d0 = d0 + pw->disp_pos.xx.w.h;
    d1 = d1 + em->disp_pos.xx.w.h;
    d1 = d1 - d0;
    if (d1 < 0) {
        d1 = -d1;
    }
    if ((unsigned short)(short)(atck_ptr->atari_lx + range->atari_lx) < (unsigned short)d1) {
        return 0;
    }
    d0 = atck_ptr->atari_dy + pw->disp_pos.yy.w.h;
    d1 = range->atari_dy + em->disp_pos.yy.w.h;
    d0 = d1 - d0;
    if (d0 < 0) {
        d0 = -d0;
    }
    if ((unsigned short)(short)(atck_ptr->atari_ly + range->atari_ly) < (unsigned short)d0) {
        return 0;
    }
    return 1;
}

/* the opponent grabbed and held */
void ok_catch(PLW *pw)
{
    PLW *em = pw->vs_player;

    em->guard_buff = 0;
    if (em->routine_1 != 1 && em->routine_1 != 3) {
        keep_pw.routine_1 = em->routine_1;
        keep_pw.routine_2 = em->routine_2;
        keep_pw.routine_3 = em->routine_3;
        keep_pw.atck_level = em->atck_level;
        keep_pw.atck_hit = em->code_ptr->atck_hit;
        keep_pw.guard_buff = em->guard_buff;
    } else if (em->pl_id == 0) {
        keep_pw = keep_p1;
    } else {
        keep_pw = keep_p2;
    }
    em->hit_pl_buff = (unsigned int *)pw;
    if (em->dm_dm_cnt == 0) {
        vital_total[em->pl_id] = 0;
    }
    em->pl_piyo_flag = 0;
    em->counter_flag = 0;
    pl_dm_to_clr(em);
    em->routine_0 = 1;
    em->routine_1 = 3;
    em->routine_2 = 0;
    em->routine_3 = 0;
    em->hs_timer = 0;
    pw->hs_timer = 0;
    em->hs_timer2 = 0;
    pw->hs_timer2 = 0;
    em->catch_flag = -1;
    pw->catch_flag = 1;
    em->pl_down_flag = 1;
    em->pl_damage_flag = 1;
    em->pl_stand_flag = 0;
    em->pl_atck_flag = 0;
    pw->pl_atck_flag = 0;
    em->pl_guard_req = 0;
    pw->pl_guard_req = 0;
}

/* the throw lands: the opponent let go, its damage and its cry */
void catch_out(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[atck_hit];

    pw->catch_prio_keep = 1;
    em->guard_buff = 0;
    em->routine_1 = em->routine_0 = 1;
    em->routine_3 = em->routine_2 = 0;
    em->ukemi_disable = 0;
    em->down_esc_disable = atck_ptr->down_esc;
    if (atck_ptr->quake_kind >= 0) {
        cam_shake_set(atck_ptr->quake_kind);
    }
    if (atck_ptr->sound_No != -1) {
        pl_hit_tbl_sd(em, atck_ptr->sound_No);
    }
    em->hit_pl_buff = (unsigned int *)pw;
    em->hit_adrs_buff = atck_ptr;
    em->damage_vec = atck_ptr->atck_vec;
    em->damage_back = atck_ptr->hit_back;
    em->damage_type = atck_ptr->dmg_kind;
    em->pl_sleep_timer = atck_ptr->sleep_pnt;
    em->chr_dir &= ~2;
    em->kaiten = 0;
    em->turnang = 0;
    em->catch_dm_flag = 1;
    em->pl_down_flag = 1;
    if (Sys->first_attack == 0) {
        Sys->first_attack = em->atari_flag + 1;
        if (pw->pl_enemy_flag) {
            em->first_atck_cnt++;
        }
    }
    if (atck_ptr->atck_pow & 0x7F) {
        dm_cnt_calc(pw, em);
    }
    shock_set(pw, em);
    damage_point_set(em, 4);
    calc_main(pw, em);
    score_set(em);
    if (em->damage_new < 0) {
        if (em->damage_type == 33) {
            em->damage_type = 34;
        }
        em->damage_new = -1;
        em->pl_down_flag = 1;
        if (em->pl_dead_vc == 0) {
            pl_die1_sd(em);
        }
    } else if (em->pl_dead_vc == 0) {
        CpSnd_pl_vo_Req(em, (Rnd() & 1) + 2);
    }
    if (atck_ptr->waz_kind == WAZA_SUPER) {
        em->ukemi_disable = 1;
        em->down_esc_disable = 1;
    }
    if (atck_ptr->waz_kind == WAZA_SUPER2) {
        em->ukemi_disable = 1;
        em->down_esc_disable = 1;
    }
    if (atck_ptr->atck_pow & 0x7F) {
        hit_vib_req(em, atck_ptr);
    }
    finish_checker(pw, em);
    pw->catch_flag = 0;
    em->catch_flag = 0;
    em->turnang = 0;
}

/* the throw's last hit: the opponent let go and knocked down */
void catch_out2(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[atck_hit];

    pw->catch_prio_keep = 1;
    em->guard_buff = 0;
    em->damage_type = 0;
    em->routine_0 = 1;
    em->routine_1 = 1;
    em->routine_2 = 1;
    em->routine_3 = 1;
    em->ukemi_disable = 0;
    em->down_esc_disable = atck_ptr->down_esc;
    if (atck_ptr->quake_kind >= 0) {
        cam_shake_set(atck_ptr->quake_kind);
    }
    if (atck_ptr->sound_No != -1) {
        pl_hit_tbl_sd(em, atck_ptr->sound_No);
    }
    em->hit_pl_buff = (unsigned int *)pw;
    em->hit_adrs_buff = atck_ptr;
    em->damage_r_no = 7;
    em->damage_type = 32;
    em->catch_dm_flag = 1;
    em->timer0 = 40;
    em->pl_sleep_timer = atck_ptr->sleep_pnt;
    em->jump_flag = 0;
    em->pl_down_flag = 1;
    if (Sys->first_attack == 0) {
        Sys->first_attack = em->atari_flag + 1;
        if (pw->pl_enemy_flag) {
            em->first_atck_cnt++;
        }
    }
    if (atck_ptr->atck_pow & 0x7F) {
        dm_cnt_calc(pw, em);
    }
    damage_point_set(em, 4);
    calc_main(pw, em);
    score_set(em);
    if (em->damage_new < 0) {
        em->damage_new = -1;
        em->pl_down_flag = 1;
        pl_die1_sd(em);
    }
    if (atck_ptr->waz_kind == WAZA_SUPER) {
        em->ukemi_disable = 1;
        em->down_esc_disable = 1;
    }
    if (atck_ptr->waz_kind == WAZA_SUPER2) {
        em->ukemi_disable = 1;
        em->down_esc_disable = 1;
    }
    if (atck_ptr->atck_pow & 0x7F) {
        hit_vib_req(em, atck_ptr);
    }
    finish_checker(pw, em);
    pw->catch_flag = 0;
    em->catch_flag = 0;
    em->shock = pw->chr_dir;
    em->turnang = 0;
    pl_char_set(em, 1, 46);
}

/* A throw's hit on the one held; 1 once it is beaten or the round is over. */
int catch_dm_calc(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[atck_hit];

    em->guard_buff = 0;
    if (atck_ptr->quake_kind >= 0) {
        cam_shake_set(atck_ptr->quake_kind);
    }
    em->damage_type = atck_ptr->dmg_kind;
    if (atck_ptr->sound_No != -1) {
        pl_hit_tbl_sd(em, atck_ptr->sound_No);
    }
    em->hit_pl_buff = (unsigned int *)pw;
    em->hit_adrs_buff = atck_ptr;
    if (atck_ptr->atck_pow & 0x7F) {
        dm_cnt_calc(pw, em);
    }
    damage_point_set(em, 1);
    calc_main(pw, em);
    score_set(em);
    if (em->damage_new < 0) {
        em->damage_new = -1;
        em->pl_down_flag = 1;
        pl_die1_sd(em);
    }
    if (atck_ptr->atck_pow & 0x7F) {
        hit_vib_req(em, atck_ptr);
    }
    finish_checker(pw, em);
    if (em->damage_new < 0) {
        return 1;
    }
    if (Sys->time_over_flag || Sys->game_demo_flag || Sys->here_busy_flag) {
        return 1;
    }
    return 0;
}

/* the same with no gauge */
int catch_dm_calc3(PLW *pw, int atck_hit)
{
    PLW *em = pw->vs_player;
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[atck_hit];

    em->guard_buff = 0;
    if (atck_ptr->quake_kind >= 0) {
        cam_shake_set(atck_ptr->quake_kind);
    }
    em->damage_type = atck_ptr->dmg_kind;
    if (atck_ptr->sound_No != -1) {
        pl_hit_tbl_sd(em, atck_ptr->sound_No);
    }
    em->hit_pl_buff = (unsigned int *)pw;
    em->hit_adrs_buff = atck_ptr;
    if (atck_ptr->atck_pow & 0x7F) {
        dm_cnt_calc(pw, em);
    }
    calc_main(pw, em);
    score_set(em);
    if (em->damage_new < 0) {
        em->damage_new = -1;
        em->pl_down_flag = 1;
        pl_die1_sd(em);
    }
    if (atck_ptr->atck_pow & 0x7F) {
        em->pl_damage_flag = 0;
        if (atck_ptr->waz_kind == WAZA_SUPER) {
            Vib_req(em->pl_id, 5);
        }
        if (atck_ptr->waz_kind == WAZA_SUPER) {
            Vib_req(em->pl_id, 5);
        }
        if (atck_ptr->waz_kind == WAZA_SPECIAL) {
            Vib_req(em->pl_id, 4);
        }
        if (atck_ptr->waz_kind == WAZA_NODEATH) {
            Vib_req(em->pl_id, 4);
        }
        if (atck_ptr->waz_kind == WAZA_NORMAL) {
            Vib_req(em->pl_id, 3);
        }
    }
    finish_checker(pw, em);
    if (em->damage_new < 0) {
        return 1;
    }
    if (Sys->time_over_flag || Sys->game_demo_flag || Sys->here_busy_flag) {
        return 1;
    }
    return 0;
}

/* a hold sped up by the lever and buttons */
void pl_furi_check(PLW *pw)
{
    if (pw->pl_sw_buff.trg != 0) {
        if (pw->pl_sw_buff.trg & KEY_LEVER) {
            pl_char_move(pw);
        }
        if (pw->pl_sw_buff.trg & KEY_BUTTON) {
            pl_char_move(pw);
        }
    }
}

/* The one held, em, works its way out: the player by the lever and buttons, the computer by chance. 1 once
   it is out. */
int pl_nige_check(PLW *pw, PLW *em)
{
    if (Sys->time_over_flag == 0) {
        if (em->damage_new < 0) {
            return 0;
        }
        if (em->pl_enemy_flag == 0) {
            if (em->pl_sw_buff.trg) {
                em->pl_yure_timer = 2;
                if (em->pl_sw_buff.trg & KEY_LEVER) {
                    pw->timer -= 3;
                }
                if (em->pl_sw_buff.trg & KEY_BUTTON) {
                    pw->timer -= 1;
                }
            }
        } else if ((Rnd() & 0x7F) < em->pl_nando) {
            em->pl_yure_timer = 2;
            if ((Rnd() & 0x7F) < em->pl_nando) {
                pw->timer -= 3;
            }
            if ((Rnd() & 0x3F) < em->pl_nando) {
                pw->timer -= 1;
            }
        }
        pw->timer -= 1;
        if (pw->timer >= 0) {
            return 0;
        }
    }
    pw->timer = 0;
    return 1;
}

/* the one thrown held where the throw puts it */
void catch_hosei0(PLW *pw)
{
    PLW *em = pw->vs_player;
    CATCH_TBL *catch_ptr;
    short d0;
    short d1;

    catch_ptr = (CATCH_TBL *)(pw->table_bin->bin_hit + ((int *)HIT_BIN_TOP(pw->table_bin, 4))[em->pl_type]);
    catch_ptr += pw->code_ptr->catch_no;
    d0 = catch_ptr->add_x;
    d1 = catch_ptr->add_y;

    if (pw->catch_flag == 0) {
        return;
    }
    if (pw->chr_dir) {
        d0 = -d0;
    }
    em->disp_pos.xx.w.h = d0 + pw->disp_pos.xx.w.h;
    em->disp_pos.yy.w.h = d1 + pw->disp_pos.yy.w.h;
    em->chr_dir = pw->chr_dir ^ catch_ptr->dir;
    em->kaiten = catch_ptr->angle << 8;
    em->turnang = em->kaiten & 0x8000;
    if (catch_ptr->prio == 0) {
        em->pl_catch_prio = 0;
    } else {
        em->pl_catch_prio = 1;
    }
    catch_char_set(em, catch_ptr->chrno);
}

/* the thrower placed by the one it holds, the other way round */
void catch_hosei1(PLW *pw)
{
    PLW *em = pw->vs_player;
    CATCH_TBL *catch_ptr;
    short d0;
    short d1;

    catch_ptr = (CATCH_TBL *)(pw->table_bin->bin_hit + ((int *)HIT_BIN_TOP(pw->table_bin, 4))[em->pl_type]);
    catch_ptr += pw->code_ptr->catch_no;
    d0 = -catch_ptr->add_x;
    d1 = -catch_ptr->add_y;

    if (pw->catch_flag == 0) {
        return;
    }
    if (pw->chr_dir) {
        d0 = -d0;
    }
    pw->disp_pos.xx.w.h = d0 + em->disp_pos.xx.w.h;
    pw->disp_pos.yy.w.h = d1 + em->disp_pos.yy.w.h;
    em->chr_dir = pw->chr_dir ^ catch_ptr->dir;
    em->kaiten = catch_ptr->angle << 8;
    em->turnang = em->kaiten & 0x8000;
    if (catch_ptr->prio == 0) {
        em->pl_catch_prio = 0;
    } else {
        em->pl_catch_prio = 1;
    }
    catch_char_set(em, catch_ptr->chrno);
}

/* the gauge holds enough for a level 3 super */
int super3_ck(PLW *pw)
{
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
        if (pw->sp_gauge >= 115) {
            return 1;
        }
        break;
    case GAUGE(1):
        if (pw->oricom_flag > 1) {
            if (pw->ori_sp_ok_flag) {
                return 1;
            }
        } else if (pw->sp_gauge >= 85) {
            return 1;
        }
        break;
    case GAUGE(2):
        if (pw->sp_gauge >= 100) {
            return 1;
        }
        break;
    case GAUGE(3):
        if (pw->sp_gauge >= 80) {
            return 1;
        }
        break;
    case GAUGE(4):
        if (pw->sp_gauge >= 90) {
            return 1;
        }
        break;
    case GAUGE(5):
        if (pw->sp_gauge >= 70) {
            return 1;
        }
        break;
    case GAUGE(-1):
        break;
    }
    return 0;
}

int em_super3_ck(PLW *pw)
{
    return super3_ck(pw);
}

/* the gauge holds enough for a super */
int super_ck(PLW *pw)
{
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
        if (pw->sp_gauge >= 115) {
            return 1;
        }
        break;
    case GAUGE(1):
        if (pw->oricom_flag > 1) {
            if (pw->ori_sp_ok_flag) {
                return 1;
            }
        } else if (pw->sp_gauge >= 85) {
            return 1;
        }
        break;
    case GAUGE(2):
        if (pw->sp_gauge >= 100) {
            return 1;
        }
        break;
    case GAUGE(3):
        if (pw->sp_gauge >= 80) {
            return 1;
        }
        break;
    case GAUGE(4):
        if (pw->sp_gauge >= 90) {
            return 1;
        }
        break;
    case GAUGE(5):
        if (pw->sp_gauge >= 70) {
            return 1;
        }
        break;
    case GAUGE(-1):
        break;
    }
    return 0;
}

/* super_ck, with the super's level then set by the gauge */
int em_super_ck(PLW *pw)
{
    unsigned char buff;

    if (pw->gc_grv_flag == 0) {
        buff = pw->atck_level;
    } else if (pw->pl_enemy_flag == 0) {
        buff = pw->gc_lev_keep;
    } else {
        buff = pw->atck_level;
    }
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
        if (pw->sp_gauge >= 115) {
            combo_last_ck(pw, buff);
            return 1;
        }
        break;
    case GAUGE(1):
        if (pw->oricom_flag > 1) {
            if (pw->ori_sp_ok_flag) {
                combo_last_ck(pw, buff);
                return 1;
            }
        } else if (pw->sp_gauge >= 85) {
            combo_last_ck(pw, buff);
            return 1;
        }
        break;
    case GAUGE(2):
        if (pw->sp_gauge >= 100) {
            combo_last_ck(pw, buff);
            return 1;
        }
        break;
    case GAUGE(3):
        if (pw->sp_gauge >= 80) {
            combo_last_ck(pw, buff);
            return 1;
        }
        break;
    case GAUGE(4):
        if (pw->sp_gauge >= 90) {
            combo_last_ck(pw, buff);
            return 1;
        }
        break;
    case GAUGE(5):
        if (pw->sp_gauge >= 70) {
            combo_last_ck(pw, buff);
            return 1;
        }
        break;
    case GAUGE(-1):
        break;
    }
    return 0;
}

/* a custom combo can start */
int oricom_ok_ck(PLW *pw)
{
    int reversal;

    if (pw->oricom_flag > 1) {
        return 0;
    }
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->jump_flag == 0) {
        reversal = 0;
        if (pw->reversal_ok == 0) {
            reversal = 1;
            if (pl_oricom_ok_ck(pw, 1, 1) == 0) {
                return 0;
            }
        }
        return pl_sp_ok_ck_1(pw, reversal);
    }
    if (pw->sjump_flag == -1) {
        return 0;
    }
    if (pl_oricom_ok_ck(pw, 1, 1) == 0) {
        return 0;
    }
    return pl_sp_ok_ck_1(pw, 1);
}

/* the max mode can start */
int level_up_ok_ck(PLW *pw)
{
    int reversal;

    if (pw->power_up_flag) {
        return 0;
    }
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->jump_flag == 0) {
        reversal = 0;
        if (pw->reversal_ok == 0) {
            reversal = 1;
            if (pl_level_up_ok_ck(pw, 1, 1) == 0) {
                return 0;
            }
        }
        return pl_sp_ok_ck_1(pw, reversal);
    }
    return 0;
}

/* a super can start on the ground */
int super_ok_ck(PLW *pw)
{
    int reversal = 0;

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->reversal_ok == 0) {
        reversal = 1;
        if (pw->jump_flag) {
            return 0;
        }
        if (pl_sp_ok_ck_2(pw, 1, 1) == 0) {
            return 0;
        }
    }
    return pl_sp_ok_ck_1(pw, reversal);
}

/* a super can start in the air */
int super_ok_ck2(PLW *pw)
{
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->jump_flag == 0) {
        return 0;
    }
    if (pw->sjump_flag == -1) {
        return 0;
    }
    if (pl_sp_ok_ck_2(pw, 1, 1) == 0) {
        return 0;
    }
    return pl_sp_ok_ck_1(pw, 1);
}

/* a special can start on an opponent lying down or asleep */
int d_atck_ok_ck(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (em->d_atck_ok == 0 && (em->pl_down_flag || em->pl_sleep_flag)) {
        return pl_sp_ok_ck(pw);
    }
    return 0;
}

/* a special can start on the ground */
#pragma inline_depth(4)
#pragma auto_inline on
int pl_sp_ok_ck(PLW *pw)
{
    int reversal = 0;

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->reversal_ok == 0) {
        reversal = 1;
        if (pw->jump_flag) {
            return 0;
        }
        if (pl_sp_ok_ck_2(pw, 1, 0) == 0) {
            return 0;
        }
    }
    return pl_sp_ok_ck_1(pw, reversal);
}
#pragma auto_inline reset

/* a special can start in the air */
int pl_sp_ok_ck2(PLW *pw)
{
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->jump_flag == 0) {
        return 0;
    }
    if (pw->sjump_flag == -1) {
        return 0;
    }
    if (pl_sp_ok_ck_2(pw, 1, 0) == 0) {
        return 0;
    }
    return pl_sp_ok_ck_1(pw, 1);
}

/* a guard cancel can start: the gauge holds enough, and the fighter is blocking on the ground, soon enough after
   the hit */
int pl_sp_ok_ck3(PLW *pw)
{
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (!gc_ck(pw) || pw->grd_disable || pw->routine_0 != 1 || pw->routine_1 != 1 || pw->damage_r_no != 1
        || pw->damage_type != -1 || pw->jump_flag || Sys->time_over_flag || Sys->game_demo_flag
        || Sys->here_busy_flag || pw->win_flag || pw->hit_back_timer >= 6) {
        return 0;
    }
    pl_sp_ok(pw, 0);
    return 1;
}

/* pl_sp_ok_ck3 at any time in the block */
int pl_sp_ok_ck4(PLW *pw)
{
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (!gc_ck(pw) || pw->grd_disable || pw->routine_0 != 1 || pw->routine_1 != 1 || pw->damage_r_no != 1
        || pw->damage_type != -1 || pw->jump_flag || Sys->time_over_flag || Sys->game_demo_flag
        || Sys->here_busy_flag || pw->win_flag) {
        return 0;
    }
    pl_sp_ok(pw, 0);
    return 1;
}

/* a move done as a block can start */
int u_guard_ok_ck(PLW *pw)
{
    int reversal;

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->jump_flag == 0) {
        reversal = 0;
        if (pw->reversal_ok == 0) {
            reversal = 1;
            if (pl_u_guard_ok_ck(pw, 1, 0) == 0) {
                return 0;
            }
        }
        return pl_sp_ok_ck_1(pw, reversal);
    }
    return 0;
}

/* the move the fighter is in can be cancelled into a block */
int pl_u_guard_ok_ck(PLW *pw, int no, int super)
{
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->routine_0 != 1 || pw->routine_1 != 0) {
        return 0;
    }
    if (pw->pl_piyo_flag) {
        return 0;
    }
    if (pw->routine_2 == 5 && pw->esc_cancel_cnt) {
        return 1;
    }
    if (pw->routine_2 == 3 && pw->routine_3 == 3 && pw->esc_cancel_cnt) {
        return 1;
    }
    if (pw->routine_2 == 5 || pw->routine_2 == 19 || pw->routine_2 == 17 || pw->routine_2 == 7 || pw->routine_2 == 8
        || pw->routine_2 == 9 || pw->routine_2 == 10 || pw->routine_2 == 11 || pw->routine_2 == 12
        || pw->routine_2 == 13 || pw->routine_2 == 14 || pw->routine_2 == 15
        || (pw->routine_2 == 3 && pw->routine_3 == 3)) {
        return 0;
    }
    return 1;
}

/* a move can start out of the one done as a block */
int pl_uc_ok_ck(PLW *pw)
{
    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 17 || pw->routine_3 != 3 || pw->jump_flag
        || Sys->time_over_flag || Sys->game_demo_flag || Sys->here_busy_flag || pw->win_flag) {
        return 0;
    }
    pl_sp_ok(pw, 0);
    return 1;
}

/* a special can start on the ground, by the buttons alone */
int pl_btn_ck(PLW *pw)
{
    int reversal = 0;
    PLW *em = pw->vs_player;
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[pw->code_ptr->atck_hit];

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->reversal_ok == 0) {
        reversal = 1;
        if (pw->jump_flag) {
            return 0;
        }
        if (pw->routine_0 != 1 || pw->routine_1 != 0) {
            return 0;
        }
        if (pw->super_cancel_flag == 1 && (pw->hit_flag || pw->shl_hit_flag) && pw->catch_flag == 0
            && em->catch_flag == 0 && (pw->routine_2 == 7 || pw->routine_2 == 11)) {
            return 1;
        }
        if (atck_ptr->snk_cancel == 1) {
            return 1;
        }
        if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 == 17 || pw->routine_2 == 7
            || pw->routine_2 == 8 || pw->routine_2 == 9 || pw->routine_2 == 10 || pw->routine_2 == 11
            || pw->routine_2 == 12 || pw->routine_2 == 13 || pw->routine_2 == 14 || pw->routine_2 == 15
            || pw->routine_2 == 19 || pw->pl_piyo_flag) {
            if (pw->routine_2 == 9 && pw->sp_ok_flag) {
                return 1;
            }
            return 0;
        }
    }
    return pl_sp_ok_ck_1(pw, reversal);
}

/* the move the fighter is in can be cancelled into the max mode */
int pl_level_up_ok_ck(PLW *pw, int no, int super)
{
    if (pw->routine_0 != 1 || pw->routine_1 != 0) {
        return 0;
    }
    if (pw->pl_piyo_flag) {
        return 0;
    }
    if (pw->routine_2 == 5 && pw->esc_cancel_cnt) {
        return 1;
    }
    if (pw->routine_2 == 7 || pw->routine_2 == 8 || pw->routine_2 == 9 || pw->routine_2 == 19 || pw->routine_2 == 20
        || pw->routine_2 == 5 || pw->routine_2 == 11 || pw->routine_2 == 12 || pw->routine_2 == 13
        || pw->routine_2 == 14 || pw->routine_2 == 15 || pw->routine_2 == 16 || pw->routine_2 == 17) {
        return 0;
    }
    return 1;
}

/* a special can start in the air, by the buttons alone */
int pl_btn_ck2(PLW *pw)
{
    int reversal = 0;
    PLW *em = pw->vs_player;
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[pw->code_ptr->atck_hit];

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->reversal_ok == 0) {
        reversal = 1;
        if (pw->routine_0 != 1 || pw->routine_1 != 0) {
            return 0;
        }
        if (pw->jump_flag == 0) {
            return 0;
        }
        if (pw->sjump_flag == -1) {
            return 0;
        }
        if (pw->super_cancel_flag == 1 && (pw->hit_flag || pw->shl_hit_flag) && pw->catch_flag == 0
            && em->catch_flag == 0 && (pw->routine_2 == 7 || pw->routine_2 == 11)) {
            return 1;
        }
        if (atck_ptr->snk_cancel == 1) {
            return 1;
        }
        if (pw->jump_flag == 0 || pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 == 7
            || pw->routine_2 == 8 || pw->routine_2 == 17 || pw->routine_2 == 10 || pw->routine_2 == 11
            || pw->routine_2 == 12 || pw->routine_2 == 13 || pw->routine_2 == 14 || pw->routine_2 == 15
            || pw->routine_2 == 19 || pw->pl_piyo_flag) {
            return 0;
        }
    }
    return pl_sp_ok_ck_1(pw, reversal);
}

/* The move the fighter is in can be cancelled into a special (super 0) or a super (super 1). */
int pl_sp_ok_ck_2(PLW *pw, int no, int super)
{
    PLW *em = pw->vs_player;
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[pw->code_ptr->atck_hit];
    int act;

    if (pw->routine_0 != 1 || pw->routine_1 != 0) {
        return 0;
    }
    if (pw->sjump_flag == -1) {
        return 0;
    }
    if (pw->oricom_flag > 1 && pw->ori_sp_ok_flag && pw->ori_cancel_disable == 0 && special_req_ck() == 0
        && pw->argb.a == 1.0f && pw->routine_2 != 9 && pw->catch_flag == 0 && em->catch_flag == 0
        && pw->routine_2 != 15) {
        if (pw->hit_flag || pw->shl_hit_flag) {
            return 1;
        }
        if (pw->routine_2 == 5 || pw->code_ptr->atck_hit) {
            return 1;
        }
    }
    if (super && pw->super_cancel_flag == 1 && pw->super_cancel_disable == 0 && (pw->hit_flag || pw->shl_hit_flag)
        && pw->catch_flag == 0 && em->catch_flag == 0) {
        act = pw->routine_2;
        if (act != 15 && act != 8 && (act == 7 || act == 11)) {
            pw->sp_chain_flag = 2;
            return 1;
        }
    }
    if (atck_ptr->snk_cancel == 1) {
        return 1;
    }
    act = pw->routine_2;
    if (act == 7 || act == 8 || act == 9 || act == 17 || act == 19 || act == 12 || act == 13 || act == 14 || act == 15
        || act == 11) {
        if (act == 9 && pw->sp_ok_flag) {
            return 1;
        }
        return 0;
    }
    if (act == 5 || act == 10 || (act == 3 && pw->routine_3 == 3)) {
        if (pw->sjump_flag == -1) {
            return 0;
        }
        if (super) {
            if (pw->sp_cancel_cnt == 0) {
                return 0;
            }
        } else if (pw->cancel_cnt == 0) {
            return 0;
        }
    }
    return pw->pl_piyo_flag == 0;
}

/* the move the fighter is in can be cancelled into a custom combo */
int pl_oricom_ok_ck(PLW *pw, int no, int super)
{
    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 3 && pw->routine_3 == 2) {
        return 0;
    }
    if (pw->routine_0 != 1 || pw->routine_1 != 0) {
        return 0;
    }
    if (pw->pl_piyo_flag) {
        return 0;
    }
    if (pw->routine_2 == 5 && pw->esc_cancel_cnt) {
        return 1;
    }
    if (pw->routine_2 == 3 && pw->routine_3 == 3 && pw->esc_cancel_cnt) {
        return 1;
    }
    if (pw->routine_2 == 5 || pw->routine_2 == 19 || pw->routine_2 == 17 || pw->routine_2 == 7 || pw->routine_2 == 8
        || pw->routine_2 == 9 || pw->routine_2 == 10 || pw->routine_2 == 11 || pw->routine_2 == 12
        || pw->routine_2 == 13 || pw->routine_2 == 14 || pw->routine_2 == 15
        || (pw->routine_2 == 3 && pw->routine_3 == 3)) {
        return 0;
    }
    return 1;
}

/* a special's strength by the punch it was done with */
void pl_sp_punch(PLW *pw, COM_WORK *cw)
{
    unsigned short sw = cw->pl_check_cnt;

    if (sw & KEY_HP) {
        pw->atck_level = 2;
    } else if (sw & KEY_MP) {
        pw->atck_level = 1;
    } else {
        pw->atck_level = 0;
    }
    pl_com_all_clr(pw);
}

/* a special's strength by the kick it was done with */
void pl_sp_kick(PLW *pw, COM_WORK *cw)
{
    unsigned short sw = cw->pl_check_cnt;

    if (sw & KEY_HK) {
        pw->atck_level = 2;
    } else if (sw & KEY_MK) {
        pw->atck_level = 1;
    } else {
        pw->atck_level = 0;
    }
    pl_com_all_clr(pw);
}

/* a super's level by the punch it was done with */
void combo_punch(PLW *pw, COM_WORK *cw)
{
    unsigned short sw = cw->pl_check_cnt & KEY_PUNCH;
    unsigned char level_ck;

    if (sw & KEY_HP) {
        level_ck = 2;
    } else if (sw & KEY_MP) {
        level_ck = 1;
    } else {
        level_ck = 0;
    }
    combo_last_ck(pw, level_ck);
    pl_com_all_clr(pw);
}

/* a super's level by the kick it was done with */
void combo_kick(PLW *pw, COM_WORK *cw)
{
    unsigned short sw = cw->pl_check_cnt & KEY_KICK;
    unsigned char level_ck;

    if (sw & KEY_HK) {
        level_ck = 2;
    } else if (sw & KEY_MK) {
        level_ck = 1;
    } else {
        level_ck = 0;
    }
    combo_last_ck(pw, level_ck);
    pl_com_all_clr(pw);
}

/* The super's level, as the gauge allows: the strongest on gauge 0 and none on gauges 1 to 4. A cancel into a
   guard cancel keeps it for later. */
#pragma auto_inline on
void combo_last_ck(PLW *pw, unsigned char level)
{
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
        level = 2;
        break;
    case GAUGE(1):
    case GAUGE(2):
    case GAUGE(3):
    case GAUGE(4):
        level = 0;
        break;
    case GAUGE(5):
        break;
    case GAUGE(-1):
        break;
    }
    if (pw->gc_grv_flag == 0) {
        pw->atck_level = level;
    } else if (pw->pl_enemy_flag == 0) {
        pw->gc_lev_keep = level;
    } else {
        pw->atck_level = level;
    }
}
#pragma auto_inline reset

/* a super started: the invincible frames, and its cost taken from the gauge */
void combo_calc(PLW *pw)
{
    pw->muteki_timer = 2;
    if (Sys->super_type[pw->pl_id] == 3) {
        return;
    }
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
        super_calc(pw, -115);
        break;
    case GAUGE(1):
        if (pw->oricom_flag) {
            pw->oricom_flag = 1;
            pw->sp_gauge = 0;
        } else {
            super_calc(pw, -85);
        }
        break;
    case GAUGE(2):
        super_calc(pw, -100);
        break;
    case GAUGE(3):
        super_calc(pw, -80);
        break;
    case GAUGE(4):
        super_calc(pw, -90);
        break;
    case GAUGE(5):
        super_calc(pw, -70);
        break;
    case GAUGE(-1):
        break;
    }
}

/* the computer's EX move: done when the gauge allows, else a special of a strength by chance */
void em_es_checker(PLW *pw)
{
    if (pw->atck_level != 3) {
        return;
    }
    if (especial_ck(pw) == 1) {
        pw->routine_2 = 11;
        return;
    }
    switch (Rnd() & 3) {
    default:
        pw->atck_level = 0;
        break;
    case 1:
        pw->atck_level = 1;
        break;
    case 2:
        pw->atck_level = 2;
        break;
    case 3:
        pw->atck_level = 2;
        break;
    }
}

/* the gauge holds enough for an EX move */
#pragma auto_inline on
int especial_ck(PLW *pw)
{
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(-1):
        break;
    case GAUGE(0):
        break;
    case GAUGE(1):
        break;
    case GAUGE(2):
        if (pw->sp_gauge >= 50) {
            return 1;
        }
        break;
    case GAUGE(3):
        if (pw->sp_gauge >= 80) {
            return 1;
        }
        break;
    case GAUGE(4):
        break;
    case GAUGE(5):
        break;
    }
    return 0;
}
#pragma auto_inline reset

/* an EX move started: the invincible frames, and its cost taken from the gauge */
void especial_calc(PLW *pw)
{
    pw->muteki_timer = 2;
    if (Sys->super_type[pw->pl_id] == 3) {
        return;
    }
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(-1):
        break;
    case GAUGE(0):
        break;
    case GAUGE(1):
        break;
    case GAUGE(2):
        super_calc(pw, -50);
        break;
    case GAUGE(3):
        super_calc(pw, -80);
        break;
    case GAUGE(4):
        break;
    case GAUGE(5):
        break;
    }
}

/* a guard cancel started: its cost taken from the gauge */
void gc_calc(PLW *pw)
{
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(-1):
        break;
    case GAUGE(0):
        break;
    case GAUGE(1):
        super_calc(pw, -85);
        break;
    case GAUGE(2):
        break;
    case GAUGE(3):
        break;
    case GAUGE(4):
        break;
    case GAUGE(5):
        super_calc(pw, -70);
        break;
    }
}

/* a super started: the opponent's hit stop and the fighter's invincible frames, by the game type */
void super_time_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_game_type) {
    case 0:
        em->hs_timer = 6;
        pw->muteki_timer = 18;
        break;
    case 1:
        em->hs_timer = 2;
        pw->muteki_timer = 10;
        break;
    case 2:
        em->hs_timer = 4;
        pw->muteki_timer = 14;
        break;
    case 3:
        break;
    case 4:
        pw->muteki_timer = 18;
        break;
    case 5:
        em->hs_timer = 4;
        pw->muteki_timer = 14;
        break;
    case 6:
        em->hs_timer = 6;
        pw->muteki_timer = 18;
        break;
    }
}

/* super_time_set for a super that throws a shot */
void shl_super_time_set(PLW *pw)
{
    PLW *em = pw->vs_player;

    switch (pw->pl_game_type) {
    case 0:
        em->hs_timer = 6;
        pw->muteki_timer = 15;
        break;
    case 1:
        em->hs_timer = 2;
        pw->muteki_timer = 9;
        break;
    case 2:
        em->hs_timer = 4;
        pw->muteki_timer = 12;
        break;
    case 3:
        break;
    case 4:
        pw->muteki_timer = 15;
        break;
    case 5:
        em->hs_timer = 4;
        pw->muteki_timer = 12;
        break;
    case 6:
        em->hs_timer = 6;
        pw->muteki_timer = 15;
        break;
    }
}

/* a normal attack started from table tblofst: its hits reset and its cancel times set */
void pl_atck_nml(PLW *pw, int tblofst)
{
    pl_char_set(pw, 3, tblofst);
    pw->chain_sw_buff = 0;
    pw->hit_flag = 0;
    pw->shl_hit_flag = 0;
    pw->pl_atck_flag = 1;
    pw->ukemi_disable = 0;
    pw->sit_grd_req = 0;
    pw->atemi_disable = 0;
    pw->no_catch_cnt = 0;
    pw->draw_type = 0;
    pw->argb.a = 1.0f;
    if ((pw->chain_flag == 0 || pw->ex_chain_flag) && pw->rapid_same == 0) {
        pw->cancel_cnt = cancel_cnt_tbl[pw->trans.seq_type & 0xF][0];
        pw->sp_cancel_cnt = cancel_cnt_tbl[pw->trans.seq_type & 0xF][1];
    }
    pl_at_mv_x(pw);
}

/* a normal attack's frame: back to standing or crouching at its end, and pressed again where it allows */
void pl_atck_move(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        if (pw->atck_status == 0) {
            pl_to_normal(pw);
        } else {
            pl_to_sit(pw);
        }
    } else if (pw->trans.chr01 < 0) {
        if (pl_rensya(pw) == 1) {
            pw->routine_3 = 0;
        }
    }
    pl_char_move(pw);
    pl_at_mv_x(pw);
}

/* the frame's step forward */
#pragma auto_inline on
void pl_at_mv_x(PLW *pw)
{
    short mv_x = pw->trans.chr00;

    if (mv_x) {
        if (pw->chr_dir == 0) {
            pw->disp_pos.xx.w.h -= mv_x;
        } else {
            pw->disp_pos.xx.w.h += mv_x;
        }
        pw->trans.chr00 = 0;
    }
}
#pragma auto_inline reset

/* A chain combo: the button pressed during the hit is a stronger one. The strengths run LP, LK, MP, MK, HP,
   HK. */
int pl_touroku(PLW *pw)
{
    short lev;

    if (pw->jump_flag == 0) {
        if (pw->chain_combo_flag == 0) {
            return 0;
        }
    } else if (pw->air_chain_flag == 0 && pw->ex_chain_flag == 0) {
        return 0;
    }
    if (pw->chain_disable) {
        return 0;
    }
    if (pw->chain_sw_buff) {
        pw->chain_sw_buff |= pw->pl_sw_buff.on;
        lev = pw->chain_sw_buff;
    } else {
        return 0;
    }
    if (pw->pl_enemy_flag) {
        return 0;
    }
    if (pw->hit_flag) {
        switch (pw->atck_kind + pw->atck_level * 2) {
        case 0:
            if ((lev & KEY_BUTTON) == KEY_LK || (lev & KEY_BUTTON) == KEY_MP || (lev & KEY_BUTTON) == KEY_MK
                || (lev & KEY_BUTTON) == KEY_HP || (lev & KEY_BUTTON) == KEY_HK) {
                return 1;
            }
            break;
        case 1:
            if ((lev & KEY_BUTTON) == KEY_MP || (lev & KEY_BUTTON) == KEY_MK || (lev & KEY_BUTTON) == KEY_HP
                || (lev & KEY_BUTTON) == KEY_HK) {
                return 1;
            }
            break;
        case 2:
            if ((lev & KEY_BUTTON) == KEY_MK || (lev & KEY_BUTTON) == KEY_HP || (lev & KEY_BUTTON) == KEY_HK) {
                return 1;
            }
            break;
        case 3:
            if ((lev & KEY_BUTTON) == KEY_HP || (lev & KEY_BUTTON) == KEY_HK) {
                return 1;
            }
            break;
        case 4:
            if ((lev & KEY_BUTTON) == KEY_HK) {
                return 1;
            }
            break;
        case 5:
            return 0;
        }
    }
    return 0;
}

/* The air chain of the game type 3: any attack button not pressed yet in this jump. */
int vampire_air_atck(PLW *pw)
{
    short lev;

    if (pw->jump_flag == 0) {
        return 0;
    }
    if (pw->pl_game_type != 3) {
        return 0;
    }
    if (pw->chain_disable) {
        return 0;
    }
    if (pw->chain_sw_buff) {
        pw->chain_sw_buff |= pw->pl_sw_buff.on;
        lev = pw->chain_sw_buff;
    } else {
        lev = pw->pl_sw_buff.on;
    }
    if (pw->pl_enemy_flag) {
        return 0;
    }
    if (pw->trans.chr01 < 0) {
        if (lev & KEY_HK) {
            if ((pw->jatck_shot & KEY_HK) == 0) {
                return 1;
            }
        } else if (lev & KEY_HP) {
            if ((pw->jatck_shot & KEY_HP) == 0) {
                return 1;
            }
        } else if (lev & KEY_MK) {
            if ((pw->jatck_shot & KEY_MK) == 0) {
                return 1;
            }
        } else if (lev & KEY_MP) {
            if ((pw->jatck_shot & KEY_MP) == 0) {
                return 1;
            }
        } else if (lev & KEY_LK) {
            if ((pw->jatck_shot & KEY_LK) == 0) {
                return 1;
            }
        } else if (lev & KEY_LP) {
            if ((pw->jatck_shot & KEY_LP) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* the time a dodge can cancel the attack */
#pragma auto_inline on
void cancel_time_set(PLW *pw)
{
    if (pw->chain_flag == 0) {
        pw->esc_cancel_cnt = 2;
    }
}
#pragma auto_inline reset

/* A light attack pressed again: it starts over, as a punch or kick, standing or crouching. 1 if it does. */
int pl_rensya(PLW *pw)
{
    unsigned char kind_buff;
    unsigned char status_buff;
    PLW *em = pw->vs_player;

    if (Sys->time_over_flag == 0 && Sys->here_busy_flag == 0 && em->pl_dead_vc == 0) {
        kind_buff = pw->atck_kind;
        status_buff = pw->atck_status;
        pw->rapid_same = 0;
        if (pw->pl_sw_buff.on & (KEY_LP | KEY_LK)) {
            pw->chr_dir = pw->pl_chr_dir;
            if (pw->pl_sw_buff.on & KEY_LP) {
                pw->atck_kind = 0;
            } else {
                pw->atck_kind = 1;
            }
            if ((pw->pl_sw_buff.new & KEY_DOWN) == 0) {
                pw->atck_status = 0;
            } else {
                pw->atck_status = 1;
            }
            pw->pl_rensya_flag = 1;
            if (kind_buff == pw->atck_kind && status_buff == pw->atck_status) {
                pw->rapid_same = 1;
                pw->cancel_cnt = 0;
                pw->sp_cancel_cnt = 0;
            }
            cancel_time_set(pw);
            switch (pw->pl_game_type) {
            case 0:
            case 3:
                break;
            case 1:
            case 2:
            case 4:
            case 5:
            case 6:
                pw->rapid_same = 0;
                break;
            }
            return 1;
        }
    }
    pw->pl_rensya_flag = 0;
    return 0;
}

/* a shot's tables, by its kind and its damage_new */
void pshl_tbl_set(HITW *w, unsigned char type)
{
    SHL_KIND *kind_ptr = (SHL_KIND *)(w->table_bin->bin_hit + ((int *)HIT_BIN_TOP(w->table_bin, 7))[type]);

    w->pat_tbl_top = (PAT_TBL *)(w->table_bin->bin_hit + kind_ptr[w->damage_new].pat);
    w->head_tbl_ptr = (HIT_RANGE *)(w->table_bin->bin_hit + kind_ptr[w->damage_new].hit);
    w->atck_tbl_ptr = (ATCK_TBL *)(w->table_bin->bin_hit + kind_ptr[w->damage_new].atck);
    w->oshi_tbl_ptr = (HIT_RANGE *)(w->table_bin->bin_hit + kind_ptr[w->damage_new].hit);
}

/* a shot's tables, by its kind alone */
void pshl_tbl_set2(HITW *w, unsigned char type)
{
    SHL_KIND *kind_ptr = (SHL_KIND *)(w->table_bin->bin_hit + ((int *)HIT_BIN_TOP(w->table_bin, 7))[type]);

    w->pat_tbl_top = (PAT_TBL *)(w->table_bin->bin_hit + kind_ptr->pat);
    w->head_tbl_ptr = (HIT_RANGE *)(w->table_bin->bin_hit + kind_ptr->hit);
    w->atck_tbl_ptr = (ATCK_TBL *)(w->table_bin->bin_hit + kind_ptr->atck);
    w->oshi_tbl_ptr = (HIT_RANGE *)(w->table_bin->bin_hit + kind_ptr->hit);
}

/* a shot held by its hit stop: 1 while it lasts */
int pshl_hit_stop_ck(HITW *wp)
{
    if (wp->hs_timer2) {
        wp->hs_timer2--;
        return 1;
    }
    return 0;
}

/* the dash, by its step routine_3 */
void rate_dash(PLW *pw)
{
    static void (*rate_dash_tbl[4])(PLW *pw) = { rate_dash0, rate_dash1, rate_dash2, rate_dash3 };

    rate_dash_tbl[pw->routine_3](pw);
}

void rate_dash0(PLW *pw)
{
    pw->routine_3++;
    pw->pl_stand_flag = 0;
    pw->jump_flag = 0;
    if (pw->dir == 1) {
        pw->timer0 = 2;
    } else {
        pw->timer0 = 3;
    }
}

/* the dash's take off, forward or back */
void rate_dash1(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_3++;
        pw->jump_flag = 1;
        if (pw->dir == 1) {
            pw->rate_x = pw->dash_rate_ptr->f_rate_x;
            pw->rate_y = pw->dash_rate_ptr->f_rate_y;
            pw->rate_gx = pw->dash_rate_ptr->f_rate_gx;
            pw->rate_gy = pw->dash_rate_ptr->f_rate_gy;
            pl_fstep_sd(pw);
        } else {
            pw->rate_x = pw->dash_rate_ptr->b_rate_x;
            pw->rate_y = pw->dash_rate_ptr->b_rate_y;
            pw->rate_gx = pw->dash_rate_ptr->b_rate_gx;
            pw->rate_gy = pw->dash_rate_ptr->b_rate_gy;
            pl_bstep_sd(pw);
        }
        rate_x_dir(pw);
    }
    pl_char_move(pw);
}

/* the dash in the air, until it lands */
void rate_dash2(PLW *pw)
{
    pl_char_move(pw);
    pl_at_mv_x(pw);
    pl_rate_add(pw);
    if (pw->land_pos >= pw->disp_pos.yy.w.h) {
        if (pw->trans.seq_type < 0) {
            land_pos_set(pw);
            ef_gr_set(pw, 0, 0);
            pw->jump_flag = 0;
            pw->muteki_flag = 0;
            if (pw->dir == 1) {
                pl_to_normal(pw);
                pw->routine_3++;
                pl_fstepe_sd(pw);
                pl_char_set(pw, 0, 34);
            } else {
                pw->routine_3++;
                pw->timer0 = 3;
                pl_bstepe_sd(pw);
                pl_char_set(pw, 0, 35);
            }
        } else {
            land_pos_set(pw);
        }
    }
}

/* the back dash's landing */
void rate_dash3(PLW *pw)
{
    if (--pw->timer0 <= 0) {
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 0;
        pw->routine_3 = 0;
        pl_to_clr(pw);
        pw->pl_stand_flag = 0;
        pw->routine_3++;
    }
}

/* the roll, by its step routine_3 */
void rate_escape(PLW *pw)
{
    static void (*rate_escape_tbl[2])(PLW *pw) = { rate_escape0, rate_escape1 };

    rate_escape_tbl[pw->routine_3](pw);
}

void rate_escape0(PLW *pw)
{
    pw->pl_stand_flag = 0;
    pw->routine_3++;
    if (pw->dir == 1) {
        pw->rate_x = pw->escape_rate_ptr->front;
    } else {
        pw->rate_x = pw->escape_rate_ptr->back;
    }
    if (pw->chr_dir) {
        pw->rate_x = -pw->rate_x;
    }
    pl_char_move(pw);
    rate_escape1(pw);
}

/* the roll: moved by its frames' steps, or by its speed in the frames without */
void rate_escape1(PLW *pw)
{
    short pos_add;

    pl_char_move(pw);
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        if (pw->trans.chr00 != 0) {
            pos_add = pw->trans.chr00;
            pw->trans.chr00 = 0;
            if (pw->chr_dir) {
                pos_add = -pos_add;
            }
            if (pw->dir == 1) {
                pw->disp_pos.xx.w.h -= pos_add;
            } else {
                pw->disp_pos.xx.w.h += pos_add;
            }
        }
        if (pw->trans.chr01 == 0) {
            pw->disp_pos.xx.l += pw->rate_x;
        }
    }
}

/* either fighter is asking for a super's freeze */
#pragma auto_inline on
int special_req_ck(void)
{
    return (player_work[0].pl_special_req | player_work[1].pl_special_req) != 0;
}
#pragma auto_inline reset

/* the computer's attack by the opponent's distance, across and up */
int pl0f_auto_atck(PLW *pw)
{
    static unsigned char auto_atck_tbl[96] = {
        0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 2, 0,
        0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 2, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 2, 0,
        0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 2, 0,
        0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 2, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 2, 0,
    };
    static char pl0f_reach_tbl[40] = {
        21, 22, 23, 11, 8,  1,  2,  3,  12, 12, 19, 0,  7,  7,  8,  5,  12, 13, 13, 20,
        7,  8,  -1, -1, 13, 13, 20, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    };
    short d1;
    short d0;
    unsigned char *ptr;

    d0 = pw->em_target_dist;
    d1 = ABS(pw->disp_pos.yy.w.h - pw->vs_player->disp_pos.yy.w.h);
    d0 += 16;
    if (d0 > 256) {
        return 0;
    }
    if (d1 >= 128) {
        return 0;
    }
    d1 >>= 4;
    d0 >>= 5;
    d1 <<= 2;
    d1 = d1 + d0;
    d1 = pl0f_reach_tbl[d1];
    if (d1 < 0) {
        return 0;
    }
    d1 <<= 2;
    ptr = &auto_atck_tbl[d1];
    pw->atck_status = ptr[0];
    pw->atck_kind = ptr[1];
    pw->atck_level = ptr[2];
    pw->atck_lever = ptr[3] << 8;
    return 1;
}

/* the computer copies the opponent's attack when it is a hit */
int auto_atck_set(PLW *pw)
{
    CODE_TBL *cp;
    PLW *em = pw->vs_player;

    if (pw->routine_0 != 1 || pw->routine_1 != 0 || pw->routine_2 != 5) {
        return 0;
    }
    for (cp = em->code_ptr;; cp++) {
        if (cp->atck_hit) {
            pw->atck_status = em->atck_status;
            pw->atck_kind = em->atck_kind;
            pw->atck_level = em->atck_level;
            pw->atck_lever = em->atck_lever;
            return 1;
        }
        if (cp->seq_type & 0xC0) {
            return 0;
        }
    }
}

/* the fighter is below the ground, by its frame's height */
int land_pos_ck(PLW *pw)
{
    short work;

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 5) {
        work = 0;
    } else {
        work = pw->code_ptr->land_high;
    }
    if (pw->land_pos > pw->disp_pos.yy.w.h + work) {
        return 1;
    }
    return 0;
}

/* land_pos_ck, offs higher */
int land_pos_ck2(PLW *pw, short offs)
{
    short work;

    if (pw->routine_0 == 1 && pw->routine_1 == 0 && pw->routine_2 == 5) {
        work = offs;
    } else {
        work = pw->code_ptr->land_high + offs;
    }
    if (pw->land_pos > pw->disp_pos.yy.w.h + work) {
        return 1;
    }
    return 0;
}

/* the fighter put on the ground */
#pragma auto_inline on
void land_pos_set(PLW *pw)
{
    pw->disp_pos.yy.w.h = pw->land_pos;
    pw->disp_pos.yy.w.l = 0;
}
#pragma auto_inline reset

void pl_rate_clr(PLW *pw)
{
    pw->rate_x = 0;
    pw->rate_gx = 0;
    pw->rate_y = 0;
    pw->rate_gy = 0;
}

void pl_rate_clr_x(PLW *pw)
{
    pw->rate_x = 0;
    pw->rate_gx = 0;
}

/* the speed across turned toward the way the fighter faces */
#pragma auto_inline on
void rate_x_dir(PLW *pw)
{
    if (pw->chr_dir == 0) {
        pw->rate_x = -pw->rate_x;
        pw->rate_gx = -pw->rate_gx;
    }
}

/* the fighter moved by its speed, and the speed by its acceleration */
void pl_rate_add(PLW *pw)
{
    pw->disp_pos.xx.l += pw->rate_x;
    pw->rate_x += pw->rate_gx;
    pw->disp_pos.yy.l += pw->rate_y;
    pw->rate_y += pw->rate_gy;
}
#pragma auto_inline reset

void pl_rate_add_x(PLW *pw)
{
    pw->disp_pos.xx.l += pw->rate_x;
    pw->rate_x += pw->rate_gx;
}

void pl_rate_add_y(PLW *pw)
{
    pw->disp_pos.yy.l += pw->rate_y;
    pw->rate_y += pw->rate_gy;
}

/* pl_rate_add, with the speed across toward the way the fighter faces */
void pl_rate_dir(PLW *pw)
{
    if (pw->chr_dir) {
        pw->disp_pos.xx.l += pw->rate_x;
    } else {
        pw->disp_pos.xx.l -= pw->rate_x;
    }
    pw->rate_x += pw->rate_gx;
    pw->disp_pos.yy.l += pw->rate_y;
    pw->rate_y += pw->rate_gy;
}

/* pl_rate_add_x, toward the way the fighter faces */
void pl_rate_dir_x(PLW *pw)
{
    if (pw->chr_dir) {
        pw->disp_pos.xx.l += pw->rate_x;
    } else {
        pw->disp_pos.xx.l -= pw->rate_x;
    }
    pw->rate_x += pw->rate_gx;
}

/* the recovery of a move: its frames, then standing */
void pl_suki_move(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        pl_to_normal(pw);
    } else {
        pl_char_move(pw);
    }
}

/* the move's end waits on the score */
void score_wait_wait(PLW *pw)
{
    if (pw->trans.seq_type < 0) {
        score_wait_set(pw);
    }
    pl_char_move(pw);
}

/* the score waits on the fighter's move */
#pragma auto_inline on
void score_wait_set(PLW *pw)
{
    if (Sys->akebono_timer == 0) {
        if (pw->pl_id == 0) {
            Sys->score_wait |= 1;
        } else {
            Sys->score_wait |= 2;
        }
    }
}
#pragma auto_inline reset

/* A throw by the effect wp: the opponent is in reach of the attack atck_hit, and can be grabbed. */
int ef_catch_ck(PLW *pw, WORK *wp, int atck_hit)
{
    PLW *em = pw->vs_player;

    if (em->no_catch_cnt || em->muteki_timer || em->muteki_flag || em->ori_muteki_timer || em->catch_flag
        || Sys->game_demo_flag) {
        return 0;
    }
    if (em->routine_0 == 1 && (em->routine_1 == 0 || em->routine_1 == 2)) {
        return ef_nage_hit_ck(pw, em, wp, atck_hit);
    }
    if (em->grd_disable) {
        return ef_nage_hit_ck(pw, em, wp, atck_hit);
    }
    if (em->routine_1 != 1) {
        return 0;
    }
    if (em->damage_r_no != 6) {
        if (pw->oricom_flag == 0) {
            return 0;
        }
        if (em->damage_type == -1) {
            return 0;
        }
    }
    return ef_nage_hit_ck(pw, em, wp, atck_hit);
}

/* jp_nage_range_ck, from the effect wp */
int ef_nage_range_ck(PLW *pw, PLW *em, WORK *wp, int atck_hit, HIT_RANGE *range)
{
    ATCK_TBL *atck_ptr = &pw->atck_tbl_ptr[atck_hit];
    short d0 = atck_ptr->atari_dx;
    short d1 = range->atari_dx;

    if (pw->chr_dir) {
        d0 = -d0;
    }
    if (em->chr_dir) {
        d1 = -d1;
    }
    d0 = d0 + wp->disp_pos.xx.w.h;
    d1 = d1 + em->disp_pos.xx.w.h;
    d1 = d1 - d0;
    if (d1 < 0) {
        d1 = -d1;
    }
    if ((unsigned short)(short)(atck_ptr->atari_lx + range->atari_lx) < (unsigned short)d1) {
        return 0;
    }
    d0 = atck_ptr->atari_dy + wp->disp_pos.yy.w.h;
    d1 = range->atari_dy + em->disp_pos.yy.w.h;
    d0 = d1 - d0;
    if (d0 < 0) {
        d0 = -d0;
    }
    if ((unsigned short)(short)(atck_ptr->atari_ly + range->atari_ly) < (unsigned short)d0) {
        return 0;
    }
    return 1;
}

/* catch_hosei0, from the effect wp */
void ef_catch_hosei0(PLW *pw, WORK *wp)
{
    PLW *em = pw->vs_player;
    CATCH_TBL *catch_ptr;
    short d0;
    short d1;

    catch_ptr = (CATCH_TBL *)(pw->table_bin->bin_hit + ((int *)HIT_BIN_TOP(pw->table_bin, 4))[em->pl_type]);
    catch_ptr += wp->trans.chr00;
    d0 = catch_ptr->add_x;
    d1 = catch_ptr->add_y;

    if (pw->catch_flag == 0) {
        return;
    }
    if (wp->chr_dir) {
        d0 = -d0;
    }
    em->disp_pos.xx.w.h = d0 + wp->disp_pos.xx.w.h;
    em->disp_pos.yy.w.h = d1 + wp->disp_pos.yy.w.h;
    em->chr_dir = wp->chr_dir ^ catch_ptr->dir;
    em->kaiten = catch_ptr->angle << 8;
    em->turnang = em->kaiten & 0x8000;
    if (catch_ptr->prio == 0) {
        em->pl_catch_prio = 0;
    } else {
        em->pl_catch_prio = 1;
    }
    catch_char_set(em, catch_ptr->chrno);
}

/* the effect wp's frames, from the fighter's table 3 */
void ef_char_set2(WORK *wp, PLW *pw, int tblno)
{
    ef_char_set(wp, TBL_BIN_TOP(pw->table_bin, 3), tblno);
}
