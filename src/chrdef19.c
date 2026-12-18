/* Jedah's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl19_jump_rate[12] = {
    0x00000, 0x84000, 0x00000, -0x5400,
    -0x50000, 0x7E000, 0x00500, -0x5400,
    0x40000, 0x86000, -0x00500, -0x5400,
};

/* WALK_RATE: forward, back */
const int pl19_walk_rate[2] = { -0x30000, 0x2A000 };

/* DASH_RATE: forward, back */
const int pl19_dash_rate[8] = {
    0x60000, -0x00500, 0x0000, 0x00000,
    -0x50000, 0x00000, 0x0000, 0x00000,
};

const int pl19_escape_rate[2] = { -0x48000, 0x60000 };

const int pl19_run_rate[1] = { 0x55000 };
