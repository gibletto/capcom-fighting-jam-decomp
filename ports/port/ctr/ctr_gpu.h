/* ctr_gpu.h  The GS's batches drawn by the 3DS's GPU (ctr_gpu.c): gpu_gs.c's back end on citro3d */
#ifndef CTR_GPU_H
#define CTR_GPU_H

#include <citro3d.h>

/* the back end started: the batches go to the GPU from now on */
void ctr_gpu_start(void);
/* the picture's width in the targets: the screen's 400 columns (stretch) or 320 (4:3); the targets' pixels scaled
   to it when it changes */
void ctr_gpu_scale(int stretch);
/* the displayed picture: the texture it is in and its corners' coordinates there (s0, t0 the top left), or NULL */
C3D_Tex *ctr_gpu_picture(float *s0, float *t0, float *s1, float *t1);
/* what it drew otherwise than the GS, and its counts, for the log */
void ctr_gpu_report(void);
/* citro3d's frame: begun by the first upload or pass (or the picture), ended by the picture, which hands the
   commands to the GPU */
void ctr_frame_begin(void);
void ctr_frame_end(void);

#endif
