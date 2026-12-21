/*
 * mister_osd.h  The game's side of the OSD's Pause and Game settings page (mister_osd.c)
 */
#ifndef MISTER_OSD_H
#define MISTER_OSD_H

#include "cfj_joy_shm.h"

/* the wrapper's page (version 3 or later, else nothing is done), after the settings are read: each one published */
void mister_osd_open(volatile CfjJoyShm *page);
/* once a frame: the wrapper's asks carried out; 1 while the OSD's Pause asks for the game to be held */
int mister_osd_poll(void);
/* whether the game is held for it now */
void mister_osd_held(int held);

#endif
