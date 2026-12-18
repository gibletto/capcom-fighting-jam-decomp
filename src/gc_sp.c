/* What the gc input starts for each character, by s1_dir, on the ground (lnd) and in the air (jmp): a special,
   its pl_sp_kind in the low bits, or a super. */
#include "gc_sp.h"

const unsigned short pl00_gc_sp_lnd[16] = {
    1, 9, GC_SUPER | 4, 0, 0, 0, GC_SUPER | 5, 2,
    2, 2, GC_SUPER | 5, GC_SUPER | 10, GC_SUPER | 10, GC_SUPER | 10, GC_SUPER | 4, 9,
};

const unsigned short pl02_gc_sp_lnd[16] = {
    2, 2, GC_SUPER | 3, 0, 0, 0, 4, 4,
    4, 4, 4, 0, 0, 0, GC_SUPER | 5, 2,
};

const unsigned short pl03_gc_sp_lnd[16] = {
    1, 1, GC_SUPER | 2, 0, 0, 0, GC_SUPER | 2, GC_SUPER | 5,
    GC_SUPER | 5, GC_SUPER | 5, GC_SUPER | 2, GC_SUPER | 3, GC_SUPER | 3, GC_SUPER | 3, GC_SUPER | 2, 1,
};

const unsigned short pl04_gc_sp_lnd[16] = {
    1, 1, 2, GC_SUPER | 8, GC_SUPER | 8, 3, 3, 7,
    7, 7, 4, 4, GC_SUPER | 5, GC_SUPER | 5, 2, 1,
};

const unsigned short pl0a_gc_sp_lnd[16] = {
    5, 9, GC_SUPER | 14, 8, 8, 8, GC_SUPER | 6, 9,
    0, 0, 1, 3, 7, 13, 4, 5,
};

const unsigned short pl0b_gc_sp_lnd[16] = {
    10, 10, GC_SUPER | 6, 1, 1, 1, GC_SUPER | 6, 2,
    2, 2, GC_SUPER | 7, 14, 14, 14, GC_SUPER | 5, 10,
};

const unsigned short pl10_gc_sp_lnd[16] = {
    3, 3, 9, 1, 1, 2, 2, 8,
    8, GC_SUPER | 6, GC_SUPER | 6, GC_SUPER | 5, GC_SUPER | 5, GC_SUPER | 5, 4, 3,
};

const unsigned short pl11_gc_sp_lnd[16] = {
    1, 1, 0, 0, 0, 0, GC_SUPER | 6, 4,
    4, 4, 3, GC_SUPER | 7, GC_SUPER | 7, GC_SUPER | 7, 5, 1,
};

const unsigned short pl12_gc_sp_lnd[16] = {
    1, 1, 7, 7, 2, 2, 3, 3,
    3, GC_SUPER | 6, GC_SUPER | 6, GC_SUPER | 5, GC_SUPER | 5, GC_SUPER | 5, 0, 0,
};

const unsigned short pl13_gc_sp_lnd[16] = {
    1, GC_SUPER | 0, 2, 3, 3, 3, 5, 4,
    4, 4, GC_SUPER | 8, GC_SUPER | 7, GC_SUPER | 7, GC_SUPER | 7, 9, GC_SUPER | 0,
};

const unsigned short pl14_gc_sp_lnd[16] = {
    0, 0, 7, 8, 8, 8, 7, 2,
    2, 2, GC_SUPER | 5, 4, 4, 4, GC_SUPER | 3, 0,
};

const unsigned short pl15_gc_sp_lnd[16] = {
    12, 12, 6, 6, 2, 2, 2, 1,
    1, 1, GC_SUPER | 7, GC_SUPER | 7, 3, GC_SUPER | 10, GC_SUPER | 10, 12,
};

const unsigned short pl16_gc_sp_lnd[16] = {
    0, 0, 1, 1, 1, GC_SUPER | 7, GC_SUPER | 7, 4,
    4, 4, 11, 11, GC_SUPER | 3, 10, 10, 0,
};

const unsigned short pl18_gc_sp_lnd[16] = {
    3, 3, 5, 4, 4, 4, GC_SUPER | 1, 0,
    0, 0, 7, GC_SUPER | 10, 6, GC_SUPER | 10, GC_SUPER | 12, GC_SUPER | 12,
};

const unsigned short pl19_gc_sp_lnd[16] = {
    0, 0, GC_SUPER | 9, 3, 3, 3, 1, 1,
    1, 2, 2, 4, 4, 4, GC_SUPER | 7, 0,
};

const unsigned short pl1a_gc_sp_lnd[16] = {
    8, 9, 9, 4, 4, 4, GC_SUPER | 10, 0,
    0, 0, GC_SUPER | 3, 6, 6, 6, 5, 8,
};

const unsigned short pl1b_gc_sp_lnd[16] = {
    0, 0, 1, 8, 8, 8, 2, 6,
    6, 6, GC_SUPER | 7, GC_SUPER | 10, 9, GC_SUPER | 10, GC_SUPER | 3, 0,
};

const unsigned short pl1c_gc_sp_lnd[16] = {
    1, 1, GC_SUPER | 8, 4, 4, 4, 0, 2,
    2, 2, GC_SUPER | 9, 3, 3, 3, GC_SUPER | 7, 1,
};

const unsigned short pl1d_gc_sp_lnd[16] = {
    0, 0, GC_SUPER | 7, 6, 6, 6, 1, 1,
    4, 4, GC_SUPER | 8, 3, 3, 3, 5, 5,
};

const unsigned short pl1f_gc_sp_lnd[16] = {
    1, 1, GC_SUPER | 7, 0, 0, 0, GC_SUPER | 6, 4,
    4, 4, GC_SUPER | 6, 5, 5, 5, 5, 1,
};

const unsigned short pl22_gc_sp_lnd[16] = {
    1, 1, GC_SUPER | 3, 0, 0, 0, 7, 7,
    2, 2, GC_SUPER | 8, 6, 6, 6, GC_SUPER | 4, 1,
};

const unsigned short pl2c_gc_sp_lnd[16] = {
    1, 1, GC_SUPER | 5, 2, 2, 2, GC_SUPER | 8, 11,
    3, 11, GC_SUPER | 6, 0, 0, 0, 4, 1,
};

const unsigned short pl2d_gc_sp_lnd[16] = {
    1, 1, GC_SUPER | 7, 13, 0, GC_SUPER | 12, GC_SUPER | 5, 10,
    2, 8, 16, GC_SUPER | GC_SUPER3 | 11, GC_SUPER | GC_SUPER3 | 11, 14, 17, 15,
};

const unsigned short none_gc_sp_jmp[16] = {
    GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE,
    GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE, GC_NONE,
};
