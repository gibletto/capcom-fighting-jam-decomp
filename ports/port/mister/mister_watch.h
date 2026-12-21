/*
 * mister_watch.h  Late frames and what took the ARM's time (mister_watch.c): a thread of its own on CPU1, woken by
 * the game's thread only when a frame comes late.
 */
#ifndef MISTER_WATCH_H
#define MISTER_WATCH_H

#include <stdint.h>

/* the watcher started: the devices and the programs running logged from its thread */
void mister_watch_start(void);
/* the game's thread, once a frame at its end (host_clock_ns); held: the menu open, where the game waits */
void mister_watch_frame(uint64_t now_ns, int held);
/* the watcher ended, and the run's late frames summed up in the log */
void mister_watch_end(void);

#endif
