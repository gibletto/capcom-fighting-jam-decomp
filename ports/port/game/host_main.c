/*
 * host_main.c  The host's run of the game: its main() on a coroutine of its own, a vertical blank each time it waits
 * for one, a log. The headless program (headless.c) runs N frames; a front end (port/pc) shows them.
 *
 *   cfj_headless_arcade --data DVD --card fghtjam.zip [--backup FILE] [--memcard FILE] [--frames N] [--press P]... [--check N]
 *       [--shot V,V...] [--gs-dump] [--gs-plain] [--gs-renderer shadow] [--gs-threads N] [--gs-prof FILE] [--vu1 c|interp|check] [--vu1-four-check]
 *       [--crtc sharp|merge] [--log FILE] [--prof on|off] [--prof-faults] [--prefault on|off] [--test-run SECONDS]
 *   cfj_headless_us --data DISC [the same]
 *
 * --press VSYNC:BUTTON[+BUTTON...][:FRAMES[:PAD]] holds buttons (cross, start, up, l1...) from a vertical blank; on
 * the arcade the pads are its switches, select a coin, and test and service its cabinet's buttons (namco_host.c).
 * --check N logs the state's checksum every N vertical blanks, and the game's (state_sum_listed, netplay's), which
 * programs that lay the game out otherwise can compare: two runs' logs are the same when the game is deterministic;
 * --state-dump V,V... writes the summed state at those blanks (state_V.bin and .txt, state_dump).
 * DVD or DISC is an ISO or BIN image, a CHD (MAME's arcade DVD, or a DVD's), or a folder of the disc's files.
 * The arcade's backup memory stays in memory unless --backup names its file; the PS2 programs have no memory card
 * unless --memcard names one (a .ps2 image, made if there's no file).
 * --prof on times each frame's parts (prof.h) and logs them at the end; --test-run SECONDS plays the program's own
 * route for that long (2600 frames at least) with --prof on (unless a --prof off comes after it). --prof-faults
 * counts page faults in its texture copies' parts and frames (Linux): a test switch, for where a slow frame's time
 * goes. --prefault on makes the state's zones' first touches at start-up (state_prefault; on by default on Linux,
 * where a first touch in a frame costs a page fault: about 12 us each on the MiSTer, 846 of them at a round's start).
 */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* (RUSAGE_THREAD) */
#endif

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __linux__
#include <sys/resource.h>
#endif

#include "build_id.h"
#include "coro.h"
#include "cut_table.h"
#include "decomp.h"
#include "gs.h"
#include "gs_pipe.h"
#include "host.h"
#include "mcard.h"
#include "native.h"
#include "prof.h"
#include "snd.h"
#include "state.h"
#include "state_sum.h"

void game_main(void); /* the game's main() (src/main.c, compiled with main=game_main) */

static FILE *log_file;
static coro *host_coro;
static coro *game_coro;
static int game_ended;
static unsigned restart_at; /* --restart-test */
unsigned host_vsyncs;
const char *host_backup_path;
const char *host_memcard_path;
uint8_t host_cabinet;

/* the EE's registers the foundation library writes and reads (eeregs.h's EE_REG): a copy each, by address */
unsigned int host_ee_regs[2][4096][4] __attribute__((aligned(16)));

void *host_ee_reg(unsigned int adrs)
{
    return host_ee_regs[(adrs >> 25) & 1][(adrs >> 4) & 0xFFF];
}

/* the game's memory: foundaps2.c's malloc of FL_MAIN_MEMORY_SIZE, the one the game makes (-Dmalloc=game_malloc).
   It starts on a 64 KB boundary whatever the build: the game's blocks are aligned by their addresses, so its
   layout, and what a block holds before the game fills it, are the same in every build */
#define GAME_MEMORY_SIZE 0x1A00000
#define GAME_MEMORY_ALIGN 0x10000
static unsigned char game_memory_space[GAME_MEMORY_SIZE + GAME_MEMORY_ALIGN];
static unsigned char *game_memory;

static unsigned char *memory(void)
{
    if (game_memory == NULL) {
        uintptr_t a = ((uintptr_t)game_memory_space + GAME_MEMORY_ALIGN - 1) & ~(uintptr_t)(GAME_MEMORY_ALIGN - 1);

        game_memory = game_memory_space + (a - (uintptr_t)game_memory_space);
    }
    return game_memory;
}

unsigned char *host_memory(void)
{
    return memory();
}

static int memory_given; /* (game_malloc gives it once a start) */

void *game_malloc(unsigned int size)
{
    if (memory_given || size > GAME_MEMORY_SIZE) {
        host_log("game_malloc %u: the game's memory is given once", size);
        return NULL;
    }
    memory_given = 1;
    return memory();
}

void game_free(void *p)
{
    host_log("game_free %p: the game's memory is never given back", p);
}

/* the state's checksum: the game's data and bss (game_begin.c to game_end.c) and its memory, 64-bit FNV-1a */
void sce_host_restart(void);
extern char game_data_begin[], game_data_end[], game_bss_begin[], game_bss_end[];

static uint64_t fnv(uint64_t h, const unsigned char *p, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) {
        h = (h ^ p[i]) * 0x100000001B3ull;
    }
    return h;
}

static uint64_t host_checksum(void)
{
    uint64_t h = 0xCBF29CE484222325ull;

    h = fnv(h, (unsigned char *)game_data_begin, game_data_end - game_data_begin);
    h = fnv(h, (unsigned char *)game_bss_begin, game_bss_end - game_bss_begin);
    return fnv(h, memory(), GAME_MEMORY_SIZE);
}

/* the game's steps (system.h's SysAllWork, r_no_0 to r_no_3; host_fight.c): logged as they change */
static void trace_steps(void)
{
    static uint32_t last = 0xFFFFFFFF;
    const unsigned char *Sys = host_steps();
    uint32_t now;

    if (Sys == NULL) {
        return;
    }
    now = Sys[0] | Sys[1] << 8 | Sys[2] << 16 | (uint32_t)Sys[3] << 24;
    if (now != last) {
        host_log("vsync %u: steps %d %d %d %d", host_vsyncs, Sys[0], Sys[1], Sys[2], Sys[3]);
        last = now;
    }
}

/* the scratchpad (flps2dma.h's FL_SPR_ADRS): a zone of the state, page-aligned */
unsigned char host_spr[0x4000] __attribute__((aligned(4096)));

/* the log's lines kept in memory (host_log_hold) until host_log_release, or NULL */
static char *log_held;
static size_t log_held_size, log_held_used;
static unsigned log_held_full;

unsigned host_log_lines;
void (*host_log_out)(const char *line, size_t n);

FILE *host_log_file(void)
{
    return log_file;
}

static void log_v(const char *format, va_list ap)
{
    va_list copy;

    __atomic_add_fetch(&host_log_lines, 1, __ATOMIC_RELAXED); /* (lines come from several threads) */
    if (host_log_out != NULL) {
        char line[1024];
        int n = vsnprintf(line, sizeof line - 1, format, ap);

        n = n < 0 ? 0 : n > (int)sizeof line - 2 ? (int)sizeof line - 2 : n;
        line[n++] = '\n';
        host_log_out(line, (size_t)n);
        return;
    }
    va_copy(copy, ap);
    vfprintf(stderr, format, ap);
    fputc('\n', stderr);
    if (log_file != NULL && log_held != NULL) {
        size_t room = log_held_size - log_held_used;
        int n = vsnprintf(log_held + log_held_used, room, format, copy);

        if (n >= 0 && (size_t)n + 1 < room) {
            log_held_used += (size_t)n;
            log_held[log_held_used++] = '\n';
        } else {
            log_held_full++; /* (the line lost: counted, said at the release) */
        }
    } else if (log_file != NULL) {
        vfprintf(log_file, format, copy);
        fputc('\n', log_file);
        fflush(log_file);
    }
    va_end(copy);
}

void host_log_hold(size_t bytes)
{
    log_held = log_file != NULL ? malloc(bytes) : NULL;
    log_held_size = bytes;
    log_held_used = 0;
    log_held_full = 0;
}

void host_log_release(void)
{
    char *held = log_held;

    if (held == NULL) {
        return;
    }
    log_held = NULL;
    fwrite(held, 1, log_held_used, log_file);
    fflush(log_file);
    free(held);
    if (log_held_full != 0) {
        host_log("the log's room in memory was full: %u lines lost", log_held_full);
    }
}

/* text for the log file only, in one write (a device's console is slow with a lot of it: the 3DS's took 13 s for
   the profiler's 320 KB) */
static void log_text(const char *text, size_t n)
{
    if (log_file == NULL) {
        fwrite(text, 1, n, stderr);
    } else if (log_held == NULL) {
        fwrite(text, 1, n, log_file);
        fflush(log_file);
    } else if (n < log_held_size - log_held_used) {
        memcpy(log_held + log_held_used, text, n);
        log_held_used += n;
    } else {
        log_held_full++;
    }
}

void host_log(const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    log_v(format, ap);
    va_end(ap);
}

void (*host_fatal_hook)(const char *message);

void host_fatal(const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    log_v(format, ap);
    va_end(ap);
    host_log_release();
    if (host_fatal_hook != NULL) {
        char message[512];

        va_start(ap, format);
        vsnprintf(message, sizeof message, format, ap);
        va_end(ap);
        host_fatal_hook(message);
    }
    exit(1);
}

void host_stub(const char *name, int *said)
{
    if (!*said) {
        *said = 1;
        host_log("stub: %s (vsync %u)", name, host_vsyncs);
    }
}

void host_hang(void)
{
    host_log("the game stopped on an error (HANG) at vsync %u", host_vsyncs);
    game_ended = 1;
    for (;;) {
        coro_switch(host_coro);
    }
}

/* the game's stack, kept in the state: from below where it waits (the switch's own frames) to game_entry's frame.
   A load puts it back only where the game waits at the same depth, so that the switch's saved stack pointer still
   fits it; the wait keeps the callee-saved registers on the stack, so that the loaded stack brings back its own */
#define STACK_BELOW 1024
#define STACK_KEPT (128 * 1024)
static unsigned char *stack_top, *stack_wait, *stack_was;

__attribute__((noinline)) void host_vsync_wait(void)
{
    __builtin_unwind_init();
    stack_was = stack_wait;
    stack_wait = __builtin_frame_address(0);
    coro_switch(host_coro);
}

/* the game waits where it waited the frame before: after the first frame (the arcade's waits deeper in its start),
   where every frame waits, so where a load can put it back */
int host_wait_settled(void)
{
    return stack_wait != NULL && stack_wait == stack_was;
}

size_t host_stack_size(void)
{
    return sizeof(void *) + sizeof(size_t) + STACK_KEPT;
}

void host_stack_save(void *to)
{
    unsigned char *at = to, *from = stack_wait - STACK_BELOW;
    size_t n = (size_t)(stack_top - from);

    if (n > STACK_KEPT) {
        host_fatal("state: the game's stack (%u bytes) is more than is kept", (unsigned)n);
    }
    memcpy(at, &stack_wait, sizeof stack_wait);
    memcpy(at + sizeof stack_wait, &n, sizeof n);
    memcpy(at + sizeof stack_wait + sizeof n, from, n);
}

int host_stack_load(const void *from)
{
    const unsigned char *at = from;
    unsigned char *wait;
    size_t n;

    memcpy(&wait, at, sizeof wait);
    memcpy(&n, at + sizeof wait, sizeof n);
    if (wait != stack_wait) {
        return 0;
    }
    memcpy(stack_wait - STACK_BELOW, at + sizeof wait + sizeof n, n);
    return 1;
}

static void game_entry(void *arg)
{
    (void)arg;
    stack_top = (unsigned char *)__builtin_frame_address(0) + 2 * sizeof(void *);
    game_main();
    host_log("game_main returned");
    game_ended = 1;
    for (;;) {
        coro_switch(host_coro);
    }
}

/* the vertical blank: the field changes, the foundation library's callback runs, and the middleware's */
static unsigned check_every; /* --check */
static char state_dumps[256]; /* --state-dump: ",V,V...," */

/* --press: buttons held over vertical blanks, a headless run's input */
typedef struct {
    unsigned from;
    unsigned frames;
    int pad;
    uint16_t buttons;
    uint8_t cabinet; /* the arcade's test switch and service button */
} PRESS;

static PRESS presses[64];
static int press_count;

static const struct {
    const char *name;
    uint16_t bit;
} button_names[] = {
    { "l2", HOST_PAD_L2 }, { "r2", HOST_PAD_R2 }, { "l1", HOST_PAD_L1 }, { "r1", HOST_PAD_R1 },
    { "triangle", HOST_PAD_TRIANGLE }, { "circle", HOST_PAD_CIRCLE }, { "cross", HOST_PAD_CROSS },
    { "square", HOST_PAD_SQUARE }, { "select", HOST_PAD_SELECT }, { "l3", HOST_PAD_L3 }, { "r3", HOST_PAD_R3 },
    { "start", HOST_PAD_START }, { "up", HOST_PAD_UP }, { "right", HOST_PAD_RIGHT }, { "down", HOST_PAD_DOWN },
    { "left", HOST_PAD_LEFT }, { "test", 0 }, { "service", 0 },
};

/* VSYNC:BUTTON[+BUTTON...][:FRAMES[:PAD]], FRAMES 4 and PAD 1 when not given */
static void add_press(const char *text)
{
    PRESS *p = &presses[press_count];
    char names[128];
    char *name;
    unsigned frames = 4;
    int pad = 1;
    int n;

    if (press_count == 64 || sscanf(text, "%u:%127[a-z0-9+]%n", &p->from, names, &n) < 2) {
        host_fatal("--press %s: VSYNC:BUTTON[+BUTTON...][:FRAMES[:PAD]]", text);
    }
    if (text[n] == ':') {
        sscanf(text + n + 1, "%u:%d", &frames, &pad);
    }
    p->frames = frames;
    p->pad = pad == 2;
    p->buttons = 0;
    p->cabinet = 0;
    for (name = strtok(names, "+"); name != NULL; name = strtok(NULL, "+")) {
        size_t i;

        for (i = 0; i < sizeof button_names / sizeof button_names[0]; i++) {
            if (!strcmp(name, button_names[i].name)) {
                p->buttons |= button_names[i].bit;
                p->cabinet |= !strcmp(name, "test") ? HOST_CAB_TEST : !strcmp(name, "service") ? HOST_CAB_SERVICE : 0;
                break;
            }
        }
        if (i == sizeof button_names / sizeof button_names[0]) {
            host_fatal("--press %s: no button %s", text, name);
        }
    }
    press_count++;
}

/* the pads' buttons for the frame the game is about to run */
static void set_pads(void)
{
    int i;

    if (press_count == 0) {
        return;
    }
    host_pad[0].buttons = 0;
    host_pad[1].buttons = 0;
    host_cabinet = 0;
    for (i = 0; i < press_count; i++) {
        if (host_vsyncs >= presses[i].from && host_vsyncs < presses[i].from + presses[i].frames) {
            host_pad[presses[i].pad].buttons |= presses[i].buttons;
            host_cabinet |= presses[i].cabinet;
        }
    }
}

/* --shot: the vsyncs whose picture is written out */
static unsigned shots[64];
static int shot_count;
#ifndef CFJ_NO_GS
static int gs_dump; /* --gs-dump: the GS's memory too, at the shots */
#endif
int host_gs_pipe;
int (*host_gs_spawn)(void (*fn)(void));

static void add_shots(const char *text)
{
    while (*text != '\0' && shot_count < 64) {
        char *end;

        shots[shot_count++] = (unsigned)strtoul(text, &end, 0);
        text = *end == ',' ? end + 1 : end;
        if (end == text && *text != '\0') {
            host_fatal("--shot %s: vsyncs, by commas", text);
        }
    }
}

#ifndef CFJ_NO_GS
/* --gs-prof: the GS's costs, a line a vsync */
static FILE *gs_prof_file;
static uint64_t gs_prof_last; /* the last line's time: a line's frame_us is the whole turn since, the game's too */

typedef struct {
    unsigned vsync;
    GSProfile p;
} ProfLine;

static void gs_prof_write(void *data, size_t n)
{
    ProfLine *l = data;
    uint64_t now = host_clock_ns();

    (void)n;
    gs_prof_take(&l->p); /* the GS side's thread's own, with gs_pipe */
    fprintf(gs_prof_file, "%u %u %u %u %u %u %u %u %u %u %u %.1f %.1f %.1f %.1f %.1f %u %u %u %u %.1f %.1f\n", l->vsync,
            l->p.chains, l->p.tags, l->p.qwords, l->p.prims, l->p.vertices, l->p.mscal, l->p.kicks, l->p.trx_bytes,
            l->p.unpack_words, l->p.clock_reads, l->p.ns[GS_PROF_PARSE] / 1000.0, l->p.ns[GS_PROF_DRAW] / 1000.0,
            l->p.ns[GS_PROF_VU1] / 1000.0, l->p.ns[GS_PROF_TRX] / 1000.0, l->p.ns[GS_PROF_UNPACK] / 1000.0, l->p.pixels,
            l->p.texels, l->p.blends, l->p.batches, gs_prof_last != 0 ? (now - gs_prof_last) / 1000.0 : 0.0,
            l->p.ns[GS_PROF_GPU] / 1000.0);
    gs_prof_last = now;
}

static void gs_prof_line(void)
{
    ProfLine l;

    memset(&l, 0, sizeof l);
    l.vsync = host_vsyncs;
    gs_prof_take(&l.p);
    if (gs_pipe_away()) {
        gs_pipe_post(gs_prof_write, &l, sizeof l);
    } else {
        gs_prof_write(&l, sizeof l);
    }
}
#endif

int host_replay; /* frames run again after a load (--state-test, netplay): nothing logged or shot */
int host_draw_skip;

static void vsync(void)
{
    volatile uint64_t *csr = host_ee_reg(0x12001000);
    int i;

    prof_in(PROF_SUBMIT);
    gs_draw_flush(); /* the frame's drawing done */
    prof_out(PROF_SUBMIT);
    host_vsyncs++;
    prof_in(PROF_SOUND);
    snd_vsync(); /* and the blank's sound */
    prof_out(PROF_SOUND);
    mcard_vsync(); /* the memory card written out once the game is done with it */
    *csr ^= 1u << 13;
    flPS2VSyncCallback();
    gs_host_vsync();
    if (host_replay) {
        return;
    }
    trace_steps();
#ifndef CFJ_NO_GS
    if (gs_prof_file != NULL) {
        gs_prof_line();
    }
#endif
    for (i = 0; i < shot_count; i++) {
        if (shots[i] == host_vsyncs) {
            char name[64];

            snprintf(name, sizeof name, "shot_%05u.bmp", host_vsyncs);
            if (!gs_host_shot(name)) {
                host_log("vsync %u: no picture to shoot", host_vsyncs);
            }
#ifndef CFJ_NO_GS
            if (gs_dump) {
                FILE *f;

                gs_draw_sync();
                snprintf(name, sizeof name, "gsmem_%05u.bin", host_vsyncs);
                f = fopen(name, "wb");
                if (f != NULL) {
                    fwrite(gs_mem, 1, GS_MEM_SIZE, f);
                    fclose(f);
                }
            }
#endif
        }
    }
    if (state_dumps[0] != 0 && !host_replay) {
        char key[16], name[32];

        snprintf(key, sizeof key, ",%u,", host_vsyncs);
        if (strstr(state_dumps, key) != NULL) {
            snprintf(name, sizeof name, "state_%u", host_vsyncs);
            state_dump(name);
        }
    }
    if (check_every != 0 && host_vsyncs % check_every == 0) {
        uint64_t gs_sum = 0;

#ifndef CFJ_NO_GS
        /* and the GS's memory: what's drawn */
        gs_draw_sync();
        gs_sum = fnv(0xCBF29CE484222325ull, gs_mem, GS_MEM_SIZE);
#endif
        host_log("vsync %u: state %016llX gs %016llX sum %08X game %08X", host_vsyncs,
                 (unsigned long long)host_checksum(), (unsigned long long)gs_sum,
                 (unsigned)state_sum_now(), (unsigned)state_sum_listed(memory()));
    }
}

/* the state's own: the game's data, bss and memory, the EE's registers and scratchpad, the blank's count */
void host_state(void)
{
    state_add_zone(game_data_begin, (size_t)(game_data_end - game_data_begin), "game data", 1);
    state_add_zone(game_bss_begin, (size_t)(game_bss_end - game_bss_begin), "game bss", 1);
    state_add_zone(memory(), GAME_MEMORY_SIZE, "game memory", 1);
    state_add_zone(host_ee_regs, sizeof host_ee_regs, "EE registers", 1);
    state_add_zone(host_spr, sizeof host_spr, "scratchpad", 1);
    state_add_summed(&host_vsyncs, sizeof host_vsyncs, "vsyncs");
    state_add(&game_ended, sizeof game_ended, "ended");
    cri_host_state();
    cse_host_state();
    sce_host_state();
    files_state();
    mcard_state();
#ifdef CFJ_ARCADE
    namco_host_state();
#endif
    gs_state();
}

/* --state-test N: from the start on, every Nth frame the state of N frames before loaded and those frames run
   again, each checked against the first run's checksum (the game's state and the GS's memory) */
static int state_test;
static STATE **test_ring;
static uint64_t *test_sums;
static unsigned test_first, test_loads, test_bad;

/* a word at a time (the state's sizes are words' multiples but for the odd tail) */
static uint64_t fast_sum(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = p;
    size_t i;

    for (i = 0; i + 8 <= n; i += 8) {
        uint64_t w;

        memcpy(&w, b + i, 8);
        h = (h ^ w) * 0x100000001B3ull;
        h ^= h >> 29;
    }
    return fnv(h, b + i, n - i);
}

static uint64_t test_sum(void)
{
    uint64_t h = 0xCBF29CE484222325ull;

    gs_draw_sync();
    h = fast_sum(h, game_data_begin, (size_t)(game_data_end - game_data_begin));
    h = fast_sum(h, game_bss_begin, (size_t)(game_bss_end - game_bss_begin));
    h = fast_sum(h, memory(), GAME_MEMORY_SIZE);
    return h ^ state_sum_zones(); /* (the other zones: SPU RAM, the movie's, the EE's registers) */
}

static void test_frame(void)
{
    unsigned k = host_vsyncs, n = (unsigned)state_test, j;

    gs_draw_sync(); /* (the threads' drawing done) */
    if (test_ring == NULL) {
        test_ring = calloc(n + 1, sizeof *test_ring);
        test_sums = calloc(n + 1, sizeof *test_sums);
        for (j = 0; test_ring != NULL && j <= n; j++) {
            test_ring[j] = state_new();
        }
        if (test_ring == NULL || test_sums == NULL || test_ring[n] == NULL) {
            host_fatal("--state-test: no room for %u states of %u bytes", n + 1, (unsigned)state_most());
        }
        test_first = k;
        host_log("state: %u bytes a save", (unsigned)state_most());
    }
    state_save(test_ring[k % (n + 1)]);
    test_sums[k % (n + 1)] = test_sum();
    if (k < test_first + n || k % n != 0) {
        return;
    }
    if (!state_load(test_ring[(k - n) % (n + 1)])) {
        host_log("vsync %u: state %u frames back not loaded (the game waits elsewhere)", k, n);
        return;
    }
    test_loads++;
    host_replay = 1;
    gs_replay_nodraw(1); /* (as netplay's re-runs: what's drawn after them is what the list compares) */
    for (j = 1; j <= n && !game_ended; j++) {
        uint64_t sum;

        set_pads();
        host_test_pads(); /* (CFJ_MASH's presses too, as the first run had them) */
        coro_switch(game_coro);
        vsync();
        sum = test_sum();
        if (sum != test_sums[(k - n + j) % (n + 1)] && test_bad++ < 20) {
            host_log("vsync %u: run again from %u, the state differs", k - n + j, k - n);
        }
    }
    gs_replay_nodraw(0);
    host_replay = 0;
    if (host_vsyncs != k) {
        host_fatal("--state-test: back at vsync %u, not %u", host_vsyncs, k);
    }
    state_save(test_ring[k % (n + 1)]); /* (the undo log's saves after the one loaded are gone: this one made again) */
}

/* --test-run: the program's own route (to a fight, then fights on with no one pressing), run for a time and then
   ended, with the profiler on: a test on a device with nothing typed (the JP disc confirms with circle) */
static const char *const test_route[] = {
#ifdef CFJ_ARCADE
    "600:select", "620:select:4:2", "640:start", "700:start:4:2", "900:cross", "940:cross:4:2", "1000:cross",
    "1040:cross:4:2", "1100:cross", "1140:cross:4:2", "1200:cross", "1240:cross:4:2", "1300:cross", "1340:cross:4:2",
#elif defined(CFJ_JP)
    "150:left", "170:circle", "900:start", "960:start", "1040:circle", "1120:circle", "1200:circle", "1280:circle",
    "1360:circle", "1440:circle", "1520:circle", "1600:circle", "1680:circle", "1760:circle",
#else
    "150:left", "170:cross", "900:start", "960:start", "1040:cross", "1120:cross", "1200:cross", "1280:cross",
    "1360:cross", "1440:cross", "1520:cross", "1600:cross", "1680:cross", "1760:cross",
#endif
};

int host_test_run; /* --test-run's seconds */
static int prof_wanted, prof_faults_wanted;
#ifdef __linux__
static int prefault = 1;
#else
static int prefault;
#endif

#ifdef __linux__
/* the minor and major page faults so far, the thread's or the program's */
static uint64_t page_faults(int whole)
{
    struct rusage u;

    getrusage(whole ? RUSAGE_SELF : RUSAGE_THREAD, &u);
    return (uint64_t)u.ru_minflt + (uint64_t)u.ru_majflt;
}
#endif
static uint64_t (*prof_now)(void);
static uint64_t prof_rate;

void host_prof_clock(uint64_t (*now)(void), uint64_t ticks_per_second)
{
    prof_now = now;
    prof_rate = ticks_per_second;
}

/* the profiler's lines, kept to be logged in one write */
static char *prof_text;
static size_t prof_used, prof_room;

static void prof_line(const char *text)
{
    size_t n = strlen(text) + 1;

    if (prof_used + n + 1 > prof_room) {
        char *more = realloc(prof_text, prof_room * 2 + n + 4096);

        if (more == NULL) {
            return;
        }
        prof_text = more;
        prof_room = prof_room * 2 + n + 4096;
    }
    memcpy(prof_text + prof_used, text, n - 1);
    prof_used += n;
    prof_text[prof_used - 1] = '\n';
    prof_text[prof_used] = '\0';
}

/* the run's options (the headless program's, which a front end passes on): 0 on one it doesn't know */
static const char *data_path;
static const char *card_path;
static long frames = 600;

int host_option(int argc, char **argv, int *i)
{
    if (!strcmp(argv[*i], "--data") && *i + 1 < argc) {
        data_path = argv[++*i];
    } else if (!strcmp(argv[*i], "--card") && *i + 1 < argc) {
        card_path = argv[++*i];
    } else if (!strcmp(argv[*i], "--frames") && *i + 1 < argc) {
        frames = strtol(argv[++*i], NULL, 0);
    } else if (!strcmp(argv[*i], "--press") && *i + 1 < argc) {
        add_press(argv[++*i]);
    } else if (!strcmp(argv[*i], "--test-run") && *i + 1 < argc) {
        size_t k;

        host_test_run = atoi(argv[++*i]);
        frames = (long)host_test_run * 60 > 2600 ? (long)host_test_run * 60 : 2600;
        for (k = 0; k < sizeof test_route / sizeof test_route[0]; k++) {
            add_press(test_route[k]);
        }
        prof_wanted = 1;
    } else if (!strcmp(argv[*i], "--prof") && *i + 1 < argc) {
        prof_wanted = !strcmp(argv[++*i], "on");
    } else if (!strcmp(argv[*i], "--prof-faults")) {
        prof_faults_wanted = 1;
    } else if (!strcmp(argv[*i], "--prefault")) {
        prefault = !(*i + 1 < argc && !strcmp(argv[*i + 1], "off"));
        *i += *i + 1 < argc && (!strcmp(argv[*i + 1], "on") || !strcmp(argv[*i + 1], "off"));
    } else if (!strcmp(argv[*i], "--state-dump") && *i + 1 < argc) {
        snprintf(state_dumps, sizeof state_dumps, ",%s,", argv[++*i]);
    } else if (!strcmp(argv[*i], "--check") && *i + 1 < argc) {
        check_every = (unsigned)strtoul(argv[++*i], NULL, 0);
    } else if (!strcmp(argv[*i], "--backup") && *i + 1 < argc) {
        host_backup_path = argv[++*i];
    } else if (!strcmp(argv[*i], "--memcard") && *i + 1 < argc) {
        host_memcard_path = argv[++*i];
#ifndef CFJ_NO_GS
    } else if (!strcmp(argv[*i], "--gs-prof") && *i + 1 < argc) {
        gs_prof_file = fopen(argv[++*i], "w");
        gs_clock = host_clock_ns;
        if (gs_prof_file != NULL) {
            uint64_t t0 = host_clock_ns(), t1;
            int k;

            for (k = 0; k < 1000000; k++) {
                t1 = host_clock_ns();
            }
            fprintf(gs_prof_file, "# a clock read costs %.1f ns\n", (double)(t1 - t0) / 1e6);
            fprintf(gs_prof_file, "vsync chains tags qwords prims vertices mscal kicks trx_bytes unpack_words clock_reads "
                                  "parse_us draw_us vu1_us trx_us unpack_us pixels texels blends batches frame_us gpu_us\n");
        }
    } else if (!strcmp(argv[*i], "--gs-plain")) {
        gs_plain = 1;
    } else if (!strcmp(argv[*i], "--gs-renderer") && *i + 1 < argc && !strcmp(argv[*i + 1], "shadow")) {
        ++*i;
        gs_draw_shadow();
    } else if (!strcmp(argv[*i], "--gs-threads") && *i + 1 < argc) {
        gs_threads = atoi(argv[++*i]);
    } else if (!strcmp(argv[*i], "--gs-pipe") && *i + 1 < argc) {
        ++*i;
        host_gs_pipe = !strcmp(argv[*i], "on");
    } else if (!strcmp(argv[*i], "--gs-dump")) {
        gs_dump = 1;
    } else if (!strcmp(argv[*i], "--vu1-four-check")) {
        gs_vu1_four_check = 1;
    } else if (!strcmp(argv[*i], "--vu1") && *i + 1 < argc) {
        ++*i;
        gs_vu1_mode = !strcmp(argv[*i], "interp") ? GS_VU1_INTERP : !strcmp(argv[*i], "check") ? GS_VU1_CHECK : GS_VU1_C;
    } else if (!strcmp(argv[*i], "--crtc") && *i + 1 < argc) {
        gs_crtc_merge = !strcmp(argv[++*i], "merge");
#endif
    } else if (!strcmp(argv[*i], "--state-test") && *i + 1 < argc) {
        state_test = atoi(argv[++*i]);
    } else if (!strcmp(argv[*i], "--restart-test") && *i + 1 < argc) {
        restart_at = (unsigned)strtoul(argv[++*i], NULL, 0); /* the game started again then, once */
    } else if (!strcmp(argv[*i], "--shot") && *i + 1 < argc) {
        add_shots(argv[++*i]);
    } else if (!strcmp(argv[*i], "--wav") && *i + 1 < argc) {
        snd_wav(argv[++*i]);
    } else if (!strcmp(argv[*i], "--no-sound")) {
        snd_disable();
    } else if (!strcmp(argv[*i], "--stereo")) {
        snd_force_stereo(1);
    } else if (!strcmp(argv[*i], "--log") && *i + 1 < argc) {
        log_file = fopen(argv[++*i], "w");
    } else {
        return 0;
    }
    return 1;
}

long host_frames(void)
{
    return frames;
}

/* the program's bytes, which both sides of a netplay session check */
static uint64_t data_id;

uint64_t host_data_id(void)
{
    return data_id;
}

void host_start(void)
{
    int i;

    if (data_path == NULL) {
        host_fatal("no --data: the disc's image or folder");
    }
    if (!files_open(data_path, card_path)) {
        host_fatal("can't read the game's files");
    }
#ifdef CFJ_ARCADE
    {
        uint32_t size;
        uint8_t *program = card_file("FJMLOAD", &size);

        if (program == NULL) {
            host_fatal("no FJMLOAD on the security card (--card)");
        }
        if (!cut_data_load(program, size)) {
            host_fatal("FJMLOAD on the security card isn't the decomp's");
        }
        data_id = fnv(0xCBF29CE484222325ull, program, size);
        free(program);
    }
#else
    {
        int h = disc_open(CFJ_DISC_PROGRAM);
        uint8_t *program;

        if (h < 0) {
            host_fatal("no " CFJ_DISC_PROGRAM " on the disc");
        }
        program = malloc(disc_size(h));
        disc_read(h, 0, program, disc_size(h));
        if (!cut_data_load(program, disc_size(h))) {
            host_fatal(CFJ_DISC_PROGRAM " on the disc isn't the decomp's");
        }
        data_id = fnv(0xCBF29CE484222325ull, program, disc_size(h));
        disc_close(h);
        free(program);
    }
#endif
    for (i = 0; i < cut_count; i++) {
        if (!strncmp(cut_table[i].name, "Vu1Code_", 8)) {
#ifndef CFJ_NO_GS
            gs_vu1_program(cut_table[i].name + 8, cut_table[i].data, cut_table[i].size);
#endif
            native_clay_program(cut_table[i].name + 8, cut_table[i].data, cut_table[i].size);
        }
    }
    if (prof_wanted) {
        prof_start(prof_now != NULL ? prof_now : host_clock_ns, prof_now != NULL ? prof_rate : 1000000000u,
                   host_test_run != 0 ? (unsigned)host_test_run * 8 + 60 : 1800, gs_pipe_here); /* (a slow device's) */
        prof_note("build", CFJ_BUILD_ID);
        prof_slow_tag(&host_vsyncs);
#ifdef __linux__
        if (prof_faults_wanted) {
            prof_faults(page_faults);
            prof_note("faults", "counted");
        }
#endif
        prof_note("prefault", prefault ? "on" : "off");
    }
    gs_reset();
    snd_start();
    host_coro = coro_self();
    game_coro = coro_create(game_entry, NULL, 1 << 20);
    host_state();
    if (host_can_restart || restart_at != 0) {
        host_can_restart = 1;
        state_keep_first();
    }
    if (prefault) {
        state_prefault();
    }
    if (host_gs_pipe && !gs_pipe_start(host_gs_spawn, 0)) {
        host_gs_pipe = 0;
    }
}

int host_can_restart;

int host_restart(void)
{
    uint64_t t0 = host_clock_ns();

    snd_settle();
    mcard_flush();
    if (!host_can_restart || !state_first()) {
        return 0;
    }
    memory_given = 0;
    game_ended = 0;
    stack_wait = stack_was = NULL;
    sce_host_restart();
    coro_restart(game_coro, game_entry, NULL);
    gs_reset();
    snd_start();
    host_log("the game started again (%u ms)", (unsigned)((host_clock_ns() - t0) / 1000000));
    return 1;
}

int host_frame(void)
{
    int skip;

    if (game_ended) {
        return 0;
    }
    if (restart_at != 0 && host_vsyncs == restart_at) {
        restart_at = 0;
        host_restart();
    }
    set_pads();
    host_test_pads();
    skip = host_draw_skip;
    if (!skip) {
        prof_frame(); /* (a frame caught up undrawn is in the next one's turn) */
    }
    if (skip) {
        gs_replay_nodraw(1);
    }
    prof_in(PROF_GAME);
    coro_switch(game_coro);
    prof_out(PROF_GAME);
    if (!game_ended) {
        vsync();
        if (state_test > 0) {
            test_frame();
        }
        host_test_frame();
        gs_pipe_frame(1);
    }
    if (skip) {
        gs_replay_nodraw(0);
    }
    return !game_ended;
}

void host_presses(void)
{
    set_pads();
    host_test_pads();
}

int host_run(int again)
{
    int undrawn = again || host_draw_skip;

    if (game_ended) {
        return 0;
    }
    host_replay = again;
    if (undrawn) {
        gs_replay_nodraw(1);
    }
    prof_in(again ? PROF_AGAIN : PROF_GAME);
    coro_switch(game_coro);
    prof_out(again ? PROF_AGAIN : PROF_GAME);
    if (again) {
        prof_count(PROF_AGAINS, 1);
    }
    if (!game_ended) {
        vsync();
        gs_pipe_frame(1);
    }
    if (undrawn) {
        gs_replay_nodraw(0);
    }
    host_replay = 0;
    return !game_ended;
}

void host_end(void)
{
    host_test_end();
    gs_pipe_stop();
    snd_end();
    mcard_flush();
#ifndef CFJ_NO_GS
    gs_vu1_report();
    gs_trx_report();
    if (host_gs_pipe) {
        gs_pipe_images();
    }
#endif
    if (state_test > 0) {
        host_log("state test: %u loads, %u frames that differed", test_loads, test_bad);
    }
    host_log("ended at vsync %u, frame %d, state %016llX", host_vsyncs, flFrame,
             (unsigned long long)host_checksum());
    if (prof_on) {
        uint64_t t;

        prof_on = 0;
        prof_dump(prof_line);
        t = host_clock_ns();
        log_text(prof_text, prof_used);
        host_log("prof: the dump took %u us to make, %.0f us to write", prof_dump_us(), (host_clock_ns() - t) / 1e3);
        free(prof_text);
    }
}
