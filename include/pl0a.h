/* M. Bison: the routines the shared player code calls through its tables, and his own work. */
#ifndef PL0A_H
#define PL0A_H

#include "player.h"

/* His own work, in local_work. */
typedef struct {
    unsigned char unused1[4];       /* 0x0 */
    short warp_alpha;               /* 0x4: his opacity in tenths, as a warp fades him out and in */
    unsigned char unused2[3];       /* 0x6 */
    unsigned char move_step;        /* 0x9: the step of the entrance or of a throw */
    unsigned char diver_drop_flag;  /* 0xA: set once the Skull Diver starts down */
    unsigned char press_drop_flag;  /* 0xB: set once the Head Press starts down again */
    unsigned char turn_flag;        /* 0xC: set once the Skull Diver has turned to the opponent */
    unsigned char press_turn_flag;  /* 0xD: as turn_flag for the Head Press; cleared, never read */
} PL0A_WORK;

#define PL0A_LW(pw) ((PL0A_WORK *)(pw)->local_work)

void pl0a_nage(PLW *pw);
void pl0a_special(PLW *pw);
void em0a_special(PLW *pw);
int em0a_special_ck(PLW *pw);
void pl0a_special_ck(PLW *pw);
void pl0a_jatck_set(PLW *pw);
void pl0a_atck(PLW *pw);
void pl0a_appear(PLW *pw);
void pl0a_win(PLW *pw);
void pl0a_init(PLW *pw);

#endif
