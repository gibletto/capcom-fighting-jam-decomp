/* psp_gu.h  The GS's batches drawn by the PSP's GE (psp_gu.c) */
#ifndef PSP_GU_H
#define PSP_GU_H

#include <stdint.h>

/* the GE started and given to gpu_gs.c; the picture over the whole screen (stretch) or at 4:3 */
void psp_gu_start(int stretch);
/* the frame's picture shown, at the next vertical blank (paced) or at once: 0 when there's none */
int psp_gu_present(int paced);
/* the screen as last shown, 480 by 272 0xRRGGBB pixels (black if nothing was): 0 when nothing was */
int psp_gu_grab(uint32_t *rgb);
/* 480 by 272 0xRRGGBB pixels shown in place of the game's (the menu's); NULL when it's done, its buffer let go */
void psp_gu_show(const uint32_t *rgb, int paced);
void psp_gu_report(void);
/* where the lists and pictures are (a stuck run's watchdog) */
void psp_gu_state(void);
/* the GE's drawing done and the picture asked for shown (before the screen is used otherwise) */
void psp_gu_idle(void);
/* 0 before psp_gu_start: each pass waited for as it's given to the GE (--ge-sync), as the exact path's are */
extern int psp_gu_overlap;
/* the microseconds waited for the GE since the last call */
unsigned psp_gu_waited(void);

#endif
