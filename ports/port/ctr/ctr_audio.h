/* ctr_audio.h  The 3DS's sound out (ctr_audio.c) */
#ifndef CTR_AUDIO_H
#define CTR_AUDIO_H

void ctr_audio_start(void); /* after host_start: NDSP's channel */
void ctr_audio_frame(void); /* after each frame: its samples queued */
void ctr_audio_end(void);
void ctr_audio_volume(int percent); /* 0 to 100, at once or from the start */

#endif
