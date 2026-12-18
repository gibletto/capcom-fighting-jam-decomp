/* The foundation library's movie textures: a texture the Sofdec player's frames are copied into. */
#ifndef FLSFD_H
#define FLSFD_H

#include "mwsfd.h"

void flSfdCrisofdecInit(int pal_flag);
unsigned int flSfdCreateTextureEX(MWPLY *mwply, int w, int h);
void flSfdReloadTexture(unsigned int tex, MwsfdFrmInf *frm, int w, int h);

#endif
