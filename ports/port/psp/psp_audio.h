/* psp_audio.h  The PSP's sound out (psp_audio.c) */
#ifndef PSP_AUDIO_H
#define PSP_AUDIO_H

/* the output thread started at percent of full volume; nothing if the sound is off */
void psp_audio_start(int percent);
void psp_audio_volume(int percent);
/* the game's last frame's sound queued: after each host_frame */
void psp_audio_frame(void);
void psp_audio_end(void);

#endif
