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

uint32_t net_game_sum(void)
{
    host_test_sum_parts();
    return state_sum_listed(host_memory());
}

void net_run(const HOST_INPUT *in, int again)
{
    host_pad[0].buttons = (uint16_t)in->player[0];
    host_pad[1].buttons = (uint16_t)in->player[1];
    host_cabinet = 0;
    host_test_flip();
    host_run(again);
}

int net_round_over(void)
{
    HOST_FIGHT f;

    return !host_fight(&f) || f.winner >= 0 || f.time_over;
}

void net_game_fresh(void)
{
    host_memcard_path = NULL;
    host_backup_path = NULL;
    host_clock_live = 0;
}
