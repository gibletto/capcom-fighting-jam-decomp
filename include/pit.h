/* pit.c: the in-fight displays set up for each fighter and the bonus stage's. */
#ifndef PIT_H
#define PIT_H

void pit_sel_init(void);
void pit_init_sub(char p);
void PitInit(void);
void bonus_set_init(void);

extern int sel_move_spd;
#endif
