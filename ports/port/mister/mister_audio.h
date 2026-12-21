/* mister_audio.h  The MiSTer's sound out (mister_audio.c) */
#ifndef MISTER_AUDIO_H
#define MISTER_AUDIO_H

/* SDL's output (the core's) at percent of full volume; nothing if the sound is off or there's no output */
void mister_audio_open(int percent);
/* the frames a second the game will run at, when it isn't the game's own: the sound's pace set from it at once, then
   measured */
void mister_audio_pace(double fps);
/* the volume, at once */
void mister_audio_volume(int percent);
/* the game's last frames' sound queued: after each host_frame */
void mister_audio_frame(void);
void mister_audio_close(void);

#endif
