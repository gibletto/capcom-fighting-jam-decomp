/* mister_lobby.h  The online lobby on the MiSTer (mister_lobby.c) */
#ifndef MISTER_LOBBY_H
#define MISTER_LOBBY_H

#include <stdint.h>

/* the lobby over the game, which waits. The OSD's buttons (CFJ_JOY_*) work it as they do the menu */
void mister_lobby_open(void);
void mister_lobby_close(void);
int mister_lobby_up(void);
/* once a turn with the pads: 0 when the player has left it */
int mister_lobby_input(const uint32_t held[2]);
/* its page, 640 by 448; *fresh: drawn again since the last call */
const uint32_t *mister_lobby_frame(int *fresh);

/* while a match connects: the page into *frame when it has changed (else NULL); late: it's taking long. 0: given up */
int mister_lobby_connecting(const uint32_t held[2], int first, int late, const uint32_t **frame);

/* once a frame: the names and ping over a match's picture (net_stats.c), or none */
void mister_lobby_stats(void);

#endif
