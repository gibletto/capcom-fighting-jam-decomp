/* Hydron's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl11_jump_rate[12] = {
    0x00000, 0x92000, 0x00000, -0x04C00,
    -0x34000, 0x90000, 0x00500, -0x04C00,
    0x36000, 0x92000, -0x00500, -0x04C00,
};

/* WALK_RATE: forward, back */
const int pl11_walk_rate[2] = { -0x26000, 0x1A000 };

/* DASH_RATE: forward, back */
const int pl11_dash_rate[8] = {
    0x68000, 0x00000, -0x01000, 0x00000,
    -0x48000, 0x00000, 0x01000, 0x00000,
};

const int pl11_escape_rate[2] = { -0x48000, 0x60000 };

const int pl11_run_rate[1] = { 0x52000 };
