/* state.h  The game's state between frames, saved and loaded whole (state.c), for rollback and its tests: the
   regions each layer lists (its data that the game's frames read or write), and the game's stack where it waits for
   the vertical blank. */
#ifndef STATE_H
#define STATE_H

#include <stddef.h>
#include <stdint.h>

/* a region of the state, listed once before the first save */
void state_add(void *p, size_t n, const char *name);
/* one that the checksum covers too: the game's own data, the same on two hosts in step (no host pointers but
   into the executable, which the sum takes from its start) */
void state_add_summed(void *p, size_t n, const char *name);
/* one of which a save or load copies only the first *used bytes (the count listed before it, so loaded first) */
void state_add_used(void *p, size_t n, const uint32_t *used, const char *name);
/* a zone: a big region the frames write a little of. Its whole pages stay live, kept by the undo log (state_log.c):
   read-only between saves, a page's first write after one logged, a load putting back what it logged (copied whole
   where the log can't watch) */
void state_add_zone(void *p, size_t n, const char *name, int summed);
/* a zone of the host's own, its versions counted anew from each load (a rollback's differ from the first run's): out
   of the zones' sum too */
void state_add_host_zone(void *p, size_t n, const char *name);
/* told the runs of a zone's bytes that a load put back (a cache of them made to follow) */
void state_zone_restored(const void *zone, void (*fn)(void *p, size_t n));
/* before a write into a zone that the log doesn't see (a system call's: it fails on a read-only page) */
void state_touch(void *p, size_t n);
/* a moment's number (never 0), and whether n bytes at p in a zone have stayed as they were at that moment (0: written or
   put back by a load since, or not known) */
uint32_t state_moment(void);
int state_untouched(const void *p, size_t n, uint32_t moment);
/* each zone's pages written once, each byte as it was: their first touches (page faults) made now, not in play (a
   test run's switch: --prefault). Before the first save */
void state_prefault(void);
/* 1 when saves go through the undo log (a save is cheap: netplay may save every frame), 0 when they copy it all.
   Before the first save (or before the regions are listed) it says whether they will: the log failing to start
   then (no room) leaves whole copies, slow but right, and the "state:" line says so. */
int state_log_on(void);
/* run after each load, in the order given: the layers' caches of the state made to follow it */
void state_on_load(void (*fn)(void));
/* run before each save, load or dump: a layer's thread done with its part of the state */
void state_before(void (*fn)(void));

/* the regions' first bytes kept, after the lists and before the first frame, and put back: the game's data as a new
   run finds it (host_restart). 0 when they weren't kept (no room) */
void state_keep_first(void);
int state_first(void);

/* a saved state, in room of state_most() bytes (a netplay session's, or a test's) */
typedef struct STATE STATE;
size_t state_most(void);
STATE *state_new(void);              /* NULL when there's no room */
void state_save(STATE *s);
/* 0, and nothing loaded, when it holds no state or the game waits elsewhere on its stack than it did in the save */
int state_load(const STATE *s);
void state_unsaved(STATE *s);        /* marks one as holding no state (made in room that held anything) */
int state_kept(const STATE *s);
void state_tag(STATE *s, int tag);   /* the caller's own number for it (a frame) */
int state_tag_of(const STATE *s);

/* the checksum of the summed regions: as they are now, or as a state holds them */
uint32_t state_sum_now(void);
uint32_t state_checksum(const STATE *s);
/* the zones' (the undo log's) as they are now, all but the host's own: the state tests' */
uint32_t state_sum_zones(void);
/* delay-based netplay's: a part of them (of parts) as they are now, mixed into h */
uint32_t state_sum_part(uint32_t h, unsigned part, unsigned parts);
/* this executable's place, from which the sum counts a number in it (a pointer there) */
void state_image(uint32_t *lo, uint32_t *hi);
/* where the summed regions lie in it, and its size: two programs with the same layout sum the same game alike (a
   pointer counted by where it points); others' sums differ */
uint64_t state_layout(void);
/* the summed regions as they are now into PREFIX.bin, and PREFIX.txt: the image's bounds, then each region's name,
   address and size (--state-dump; tools/state_diff.py compares two hosts') */
void state_dump(const char *prefix);

/* the layers' lists (each in its own file) */
void host_state(void);    /* host_main.c: the game's data, memory and stack, the EE's registers, the pads */
void cri_host_state(void);
void cse_host_state(void);
void sce_host_state(void);
void files_state(void);
void mcard_state(void);
void namco_host_state(void); /* the arcade's */
void gs_state(void);      /* the GS's memory and registers, the GIF, VU1 */

/* the game's stack where it waits (host_main.c) */
size_t host_stack_size(void);
void host_stack_save(void *to);
int host_stack_load(const void *from);

#endif
