/* The sound tables: each character's voices, as pairs of the voice's sound and the frames it lasts. */
#include "snd_Tbl.h"

static unsigned short pl00_words[8] = { 0x38, 88, 0x39, 66, 0x3A, 66, 0x12, 87 };
static unsigned short pl01_words[14] = { 0x38, 88, 0x39, 66, 0x3A, 44, 0x12, 45, 0x13, 69, 0x14, 51, 0x3B, 44 };
static unsigned short pl02_words[22] = {
    0x38, 60, 0x39, 84, 0x3A, 48, 0x3B, 96, 0x3C, 96, 0x3D, 72, 0x3E, 54, 0x12, 66, 0x13, 156, 0x14, 36, 0x15, 12,
};
static unsigned short pl03_words[10] = { 0x38, 66, 0x39, 66, 0x3A, 66, 0x12, 83, 0x13, 64 };
static unsigned short pl04_words[10] = { 0x38, 156, 0x39, 156, 0x12, 72, 0x13, 128, 0x14, 76 };
static unsigned short pl05_words[8] = { 0x38, 88, 0x39, 66, 0x12, 84, 0x13, 114 };
static unsigned short pl06_words[6] = { 0x12, 127, 0x13, 83, 0x14, 132 };
static unsigned short pl07_words[10] = { 0x38, 88, 0x39, 88, 0x12, 90, 0x13, 141, 0x14, 69 };
static unsigned short pl08_words[4] = { 0x12, 60, 0x13, 60 };
static unsigned short pl09_words[6] = { 0x38, 156, 0x12, 152, 0x13, 82 };
static unsigned short pl0a_words[10] = { 0x38, 178, 0x39, 156, 0x12, 100, 0x13, 126, 0x14, 108 };
static unsigned short pl0b_words[10] = { 0x38, 111, 0x39, 111, 0x3A, 66, 0x3B, 88, 0x12, 53 };
static unsigned short pl0c_words[12] = { 0x38, 88, 0x39, 66, 0x3A, 66, 0x12, 60, 0x13, 55, 0x14, 55 };
static unsigned short pl0d_words[6] = { 0x38, 66, 0x12, 46, 0x13, 57 };
static unsigned short pl0e_words[10] = { 0x38, 111, 0x39, 88, 0x12, 108, 0x13, 56, 0x14, 62 };
static unsigned short pl0f_words[10] = { 0x38, 156, 0x39, 133, 0x3A, 66, 0x12, 135, 0x13, 137 };
static unsigned short pl10_words[18] = {
    0xFFFF, 133, 0x38, 44, 0x39, 244, 0x3A, 156, 0x12, 37, 0x13, 35, 0x14, 52, 0x15, 42, 0x16, 89,
};
static unsigned short pl11_words[18] = {
    0x38, 200, 0x39, 133, 0x3A, 200, 0x3B, 74, 0x3E, 111, 0x12, 111, 0x13, 180, 0x3C, 81, 0x5D, 136,
};
static unsigned short pl12_words[10] = { 0x38, 111, 0x39, 88, 0x12, 76, 0x13, 73, 0x14, 31 };
static unsigned short pl13_words[10] = { 0x38, 88, 0x39, 88, 0x12, 66, 0x13, 73, 0x14, 82 };
static unsigned short pl14_words[12] = { 0x38, 88, 0x39, 133, 0x12, 82, 0x13, 115, 0x14, 135, 0x3A, 115 };
static unsigned short pl15_words[14] = { 0x39, 44, 0x3A, 88, 0x12, 134, 0x13, 109, 0x14, 18, 0x38, 200, 0x3B, 44 };
static unsigned short pl16_words[12] = { 0x38, 200, 0x39, 178, 0x3A, 66, 0x12, 75, 0x13, 17, 0x14, 147 };
static unsigned short pl17_words[16] = {
    0x38, 111, 0x39, 156, 0x3A, 133, 0x3B, 133, 0x3C, 111, 0x3D, 133, 0x3E, 133, 0x3F, 133,
};
static unsigned short pl18_words[12] = { 0x38, 133, 0x39, 88, 0x3A, 156, 0x12, 85, 0x13, 75, 0x14, 102 };
static unsigned short pl19_words[12] = { 0x38, 156, 0x39, 133, 0x3A, 44, 0x3B, 200, 0x3C, 244, 0x12, 102 };
static unsigned short pl1a_words[10] = { 0x38, 156, 0x39, 267, 0x3A, 156, 0x12, 132, 0x13, 151 };
static unsigned short pl1b_words[16] = {
    0x38, 111, 0x39, 88, 0x3A, 109, 0x12, 50, 0x13, 88, 0x3B, 88, 0x3C, 88, 0x3D, 88,
};
static unsigned short pl1c_words[18] = {
    0x38, 133, 0x39, 111, 0x3A, 88, 0x3B, 44, 0x3C, 66, 0x3D, 133, 0x3E, 66, 0x3F, 133, 0x27, 133,
};
static unsigned short pl1d_words[6] = { 0x38, 88, 0x12, 70, 0x13, 96 };
static unsigned short pl1e_words[8] = { 0x38, 88, 0x12, 94, 0x13, 112, 0x14, 96 };
static unsigned short pl1f_words[8] = { 0x38, 222, 0x39, 267, 0x12, 148, 0x13, 168 };
static unsigned short pl20_words[8] = { 0x38, 133, 0x39, 111, 0x12, 87, 0x13, 67 };
static unsigned short pl21_words[4] = { 0x38, 45, 0x3A, 45 };
static unsigned short pl22_words[2] = { 0x5C, 133 };
static unsigned short pl23_words[6] = { 0x38, 60, 0x12, 96, 0x13, 72 };
static unsigned short pl24_words[14] = { 0x38, 78, 0x39, 102, 0x3A, 96, 0x12, 78, 0x13, 78, 0x14, 60, 0x15, 78 };
static unsigned short pl25_words[6] = { 0x38, 102, 0x12, 186, 0x13, 162 };
static unsigned short pl26_words[10] = { 0x38, 84, 0x39, 66, 0x12, 96, 0x13, 84, 0x14, 96 };
static unsigned short pl27_words[20] = {
    0x38, 72, 0x39, 108, 0x3A, 72, 0x3B, 54, 0x3C, 84, 0x3D, 90, 0x3E, 72, 0x12, 84, 0x13, 144, 0x14, 84,
};
static unsigned short pl28_words[18] = {
    0x38, 150, 0x39, 66, 0x3A, 72, 0x3B, 150, 0x12, 24, 0x13, 60, 0x14, 42, 0x15, 162, 0x16, 174,
};
static unsigned short pl29_words[22] = {
    0x38, 84, 0x39, 60, 0x3A, 18, 0x3B, 168, 0x3C, 42, 0x11, 60, 0x12, 30, 0x13, 36, 0x14, 42, 0x15, 48, 0x16, 144,
};
static unsigned short pl2a_words[16] = {
    0x38, 42, 0x39, 24, 0x11, 72, 0x12, 60, 0x13, 30, 0x14, 48, 0x15, 54, 0x16, 36,
};
static unsigned short pl2b_words[14] = { 0x38, 18, 0x39, 132, 0x3A, 228, 0x3B, 174, 0x12, 42, 0x13, 66, 0x3C, 133 };
static unsigned short pl2c_words[20] = {
    0x38, 90, 0x39, 102, 0x3A, 78, 0x3B, 156, 0x3C, 90, 0x12, 72, 0x13, 30, 0x14, 54, 0x15, 72, 0x16, 60,
};
static unsigned short pl2d_words[10] = { 0x38, 180, 0x39, 78, 0x3A, 133, 0x12, 48, 0x13, 60 };
static unsigned short pl2e_words[10] = { 0x38, 138, 0x39, 132, 0x3A, 42, 0x3B, 138, 0x12, 108 };
static unsigned short pl2f_words[8] = { 0x38, 36, 0x12, 96, 0x13, 102, 0x14, 114 };

unsigned short *Player_words[PL_MAX] = {
    pl00_words, pl01_words, pl02_words, pl03_words, pl04_words, pl05_words, pl06_words, pl07_words,
    pl08_words, pl09_words, pl0a_words, pl0b_words, pl0c_words, pl0d_words, pl0e_words, pl0f_words,
    pl10_words, pl11_words, pl12_words, pl13_words, pl14_words, pl15_words, pl16_words, pl17_words,
    pl18_words, pl19_words, pl1a_words, pl1b_words, pl1c_words, pl1d_words, pl1e_words, pl1f_words,
    pl20_words, pl21_words, pl22_words, pl23_words, pl24_words, pl25_words, pl26_words, pl27_words,
    pl28_words, pl29_words, pl2a_words, pl2b_words, pl2c_words, pl2d_words, pl2e_words, pl2f_words,
};
