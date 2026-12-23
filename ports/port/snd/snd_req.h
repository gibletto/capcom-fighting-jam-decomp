/* snd_req.h  The game's sound requests a frame at a time (snd_req.c): the sound is outside the state, so a frame
   run again after a load plays only what its earlier run didn't, and stops what that run started and this one
   doesn't */
#ifndef SND_REQ_H
#define SND_REQ_H

#include <stdint.h>

enum { SND_REQ_CSE, SND_REQ_ADX };

/* a request in the frame now running (its n bytes, at most SND_REQ_DATA): 1 when it's to be carried out now, 0 when
   the frame's earlier run made it and what it started plays on */
#define SND_REQ_DATA 72
int snd_req(int kind, const void *data, unsigned n);
/* after a 1: what the request just carried out started (the driver's or the streams' own number, not 0), for
   snd_req_frame to stop if a later run of the frame doesn't make it */
void snd_req_started(uint32_t undo);
/* frame v's end (snd_vsync): what its earlier run requested and this one didn't stopped */
void snd_req_frame(unsigned v);
/* CFJ_SND_LOG=FILE: each frame's requests as last run, a line each (tests: a run with rollbacks against one
   without); written as frames leave the log, the rest at the end */
void snd_req_end(void);
/* the frames kept forgotten: the game starts again (snd_start) */
void snd_req_reset(void);

#endif
