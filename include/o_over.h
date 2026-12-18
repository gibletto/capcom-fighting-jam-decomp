/* The players' work outside the fights. */
#ifndef O_OVER_H
#define O_OVER_H

#include "player.h"

/* a side's entry, pl_r_no_0 */
enum {
    ENTRY_WAIT, /* an empty side */
    ENTRY_PLAY, /* in the game */
    ENTRY_CONT, /* the continue count */
    ENTRY_NAME, /* the name entry */
    ENTRY_OVER, /* the game over */
};

extern char *score_name_conv_tbl[72];

void to_game_init(PLW *wp);
void PlOverMove(void);
void pl_score_disp(void);

#endif
