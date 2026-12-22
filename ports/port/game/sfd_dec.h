/* sfd_dec.h  A Sofdec movie (SFD) taken apart and decoded (sfd_dec.c): an MPEG program stream with MPEG-1 video
   and its sound as an ADX file in audio stream 0. cri_host.c's player shows its frames and plays its sound. */
#ifndef SFD_DEC_H
#define SFD_DEC_H

#include <stdint.h>

typedef struct SFD_DEC SFD_DEC;
typedef struct SFD_AUDIO SFD_AUDIO;

/* reads as disc_read: size bytes of the source at ofst into buf, the count read or -1 */
typedef int (*SFD_READ)(void *user, uint32_t ofst, void *buf, uint32_t size);

/* a movie of size bytes read through read; NULL if it isn't one */
SFD_DEC *sfd_dec_open(SFD_READ read, void *user, uint32_t size);
/* the same with the decoder's memory the host's, outside the state, and the file's sound given to sound as it's come to */
SFD_DEC *sfd_dec_open_host(SFD_READ read, void *user, uint32_t size,
                           void (*sound)(void *user, const uint8_t *p, uint32_t n), void *sound_user);
void sfd_dec_close(SFD_DEC *d);
/* the file taken apart one packet further (its video kept for the decoder): -1 at its end */
int sfd_dec_demux(SFD_DEC *d);
/* the video's size and frame rate (rate_num / rate_den frames a second) */
void sfd_dec_info(const SFD_DEC *d, int *w, int *h, uint32_t *rate_num, uint32_t *rate_den);
/* the next frame decoded: 1, or 0 at the video's end */
int sfd_dec_next(SFD_DEC *d);
/* the next frame decoded as far as its first share / of of macroblocks: 1 with it done, -1 with it
   begun (the next call goes on with it), 0 at the video's end */
int sfd_dec_part(SFD_DEC *d, int share, int of);
/* the last frame decoded, as the IPU gives Sofdec's: 32-bit pixels (R, G, B, then 0x80 for alpha) in 16x16 blocks,
   the blocks a column at a time, into out of w by h (both multiples of 16; the frame at its top left) */
void sfd_dec_blocks(const SFD_DEC *d, uint32_t *out, int w, int h);
/* the same pixels as rows, w by h, each row's last repeated pad times after it and the last row pad times after that */
void sfd_dec_rows(const SFD_DEC *d, uint32_t *out, int w, int h, int pad);
/* a movie's sound, read on its own (outside the state, its demuxer the host's): NULL if there's no room */
SFD_AUDIO *sfd_audio_open(SFD_READ read, void *user, uint32_t size);
void sfd_audio_close(SFD_AUDIO *a);
/* the sound's ADX file: as disc_read, taking the stream apart further as it's needed (forward only) */
int sfd_audio_read(void *audio, uint32_t ofst, void *buf, uint32_t size);
/* the decoders' memory, in the state (a load puts a movie back as it played) */
void sfd_dec_state(void);

#endif
