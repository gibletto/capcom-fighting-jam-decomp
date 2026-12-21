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
/* once a frame, after the picture: a poll, then the ping and the state for the OSD */
void mister_net_show(void);
/* why the session ended, for the OSD's message, then closed */
void mister_net_end(void);

#endif
