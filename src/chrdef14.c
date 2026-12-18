/* Karin's movement speeds: its jumps, walk, dashes, escape and run (16.16 fixed point). */
#include "chrdef.h"

/* JUMP_RATE: straight up, forward, back; each x, y and their changes per frame */
const int pl14_jump_rate[12] = {
    0x00000, 0x72000, 0x00000, -0x05000,
    -0x37800, 0x7EC00, 0x00500, -0x06000,
    0x40000, 0x74000, -0x00500, -0x05000,
};

/* WALK_RATE: forward, back */
const int pl14_walk_rate[2] = { -0x40000, 0x30000 };

/* DASH_RATE: forward, back */
const int pl14_dash_rate[8] = {
    0x68000, 0x00000, -0x01000, 0x00000,
    -0x48000, 0x00000, 0x01000, 0x00000,
};

const int pl14_escape_rate[2] = { -0x48000, 0x60000 };

const int pl14_run_rate[1] = { 0x52000 };
