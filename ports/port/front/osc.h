/*
 * osc.h  The fight's state sent over UDP as OSC (osc.c, docs/OSC.md)
 */
#ifndef OSC_H
#define OSC_H

void osc_init(void);   /* the socket, when cfj.cfg's osc or CFJ_OSC names a host */
void osc_update(void); /* after each frame of the game */
int osc_on(void);      /* sending */
void osc_close(void);

#endif
