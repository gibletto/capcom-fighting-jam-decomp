/* Screen fades and wipes. */
#ifndef SCREEN_H
#define SCREEN_H

enum {
    SCREEN_FADE_IN = 0,
    SCREEN_FADE_OUT = 1,
    SCREEN_STOP_IN = 2,
    SCREEN_STOP_OUT = 3,
    SCREEN_STOP_HERE = 4,
    SCREEN_WIPE_IN_A = 5,
    SCREEN_WIPE_OUT_A = 6,
    SCREEN_WIPE_IN_B = 7,
    SCREEN_WIPE_OUT_B = 8,
    SCREEN_WIPE_IN_C = 9,
    SCREEN_WIPE_OUT_C = 10,
    SCREEN_OPEN = 11,
    SCREEN_CLOSE = 12
};

/* the fade or wipe running over the screen */
typedef struct _SCREEN_WORK_ {
    int in_screen;              /* 0x00 */
    int type;                   /* 0x04 */
    unsigned int color;         /* 0x08 */
    unsigned int timer;         /* 0x0C */
    unsigned int count;         /* 0x10 */
    int wipe_r_no;              /* 0x14 */
    unsigned char freeDT[8];    /* 0x18 */
} SCREEN_WORK;

void screen_init(void);
void screen_move(void);
int screen_fade_ck(void);
void screen_fade_set(unsigned int color, unsigned int count, int type);
void screen_fade_in(void);
void screen_fade_out(void);
void screen_stop_in(void);
void screen_stop_out(void);
void screen_stop_here(void);
void screen_wipe_in(void);
void screen_wipe_out(void);
void screen_open(void);
void screen_close(void);

#endif
