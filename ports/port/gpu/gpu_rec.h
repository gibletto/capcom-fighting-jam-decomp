/* gpu_rec.h  The frame list written down (--frame-list FILE), to compare two renderers' (port/tools/frame_list.py).
   The headless program's back end, which draws nothing: each draw as its target, its state and its triangles, the
   consecutive ones that share target and state as one, whatever passes they came in; textures by their texels and
   palettes by their colours, so that the same frame made two ways reads the same. */
#ifndef GPU_REC_H
#define GPU_REC_H

#include "gpu_gs.h"

/* the back end that writes the list to path (downloads read 0) */
const GpuApi *gpu_rec_start(const char *path);
/* the list's end written */
void gpu_rec_end(void);

#endif
