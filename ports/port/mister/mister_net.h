/*
 * mister_net.h  The MiSTer's side of the netplay (port/net/net_play.c): rollback or delay-based, at the display's
 * rate (mister_net.c)
 */
#ifndef MISTER_NET_H
#define MISTER_NET_H

#include "cfj_joy_shm.h"

/* before the session starts: the wrapper's page (NULL without), the display's refresh when the swap waits for it (0
   when the program paces itself), and what to call with the rate the two sides agree when it paces itself */
int mister_net_start(volatile CfjJoyShm *page, double display_hz, void (*set_rate)(double hz));
/* a vsync in the session: the frame run with the pads (1), after any a correction runs again, or none (0: the
   session waits for the other side, or a frame is left out for a clock running ahead), the picture then shown again */
int mister_net_frame(int test_run);
/* its last vsync without a frame is a refresh given up, which the frames after it aren't to make up */
int mister_net_held(void);
/* once a frame, after the picture: a poll, then the ping and the state for the OSD */
void mister_net_show(void);
/* a session begun inside the program: the lobby's match (LOBBY_MATCHED), or one from the menu */
enum { MISTER_NET_LOBBY = 1, MISTER_NET_HOST, MISTER_NET_JOIN_LAN };
/* it: the other side found and the settings agreed, on the connecting screen; pads reads
   the buttons held (0 when the program should end), show puts a page in the picture's place. 1: the game is to be
   started again with it */
int mister_net_match(int kind, volatile CfjJoyShm *page, double display_hz, void (*set_rate)(double hz),
                     int (*pads)(uint32_t held[2]), void (*show)(const uint32_t *frame));
/* the session, connecting or playing, is one of those (or 0: the program was started with it) */
int mister_net_inside(void);
/* the OSD's Leave chosen since the last call */
int mister_net_leave_asked(void);
/* why the session ended, for the OSD's message (a lobby's match: on the lobby), then closed. After one begun
   inside the program the game is to be started again */
void mister_net_end(void);

#endif
