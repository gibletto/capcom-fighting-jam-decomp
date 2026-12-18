/* The computer's checks: whether to guard, and when to jump in with an attack. */
#include "player.h"
#include "system.h"
#include "pldef.h"
#include "enemy.h"
#include "emsub1.h"
#include "o_sub2.h"
#include <stdlib.h>

int em_jatck_ck(PLW *pw)
{
    short d0;
    short d1;

    if (pw->em_nage_req && pw->disp_pos.yy.w.h + pw->land_pos < 32) {
        return 0;
    }
    if (pw->em_read_buff2 & 0x1800) {
        switch (pw->em_read_buff4 & 3) {
        case 0:
        case 1:
            if (pw->em_target_dist > pw->em_read_buff6) {
                break;
            }
            if (em_special_set(pw)) {
                return 1;
            }
            break;
        case 2:
            pw->em_timer--;
            if (pw->em_timer <= 0) {
                pw->em_timer = 0;
                if (em_special_set(pw)) {
                    return 1;
                }
            }
            break;
        case 3:
            if (pw->em_target_dist > pw->em_read_buff6 >> 8) {
                break;
            }
            d0 = pw->em_read_buff6 & 0xFF;
            d1 = pw->disp_pos.yy.w.h - pw->vs_player->disp_pos.yy.w.h;
            d1 += d0;
            d0 += d0;
            if (abs(d0) >= abs(d1) && em_special_set(pw)) {
                return 1;
            }
            break;
        }
    } else {
        switch (pw->em_read_buff4 & 3) {
        case 0:
        case 1:
            if (pw->em_target_dist <= pw->em_read_buff6) {
                pl_jatck_set(pw);
                return 1;
            }
            return 0;
        case 2:
            if (pw->em_timer == 0) {
                pl_jatck_set(pw);
                return 1;
            }
            pw->em_timer--;
            return 0;
        case 3:
            if (pw->em_target_dist > pw->em_read_buff6 >> 8) {
                return 0;
            }
            d0 = pw->em_read_buff6 & 0xFF;
            d1 = pw->disp_pos.yy.w.h - pw->vs_player->disp_pos.yy.w.h;
            d1 += d0;
            d0 += d0;
            if (abs(d0) < abs(d1)) {
                return 0;
            }
            pl_jatck_set(pw);
            return 1;
        }
    }
    return 0;
}

int em_guard_ck(PLW *pw)
{
    PLW *em;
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
    em = pw->vs_player;
    if (pw->jump_flag == 0) {
        for (work = Hitck_chain_top[0]; work; work = work->work_next) {
            if (work->master_add == (HITW *)em
                && work->in_screen
                && work->be_flag == 1
                && work->no_hit_flag == 0
                && em->atari_flag == work->atari_flag
                && work->code_ptr->atck_hit) {
                return 1;
            }
        }
    }
    return em_guard_sub(pw);
}

int em_guard_sub(PLW *pw)
{
    PLW *em = pw->vs_player;

    if (pw->jump_flag && em->jump_flag == 0) {
        return 0;
    }
    if (em->pl_guard_req) {
        return 1;
    }
    if (em->zip_adrs->zip3 < 0) {
        return 0;
    }
    if (em->pl_atck_flag) {
        if (em->pl_atck_flag != 0 && em->zip_adrs->zip3 >= 0) {
            return !em->pl_rensya_flag;
        }
    }
    return 0;
}

void em_guard_set(PLW *pw)
{
    PLW *em = pw->vs_player;
    short work = 0;

    if (em->jump_flag == 0) {
        if (em->sit_grd_req) {
            work = 1;
        } else if (em->pl_stand_flag) {
            work = 1;
        }
    }
    if (work) {
        pw->pl_stand_flag = 1;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 6;
        pw->routine_3 = 2;
        pl_char_set(pw, 0, 0x18);
    } else {
        pw->pl_stand_flag = 0;
        pw->routine_0 = 1;
        pw->routine_1 = 0;
        pw->routine_2 = 6;
        pw->routine_3 = 0;
        pl_char_set(pw, 0, 0x15);
    }
}

int em_delta_ck(PLW *pw)
{
    if (pw->em_read_buff4 & 0x80
        && pl_delta_tbl[pw->pl_type] == 1
        && pw->disp_pos.yy.w.h > pw->land_pos + 32
        && pw->dir
        && pw->pl_kabe_flag != 0) {
        if (pw->rate_x > 0) {
            if (pw->pl_kabe_flag == 2) {
                return 1;
            }
        } else if (pw->rate_x < 0) {
            if (pw->pl_kabe_flag == 1) {
                return 1;
            }
        }
    }
    return 0;
}
