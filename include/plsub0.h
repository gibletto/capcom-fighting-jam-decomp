/* The command checks: reading the stick and buttons for special moves. */
#ifndef PLSUB0_H
#define PLSUB0_H

#include "player.h"

int cmd_start_check(PLW *pw);
int rapid_k_check(PLW *pw, COM_WORK *cw);
int chg_1318k_check(PLW *pw, COM_WORK *cw);
int chg_4646k_check(PLW *pw, COM_WORK *cw);
int chg_4646p_check(PLW *pw, COM_WORK *cw);
int chg_28k_check(PLW *pw, COM_WORK *cw);
int chg_28p_check(PLW *pw, COM_WORK *cw);
int chg_46k_check(PLW *pw, COM_WORK *cw);
int chg_46p_check(PLW *pw, COM_WORK *cw);
int round1_k_check(PLW *pw, COM_WORK *cw);
int round2_p_check(PLW *pw, COM_WORK *cw);
int round1_p_check(PLW *pw, COM_WORK *cw);
int cmd_632163214p_check(PLW *pw, COM_WORK *cw);
int cmd_6321463214k_check(PLW *pw, COM_WORK *cw);
int cmd_23623p_check(PLW *pw, COM_WORK *cw);
int cmd_236236k_check(PLW *pw, COM_WORK *cw);
int cmd_236236p_check(PLW *pw, COM_WORK *cw);
int cmd_23623k_check(PLW *pw, COM_WORK *cw);
int cmd_214214k_check(PLW *pw, COM_WORK *cw);
int cmd_214214p_check(PLW *pw, COM_WORK *cw);
int cmd_412k_check(PLW *pw, COM_WORK *cw);
int cmd_412p_check(PLW *pw, COM_WORK *cw);
int cmd_214k_check(PLW *pw, COM_WORK *cw);
int cmd_214p_check(PLW *pw, COM_WORK *cw);
int cmd_421k_check(PLW *pw, COM_WORK *cw);
int cmd_421p_check(PLW *pw, COM_WORK *cw);
int cmd_623k_check(PLW *pw, COM_WORK *cw);
int cmd_263k_check(PLW *pw, COM_WORK *cw);
int cmd_46p_check(PLW *pw, COM_WORK *cw);
int cmd_263p_check(PLW *pw, COM_WORK *cw);
int cmd_623p_check(PLW *pw, COM_WORK *cw);
int cmd_63214p_check(PLW *pw, COM_WORK *cw);
int cmd_41236k_check(PLW *pw, COM_WORK *cw);
int cmd_41236p_check(PLW *pw, COM_WORK *cw);
int cmd_2369k_check(PLW *pw, COM_WORK *cw);
int cmd_632146k_check(PLW *pw, COM_WORK *cw);
int cmd_632146p_check(PLW *pw, COM_WORK *cw);
int cmd_63214k_check(PLW *pw, COM_WORK *cw);
int cmd_236k_check(PLW *pw, COM_WORK *cw);
int cmd_896p_check(PLW *pw, COM_WORK *cw);
int cmd_684p_check(PLW *pw, COM_WORK *cw);
int cmd_236p_check(PLW *pw, COM_WORK *cw);
int cmd_22k_check(PLW *pw, COM_WORK *cw);
int cmd_22p_check(PLW *pw, COM_WORK *cw);
int cmd_gc_r_check(PLW *pw);
int cmd_gc_check(PLW *pw);
int cmd_HH_check(PLW *pw);
int cmd_MM_check(PLW *pw);
int cmd_LL_check(PLW *pw);
int cmd_KKK_check(PLW *pw);
int cmd_PPP_check(PLW *pw);
int cmd_KK_check(PLW *pw);
int cmd_PP_check(PLW *pw);
int btn_ea2db_check(PLW *pw, COM_WORK *cw);
int btn_ab6ee_check(PLW *pw, COM_WORK *cw);
int btn_aa6dc_check(PLW *pw, COM_WORK *cw);
int sjump_check(PLW *pw);
int bdash_check(PLW *pw);
int fdash_check(PLW *pw);

#endif
