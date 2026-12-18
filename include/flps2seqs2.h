#ifndef FLPS2SEQS2_H
#define FLPS2SEQS2_H

#include "work.h"

/* The PS2 library's melted sequence sprites: a handle per loaded set of motion data. */
int flTransSS(unsigned int hSS, int pno, MTX *mat, unsigned int col, int ofs, unsigned int flg);
unsigned int flCreateSSHandle(void *lpTop, unsigned int pl);
int flReleaseSSHandle(unsigned int hSS);
void flUpdateSSSystem(void);

#endif
