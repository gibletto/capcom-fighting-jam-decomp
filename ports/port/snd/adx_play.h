/* adx_play.h  The music's streams (adx_play.c): ADX files of the disc decoded as they play, at 48 kHz, looping at
   their loop points */
#ifndef ADX_PLAY_H
#define ADX_PLAY_H

#include <stdint.h>

#define ADX_PLAY_MAX 2 /* the game's (ADXT) */
#define ADX_PLAY_MOVIE 2 /* the movie's sound */
#define ADX_PLAY_STREAMS 3

enum { ADX_PLAY_STOP, ADX_PLAY_PLAYING, ADX_PLAY_END, ADX_PLAY_ERROR };

/* stream s starts the ADX file at ofst in the disc's file handle (size bytes); ADX_PLAY_ERROR if it isn't one */
int adx_play_start(int s, int handle, uint32_t ofst, uint32_t size);
/* stream s starts an ADX file read through read (as disc_read, user its first argument), without its loop: the
   movie's sound (cri_host.c) */
int adx_play_start_read(int s, int (*read)(void *user, uint32_t ofst, void *buf, uint32_t size), void *user);
void adx_play_stop(int s);
/* the stream's start's own number (never 0, none alike) while it plays, else 0 */
uint32_t adx_play_started(int s);
/* the stream that start was stopped, if it's still that one's (snd_req.c's: a start a frame run again doesn't make) */
void adx_play_stop_started(uint32_t started);
/* the ADX file at ofst in the disc's file handle (or read through read, handle -1) played: ADX_PLAY_PLAYING, and its
   length in samples (0 for one that loops, never ending), or ADX_PLAY_ERROR if it isn't one played here. The game's
   view of a stream (cri_host.c) is timed by this and the frames, not by the stream heard */
int adx_play_length(int handle, int (*read)(void *user, uint32_t ofst, void *buf, uint32_t size), void *user,
                    uint32_t ofst, uint32_t size, uint32_t *samples);
void adx_play_pause(int s, int on);
/* its volume in tenths of a decibel: 0 full, -999 silent */
void adx_play_volume(int s, int vol);
/* every stream's output mono */
void adx_play_mono(int on);
/* the game's mono ignored (kept, for when this is turned off) */
void adx_play_force_stereo(int on);
int adx_play_stat(int s);
/* whether the streams' next n samples can be mixed with no read (the disc's are the game's thread's): what they take
   read now */
int adx_play_ready(int n);
/* the streams' next n stereo samples added into mix */
void adx_play_mix(int32_t *mix, int n);
void adx_play_reset(void);

#endif
