/* The foundation library's VU1 shaders: choosing a clay's shader. */
#ifndef FLPS2SHADER_H
#define FLPS2SHADER_H

#include "flps2d3d.h"

/* the shaders' VU1 microcode, in .vutext */
extern unsigned int Vu1Code_0006_0002[];
extern unsigned int Vu1Code_000f_0002[];
extern unsigned int Vu1Code_000f_0006[];
extern unsigned int Vu1Code_0010_0002[];
extern unsigned int Vu1Code_0010_0006[];
extern unsigned int Vu1Code_0011_0002[];
extern unsigned int Vu1Code_0011_0006[];
extern unsigned int Vu1Code_0012_0002[];
extern unsigned int Vu1Code_0012_0006[];
extern unsigned int Vu1Code_0022_0002[];
extern unsigned int Vu1Code_0023_0002[];
extern unsigned int Vu1Code_0024_0002[];
extern unsigned int Vu1Code_0025_0002[];
extern unsigned int Vu1Code_003e_0002[];
extern unsigned int Vu1Code_0057_0002[];

void flPS2SetShaderParam(FLPS2Clay *lpflPS2Clay);

#endif
