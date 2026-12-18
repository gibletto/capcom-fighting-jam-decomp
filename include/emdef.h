/* The computer opponent's per-character routines. */
#ifndef EMDEF_H
#define EMDEF_H

#include "player.h"

/* whether the character's special move read may start, by pl_type */
extern int (*em_sp_ck_jmp[PL_MAX])(PLW *);

/* the character's attack, by pl_type */
extern void (*em_mv8_jmp[PL_MAX])(PLW *);

#endif
