/* The game's flow between rounds and stages. */
#ifndef GAME_H
#define GAME_H

#include "player.h"

/* a side's choice of fighter for the next round */
typedef struct {
    char r_no;  /* 0x0 */
    char oder;  /* 0x1 */
    short time; /* 0x2 */
} ODER_WORK;

extern short round_timer_tbl[4];
extern ODER_WORK ow[2];
extern char oder_flag[2];
extern char pl_type_1p;
extern char pl_type_2p;
extern char pl_load_req[2];

void PlDemoMove(void);
void next_stage_set(PLW *pl);
void ToSelect(void);
#ifdef TARGET_PS2
extern char result_flag; /* what the file menu follows: ToFileSelect's flag */
void ToFileSelect(char flag);
void turbo_init(void);
#endif
void round_work_init(void);
int sys_KK_check(PLW *pw);
int sys_PP_check(PLW *pw);
void GameMainMove(void);

#endif
