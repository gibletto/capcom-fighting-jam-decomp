/* q_sound: the requests for sounds: the fighters' own voices and the shared sounds, panned to where they stand,
   the menus' sounds, the coin's and the music's. */
#include "cs_menu.h"
#include "player.h"
#include "system.h"
#include "camera.h"
#include "sysdemo.h"
#include "o_sub0.h"
#include "sound.h"
#include "snd_Tbl.h"
#include "q_sound.h"

#pragma inline_depth(4)

/* a character that lands and falls heavily */
static const unsigned char Cos_Player_tbl[PL_MAX] = {
    1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1,
    0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};

/* Where x stands on the screen, 0 to 383; the requests pan to a sixteenth of it. */
static inline unsigned short get_2d_pan(short x)
{
    short pan;

    pan = x - (cam_w[0].pos.x * 384.0f / 640.0f - 192.0f);
    if (pan < 0) {
        pan = 0;
    }
    if (pan > 383) {
        pan = 383;
    }
    return pan;
}

#ifdef TARGET_PS2
/* The pause's start: the sound effects silenced, the music paused. */
void CpSnd_pause_on(void)
{
    sdVolumePause(0);
    sdStreamPauseN(1);
}

/* The pause's end: the sound effects back at the option's volume, the music on. */
void CpSnd_pause_off(void)
{
    sdVolumePause(se_vol_tbl[Sys->se_volume]);
    sdStreamPauseN(0);
}

void CpSnd_pause_Req(unsigned char code, int pos)
{
    sdRequestCom(4, code, pos, 0);
}
#else
void CpSnd_pause_off(void)
{
}

void CpSnd_pause_Req(unsigned char code, int pos)
{
}
#endif

/* The music's stream, when the music is on. */
void CpSnd_stream_play(unsigned char music_no)
{
    if (CS_Option_Work.bgm_on) {
        sdStreamStartN(music_no);
    }
}

/* A shared sound, from where the fighter stands (inlined throughout). */
#pragma auto_inline on
void CpSnd_cm_vo_Req(PLW *pw, unsigned char code)
{
    int pan;

    if (CS_Option_Work.se_on) {
        pan = get_2d_pan(pw->disp_pos.xx.w.h);
        sdRequestCom(0, code, pan / 24 & 15, pw->pl_id);
    }
}
#pragma auto_inline reset

/* The fighter's own sound, from where it stands (inlined throughout). */
#pragma auto_inline on
void CpSnd_pl_vo_Req(PLW *pw, unsigned char code)
{
    int pan;

    if (CS_Option_Work.se_on) {
        pan = get_2d_pan(pw->disp_pos.xx.w.h);
        sdRequestCom(pw->pl_id + 2, code, pan / 24 & 15, pw->pl_id);
    }
}
#pragma auto_inline reset

/* The sound of an effect's fighter, from where the effect is (inlined in wk_chr_tbl_sd). */
#pragma auto_inline on
void CpSnd_wk_vo_Req(WORK *pw, unsigned char code)
{
    int pan;

    if (CS_Option_Work.se_on) {
        pan = get_2d_pan(pw->disp_pos.xx.w.h);
        sdRequestCom(pw->pl_no + 2, code, pan / 24 & 15, pw->pl_no);
    }
}
#pragma auto_inline reset

/* A shared sound, from where an effect is. */
static inline void CpSnd_cw_vo_Req(WORK *wk, unsigned char code)
{
    int pan;

    if (CS_Option_Work.se_on) {
        pan = get_2d_pan(wk->disp_pos.xx.w.h);
        sdRequestCom(0, code, pan / 24 & 15, wk->pl_no);
    }
}

/* A shared sound, from pan pos (inlined in pl_gauge_max_sd). */
#pragma auto_inline on
void CpSnd_cm_sd_Req(unsigned char code, int pos)
{
    if (CS_Option_Work.se_on) {
        sdRequestCom(0, code, pos, 0);
    }
}
#pragma auto_inline reset

/* A narrator's line, from pan pos. */
void CpSnd_na_vo_Req(unsigned char code, int pos)
{
    if (CS_Option_Work.se_on) {
        sdRequestCom(0, code, pos, 0);
    }
}

/* The coin's sound: the first credit's, or another's. */
void CreditSd(int type)
{
    if (CS_Option_Work.se_on) {
        if (!type) {
            sdRequestCom(4, 0, 8, 0);
        } else {
            sdRequestCom(4, 2, 8, 0);
        }
    }
}

#ifndef TARGET_PS2
/* Shared sound 0xF0, 0xF1 or 0xF2, from the middle. */
void CpSnd_system_sd_Req(int type)
{
    if (CS_Option_Work.se_on) {
        switch (type) {
        case 0:
            sdRequestCom(0, 0xF0, 8, 0);
            break;
        case 1:
            sdRequestCom(0, 0xF1, 8, 0);
            break;
        case 2:
            sdRequestCom(0, 0xF2, 8, 0);
            break;
        }
    }
}
#endif

/* Its sounds stopped, once, as it is beaten. */
void pl_die1_sd(PLW *pw)
{
    if (!pw->pl_dead_vc) {
        pl_all_stop(pw);
        pw->pl_dead_vc = 1;
    }
}

/* While it still lives, a voice of pain, now and then after its sounds are stopped. */
void pl_dm0_sd(PLW *pw)
{
    if (pw->damage_new >= 0) {
        if (!(Rnd() & 3)) {
            pl_all_stop(pw);
        }
        CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 1);
    }
}

/* Now and then its sounds stopped and a voice of pain, more often the stronger the hit. */
void pl_dm1_sd(PLW *pw)
{
    static char damage_level_tbl[32] = {
        0, 1, 2, 0, 1, 2, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    };

    if (hit_keeper[pw->pl_id]->sound_No >= 0 && pw->damage_new >= 0) {
        switch (damage_level_tbl[hit_keeper[pw->pl_id]->sound_No]) {
        case 0:
            if (!(Rnd() & 3)) {
                pl_all_stop(pw);
                CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 1);
            }
            break;
        case 1:
            if (!(Rnd() & 3)) {
                pl_all_stop(pw);
                CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 2);
            }
            break;
        case 2:
            if (!(Rnd() & 1)) {
                pl_all_stop(pw);
                CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 2);
            }
            break;
        }
    }
}

/* A hit's sound, after its sounds are stopped; another once it is beaten. */
void pl_punch0_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 0);
    } else {
        CpSnd_cm_vo_Req(pw, 0xD0);
    }
}

void pl_punch1_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 1);
    } else {
        CpSnd_cm_vo_Req(pw, 0xD1);
    }
}

void pl_punch2_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 2);
    } else {
        CpSnd_cm_vo_Req(pw, 0xD2);
    }
}

void pl_kick0_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 4);
    } else {
        CpSnd_cm_vo_Req(pw, 0xD4);
    }
}

void pl_kick1_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 5);
    } else {
        CpSnd_cm_vo_Req(pw, 0xD5);
    }
}

void pl_kick2_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 6);
    } else {
        CpSnd_cm_vo_Req(pw, 0xD6);
    }
}

/* A blade's hit when the opponent holds one, a punch's when not. */
void pl_blade0_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (pw->vs_player->blade_use) {
        if (!pw->pl_dead_vc) {
            CpSnd_cm_vo_Req(pw, 8);
        } else {
            CpSnd_cm_vo_Req(pw, 0xD8);
        }
    } else {
        pl_punch0_sd(pw);
    }
}

void pl_blade1_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (pw->vs_player->blade_use) {
        if (!pw->pl_dead_vc) {
            CpSnd_cm_vo_Req(pw, 9);
        } else {
            CpSnd_cm_vo_Req(pw, 0xD9);
        }
    } else {
        pl_punch1_sd(pw);
    }
}

void pl_blade2_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (pw->vs_player->blade_use) {
        if (!pw->pl_dead_vc) {
            CpSnd_cm_vo_Req(pw, 10);
        } else {
            CpSnd_cm_vo_Req(pw, 0xDA);
        }
    } else {
        pl_punch2_sd(pw);
    }
}

/* A hit's sound, after its sounds are stopped; another once it is beaten. */
void pl_explose_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 16);
    } else {
        CpSnd_cm_vo_Req(pw, 0xE0);
    }
}

void pl_fire_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 17);
    } else {
        CpSnd_cm_vo_Req(pw, 0xE1);
    }
}

void pl_elec_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 18);
    } else {
        CpSnd_cm_vo_Req(pw, 0xE2);
    }
}

void pl_tight_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 19);
    } else {
        CpSnd_cm_vo_Req(pw, 0xE3);
    }
}

void pl_bite_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 20);
    } else {
        CpSnd_cm_vo_Req(pw, 0xE4);
    }
}

void pl_bone_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (!pw->pl_dead_vc) {
        CpSnd_cm_vo_Req(pw, 21);
    } else {
        CpSnd_cm_vo_Req(pw, 0xE5);
    }
}

/* Shared sounds: falls, steps and dashes. */
void pl_down1_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 50);
}

void pl_down2_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 51);
}

void pl_down3_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 52);
}

void pl_down4_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 53);
}

void pl_fstep_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 62);
}

void pl_fstepe_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 54);
}

void pl_rune_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 75);
}

void pl_bstep_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 63);
}

void pl_bstepe_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 55);
}

/* The jump's sound, by the character's weight and whether it is a super jump. */
void pl_jump_sd(PLW *pw)
{
    unsigned char code;

    if (Cos_Player_tbl[pw->pl_type]) {
        code = pw->sjump_flag == 1 ? 60 : 58;
        CpSnd_cm_vo_Req(pw, code);
    } else {
        code = pw->sjump_flag == 1 ? 61 : 59;
        CpSnd_cm_vo_Req(pw, code);
    }
}

/* The landing's sound. */
void pl_land_sd(PLW *pw)
{
    unsigned char code;

    code = pw->sjump_flag == 1 ? 65 : 64;
    CpSnd_cm_vo_Req(pw, code);
}

void pl_trijump_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 49);
}

/* The fall's sound, by the character's weight. */
void pl_spin_sd(PLW *pw)
{
    unsigned char code;

    code = Cos_Player_tbl[pw->pl_type] ? 56 : 57;
    CpSnd_cm_vo_Req(pw, code);
}

/* A guard's sound; Urien's is his own. */
void pl_guard_sd(PLW *pw)
{
    pl_all_stop(pw);
    if (pw->pl_type == PL_URIEN) {
        CpSnd_pl_vo_Req(pw, 40);
    } else {
        CpSnd_cm_vo_Req(pw, 44);
    }
}

/* A guard's sound from below. */
void pl_u_guard_sd(PLW *pw)
{
    pl_all_stop(pw);
    CpSnd_cm_vo_Req(pw, 200);
}

/* A shared sound, and its own sound 5. */
void pl_crash_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 68);
    CpSnd_pl_vo_Req(pw, 5);
}

/* The grabbed opponent's sounds stopped, and the grab's sound. */
void pl_catch_sd(PLW *pw)
{
    pl_piyo_stop(pw->vs_player);
    pl_all_stop(pw->vs_player);
    CpSnd_cm_vo_Req(pw, 43);
}

/* The stun's sound, by the groove. */
void pl_piyo_sd(PLW *pw)
{
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
    case GAUGE(1):
    case GAUGE(2):
    case GAUGE(3):
    case GAUGE(4):
    case GAUGE(5):
        CpSnd_cm_vo_Req(pw, 69);
        break;
    case GAUGE(-1):
        CpSnd_cm_vo_Req(pw, 70);
        break;
    }
}

/* Its sounds stopped, out of a stun (inlined throughout). */
#pragma auto_inline on
void pl_piyo_stop(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 79);
}
#pragma auto_inline reset

void pl_kiai_off_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 67);
}

void pl_kiai_vc(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 15);
}

void pl_escape_vc(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 6);
    CpSnd_cm_vo_Req(pw, 63);
}

void pl_suka_vc(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 14);
}

/* A full gauge's sound, from the middle, by side and groove; none in the demo. */
void pl_gauge_max_sd(PLW *pw)
{
    if (Sys->game_status == PLAY_DEMO) {
        return;
    }
    switch (GAUGE(pw->gauge_type)) {
    case GAUGE(0):
    case GAUGE(1):
    case GAUGE(2):
    case GAUGE(3):
    case GAUGE(4):
    case GAUGE(5):
        CpSnd_cm_sd_Req(pw->pl_id + 112, 8);
        break;
    case GAUGE(-1):
        CpSnd_cm_sd_Req(pw->pl_id + 114, 8);
        break;
    }
}

/* The character's own sounds. */
void pl_block_vc(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 65);
}

void pl_adv_vc(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 66);
}

void pl_down_vc(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 68);
}

/* Voice n of the character: its sound, and the frames it lasts; 0 for none (inlined in pl_chr_tbl_sd). */
#pragma auto_inline on
unsigned int pl_speech(PLW *pw, int n)
{
    unsigned short *tbl;
    unsigned char no;

    tbl = Player_words[pw->pl_type];
    if ((short)tbl[n * 2] == -1) {
        return 0;
    }
    no = tbl[n * 2];
    if ((char)no == -1) {
        return 0;
    }
    CpSnd_pl_vo_Req(pw, no);
    return tbl[n * 2 + 1];
}
#pragma auto_inline reset

/* A shot's sound, from where it is. */
void pl_setoff_sd(HITW *wp)
{
    int pan;

    if (CS_Option_Work.se_on) {
        pan = get_2d_pan(wp->disp_pos.xx.w.h);
        sdRequestCom(0, 42, pan / 24 & 15, wp->pl_no);
    }
}

/* A shared sound, and both fighters' sound 5. */
void pl_nuke_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 41);
    CpSnd_pl_vo_Req(pw, 5);
    CpSnd_pl_vo_Req(pw->vs_player, 5);
}

/* Shared sounds. */
void pl_sting_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 12);
}

void pl_smoke_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 26);
}

void pl_shell_hit_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 22);
}

void pl_sp0_hit_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 23);
}

void pl_sp1_hit_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 24);
}

void pl_no_hit_sd(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 54);
    CpSnd_cm_vo_Req(pw, 25);
}

void pl_counter_sd(PLW *pw)
{
}

void pl_block_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 73);
}

void pl_n_max_sd(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 74);
}

/* The character's own sounds. */
void pl_vc_stop(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 52);
}

void pl_sd_stop(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 53);
}

void pl_dm_stop(PLW *pw)
{
    CpSnd_pl_vo_Req(pw, 71);
}

/* Its sounds stopped (inlined throughout). */
#pragma auto_inline on
void pl_all_stop(PLW *pw)
{
    CpSnd_cm_vo_Req(pw, 79);
}
#pragma auto_inline reset

/* The sound of the hit that struck the fighter, by its kind; -1 for none. */
void pl_hit_tbl_sd(PLW *pw, char code)
{
    static void (*hit_sd_tbl[26])(PLW *) = {
        pl_punch0_sd, pl_punch1_sd,  pl_punch2_sd,    pl_kick0_sd,   pl_kick1_sd,
        pl_kick2_sd,  pl_blade0_sd,  pl_blade1_sd,    pl_blade2_sd,  pl_catch_sd,
        pl_guard_sd,  pl_punch0_sd,  pl_bone_sd,      pl_tight_sd,   pl_elec_sd,
        pl_down3_sd,  pl_crash_sd,   pl_explose_sd,   pl_fire_sd,    pl_bite_sd,
        pl_down4_sd,  pl_sting_sd,   pl_shell_hit_sd, pl_sp0_hit_sd, pl_sp1_hit_sd,
        pl_no_hit_sd,
    };

    if (code != -1) {
        hit_sd_tbl[code](pw);
    }
}

/* An animation frame's sound, the low byte, by the kind in the top four bits: a shared one (0x1000), with now and
   then a voice for some characters, the character's own (0x3000), or one of its voices (0xF000). */
void pl_chr_tbl_sd(PLW *pw, unsigned short code)
{
    if ((code & 0xF000) == 0x1000) {
        CpSnd_cm_vo_Req(pw, code & 0xFF);
        if (pw->pl_type == PL_RYU || pw->pl_type == PL_GUILE || pw->pl_type == PL_ZANGIEF || pw->pl_type == PL_BISON
            || pw->pl_type == PL_SAKURA || pw->pl_type == PL_HYDRON || pw->pl_type == PL_YUN
            || pw->pl_type == PL_SHIN_GOUKI) {
            if ((code & 0xF00) == 0x100) {
                if (!(Rnd() & 3)) {
                    CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 8);
                }
            } else if ((code & 0xF00) == 0x200) {
                if (!(Rnd() & 3)) {
                    CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 9);
                }
            } else if ((code & 0xF00) == 0x300) {
                if (!(Rnd() & 1)) {
                    CpSnd_pl_vo_Req(pw, (Rnd() & 1) + 9);
                }
            }
        }
    } else if ((code & 0xF000) == 0x3000) {
        CpSnd_pl_vo_Req(pw, code & 0xFF);
    } else if ((code & 0xF000) == 0xF000) {
        pl_speech(pw, code & 0xFF);
    }
}

/* An effect's animation frame's sound, the low byte: a shared one (0x1000), or its fighter's own (0x3000). */
void wk_chr_tbl_sd(WORK *pw, unsigned short code)
{
    if ((code & 0xF000) == 0x1000) {
        CpSnd_cw_vo_Req(pw, code & 0xFF);
    } else if ((code & 0xF000) == 0x3000) {
        CpSnd_wk_vo_Req(pw, code & 0xFF);
    }
}
