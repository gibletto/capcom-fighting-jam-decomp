/* The game from the first start to the game over: select, fights, continue and ending. */
#ifndef SYSGAME_H
#define SYSGAME_H

extern int select_flag; /* 1 while the character select runs */

void MainGame(void);
void BossModeCk(); /* takes nothing, though to_game_init passes its PLW */

#endif
