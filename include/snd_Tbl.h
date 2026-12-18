/* The sound tables: each character's voices. */
#ifndef SND_TBL_H
#define SND_TBL_H

#include "player.h"

/* each character's voices: the sound and the frames it lasts, a pair per voice; -1 for none */
extern unsigned short *Player_words[PL_MAX];

#endif
