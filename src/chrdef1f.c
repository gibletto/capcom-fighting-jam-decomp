/* Felicia's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl1f_jump_rate[12] = {
    0x00000, 0xD0000, 0x00000, -0x0B800,
    -0x50000, 0xD4000, 0x00500, -0x0B800,
    0x58000, 0xD8000, -0x00500, -0x0B800,
};

/* WALK_RATE: forward, back */
const int pl1f_walk_rate[2] = { -0x3C000, 0x32000 };

/* DASH_RATE: forward, back */
const int pl1f_dash_rate[8] = {
    0xB8000, 0x50000, -0x07000, -0x07800,
    -0x90000, 0x50000, 0x04000, -0x08000,
};

const int pl1f_escape_rate[2] = { -0x48000, 0x60000 };

const int pl1f_run_rate[1] = { 0x52000 };
