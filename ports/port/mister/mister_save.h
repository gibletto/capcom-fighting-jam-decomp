/* mister_save.h  The game's saves written by a thread of their own (mister_save.c) */
#ifndef MISTER_SAVE_H
#define MISTER_SAVE_H

/* from now on saves are written by the writer's thread */
void mister_save_start(void);
/* every save due written, and saves from now on written where they're asked for (also at exit) */
void mister_save_flush(void);
void mister_save_wait(void); /* what's due written, the writer going on: before the game's card is let go */

#endif
