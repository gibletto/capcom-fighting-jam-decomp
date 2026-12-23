/*
 * host_fight.c  The fight's state as the game keeps it (player_work, Sys), for a front end's OSC and a netplay match's
 * report: plain numbers in HOST_FIGHT, read after a frame
 */

#include "decomp.h"
#include "host.h"
#include "player.h"
#include "system.h"

int host_fight(HOST_FIGHT *f)
{
    int i;

    if (Sys == NULL || !player_work[0].be_flag || !player_work[1].be_flag) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        const PLW *pw = &player_work[i];
        HOST_FIGHTER *w = &f->pl[i];

        w->pl_type = pw->pl_type;
        w->vital = pw->damage_new;
        w->vital_max = pw->damage_max;
        w->super = pw->sp_gauge;
        w->stun = pw->pl_piyo_pnt;
        w->stun_max = pw->pl_piyo_max;
        w->rounds = pw->round_win_cnt;
        w->dead = pw->pl_dead_vc != 0;
        w->in = pw->be_flag != 0;
        w->cpu = pw->pl_enemy_flag != 0;
        w->team[0] = pw->keep_pl_type[0];
        w->team[1] = pw->keep_pl_type[1];
        w->team_n = pw->keep_pl_type[1] >= 0 ? 2 : 1;
        w->order = pw->pl_type != pw->keep_pl_type[0];
        w->combo = player_work[i ^ 1].dm_dm_cnt;
        w->finish = pw->finish_kind;
    }
    f->round_time = Sys->round_timer0;
    f->round_no = Sys->round;
    f->winner = Sys->round_clr_flag ? Sys->win_player : -1;
    f->time_over = Sys->time_over_flag != 0;
    f->training = Sys->training != 0;
    f->versus = Sys->vs_flag != 0 && Sys->cs_mode_flag != HOME_TRAINING;
    f->rounds_each = Sys->battle_type == 1 ? Sys->round_mode : 0;
    f->decided = Sys->round_clr_flag != 0;
    f->end = Sys->ko_status;
    f->won = Sys->stage_clr_flag & 3;
    return 1;
}

const unsigned char *host_steps(void)
{
    return (const unsigned char *)Sys;
}
