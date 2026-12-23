// Pads shared from MiSTer_CFJ to the game. joy_mask bits are the PS2 pad's
// buttons as the OSD names them (on Pinedra's core the wrapper asks for them in
// this order): 0 right, 1 left, 2 down, 3 up, 4 Cross, 5 Circle, 6 Square,
// 7 Triangle, 8 L1, 9 R1, 10 L2, 11 R2, 12 Select, 13 Start, 14 L3, 15 R3,
// 16 Menu (the game's menu). The OSD's asks go the same way: menu_asked and
// restart_asked count up each time one is chosen. The game writes back whether
// its menu shows (menu_state) and a note for the OSD (note, note_serial).
// Version 2 adds pad_turns at the end, the old fields where they were; version 3 the OSD's Pause and its Game
// settings page after it: the game publishes each setting (set_value, and set_running as this run started with it)
// and is the one that writes cfj.cfg, the wrapper asks it to turn one (set_ask). Version 4 the Netplay page: the
// output's refresh from the wrapper, the session's state from the game (net_*), and Leave (net_cancel). Version 5 the
// online lobby asked for.
#ifndef CFJ_JOY_SHM_H
#define CFJ_JOY_SHM_H

#include <stdint.h>

#define CFJ_JOY_SHM_PATH    "/dev/shm/cfj-joy"
#define CFJ_JOY_SHM_MAGIC   0x4A464321u   /* "!CFJ" */
#define CFJ_JOY_SHM_VERSION 5
#define CFJ_JOY_PLAYERS     2

enum {
	CFJ_JOY_RIGHT, CFJ_JOY_LEFT, CFJ_JOY_DOWN, CFJ_JOY_UP, CFJ_JOY_CROSS, CFJ_JOY_CIRCLE, CFJ_JOY_SQUARE,
	CFJ_JOY_TRIANGLE, CFJ_JOY_L1, CFJ_JOY_R1, CFJ_JOY_L2, CFJ_JOY_R2, CFJ_JOY_SELECT, CFJ_JOY_START, CFJ_JOY_L3,
	CFJ_JOY_R3, CFJ_JOY_MENU
};

// the Game settings page's settings, as set_value has them: volume 0 to 100, stereo 1 always, filter 1 nearest, sound
// 1 on, rate in hundredths of a frame a second (5700 to 6100), vsync 1 on, vrr 1 on, crop lines, log 1 on. Those
// from sound on take effect at the next start (CFJ_SETS_LATER)
enum {
	CFJ_SET_VOLUME, CFJ_SET_STEREO, CFJ_SET_FILTER, CFJ_SET_SOUND, CFJ_SET_RATE, CFJ_SET_VSYNC, CFJ_SET_VRR,
	CFJ_SET_CROP, CFJ_SET_LOG, CFJ_SETS
};
#define CFJ_SETS_LATER CFJ_SET_SOUND
#define CFJ_SET_ASKS 8
#define CFJ_SET_NET_DELAY 32   // a set ask's row for netplay's delay (cfj.cfg's net_delay, net_delay below)

// a netplay session's state, as net_state has it
enum { CFJ_NET_OFF, CFJ_NET_CONNECTING, CFJ_NET_PLAYING };

typedef struct {
	uint32_t magic;
	uint32_t version;
	uint32_t joy_mask[CFJ_JOY_PLAYERS];
	int8_t   left_stick_x[CFJ_JOY_PLAYERS];
	int8_t   left_stick_y[CFJ_JOY_PLAYERS];
	int8_t   right_stick_x[CFJ_JOY_PLAYERS];
	int8_t   right_stick_y[CFJ_JOY_PLAYERS];
	uint32_t menu_asked;             // one more each time the OSD's Game menu is chosen
	uint32_t restart_asked;          // one more each time the OSD's Restart the game is chosen
	uint32_t menu_state;             // 1 while the game's menu shows
	uint32_t note_serial;            // one more for each note
	char     note[96];               // a line for the OSD's message, from the game
	uint32_t pad_turns;              // one more each time the wrapper writes the pads (version 2)
	uint32_t pause_asked;            // 1 while the OSD's Pause holds the game (version 3, as all below)
	uint32_t pause_state;            // 1 while the game is held for it
	uint32_t set_serial;             // one more each time the game changes set_value or set_running
	int16_t  set_value[CFJ_SETS];    // each setting as cfj.cfg has it now
	int16_t  set_running[CFJ_SETS];  // as this run started with it: one that differs shows "(new)"
	uint32_t set_asked;              // one more for each ask, at set_ask[(set_asked - 1) % CFJ_SET_ASKS]
	struct { int16_t row, step; } set_ask[CFJ_SET_ASKS];   // a setting turned a step (-1 or 1)
	uint32_t video_mhz;              // the video output's refresh in thousandths of a Hz, 0 unknown (version 4, as all below)
	uint32_t net_state;              // CFJ_NET_*
	int32_t  net_ping;               // the session's ping in ms, -1 unknown
	int32_t  net_delay;              // cfj.cfg's net_delay: 0 auto, else frames
	uint32_t net_serial;             // one more each time the game changes net_text or net_code
	char     net_text[96];           // what the session does now (connecting), or why it couldn't start or ended
	char     net_code[28];           // the room code while hosting, "" until there is one
	uint32_t net_cancel;             // one more each time the OSD's Leave is chosen
	uint32_t lobby_asked;            // one more each time the OSD's Play online is chosen (version 5)
} CfjJoyShm;

#define CFJ_RESTART_EXIT 21          // the game asked to be started again (a version change from its menu)

#endif
