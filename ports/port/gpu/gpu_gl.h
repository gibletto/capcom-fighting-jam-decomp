/* gpu_gl.h  gpu_gs.c's back end on OpenGL 3.3 core (gpu_gl.c) */
#ifndef GPU_GL_H
#define GPU_GL_H

/* the GS's batches drawn with the current OpenGL context from now on; 0 if it can't (too old, say) */
int gpu_gl_start(void);
/* the picture into the window's framebuffer (window_w by window_h), at (dx, dy) from its top left, dw by dh;
   scaled to the nearest pixel when gpu_gl_nearest is set (the front end's sharp filter), else linearly */
extern int gpu_gl_nearest;
void gpu_gl_present(int window_w, int window_h, float dx, float dy, float dw, float dh);

#endif
