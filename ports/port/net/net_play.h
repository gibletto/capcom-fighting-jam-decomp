/*
 * net_play.h  Two players over UDP with rollback, and the rollback check (net_play.c), for any front end
 */

#ifndef NET_PLAY_H
#define NET_PLAY_H

#include "host.h"
#include <stddef.h>
#include <stdint.h>

/* a frame's controls, as the session passes them: each player's pad (HOST_PAD_ bits; select is the arcade's coin) */
typedef struct {
    uint32_t player[2];
    int coin;               /* (no coin of its own: the arcade's is the pad's select) */
    int test;
} HOST_INPUT;

/* what the front end gives the netplay */
typedef struct {
    double (*now_ms)(void);
    void (*sleep_ms)(int ms);
    int (*waiting)(void);                   /* while connecting, each few ms: 0 when the player gives up; or NULL */
    void (*title)(const char* text);        /* the connecting screen's line, then the game's; or NULL */
    void (*tell)(const char* text);         /* why it could not connect, for the player; or NULL */
    void (*keep)(unsigned frame);           /* test runs: the front end's writes before this frame; or NULL */
    void (*again)(unsigned frame);          /* test runs: those writes again, as the frame is run again; or NULL */
    int catches_up;                         /* 1: frames this side runs late are made up, run without being shown */
    int lockstep;                           /* 1: this side can't roll back (no time to run frames again): both
                                               sides play delay-based */
    double rate;                            /* the frames a second this side can't change (its display's); 0: any */
    void (*set_rate)(double hz);            /* the rate both sides agreed (the slower side's); or NULL */
    double screen_hz;                       /* its screen's refreshes a second, 0 unknown: from 120, the picture
                                               comes sooner, so auto's most delay is 3, not 2 */
    int rollback_most;                      /* the frames this side can run again within a frame, 0 any: auto's
                                               delay goes past its most to keep a correction that short */
    void (*fought)(unsigned frame, const HOST_FIGHT* f);    /* the fight after each frame, those run again too; or NULL */
} NET_FRONT;

int net_args(int* argc, char** argv);   /* takes out --host [PORT], --join CODE[/PORT]|IP:PORT|lan, --net off (cfj.cfg's
                                           net_host and net_join left alone) and cfj://join/CODE: 1 for netplay or
                                           the check */
const char* net_link(void);             /* a cfj://join/CODE link's code, or "" */
int net_on(void);
int net_play(void);                     /* two players, not the check */
/* before the game starts: the other side found, and its settings agreed. Both sides then start the game as a new
   machine finds it: no memory card, no backup memory, the clock's fixed date */
int net_start(const NET_FRONT* front);
int net_frame(HOST_INPUT* in, int test_run);   /* the session's frames: 1 when a new one was shown */
void net_poll(void);                    /* while waiting between frames, as often as it likes */
double net_slow(void);                  /* how much longer a frame should take, to let the other side catch up */
double net_pace(void);                  /* the same, either way (shorter when behind), for a front free to do both */
double net_step(void);                  /* a fixed-rate front's, added up: a frame left out at +1, one more at -1 */
void net_keep_presses(const HOST_INPUT* in);    /* a held frame's new button presses, for the next frame the session
                                                   takes */
int net_wait_holds(void);               /* net_frame waited: 1 when that is a held frame, the front's schedule moved
                                           on (ahead of a side that doesn't catch up); 0 when the schedule stays */
int net_wait_free(void);                /* a wait isn't owed: this side is ahead, so it can't make the wait up */
int net_over(void);                     /* the other side left, or the session can't go on */
const char* net_over_text(void);        /* why, for the player */
const char* net_end_text(void);         /* at a session's end, for the player: net_over_text, or when this side ended
                                           it, the other side's stalls and many brief pauses (a lag switch's marks);
                                           "" when there were none */
#define NET_LEFT "The other player left the game."   /* when that's all */
int net_ping(void);                     /* ms, -1 unknown */
const char* net_code(void);             /* this side's room code, or "" */
const char* net_doing(void);            /* while connecting: hosting, looking on the LAN or joining, as text */
int net_other_version(void);    /* while connecting: another version seen on this network (never which) */
int net_hosting(void);
int net_port(void);                     /* the host's UDP port (0 when joining) */
const char* net_peer(void);             /* the other side's IP:PORT, "" until known */
int net_relayed(void);                  /* through a relay: hosting on one (net_relay), or the lobby's */
int net_way_lost(void);     /* net_start ended as the TURN service failed, and nothing has been said about it */
int net_lane(const char* relay, const char* ticket);   /* before net_start: both sides through the lobby's relay
                                           (lobby_relay.h) at NAME:PORT; 0 when they're no good.
                                           A ticket of two words is a login for a TURN service there (lobby_turn.h) */
void net_port_told(void);               /* before net_start: the joiner is told the host's port, so any does when its
                                           own is taken */
int net_open_way(const char* code);     /* the host, while waiting: the other side's code; 0 when it isn't one */
int net_lockstep(void);                 /* 1: delay-based */
int net_delay(void);
void net_side(int pl, int* own_delay, int* back);   /* player pl's (0 or 1) delay and, in rollback, the most frames
                                                       guessed in the last half second; -1 not known yet */
int net_delay_auto(void);                /* 1: rollback's delay picked from the ping */
void net_report(void);
const char* net_end_why(int* seconds);  /* after net_close, once: how the last session ended, as a word for the server
                                           (lobby_report.h), and how long it was played */
void net_close(void);                   /* the session over (net_report's counts logged if they weren't), or one that
                                           never started: all let go for another net_start, the game to be started
                                           again */

/* the host's side (net_host.c) */
enum { GAME_ARCADE, GAME_US, GAME_JP, GAME_EU, GAMES };    /* the programs, as front.h's FRONT_ */
int game_offer(void);                   /* the host's: this program */
int game_take(int game);                /* the joining side's: 0 when it runs another */
const char* game_title(void);
const char* game_name(int game);          /* a GAME_'s, for the player */
uint64_t game_data_id(void);            /* the running game's data, the same where the data is the same */
uint64_t net_build_id(void);            /* this program's build: two sides in step run the same */
uint32_t net_game_sum(void);            /* the checksum the sides compare: the game's listed bytes (state_sum.h), alike
                                           on every host whatever its layout */
void net_out_of_step(void);     /* the match went out of step: its buttons and last checked states written */
extern const char *(*net_keep_path)(const char *name, char *buf, size_t size);  /* where (the front's; else here) */
void net_run(const HOST_INPUT* in, int again);  /* a frame with these controls; again: run a second time */
int net_round_over(void);               /* 1 outside a fight's round */
void net_game_fresh(void);              /* before the game starts: as a new machine finds it */
void net_game_back(void);               /* after a session: the player's own card, backup memory and clock again */

#endif
