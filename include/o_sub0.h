/* Screen checks, the random numbers and the replay. */
#ifndef O_SUB0_H
#define O_SUB0_H

#include "player.h"

extern char *RAM_FREE_WORK_START;
extern char *FIX_FREE_WORK_START;
#ifdef TARGET_PS2
extern int CS_ResetTimer; /* frames a pad has held start and select */
extern int CS_ResetReq;   /* the soft reset waits for the menu */
#endif

/* Sys->replay_status */
#define REPLAY_STOP  0
#define REPLAY_PLAY  1
#define REPLAY_REC   2
#define REPLAY_PAUSE 3

void CS_GameConfigSet(void);
void CS_ConfigSet(void);
void Replay_play_continue(void);
void Replay_play_pause(void);
void Replay_play_set(void);
void Replay_play_start(void);
void Replay_record_stop(void);
void Replay_record_continue(void);
void Replay_record_pause(void);
void Replay_record(void);
void Replay_stop(void);
#ifdef TARGET_PS2
int Replay_status(void);
#endif
void Meltw(unsigned short *s, unsigned short *d);
int screen_ud_ck(WORK *wp);
int screen_lr_ck(WORK *wp);
int screen_in_ck(WORK *wp);
void pl_screen_ck(void);
int Clear_demo_cut(void);
void sw_set(void);
unsigned int Rnd(void);
void RndInit(void);

#endif
