/* movie_ahead.h  A front end's own movie player for cri_host.c's: one that reads and decodes the file on a thread of
   its own, ahead of the game. Which frame is shown when is still cri_host.c's, by the vertical blanks. Nothing of it
   is in the state, so it's for programs that load none. */
#ifndef MOVIE_AHEAD_H
#define MOVIE_AHEAD_H

#include <stdint.h>

/* a frame's rows: w pixels (R, G, B, 0x80) then MOVIE_PAD more of the last one, and MOVIE_PAD rows of the last row
   after the h rows, so a filter reading past the edge finds the edge's colours */
#define MOVIE_PAD 8

typedef struct {
    /* the movie at ofst in disc handle's file, size bytes, for frames of w by h: 1 once its header is read, else 0 */
    int (*open)(int handle, uint32_t ofst, uint32_t size, int w, int h);
    void (*info)(int *w, int *h, uint32_t *rate_num, uint32_t *rate_den);
    /* frame no's rows, waited for; NULL past the last. They stay until the frame two after it is asked for */
    const uint32_t *(*frame)(uint32_t no);
    /* the sound's ADX file, as sfd_audio_read */
    int (*sound)(void *user, uint32_t ofst, void *buf, uint32_t size);
    void (*close)(void);
} MOVIE_AHEAD;

extern const MOVIE_AHEAD *movie_ahead; /* (cri_host.c's: NULL when the game's thread decodes) */

#endif
