/* Sound and voice requests. */
#ifndef Q_SOUND_H
#define Q_SOUND_H

#include "player.h"

void wk_chr_tbl_sd(WORK *pw, unsigned short code);
void pl_chr_tbl_sd(PLW *pw, unsigned short code);
void pl_hit_tbl_sd(PLW *pw, char code);
void pl_all_stop(PLW *pw);
void pl_dm_stop(PLW *pw);
void pl_sd_stop(PLW *pw);
void pl_vc_stop(PLW *pw);
void pl_n_max_sd(PLW *pw);
void pl_block_sd(PLW *pw);
void pl_counter_sd(PLW *pw); /* emptied in this build; its callers still pass the fighter */
void pl_no_hit_sd(PLW *pw);
void pl_sp1_hit_sd(PLW *pw);
void pl_sp0_hit_sd(PLW *pw);
void pl_shell_hit_sd(PLW *pw);
void pl_smoke_sd(PLW *pw);
void pl_sting_sd(PLW *pw);
void pl_nuke_sd(PLW *pw);
void pl_setoff_sd(HITW *wp);
unsigned int pl_speech(PLW *pw, int n);
void pl_down_vc(PLW *pw);
void pl_adv_vc(PLW *pw);
void pl_block_vc(PLW *pw);
void pl_gauge_max_sd(PLW *pw);
void pl_suka_vc(PLW *pw);
void pl_escape_vc(PLW *pw);
void pl_kiai_vc(PLW *pw);
void pl_kiai_off_sd(PLW *pw);
void pl_piyo_stop(PLW *pw);
void pl_piyo_sd(PLW *pw);
void pl_catch_sd(PLW *pw);
void pl_crash_sd(PLW *pw);
void pl_u_guard_sd(PLW *pw);
void pl_guard_sd(PLW *pw);
void pl_spin_sd(PLW *pw);
void pl_trijump_sd(PLW *pw);
void pl_land_sd(PLW *pw);
void pl_jump_sd(PLW *pw);
void pl_bstepe_sd(PLW *pw);
void pl_bstep_sd(PLW *pw);
void pl_rune_sd(PLW *pw);
void pl_fstepe_sd(PLW *pw);
void pl_fstep_sd(PLW *pw);
void pl_down4_sd(PLW *pw);
void pl_down3_sd(PLW *pw);
void pl_down2_sd(PLW *pw);
void pl_down1_sd(PLW *pw);
void pl_bone_sd(PLW *pw);
void pl_bite_sd(PLW *pw);
void pl_tight_sd(PLW *pw);
void pl_elec_sd(PLW *pw);
void pl_fire_sd(PLW *pw);
void pl_explose_sd(PLW *pw);
void pl_blade2_sd(PLW *pw);
void pl_blade1_sd(PLW *pw);
void pl_blade0_sd(PLW *pw);
void pl_kick2_sd(PLW *pw);
void pl_kick1_sd(PLW *pw);
void pl_kick0_sd(PLW *pw);
void pl_punch2_sd(PLW *pw);
void pl_punch1_sd(PLW *pw);
void pl_punch0_sd(PLW *pw);
void pl_dm1_sd(PLW *pw);
void pl_dm0_sd(PLW *pw);
void pl_die1_sd(PLW *pw);
#ifndef TARGET_PS2
/* not in CFE: the name is descriptive */
void CpSnd_system_sd_Req(int type);
#endif
void CreditSd(int type);
void CpSnd_na_vo_Req(unsigned char code, int pos);
void CpSnd_cm_sd_Req(unsigned char code, int pos);
void CpSnd_wk_vo_Req(WORK *pw, unsigned char code);
void CpSnd_pl_vo_Req(PLW *pw, unsigned char code);
void CpSnd_cm_vo_Req(PLW *pw, unsigned char code);
void CpSnd_stream_play(unsigned char music_no);
void CpSnd_pause_Req(unsigned char code, int pos);
void CpSnd_pause_off(void);
#ifdef TARGET_PS2
void CpSnd_pause_on(void);
#endif

#endif
