/* gpu_gl1.h  gpu_gs.c's back end on fixed-function OpenGL 1.4 with framebuffer objects (gpu_gl1.c): the MiSTer's
   GPU core, and a desktop driver's compatibility profile for testing */
#ifndef GPU_GL1_H
#define GPU_GL1_H

#include <stdint.h>

/* the GS's batches drawn with the current OpenGL context from now on, its functions found by proc (the core ones
   too); 0 if it can't (no framebuffer objects, say). All calls from the context's thread */
int gpu_gl1_start(void *(*proc)(const char *name));
/* the picture into the window's framebuffer (window_w by window_h), at (dx, dy) from its top left, dw by dh, filtered
   linearly or to the nearest pixel; the rest of the window black. 0 when there's no picture; 2 when the window was
   drawn into directly (the picture one to one) and nothing new was drawn: the last picture to be left up, not swapped */
int gpu_gl1_present(int window_w, int window_h, int dx, int dy, int dw, int dh, int linear);
/* the next gpu_gl1_present to put the picture in the window (not 2), to be read back */
void gpu_gl1_want_picture(void);
/* a frame (w by h, at most 1024 by 512, 0xAARRGGBB, its alpha not used) shown by gpu_gl1_present in the picture's
   place, until NULL: the menu's. It's read at each present */
void gpu_gl1_frame(const uint32_t *argb, int w, int h);
/* the frame gpu_gl1_frame last gave, unchanged: its texture is drawn again, not sent again */
void gpu_gl1_frame_again(void);
/* a strip w by h (512 by 32 at most) over the picture from (x, y) of its 640 by 448, in every
   present until NULL is given; its pixels 0xAARRGGBB, those of alpha 0 left out */
void gpu_gl1_over(const uint32_t *argb, int x, int y, int w, int h);
/* the window's framebuffer as it is now (after a present, before the swap), w by h from its top left, into argb
   (0xAARRGGBB); 0 if it can't */
int gpu_gl1_read_window(int w, int h, uint32_t *argb);
/* the driver's texture uploads and their bytes so far, where it counts them (the MiSTer's); 0 where it doesn't */
int gpu_gl1_driver_uploads(uint64_t *uploads, uint64_t *bytes);
/* the frames the driver has finished so far, where it counts them; 0 where it doesn't */
int gpu_gl1_driver_frames(uint32_t *frames);
/* what it drew otherwise and its costs, for the log */
void gpu_gl1_report(void);

#endif
