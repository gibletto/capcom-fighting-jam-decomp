/* The fighters' common effects: hit sparks, dust, super flashes. */
#ifndef EFT_H
#define EFT_H

#include "player.h"

void ef_ing_akebono_set(void);
void eft_sp_slhit_set(PLW *plw, short x, short y);
void ef_smoke_dash_set(PLW *plw, unsigned char dir);
void ef_piyo_set(PLW *plw);
void ef_back_dust_set(PLW *plw);
void ef_spstart_set(PLW *plw, short x, short y);
void ef_spcomWZD_set(PLW *plw, short x, short y);
void ef_psp_hit_set(PLW *plw, short x, short y);
void eft_sp_hit_set(PLW *plw, short x, short y);
void ef_sp_gr_hit_set(PLW *plw, short x, short y);
void pl_oricom_ef(PLW *plw, short x, short y);
void ef_spcomING_set(PLW *plw, short x, short y);
void ef_spcomSF3_set(PLW *plw, short x, short y);
void ef_spcomSF2_set(PLW *plw, short x, short y);
void ef_spcomSFZ_set(PLW *plw, short x, short y);
void pl_spcom_ef2(PLW *plw, short x, short y);
void pl_spcom_ef(PLW *plw, short x, short y);
void ef_lvup_set(PLW *plw);
void ef_vesex_set(PLW *plw, short x, short y, short exflag);
void ef_sp33_set(PLW *plw, short x, short y);
void ef_gcancel_set(PLW *plw);
void ef_pslhit_set(PLW *plw, short x, short y, unsigned char type);
void ef_pslhith_set(PLW *plw, short x, short y);
void ef_pslhitm_set(PLW *plw, short x, short y);
void ef_pslhitl_set(PLW *plw, short x, short y);
void eft_slhit_set(PLW *plw, short x, short y);
void ef_aguard_set(PLW *plw, short x, short y);
void ef_gr_set(PLW *plw, short x, short y);
void ef_gr_hit_set(PLW *plw, short x, short y);
void ef_nagenuke_set(PLW *plw, short x, short y);
void ef_blocking_set(PLW *plw, short x, short y);
void ef_guard_set(PLW *plw);
void a_grd_set(PLW *plw);
void ef_fire_set(PLW *plw, int type);
void ef_phit_set(PLW *plw, short x, short y);
void ef_hit_set(PLW *plw);

#endif
