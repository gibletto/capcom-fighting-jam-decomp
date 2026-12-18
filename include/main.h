/* The main loop and its setup. */
#ifndef MAIN_H
#define MAIN_H

extern void *app_mem_top; /* the game's memory, from flAllocMemory */
extern void *hierarchy_heap_area;
extern int FukaFlag;
extern int RenderEndFlag;

void system_w_init(void);
void Texture_Init(void);

#endif
