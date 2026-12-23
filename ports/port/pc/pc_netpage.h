/*
 * pc_netpage.h  Netplay's screens on the PC (pc_netpage.c), drawn into the menu's 640 by 480 frame
 */

#ifndef PC_NETPAGE_H
#define PC_NETPAGE_H

#include <SDL3/SDL.h>
#include <stdint.h>

/* the online lobby over the game; menu: opened from the menu, which it goes back to */
void netpage_open(int menu);
void netpage_close(void);
int netpage_up(void);
void netpage_draw(uint32_t* frame, int w, int h);
int netpage_event(const SDL_Event* e);     /* 1: taken; the mouse in the frame's pixels */
/* while a session connects; the event's 0: the player gave up */
void netpage_connecting_fresh(void);
void netpage_connecting_draw(uint32_t* frame, int w, int h);
int netpage_connecting_event(const SDL_Event* e);
/* why a session ended or couldn't start; back: the game goes on after it. The event's 1: read */
void netpage_said_draw(uint32_t* frame, int w, int h, const char* text, int back);
int netpage_said_event(const SDL_Event* e);

#endif
