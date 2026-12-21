/* snd.h  The game's sound, as the front ends see it (snd.c): made on the game's thread a vertical blank at a time,
   the driver's voices and the music's streams mixed at 48 kHz */
#ifndef SND_H
#define SND_H

#include <stdint.h>

#define SND_RATE 48000
#define SND_FRAME_US 16683 /* a vertical blank at 59.94 Hz */

/* on unless --no-sound or CFJ_SOUND=0; off, the sound is still made (the game sees the music's streams end), as
   silence */
int snd_enabled(void);
void snd_disable(void);
/* stereo whatever the game asks: the arcade's test menu has stereo and monaural the wrong way round, and its
   factory setting, "stereo", has the driver and the streams play mono */
void snd_force_stereo(int on);
/* host_main.c's: the start, and each vertical blank's sound made */
void snd_start(void);
void snd_vsync(void);
/* the last vertical blank's stereo samples (800 or 801), and their count */
int snd_frame(const int16_t **out);
/* the blanks' sound to be heard, oldest first, one a call, and 0 when none is left: each blank's once, as first run
   (a blank run again after a state's load, in netplay, was heard then, or never was: a correction isn't played).
   Kept for the last 8 blanks */
int snd_heard(const int16_t **out);
uint32_t snd_base_us(void);
/* --wav: every vertical blank's sound into a WAV file; closed by snd_end */
void snd_wav(const char *path);
void snd_end(void);

#endif
