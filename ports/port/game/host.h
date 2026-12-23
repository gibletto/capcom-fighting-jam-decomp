/*
 * host.h  The host's side of the game: its log, its frame, and what the libraries below the foundation library
 * share.
 */

#ifndef HOST_H
#define HOST_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

/* the log (stderr, and the file --log names) */
void host_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
extern unsigned host_log_lines; /* the lines logged so far */
/* when set, each line logged (with its newline) goes here and nowhere else: a front end's writer on another thread
   (the MiSTer's), which writes it to stderr and host_log_file() */
extern void (*host_log_out)(const char *line, size_t n);
FILE *host_log_file(void); /* --log's file, or NULL */
/* a stub's first call, on the log (port/tools/gen_stubs.py's) */
void host_stub(const char *name, int *said);
/* the game stopped on an error (common.h's HANG) */
void host_hang(void);
/* a host error before or outside the game: logged, and the program ends */
void host_fatal(const char *format, ...) __attribute__((format(printf, 1, 2), noreturn));
extern void (*host_fatal_hook)(const char *message); /* a front end's: shows the error before the program ends */
/* the log's lines kept in memory from now on (bytes of room), not written as they come (a slow card's writes kept out
   of the frames being timed); host_log_release writes them, and host_fatal does */
void host_log_hold(size_t bytes);
void host_log_release(void);

/* the run (host_main.c): an option of argv's at *i, taken (and *i moved past its value) or 0; the start, once the
   options are in (the user's files, the program's cut data, the game's thread); a frame, the game's run to its
   next wait for the vertical blank and the blank, 0 once the game has ended; the end's report */
int host_option(int argc, char **argv, int *i);
long host_frames(void); /* --frames, 600 when not given */
extern int host_test_run; /* --test-run's seconds, or 0 */
/* the profiler's clock (--prof), before host_start: the host's own (host_clock_ns) if not given */
void host_prof_clock(uint64_t (*now)(void), uint64_t ticks_per_second);
void host_start(void);
int host_frame(void);
/* the game started again from its first frame, in this run (the menu's restart, a netplay session begun or ended):
   0 when it can't be. host_can_restart is set before host_start by a front end that will ask. The paths of the card
   and the backup memory, changed before the call, are read again */
extern int host_can_restart;
int host_restart(void);
void host_end(void);
/* netplay's frames: the press list's pads for the next frame (when there is one, a test's), and a frame run with
   host_pad as it is; again: run a second time after a load, so nothing shown, logged or heard */
void host_presses(void);
int host_run(int again);
extern int host_replay; /* in a frame run again */
/* the next frames host_frame and host_run run undrawn, sound and all: a front end's catch-up after a late one */
extern int host_draw_skip;
/* rollback's tests (host_test.c), set by the environment: the pads' (after the route's), each frame's (after its
   blank), a session run's (before it), a session checksum's, the end's */
void host_test_pads(void);
void host_test_frame(void);
void host_test_flip(void);
void host_test_sum_parts(void);
void host_test_end(void);
int host_wait_settled(void); /* the game waits where it did the frame before: a load can put it back there */
uint64_t host_data_id(void); /* the game's program, as the data has it (after host_start) */
extern const char host_render[]; /* the renderer built in: "exact" or "native" (render_kind.c) */

/* gs_host.c: the picture the display shows (0x00RRGGBB), at most max_w by max_h; 0 when there's none */
int gs_host_picture(uint32_t *pic, int max_w, int max_h, int *w, int *h);

/* the game's thread gives the host the vertical blank: it comes back after it (the host's frame) */
void host_vsync_wait(void);
/* vertical blanks since the start */
extern unsigned host_vsyncs;

/* the user's copy (files.c): the disc's or DVD's files, the security card's, and the program's */
int files_open(const char *data, const char *card);
/* a file of the disc by its path (case ignored, '\\' or '/', a ";1" ignored): its handle, or -1 */
int disc_open(const char *path);
int disc_read(int handle, uint32_t offset, void *buf, uint32_t size);
uint32_t disc_size(int handle);
void disc_close(int handle);
int disc_same(int a, int b); /* both open, and the same file */
/* a file of the image to hold in memory (1 when there's room), read by a thread that calls disc_hold_run, which
   returns when it is all there: the steps of 128 KB read; the game's reads from it then cost a copy */
int disc_hold(const char *path);
uint32_t disc_hold_run(void);
void disc_hold_report(void);
/* a read the game will make later: a thread of the front end's (one that calls disc_ahead_run whenever
   disc_ahead_wake is called) makes it before, and the game's costs a copy. Without disc_ahead_wake, nothing */
void disc_ahead(int handle, uint32_t offset, uint32_t size);
extern void (*disc_ahead_wake)(void);
/* the disc for a thread of the front end's: its own reader, that reads files the game's thread has open */
typedef struct DISC_READER DISC_READER;
DISC_READER *disc_reader_open(void);
int disc_reader_read(DISC_READER *r, int handle, uint32_t offset, void *buf, uint32_t size);
void disc_ahead_run(DISC_READER *r);
/* a file of the security card: its bytes (malloc'd) and size, or NULL */
uint8_t *card_file(const char *name, uint32_t *size);
/* the card's pages let go where memory is short (the game reads its files at its start), to be read again from its
   zip if it wants another */
void files_card_done(void);

/* MAME's zip of a set (port/sys/set_zip.c): the security card's */
typedef struct SET_ZIP SET_ZIP;
SET_ZIP *set_zip_open(const char *path);
int set_zip_has(const SET_ZIP *zip, const char *name, uint32_t size);
int set_zip_read(SET_ZIP *zip, const char *name, uint8_t *dst, uint32_t size, void (*on_step)(uint32_t done));
uint32_t set_zip_crc(const SET_ZIP *zip, const char *name);
void set_zip_close(SET_ZIP *zip);

/* the program's cut data (cut_data.c): the sound banks' bytes, from the user's FJMLOAD or SLUS_209.50; 0 when
   they aren't the build's */
int cut_data_load(const uint8_t *elf, uint32_t size);

/* the arcade's backup memory's file (namco_host.c), or NULL to keep it in memory */
extern const char *host_backup_path;
/* the PS2 programs' memory card in port 0 (mcard.c), a .ps2 image, or NULL for none (--memcard) */
extern const char *host_memcard_path;

/* host_save.c: a whole file written to PATH.new and renamed over PATH (0, or -1 with the old file kept);
   host_save gives it to host_save_hook when a front end has set one (a thread of its own), else writes it now */
int host_save_file(const char *path, const void *data, uint32_t size);
extern void (*host_save_hook)(const char *path, const void *data, uint32_t size);
void host_save(const char *path, const void *data, uint32_t size);

/* host_save.c: the date and time the game's clock reads (sceCdReadClock, the card's files): a fixed one, 2005-01-01
   12:00, so that runs repeat, or with host_clock_live the host's local time (a front end's) */
typedef struct {
    int year, month, day, hour, minute, second;
} HOST_DATE;
extern int host_clock_live;
void host_date(HOST_DATE *d);

/* host_clock.c: a monotonic clock, in nanoseconds */
uint64_t host_clock_ns(void);

/* host_main.c: the host's copy of the EE register at adrs */
void *host_ee_reg(unsigned int adrs);
unsigned char *host_memory(void); /* the game's memory (its one malloc): its layout is the same in every build */

/* gs_host.c: writes the picture the display shows as a BMP; 0 when there's none */
int gs_host_shot(const char *path);
/* --gs-pipe on: the GS side on a thread of its own (gs_pipe.h), started by host_start with the front end's spawn
   (NULL: the host's threads) */
extern int host_gs_pipe;
extern int (*host_gs_spawn)(void (*fn)(void));
/* gs_host.c: the vertical blank's display registers, for the GS side's thread (gs_pipe) to show them by */
void gs_host_vsync(void);
extern int (*gs_host_shot_hook)(const char *path); /* a front end's renderer's own picture for gs_host_shot */
int host_write_bmp(const char *path, const uint32_t *pic, int w, int h); /* 0xRRGGBB pixels */

/* the pads (sce_host.c): a DUALSHOCK 2's buttons, pressed high, as ps2PAD.c's ix.sw has them (HOST_PAD_ bits), and
   its sticks (right x, y, left x, y; 0x80 at rest) */
#define HOST_PAD_L2 0x0001
#define HOST_PAD_R2 0x0002
#define HOST_PAD_L1 0x0004
#define HOST_PAD_R1 0x0008
#define HOST_PAD_TRIANGLE 0x0010
#define HOST_PAD_CIRCLE 0x0020
#define HOST_PAD_CROSS 0x0040
#define HOST_PAD_SQUARE 0x0080
#define HOST_PAD_SELECT 0x0100
#define HOST_PAD_L3 0x0200
#define HOST_PAD_R3 0x0400
#define HOST_PAD_START 0x0800
#define HOST_PAD_UP 0x1000
#define HOST_PAD_RIGHT 0x2000
#define HOST_PAD_DOWN 0x4000
#define HOST_PAD_LEFT 0x8000
typedef struct {
    uint16_t buttons;
    uint8_t stick[4];
} HOST_PAD;

extern HOST_PAD host_pad[2];

/* the arcade cabinet's own buttons, held (namco_host.c): the test switch, the service button */
#define HOST_CAB_TEST 0x01
#define HOST_CAB_SERVICE 0x02
extern uint8_t host_cabinet;

/* host_fight.c: the fight's state as the game keeps it, for OSC (a front end's) and a netplay match's report */
typedef struct {
    int pl_type;           /* the character, as the game numbers them */
    int vital, vital_max;  /* the vitality left, of the most */
    int super;             /* the super gauge */
    int stun, stun_max;
    int rounds;            /* rounds won */
    int dead;              /* knocked out */
    int in;                /* in the fight */
    int cpu;               /* played by the game */
    int team[2], team_n;   /* the side's fighters, in the order picked */
    int order;             /* the one of them in this round */
    int combo;             /* the hits it has just now in a row */
    int finish;            /* the attack it won the round with (player.h's WAZA_), -1 none */
} HOST_FIGHTER;
typedef struct {
    HOST_FIGHTER pl[2];
    int round_time;        /* the round's clock */
    int round_no;
    int winner;            /* the round's: 0 or 1, -1 none yet */
    int time_over;
    int training;
    int versus;            /* two sides' match, not training */
    int rounds_each;       /* a fighter's rounds don't end with it: the first to win so many (0: a fighter a round) */
    int decided;           /* the round has ended */
    int end;               /* (decided) how: 0 a KO, 1 both, 2 as much life left, 3 the time up */
    int won;               /* the sides that have won the match, a bit each */
} HOST_FIGHT;
/* 1 and the state when a fight is on */
int host_fight(HOST_FIGHT *f);
/* the game's steps, its first four bytes (r_no_0 to r_no_3), or NULL before it has them */
const unsigned char *host_steps(void);

/* the sound engine's and the movie's servers, run at the vertical blank (cri_host.c, cse_host.c) */
void cri_vsync(void);

#endif
