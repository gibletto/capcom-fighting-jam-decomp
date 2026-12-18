/* After a one-player round: the boss stage or the ending, and the challenger stage. */
#ifndef CLEAR_H
#define CLEAR_H

#include "player.h"

#ifdef TARGET_PS2
extern float cursor_h; /* the menus' cursor height */
extern char sel_mode;  /* the result screen's chosen item */
#endif

void ReplayResult(void);
void VersusResult(void);
void BossBattleCheck(void);
void CpuHereCheck(PLW *plw);

#endif
