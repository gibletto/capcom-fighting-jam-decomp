/* host_test.c  Rollback's tests (docs/NETPLAY.md's Testing), switched on by the environment and idle without it:
 *
 *   CFJ_MISPREDICT=N        every 2N frames, N frames run on made-up pads and shown, the state before them loaded,
 *                           and N - 1 run again on the route's, as a session does after a wrong guess
 *   CFJ_MISPREDICT_FROM=V   none before vertical blank V (a loading screen's frames can't be loaded back to)
 *   CFJ_SAVE_EVERY=1        with CFJ_MISPREDICT, a save every frame from V, as a session makes them (the made-up
 *                           frames and those run again too), a wrong guess loading the one N saves back
 *   CFJ_MASH=V[,V2]         from vertical blank V, player 1 presses buttons of a hash of the time (each held three
 *                           frames), the same in every run: a fight with things happening in it; from V2, player 2
 *                           too, on a hash of its own (a session's two sides, each playing its own player)
 *   CFJ_PADS=FILE           both pads' buttons, two 16-bit words a vertical blank from the start: a desync.pads that
 *                           a netplay match left, or a script's
 *   CFJ_RESIDENT=V1-V2      (Linux) the pages first touched in vertical blanks V1 to V2, by mapping, logged at V2's
 *                           end: where a slow frame's page faults are (the heap, a stack, the executable's data)
 *   CFJ_DRAW_SKIP=N         each Nth frame run without its picture (as a front end's catch-up runs one), to see that
 *                           it changes nothing but the picture: the sums, the state and the sound as without
 *   CFJ_TEST_FLIP=V[,I]     at vertical blank V (each run of it in a session), one bit flipped in the first byte of
 *                           the checksum's part I (state_sum_parts[I], else the middle one) on this side only: a
 *                           session must find the desync (a byte the game writes before it reads shows only if the
 *                           sum comes between)
 *   CFJ_SUM_PARTS=N,FILE    each Nth vertical blank, its number (4 bytes, little-endian) and the bytes the checksum
 *                           lists (state_sum_parts, in order) appended to FILE; in a session, each checksum's (a
 *                           frame run again adds its own, the last the one kept): two hosts' runs compared find the
 *                           words that differ between them (port/tools/state_trace.py hostwords)
 *   CFJ_MEMHASH=FILE        a line a frame (the frames a session shows): the state's sums and the picture's, the GS's
 *                           registers, VU1's data and the GS's memory in 64 KB blocks (port/tools/memhash_cmp.py
 *                           compares two runs' files)
 *
 * A run with CFJ_MISPREDICT against one without, both with CFJ_MEMHASH, shows whether a frame after a rollback is
 * the frame it was without one. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gs.h"
#include "host.h"
#include "state.h"
#include "state_sum.h"
#ifdef CFJ_STATE_TRACE
#include "state_trace.h"
#endif

#ifdef __linux__
#include <sys/mman.h>
#include <unistd.h>
#endif

#define HASH0 0xCBF29CE484222325ull

static int set_up;
static unsigned mis_n, mis_from, mash_from[2], skip_n, flip_at, flip_part, parts_every;
static FILE *parts_file, *pads_file;
static int mash[2];
static STATE *mis_state;
static STATE **every; /* (CFJ_SAVE_EVERY) the last N + 1 frames' saves, by vertical blank */
static uint32_t mis_seed = 12345;
static FILE *hash_file;
static uint32_t *picture; /* (1024 by 1024, once hashing) */

static uint64_t hash(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = p;
    size_t i;

    for (i = 0; i + 8 <= n; i += 8) {
        uint64_t w;

        memcpy(&w, b + i, 8);
        h = (h ^ w) * 0x100000001B3ull;
    }
    for (; i < n; i++) {
        h = (h ^ b[i]) * 0x100000001B3ull;
    }
    return h;
}

#ifdef __linux__
/* (CFJ_RESIDENT) the mappings as they were at V1's start: each one's pages in memory then */
#define MAPS_MOST 512
typedef struct {
    uintptr_t lo, hi;
    unsigned char *in;
    char name[64];
} MAP;
static MAP maps[MAPS_MOST], now_maps[MAPS_MOST];
static int nmaps;
static unsigned res_from, res_to;

/* the process's mappings, now: each one's range and name, its pages' residence (in, when wanted) */
static int read_maps(MAP *maps, int with_in)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[512];
    int n = 0;

    if (f == NULL) {
        return 0;
    }
    while (n < MAPS_MOST && fgets(line, sizeof line, f) != NULL) {
        unsigned long lo, hi;
        char perms[8], path[256] = "";

        if (sscanf(line, "%lx-%lx %7s %*s %*s %*s %255[^\n]", &lo, &hi, perms, path) < 3) {
            continue;
        }
        maps[n].lo = lo;
        maps[n].hi = hi;
        snprintf(maps[n].name, sizeof maps[n].name, "%s %s", perms, path[0] != '\0' ? path : "(anonymous)");
        maps[n].in = NULL;
        if (with_in) {
            size_t pages = (hi - lo) / (size_t)sysconf(_SC_PAGESIZE);

            maps[n].in = calloc(pages, 1);
            if (maps[n].in != NULL && mincore((void *)lo, hi - lo, maps[n].in) != 0) {
                free(maps[n].in);
                maps[n].in = NULL;
            }
        }
        n++;
    }
    fclose(f);
    return n;
}

/* the pages in memory now that weren't at V1's start, by mapping (all of a mapping made since) */
static void resident_report(void)
{
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    int i, j, n = read_maps(now_maps, 1);

    host_log("resident: pages first in memory in vsyncs %u-%u, by mapping (none: not listed)", res_from, res_to);
    for (i = 0; i < n; i++) {
        size_t pages = (now_maps[i].hi - now_maps[i].lo) / page, k, in = 0;

        for (j = 0; j < nmaps && maps[j].lo != now_maps[i].lo; j++) {
        }
        /* (a mapping grown since, the heap's: its pages past the old end) */
        for (k = j < nmaps ? (maps[j].hi - maps[j].lo) / page : 0; now_maps[i].in != NULL && k < pages; k++) {
            in += now_maps[i].in[k] & 1;
        }
        if (in > 0) {
            host_log("resident: %6u pages in %08lx-%08lx %s (made or grown since)", (unsigned)in,
                     (unsigned long)now_maps[i].lo, (unsigned long)now_maps[i].hi, now_maps[i].name);
        }
        free(now_maps[i].in);
    }
    for (i = 0; i < nmaps; i++) {
        size_t pages = (maps[i].hi - maps[i].lo) / page, k, fresh = 0;
        unsigned char *now;
        uintptr_t first = 0;

        if (maps[i].in == NULL || (now = calloc(pages, 1)) == NULL) {
            continue;
        }
        if (mincore((void *)maps[i].lo, maps[i].hi - maps[i].lo, now) == 0) {
            for (k = 0; k < pages; k++) {
                if ((now[k] & 1) && !(maps[i].in[k] & 1)) {
                    first = fresh++ == 0 ? maps[i].lo + k * page : first;
                }
            }
        }
        if (fresh > 0) {
            host_log("resident: %6u pages in %08lx-%08lx %s (the first at %08lx)", (unsigned)fresh,
                     (unsigned long)maps[i].lo, (unsigned long)maps[i].hi, maps[i].name, (unsigned long)first);
        }
        free(now);
    }
}

static void resident_frame(void)
{
    if (res_to == 0) {
        return;
    }
    if (host_vsyncs + 1 == res_from) {
        nmaps = read_maps(maps, 1);
    } else if (host_vsyncs == res_to && nmaps > 0) {
        resident_report();
        res_to = 0;
    }
}
#endif

static void set_up_once(void)
{
    const char *e;

    set_up = 1;
#ifdef __linux__
    if ((e = getenv("CFJ_RESIDENT")) != NULL && sscanf(e, "%u-%u", &res_from, &res_to) != 2) {
        res_to = 0;
    }
#endif
    if ((e = getenv("CFJ_MISPREDICT")) != NULL && atoi(e) > 0) {
        mis_n = (unsigned)atoi(e);
        mis_from = getenv("CFJ_MISPREDICT_FROM") != NULL ? (unsigned)atoi(getenv("CFJ_MISPREDICT_FROM")) : 0;
        mis_state = state_new();
        if (mis_state == NULL) {
            host_fatal("CFJ_MISPREDICT: no room for a state");
        }
        if (getenv("CFJ_SAVE_EVERY") != NULL && atoi(getenv("CFJ_SAVE_EVERY")) != 0) {
            unsigned i;

            every = calloc(mis_n + 1, sizeof *every);
            for (i = 0; every != NULL && i <= mis_n; i++) {
                if ((every[i] = state_new()) == NULL) {
                    host_fatal("CFJ_SAVE_EVERY: no room for the states");
                }
            }
            host_log("test: a save every frame");
        }
        host_log("test: %u frames guessed wrong every %u from vsync %u", mis_n, 2 * mis_n, mis_from);
    }
    if ((e = getenv("CFJ_MASH")) != NULL) {
        mash[0] = 1;
        mash[1] = sscanf(e, "%u,%u", &mash_from[0], &mash_from[1]) == 2;
    }
    if ((e = getenv("CFJ_PADS")) != NULL && (pads_file = fopen(e, "rb")) == NULL) {
        host_fatal("CFJ_PADS: %s can't be read", e);
    }
    if ((e = getenv("CFJ_SUM_PARTS")) != NULL && strchr(e, ',') != NULL && atoi(e) > 0) {
        parts_every = (unsigned)atoi(e);
        if ((parts_file = fopen(strchr(e, ',') + 1, "wb")) == NULL) {
            host_log("CFJ_SUM_PARTS: can't write %s", strchr(e, ',') + 1);
        }
    }
    if ((e = getenv("CFJ_TEST_FLIP")) != NULL && atoi(e) > 0) {
        flip_at = (unsigned)atoi(e);
        flip_part = strchr(e, ',') != NULL ? (unsigned)atoi(strchr(e, ',') + 1) : state_sum_count / 2;
        if (flip_part >= state_sum_count) {
            flip_part = state_sum_count / 2;
        }
        host_log("test: part %u's first byte flipped at vsync %u", flip_part, flip_at);
    }
    if ((e = getenv("CFJ_DRAW_SKIP")) != NULL && atoi(e) > 0) {
        skip_n = (unsigned)atoi(e);
        host_log("test: each %uth frame run without its picture", skip_n);
    }
    if ((e = getenv("CFJ_MEMHASH")) != NULL) {
        picture = malloc(1024 * 1024 * sizeof *picture);
        if (picture == NULL || (hash_file = fopen(e, "w")) == NULL) {
            host_fatal("CFJ_MEMHASH: %s not written", e);
        }
    }
}

/* the buttons a mashing player presses at the time: player 1's hash as it always was, player 2's on its own */
static uint16_t mash_buttons(int pad)
{
    uint32_t h = (host_vsyncs / 3) * 2654435761u ^ (pad ? 0x9E3779B9u : 0);

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return (uint16_t)(h & 0xF0FF); /* (not select or start: the pause) */
}

/* each run of a session's frame (net_run): a run again after a load flips it again */
void host_test_flip(void)
{
    if (flip_at != 0 && host_vsyncs == flip_at && state_sum_count > 0) {
        const STATE_SUM_PART *f = &state_sum_parts[flip_part];
        unsigned char *b = (f->p != NULL ? (unsigned char *)f->p : host_memory()) + f->at;

        *b ^= 1;
        host_log("test: vsync %u, a listed byte flipped", host_vsyncs);
    }
}

void host_test_pads(void)
{
    int pad;

    if (!set_up) {
        set_up_once();
    }
    for (pad = 0; pad < 2; pad++) {
        if (mash[pad] && host_vsyncs >= mash_from[pad]) {
            host_pad[pad].buttons = mash_buttons(pad);
        }
    }
    if (pads_file != NULL) {
        uint16_t b[2] = { 0, 0 };

        if (fseek(pads_file, (long)(host_vsyncs * sizeof b), SEEK_SET) != 0 || fread(b, sizeof b, 1, pads_file) != 1) {
            b[0] = b[1] = 0; /* (past its end) */
        }
        host_pad[0].buttons = b[0];
        host_pad[1].buttons = b[1];
    }
    if (skip_n > 0) {
        host_draw_skip = host_vsyncs % skip_n == skip_n - 1;
    }

#ifdef CFJ_STATE_TRACE
    state_trace_run();
#endif
}

void host_test_sum_parts(void)
{
    unsigned char v[4] = { (unsigned char)host_vsyncs, (unsigned char)(host_vsyncs >> 8),
                           (unsigned char)(host_vsyncs >> 16), (unsigned char)(host_vsyncs >> 24) };
    unsigned i;

    if (parts_file == NULL || host_vsyncs % parts_every != 0) {
        return;
    }
    fwrite(v, 1, 4, parts_file);
    for (i = 0; i < state_sum_count; i++) {
        const STATE_SUM_PART *p = &state_sum_parts[i];

        fwrite((p->p != NULL ? (const unsigned char *)p->p : host_memory()) + p->at, 1, p->n, parts_file);
    }
}

static void hash_line(void)
{
    GSState regs = gs;
    int w, ht;
#ifndef CFJ_NO_GS
    int b;
#endif

    gs_draw_sync();
    fprintf(hash_file, "%u S%08X Z%08X", host_vsyncs, (unsigned)state_sum_now(), (unsigned)state_sum_zones());
    if (gs_host_picture(picture, 1024, 1024, &w, &ht)) {
        fprintf(hash_file, " P%016llX", (unsigned long long)hash(HASH0, picture, (size_t)w * ht * 4));
    } else {
        fputs(" P-", hash_file);
    }
    regs.clut_gen = 0; /* (a count of the host's) */
    fprintf(hash_file, " R%016llX", (unsigned long long)hash(HASH0, &regs, sizeof regs));
#ifndef CFJ_NO_GS
    fprintf(hash_file, " V%016llX", (unsigned long long)hash(HASH0, gs_vu1_data, sizeof gs_vu1_data));
    for (b = 0; b < GS_MEM_SIZE / 65536; b++) {
        fprintf(hash_file, " %016llX", (unsigned long long)hash(HASH0, gs_mem + (size_t)b * 65536, 65536));
    }
#endif
    fputc('\n', hash_file);
}

/* (CFJ_SAVE_EVERY) frame k's save */
static void save_every(unsigned k)
{
    if (every != NULL) {
        state_save(every[k % (mis_n + 1)]);
    }
}

/* N frames on made-up pads, then back and N - 1 run again on the route's */
static void mispredict(void)
{
    unsigned k = host_vsyncs, j;
    STATE *back = every != NULL ? every[k % (mis_n + 1)] : mis_state;

    if (k < mis_from) {
        return;
    }
    if (k % (2 * mis_n) != 0) {
        save_every(k);
        return;
    }
    state_save(back);
    for (j = 1; j <= mis_n; j++) {
        if (j > 1) {
            save_every(k + j - 1);
        }
        host_presses();
        mis_seed ^= mis_seed << 13;
        mis_seed ^= mis_seed >> 17;
        mis_seed ^= mis_seed << 5;
        host_pad[0].buttons = (uint16_t)(mis_seed & 0xF0FF); /* (not select or start: the pause) */
        host_pad[1].buttons = (uint16_t)(mis_seed >> 16 & 0xF0FF);
        if (!host_run(0)) {
            return;
        }
    }
    if (!state_load(back)) {
        host_log("test: vsync %u not loaded back (the game waits elsewhere)", k);
        return;
    }
    for (j = 1; j < mis_n; j++) {
        if (j > 1) {
            save_every(k + j - 1);
        }
        host_presses();
        if (!host_run(1)) {
            return;
        }
    }
}

void host_test_frame(void)
{
#ifdef CFJ_STATE_TRACE
    state_trace_frame();
#endif
    if (!set_up) {
        set_up_once();
    }
    if (hash_file != NULL) {
        hash_line();
    }
    host_test_sum_parts();
#ifdef __linux__
    resident_frame();
#endif
    if (mis_n > 0) {
        mispredict();
    }
}

void host_test_end(void)
{
    if (parts_file != NULL) {
        fclose(parts_file);
        parts_file = NULL;
    }
    if (hash_file != NULL) {
        fclose(hash_file);
        hash_file = NULL;
    }
}
