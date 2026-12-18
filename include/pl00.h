/* Ryu's routines that the shared player code calls through its tables. */
#ifndef PL00_H
#define PL00_H

#include "player.h"

void pl00_nage2(PLW *pw);
void pl00_nage1(PLW *pw);
void pl00_nage0(PLW *pw);
void pl00_nage(PLW *pw);
void pl00_spa7(PLW *pw);
void pl00_spa6(PLW *pw);
void pl00_spa4(PLW *pw);
void pl00_spa3(PLW *pw);
void pl00_spa2(PLW *pw);
void pl00_spa1(PLW *pw);
void pl00_spa0(PLW *pw);
void pl00_spa(PLW *pw);
void pl00_sp80(PLW *pw);
void pl00_sp8(PLW *pw);
void pl00_sp73(PLW *pw);
void pl00_sp72(PLW *pw);
void pl00_sp71(PLW *pw);
void pl00_sp70(PLW *pw);
void pl00_sp7(PLW *pw);
void pl00_sp60(PLW *pw);
void pl00_sp6(PLW *pw);
void pl00_sp55(PLW *pw);
void pl00_sp54(PLW *pw);
void pl00_sp53(PLW *pw);
void pl00_sp52(PLW *pw);
void pl00_sp51(PLW *pw);
void pl00_sp50(PLW *pw);
void pl00_sp5(PLW *pw);
void pl00_sp43(PLW *pw);
void pl00_sp42(PLW *pw);
void pl00_sp41(PLW *pw);
void pl00_sp40(PLW *pw);
void pl00_sp4(PLW *pw);
void pl00_sp33(PLW *pw);
void pl00_sp32(PLW *pw);
void pl00_sp31(PLW *pw);
void pl00_sp30(PLW *pw);
void pl00_sp3(PLW *pw);
void pl00_sp23(PLW *pw);
void pl00_sp22(PLW *pw);
void pl00_sp21(PLW *pw);
void pl00_sp20(PLW *pw);
void pl00_sp2(PLW *pw);
void pl00_sp11(PLW *pw);
void pl00_sp10(PLW *pw);
void pl00_sp1(PLW *pw);
void pl00_sp03(PLW *pw);
void pl00_sp02(PLW *pw);
void pl00_sp01(PLW *pw);
void pl00_sp00(PLW *pw);
void pl00_sp0(PLW *pw);
void pl00_special(PLW *pw);
void em00_special(PLW *pw);
int em00_special_ck(PLW *pw);
void pl00_special_ck(PLW *pw);
void pl00_jatck_set(PLW *pw);
void pl00_sit_k00(PLW *pw);
void pl00_sit_p00(PLW *pw);
void pl00_nml_k03(PLW *pw);
void pl00_nml_k02(PLW *pw);
void pl00_nml_k00(PLW *pw);
void pl00_nml_p03(PLW *pw);
void pl00_nml_p02(PLW *pw);
void pl00_nml_p00(PLW *pw);
void pl00_atck(PLW *pw);
void pl00_appear(PLW *pw);
void pl00_win3(PLW *pw);
void pl00_win2(PLW *pw);
void pl00_win1(PLW *pw);
void pl00_win0(PLW *pw);
void pl00_win(PLW *pw);
void pl00_init(void);

#endif
