/* Guy's movement speeds: his jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl12_jump_rate[12] = {
    0x00000, 0x84000, 0x00000, -0x05600,
    -0x50000, 0x82000, 0x00500, -0x05600,
    0x52000, 0x82000, -0x00500, -0x05600,
};

/* WALK_RATE: forward, back */
const int pl12_walk_rate[2] = { -0x40000, 0x30000 };

/* DASH_RATE: forward, back */
const int pl12_dash_rate[8] = {
    0x68000, 0x00000, -0x01000, 0x00000,
    -0x48000, 0x00000, 0x01000, 0x00000,
};

const int pl12_escape_rate[2] = { -0x48000, 0x60000 };

const int pl12_run_rate[1] = { 0x52000 };
