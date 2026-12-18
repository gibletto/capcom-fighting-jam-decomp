/* The fighters' sprites from their motion data, and their palette animations. */
#ifndef MTRANS_H
#define MTRANS_H

#include "sysdemo.h"

void flMeltTransInitialize(PL_MT_WORK *mt);
void flMeltTransTerminate(void);
void flMeltTransChangeData(); /* takes mt only, though load_tex_player also passes the motion's bin */
void flMeltTransUpdate(); /* takes nothing, though draw_game passes each player's pl_mt */
void flMeltTrans(PL_MT_WORK *mt, int pno, short color, int bld, unsigned int flg);
void flMeltTrans2(char id, int pno, short color, int bld, unsigned int flg);

void plt_move(void);
void plt_init(void);
#endif
