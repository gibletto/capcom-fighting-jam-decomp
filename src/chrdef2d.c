/* Shin Akuma's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl2d_jump_rate[12] = {
    0x00000, 0x6A000, 0x00000, -0x05000,
    -0x3C000, 0x68000, 0x00500, -0x05000,
    0x44000, 0x6C000, -0x00500, -0x05000,
};

/* WALK_RATE: forward, back */
const int pl2d_walk_rate[2] = { -0x4A400, 0x31800 };

/* DASH_RATE: forward, back; each x, y and their changes per frame (both slide along the ground) */
const int pl2d_dash_rate[8] = {
    0x80000, 0x00000, -0x02000, 0x00000,
    -0x80000, 0x00000, 0x02000, 0x00000,
};

const int pl2d_escape_rate[2] = { -0x48000, 0x60000 };

const int pl2d_run_rate[1] = { 0x65000 };
