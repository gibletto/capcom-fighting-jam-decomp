/* pc_audio.h  The PC's sound out (pc_audio.c) */
#ifndef PC_AUDIO_H
#define PC_AUDIO_H

/* the output named (NULL or "default": the system's), at percent of full volume; nothing if the sound is off or
   there's no output */
void pc_audio_open(int percent, const char *output);
/* the volume, at once */
void pc_audio_volume(int percent);
/* the outputs, listed again: their count, then each one's name */
int pc_audio_outputs(void);
const char *pc_audio_output(int i);
/* the output named, at once (NULL: the default) */
void pc_audio_use(const char *name);
/* the game's last frame's sound queued: after each host_frame */
void pc_audio_frame(double slow);
void pc_audio_close(void);

#endif
