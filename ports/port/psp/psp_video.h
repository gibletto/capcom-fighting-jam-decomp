/* psp_video.h  The PSP's screen (psp_video.c) */
#ifndef PSP_VIDEO_H
#define PSP_VIDEO_H

/* the screen's two buffers in VRAM, shown */
void psp_video_start(void);
/* the frames drawn by the GE (1) or the reference renderer (0); the picture over the whole screen (stretch 1) or
   at 4:3 with bars (0) */
void psp_video_renderer(int gu, int stretch);
/* the frame's picture drawn and shown, at the next vertical blank (paced) or at once */
void psp_video_present(int paced);
/* a message on the screen in place of the picture */
void psp_video_message(const char *text);
/* the menu over the picture as it opened, shown in place of the game's while it's open (then let go) */
void psp_video_menu(int paced);
/* the menu's last frame as a BMP (a test's), 0 when it's closed */
int psp_video_menu_shot(const char *path);
/* the renderer's counts, for the log */
void psp_video_report(void);

#endif
