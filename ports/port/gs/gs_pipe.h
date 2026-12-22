/* gs_pipe.h  The GS side on a thread of its own (--gs-pipe): the game's thread keeps the DMA, VIF1 and VU1, and
   what they hand the GIF (and the host's register writes, and the frame's end) is copied into a ring and run on the
   GS side's thread in the order sent, while the game goes on with its next frame. What the game reads back from the
   GS waits for it there: a read-back, the pictures, the checks, a state's save or load. The FINISH interrupt doesn't:
   the sender finds the FINISH writes in the packets' tags (gs_gif.c). With the pipe off, all of it runs on the
   caller's thread at once, as before. */
#ifndef GS_PIPE_H
#define GS_PIPE_H

#include <stddef.h>
#include <stdint.h>

#ifdef CFJ_NO_GS /* (a program without port/gs: all on the caller's thread) */

static inline int gs_pipe_start(int (*spawn)(void (*fn)(void)), size_t room)
{
    (void)spawn;
    (void)room;
    return 0;
}

static inline void gs_pipe_stop(void)
{
}

static inline int gs_pipe_away(void)
{
    return 0;
}

static inline int gs_pipe_here(void)
{
    return 0;
}

static inline void gs_pipe_frame(int ahead)
{
    (void)ahead;
}

#else

/* starts the GS side's thread with spawn (a platform's, which runs fn on a thread of its own and returns 1, or 0 if
   it can't), or the host's own threads when spawn is NULL; the ring holds room bytes (0: 4 MB). 0 when it couldn't
   start: the pipe stays off */
int gs_pipe_start(int (*spawn)(void (*fn)(void)), size_t room);
/* everything sent run, and the thread ended: the GS side is the caller's again */
void gs_pipe_stop(void);
/* the pipe is on and the caller isn't its thread: what touches the GS side goes through the pipe */
int gs_pipe_away(void);
/* the pipe is on and the caller is its thread */
int gs_pipe_here(void);

/* the time each side has waited for the other so far: the sender for room or jobs done, the GS side's for jobs */
void gs_pipe_waits(uint64_t *sender_ns, uint64_t *runner_ns);

/* fn run on the GS side's thread after what was sent before, on a copy of the n bytes at data (n at most a
   sixteenth of the ring) */
void gs_pipe_post(void (*fn)(void *data, size_t n), const void *data, size_t n);
/* the same, its data hn bytes at head then n at data */
void gs_pipe_post_two(void (*fn)(void *data, size_t n), const void *head, size_t hn, const void *data, size_t n);
/* fn(arg) run there, after everything sent before; returns when it's done */
void gs_pipe_call(void (*fn)(void *arg), void *arg);
/* returns when everything sent is done */
void gs_pipe_drain(void);
/* a frame sent: waits until no more than ahead frames are still to be done there */
void gs_pipe_frame(int ahead);

/* gs_gif.c: the images the sender sent again as they were, and new ones, to the log */
void gs_pipe_images(void);

#endif

#endif
