/* Urien's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl1b_jump_rate[12] = {
    0x00000, 0x80000, 0x00000, -0x06600,
    -0x34000, 0x80000, 0x00000, -0x06600,
    0x32000, 0x80000, 0x00000, -0x06600,
};

/* WALK_RATE: forward, back */
const int pl1b_walk_rate[2] = { -0x33000, 0x2D000 };

/* DASH_RATE: forward, back */
const int pl1b_dash_rate[8] = {
    0xA8000, 0x23000, -0x04000, -0x06000,
    -0x70000, 0x23000, 0x04000, -0x06000,
};

const int pl1b_escape_rate[2] = { -0x48000, 0x60000 };

const int pl1b_run_rate[1] = { 0x52000 };
