/* ctr_video.h  The 3DS's screens (ctr_video.c): the game's picture on the top screen, scaled to it */
#ifndef CTR_VIDEO_H
#define CTR_VIDEO_H

#include <citro3d.h>

/* the scalings of the game's 4:3 picture: 4:3 in the middle, or the whole screen */
enum { CTR_SCALE_ASPECT, CTR_SCALE_STRETCH };

/* citro3d, the top screen's target and the shader; soft: the reference renderer's picture, else the GPU's */
void ctr_video_start(int soft);
/* the frame's picture shown: the GPU's drawing ended, the picture drawn to the top screen; waits for the screen's
   vertical blank */
void ctr_video_present(void);
void ctr_video_end(void);
void ctr_video_scale(int scale);

/* for the GPU renderer (ctr_gpu.c): the shader's program and its projection's uniform */
extern shaderProgram_s ctr_program;
extern int ctr_u_proj;

#endif
