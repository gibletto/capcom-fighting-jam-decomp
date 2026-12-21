/* prof.h  The frame profiler for test runs on real hardware: each frame's time split into parts, rolled up a second
   at a time into a ring in RAM, and written out once, at the end. Nothing is written during play.

   A platform turns it on with prof_start (its clock: a raw tick count and its rate) and writes it out with
   prof_dump. Off, each call is a test of one global. Parts nest: a part's time inside another is taken off the
   other, so on the game's thread the parts and PROF_OTHER add up to the frame. The GS side's thread (gs_pipe), if
   there is one, has parts of its own, kept apart. VU1's programs, many a frame, are timed one in 8, each such time
   counted 8 times (and taken off the part they ran in): a clock read is a system call on some devices. */
#ifndef PROF_H
#define PROF_H

#include <stdint.h>

enum {
    PROF_GAME,   /* the game's own code, up to its wait for the vsync */
    PROF_VU1,    /* VU1's programs */
    PROF_BUILD,  /* the frame's packets read and its draws made (the DMA's chains, the GS side, the frame list) */
    PROF_SUBMIT, /* the back end's passes handed to the GPU */
    PROF_WAIT,   /* the picture shown: the GPU's end and the vsync waited for */
    PROF_SOUND,  /* the sound made for the frame */
    PROF_READ,   /* the disc and card read */
    PROF_SYNC,   /* the game's thread waiting for the GS side's (gs_pipe) */
    PROF_AGAIN,  /* the game's own code in frames run again after a load (netplay's corrections) */
    PROF_STATE,  /* the state saved or loaded (netplay) */
    PROF_FAULT,  /* the undo log's first writes to a page after a save (state_log.c) */
    PROF_NET,    /* netplay's session: its update and the polls */
    PROF_MARK,   /* a save's mark in the undo log (state_log.c's log_mark: its hot pages copied, a part opened) */
    PROF_COPY,   /* a save's or load's copy of the regions outside the undo log */
    PROF_TEXCOPY, /* the native side's copies of textures' texels sent (native_gs.c's host_put) */
    PROF_GSMEM,   /* texels written to GS memory (native_gs.c's n_trx_data) */
    PROF_PROTECT, /* the undo log's changes to its pages' protection (in a fault's, a mark's or a load's time) */
    PROF_UNLOG,   /* a load's pages put back from the undo log */
    PROF_IMAGES,  /* the back end's images made, filled and freed by the native side (gpu_api's image calls) */
    PROF_PASS,    /* the back end's passes handed over while the frame's draws are made (gpu_draw_end_pass) */
    PROF_OTHER,  /* the rest of the game's thread's frame (no part's) */
    PROF_PARTS
};

enum {
    PROF_DRAWS,    /* draws in the frame list */
    PROF_UPLOADS,  /* texture uploads */
    PROF_UP_BYTES, /* their bytes */
    PROF_PASSES,   /* passes (runs of draws into one target) given to the GPU */
    PROF_AGAINS,   /* frames run again */
    PROF_FAULTS,   /* the undo log's faults */
    PROF_TEXCOPY_FLT, /* page faults in PROF_TEXCOPY and PROF_GSMEM, and in the frame on any thread (prof_faults) */
    PROF_GSMEM_FLT,
    PROF_FRAME_FLT,
    PROF_PROTECTS, /* the undo log's protection changes (system calls) */
    PROF_UNLOGGED, /* the pages loads put back */
    PROF_GAME_FLT, /* page faults in PROF_GAME, PROF_BUILD (its texcopy and gsmem in it) and PROF_SUBMIT (prof_faults) */
    PROF_BUILD_FLT,
    PROF_SUBMIT_FLT,
    PROF_IMAGES_FLT, /* page faults in PROF_IMAGES and PROF_PASS (prof_faults) */
    PROF_PASS_FLT,
    PROF_COUNTS
};

extern int prof_on;

/* on: now() the clock in ticks, ticks_per_second its rate, max_seconds the seconds kept (the earliest are given up
   past it); thread(), if given, the calling thread's number (0 the game's, 1 the GS side's), else 0 */
void prof_start(uint64_t (*now)(void), uint64_t ticks_per_second, unsigned max_seconds, int (*thread)(void));
/* the busiest frames' tag: the value there at each one's end (the host's vsyncs), in place of its number */
void prof_slow_tag(const unsigned *tag);
/* the page faults so far, the calling thread's (whole 0) or the program's (1), for the fault counts; unset, they're
   0 (a read is a system call, a test run's switch: --prof-faults) */
void prof_faults(uint64_t (*count)(int whole));
/* each of the first max frames kept whole and written out by prof_dump (a test's split by frame; 0 none) */
void prof_frames(unsigned max);
/* a line of the header: what the run was on (model, clock, build, renderer) */
void prof_note(const char *key, const char *value);

/* (through the macros below) */
void prof_part_in(int part);
void prof_part_out(int part);
void prof_add_count(int counter, uint64_t n);
/* each frame's end (the host's frame loop, once a frame) */
void prof_end_frame(void);

#define prof_in(part)                                                                                              \
    do {                                                                                                           \
        if (prof_on)                                                                                               \
            prof_part_in(part);                                                                                    \
    } while (0)
#define prof_out(part)                                                                                             \
    do {                                                                                                           \
        if (prof_on)                                                                                               \
            prof_part_out(part);                                                                                   \
    } while (0)
#define prof_count(counter, n)                                                                                     \
    do {                                                                                                           \
        if (prof_on)                                                                                               \
            prof_add_count(counter, n);                                                                            \
    } while (0)
#define prof_frame()                                                                                               \
    do {                                                                                                           \
        if (prof_on)                                                                                               \
            prof_end_frame();                                                                                      \
    } while (0)

/* everything kept, a line at a time to line() (no newline in it): the notes, the costs of the clock and of a part,
   then a line a second. The lines given */
int prof_dump(void (*line)(const char *text));
/* how long the last prof_dump took, in microseconds, its lines' writing included */
unsigned prof_dump_us(void);

#endif
