/*
 * net_host.c  What netplay (net_play.c) asks of the host: the program, its data and build, a frame run with the
 * session's controls, and the game as a new machine finds it.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "front.h"
#include "game_id.h"
#include "host.h"
#include "net_play.h"
#include "state_sum.h"

/* the programs as the front end's table has them (front_config.c) */
#if defined(CFJ_ARCADE)
#define GAME GAME_ARCADE
#elif defined(CFJ_JP)
#define GAME GAME_JP
#elif defined(CFJ_EU)
#define GAME GAME_EU
#else
#define GAME GAME_US
#endif

int game_offer(void)
{
    return GAME;
}

int game_take(int game)
{
    return game == GAME;
}

const char *game_title(void)
{
    return front_programs[GAME].title;
}

const char *game_name(int game)
{
    return game >= 0 && game < GAMES ? front_programs[game].title : "another game";
}

uint64_t game_data_id(void)
{
    return host_data_id();
}

/* the game's and the host's sources (port/tools/game_id.py): the same on every host built from one tree, whatever its
   compiler and link (net_game_sum is alike where the two lay the game out otherwise); and the renderer,
   so that an exact and a native program never meet */
uint64_t net_build_id(void)
{
    uint64_t id = CFJ_GAME_ID;
    const char *c;

    for (c = host_render; *c != '\0'; c++) {
        id = (id ^ (uint8_t)*c) * 0x100000001B3ull;
    }
    return id;
}

/* what a match that goes out of step leaves: each frame's buttons from the game's start (CFJ_PADS plays them again),
   and the bytes its last checksums were made over (as CFJ_SUM_PARTS writes them) */
enum { SUMS_KEPT = 4 };
static struct {
    uint16_t (*pads)[2];
    unsigned frames, room;
    unsigned char *parts;   /* SUMS_KEPT of them, each its frame's number and the bytes */
    size_t part_size;
    unsigned sums;
} kept;

static void keep_pads(const HOST_INPUT *in)
{
    if (host_vsyncs >= kept.room) {
        unsigned room = host_vsyncs + 36000; /* (ten minutes more) */
        void *more = realloc(kept.pads, room * sizeof *kept.pads);

        if (more == NULL) {
            return;
        }
        kept.pads = more;
        memset(kept.pads + kept.room, 0, (room - kept.room) * sizeof *kept.pads);
        kept.room = room;
    }
    kept.pads[host_vsyncs][0] = (uint16_t)in->player[0];
    kept.pads[host_vsyncs][1] = (uint16_t)in->player[1];
    kept.frames = host_vsyncs + 1;
}

static void keep_parts(void)
{
    unsigned char *to;
    uint32_t at = host_vsyncs;
    unsigned i;

    if (kept.parts == NULL) {
        kept.part_size = sizeof at;
        for (i = 0; i < state_sum_count; i++) {
            kept.part_size += state_sum_parts[i].n;
        }
        kept.parts = calloc(SUMS_KEPT, kept.part_size);
        if (kept.parts == NULL) {
            return;
        }
    }
    to = kept.parts + kept.sums++ % SUMS_KEPT * kept.part_size;
    memcpy(to, &at, sizeof at);
    to += sizeof at;
    for (i = 0; i < state_sum_count; i++) {
        const STATE_SUM_PART *p = &state_sum_parts[i];

        memcpy(to, (p->p != NULL ? (const unsigned char *)p->p : host_memory()) + p->at, p->n);
        to += p->n;
    }
}

const char *(*net_keep_path)(const char *name, char *buf, size_t size);

static void keep_write(const char *name, const void *p, size_t size, size_t n)
{
    char path[512];
    FILE *f = fopen(net_keep_path != NULL ? net_keep_path(name, path, sizeof path) : name, "wb");

    if (f == NULL || fwrite(p, size, n, f) != n) {
        host_log("netplay: %s couldn't be written", name);
    }
    if (f != NULL) {
        fclose(f);
    }
}

void net_out_of_step(void)
{
    if (kept.pads != NULL && kept.parts != NULL) {
        keep_write("desync.pads", kept.pads, sizeof *kept.pads, kept.frames);
        keep_write("desync.parts", kept.parts, kept.part_size, SUMS_KEPT);
        host_log("netplay: the match's buttons and last checked states are in desync.pads and desync.parts");
    }
}

uint32_t net_game_sum(void)
{
    host_test_sum_parts();
    keep_parts();
    return state_sum_listed(host_memory());
}

void net_run(const HOST_INPUT *in, int again)
{
    host_pad[0].buttons = (uint16_t)in->player[0];
    host_pad[1].buttons = (uint16_t)in->player[1];
    host_cabinet = 0;
    keep_pads(in);
    host_test_flip();
    host_run(again);
}

int net_round_over(void)
{
    HOST_FIGHT f;

    return !host_fight(&f) || f.winner >= 0 || f.time_over;
}

/* the player's own, kept while a session plays */
static struct {
    int kept, clock_live;
    const char *memcard, *backup;
} own;

void net_game_fresh(void)
{
    if (!own.kept) {
        own.kept = 1;
        own.clock_live = host_clock_live;
        own.memcard = host_memcard_path;
        own.backup = host_backup_path;
    }
    host_memcard_path = NULL;
    host_backup_path = NULL;
    host_clock_live = 0;
    kept.frames = 0;
}

void net_game_back(void)
{
    if (own.kept) {
        host_memcard_path = own.memcard;
        host_backup_path = own.backup;
        host_clock_live = own.clock_live;
        own.kept = 0;
    }
}
