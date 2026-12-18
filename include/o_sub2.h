/* Routines shared by the fighters' and objects' code. */
#ifndef O_SUB2_H
#define O_SUB2_H

#include "player.h"

int akebono_move(void);
void akebono_pull(void);
void gouki_mp_off(PLW *em);
void gouki_mp_on(void);
void catch_char_set(PLW *pl_w, int tblofst);
void ef_char_set(WORK *wk, unsigned int *char_top, int tblno);
void shell_char_set(HITW *wk, unsigned int *char_top, int tblno);
void pl_char_set(PLW *pl_w, int tblno, int tblofst);
char pl_char_move(PLW *pl_w);
char hs_char_move2(PLW *pl_w);
char hs_char_move(PLW *pl_w);
char ef_char_move(WORK *wk);
char shell_char_move(HITW *wk);
void cpsprsyc(void);

#endif
