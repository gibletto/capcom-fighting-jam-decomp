/* pc_layer_gl.h  The F1 menu's layer over the OpenGL renderer's picture (pc_layer_gl.c) */
#ifndef PC_LAYER_GL_H
#define PC_LAYER_GL_H

#include <stdint.h>

/* argb (w by h, its alpha how much it hides) blended over the window's framebuffer (window_w by window_h) at x, y
   from its top left, dw by dh */
void layer_gl_draw(const uint32_t *argb, int w, int h, int window_w, int window_h, float x, float y, float dw,
                   float dh);

#endif
