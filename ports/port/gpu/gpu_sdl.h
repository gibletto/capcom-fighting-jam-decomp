/* gpu_sdl.h  gpu_gs.c's back end on SDL_GPU (gpu_sdl.c) */
#ifndef GPU_SDL_H
#define GPU_SDL_H

#include <SDL3/SDL.h>

#include "gpu_gs.h"

/* the GS's batches drawn on device from now on; 0 if it can't (the shaders, say) */
int gpu_sdl_start(SDL_GPUDevice *device);
/* the displayed picture, w by h, with the bits every draw kept cleared; NULL when nothing is shown. The texture
   stays the same while the size does */
SDL_GPUTexture *gpu_sdl_picture(int *w, int *h);

#endif
