/*
 * pc_input.h  The players' controls (pc_input.c)
 */

#ifndef PC_INPUT_H
#define PC_INPUT_H

#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdint.h>

enum { ACTIONS = 14, MAX_BINDINGS = 6 };

typedef struct {
    const char *name;  /* cfj.cfg's: "p1 square" */
    uint16_t bit;      /* a HOST_PAD_ bit */
} INPUT_ACTION;

enum { BIND_NONE, BIND_KEY, BIND_BUTTON, BIND_AXIS };

typedef struct {
    int type;
    int code;
    int dir; /* an axis: -1 or 1 */
} BINDING;

extern const INPUT_ACTION input_actions[ACTIONS];
extern BINDING bindings[2][ACTIONS][MAX_BINDINGS]; /* ended by BIND_NONE */

/* the defaults, then cfj.cfg's */
void input_init(void);
void input_defaults(int pl, int action);
/* the controllers as they come and go: the first two, players 1 and 2 */
void input_event(const SDL_Event *e);
SDL_Gamepad *input_pad(int pl);
int input_pad_player(SDL_JoystickID id);
/* Back and the right shoulder, or both sticks pressed: F1's menu from a controller */
int input_menu_combo(int pl);
int input_held(int pl, const BINDING *b);
/* each pad's buttons now, as HOST_PAD_ bits */
void input_read(uint16_t buttons[2]);
void input_load(void);
/* those changed, and those cfj.cfg has already */
void input_save(int pl);
/* a key replaces the action's keys, a button or axis its controller's; taken from any other action */
void input_set(int pl, int action, const BINDING *b);
/* key:NAME, pad:BUTTON, or pad:AXIS+ or - */
const char *binding_name(const BINDING *b, char *buf, size_t size);

#endif
