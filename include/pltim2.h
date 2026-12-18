/* The AcrSDK's reader of TIM2 image files. */
#ifndef PLTIM2_H
#define PLTIM2_H

#include "flps2vram.h"

int plTIM2GetMipmapTextureNum(void *lpbas);
int plTIM2SetContextFromImage(PLContext *dst, void *lpbas);
int plTIM2SetPaletteContextFromImage(PLContext *dst, void *lpbas);
unsigned char *plTIM2GetPixelAddressFromImage(void *lpbas, int Mipmap);
unsigned char *plTIM2GetPaletteAddressFromImage(void *lpbas);

#endif
