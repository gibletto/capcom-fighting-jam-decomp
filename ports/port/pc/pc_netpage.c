/*
 * pc_netpage.c  Netplay's screens on the PC (pc_netpage.h): the online lobby (port/front/lobby_view.c) over the game,
 * the screen while a session connects (this side's code, and the host's way to the other side's), and why one ended
 */

#include <stdio.h>
#include <string.h>

#include "front.h"
#include "host.h"
#include "lobby.h"
#include "lobby_view.h"
#include "menu.h"
#include "menu_font.h"
#include "menu_look.h"
#include "menu_words.h"
#include "net_play.h"
#include "pc_input.h"
#include "pc_net.h"
#include "pc_netpage.h"

enum { SCALE = 2, CW = 6 * SCALE, CH = 16, LEFT = 32, TOP = 16, FIELD = 40 };     /* the menu's lines */

#define key_mods(e) ((e)->key.mod)
#define key_sym(e) ((e)->key.key)
#define key_scancode(e) ((e)->key.scancode)

#define WHITE 0xFFFFFFFFu
#define YELLOW 0xFFFFE040u
#define GREY 0xFFA0A0A0u

static uint32_t* dst;
static int dst_w, dst_h;

/* the lines are close together: the taller letters take more room, the last two from the bottom */
static int line_top(int line) {
    if (words_japanese()) {
        return line > 20 ? dst_h - 34 - (25 - line) * 24 : TOP + line * 22;
    }
    return TOP + line * CH;
}

static void text_at(int col, int line, const char* s, uint32_t color) {
    char fits[200];
    int x = LEFT + col * CW;
    s = tr(s);
    snprintf(fits, sizeof fits, "%.*s", menu_clip(s, dst_w - LEFT / 2 - x, SCALE), s);
    menu_text(dst, dst_w, dst_h, x, line_top(line), fits, color, SCALE);
}

static void hint_at(int line, const char* s) {
    look_hint(dst, dst_w, dst_h, LEFT, line_top(line), s, SCALE);
}

/* broken between words to the screen's width; the line below it */
static int wrapped(int line, const char* s, uint32_t color) {
    char buf[200];
    s = tr_said(s);
    while (*s != 0) {
        int cut = menu_fit(s, dst_w - LEFT - LEFT / 2, SCALE);
        snprintf(buf, sizeof buf, "%.*s", cut, s);
        text_at(0, line++, buf, color);
        s += cut;
        while (*s == ' ') {
            s++;
        }
    }
    return line;
}

static void begin(uint32_t* frame, int w, int h) {
    int i;
    dst = frame, dst_w = w, dst_h = h;
    for (i = 0; i < w * h; i++) {
        frame[i] = 0xFF101830u;
    }
    look_scale(SCALE);
    text_at(0, 0, "NETPLAY", WHITE);
}

/* ---- a code or an address typed, pasted, or put together a character at a time on a pad ---- */

static const char base32[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
static const char base36[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

typedef struct {
    char text[FIELD + 1];
    int editing, cursor;    /* a pad's: the cursor on one of the code's 18 characters */
} FIELD_TEXT;

static int field_char(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || c == '-' || c == '.' || c == ':';
}

static void field_add(FIELD_TEXT* f, const char* s) {
    size_t n = strlen(f->text);
    for (; *s != 0 && n < FIELD; s++) {
        char c = *s >= 'a' && *s <= 'z' ? (char)(*s - 'a' + 'A') : *s;
        if (field_char(c)) {
            f->text[n++] = c;
        }
    }
    f->text[n] = 0;
}

static void field_paste(FIELD_TEXT* f) {
    char* clip = SDL_HasClipboardText() ? SDL_GetClipboardText() : NULL;
    if (clip != NULL) {
        f->text[0] = 0;
        field_add(f, clip);
        SDL_free(clip);
    }
}

/* the place on the line of the cursor's character: the dashes are places of their own */
static int field_at(const FIELD_TEXT* f) {
    return f->cursor + f->cursor / 6;
}

static void field_edit(FIELD_TEXT* f) {
    if (strlen(f->text) != 20 || f->text[6] != '-' || f->text[13] != '-') {
        strcpy(f->text, "000000-000000-000000");
    }
    f->editing = 1, f->cursor = 0;
}

/* a pad's up or down on the cursor's character; the last is the check character, any of 0-9A-Z */
static void field_turn(FIELD_TEXT* f, int way) {
    const char* set = f->cursor == 17 ? base36 : base32;
    int n = (int)strlen(set);
    const char* now = strchr(set, f->text[field_at(f)]);
    int k = now != NULL ? (int)(now - set) : 0;
    f->text[field_at(f)] = set[(k + way + n) % n];
}

/* a key on the field's line: 1 when it took it */
static int field_key(FIELD_TEXT* f, const SDL_Event* e) {
    SDL_Keycode k = key_sym(e);
    size_t n = strlen(f->text);
    if ((key_mods(e) & SDL_KMOD_CTRL) != 0) {
        if (k == SDLK_V) {
            field_paste(f);
            f->editing = 0;
            return 1;
        }
        return 0;
    }
    if (k == SDLK_BACKSPACE) {
        if (n > 0) {
            f->text[n - 1] = 0;
        }
        f->editing = 0;
        return 1;
    }
    if (k == SDLK_DELETE) {
        f->text[0] = 0;
        f->editing = 0;
        return 1;
    }
    if ((k >= SDLK_A && k <= SDLK_Z) || (k >= SDLK_0 && k <= SDLK_9) || k == SDLK_MINUS || k == SDLK_PERIOD ||
        k == SDLK_SEMICOLON || (k >= SDLK_KP_1 && k <= SDLK_KP_0) || k == SDLK_KP_PERIOD || k == SDLK_KP_MINUS) {
        char c[2] = { 0, 0 };
        c[0] = k >= SDLK_KP_1 && k <= SDLK_KP_9 ? (char)('1' + (k - SDLK_KP_1))
               : k == SDLK_KP_0                ? '0'
               : k == SDLK_KP_PERIOD           ? '.'
               : k == SDLK_KP_MINUS            ? '-'
               : k == SDLK_SEMICOLON           ? ((key_mods(e) & SDL_KMOD_SHIFT) != 0 ? ':' : 0)
                                               : (char)k;
        if (c[0] != 0) {
            field_add(f, c);
        }
        f->editing = 0;
        return 1;
    }
    return 0;
}

static void field_draw(const FIELD_TEXT* f, int line, uint32_t color, int cursor) {
    char shown[FIELD + 4];
    snprintf(shown, sizeof shown, "%s%s", f->text, f->editing || !cursor ? "" : "_");
    text_at(2, line, shown, color);
    if (f->editing) {
        char c[2] = { f->text[field_at(f)], 0 };
        int x = LEFT + (2 + field_at(f)) * CW, y = line_top(line), i, j;
        for (j = -1; j < 7 * SCALE + 1; j++) {
            for (i = -1; i < 5 * SCALE + 1; i++) {
                if (x + i >= 0 && x + i < dst_w && y + j >= 0 && y + j < dst_h) {
                    dst[(y + j) * dst_w + x + i] = YELLOW;
                }
            }
        }
        menu_text(dst, dst_w, dst_h, x, y, c, 0xFF101830u, SCALE);
    }
}

/* ---- the online lobby (lobby_view.c), over the whole menu ---- */

static int in_lobby, from_menu;
static int nav_axis[2];
static char join_note[40];      /* the connecting screen's */

void netpage_open(int menu) {
    in_lobby = 1, from_menu = menu;
    look_scale(SCALE);
    lobby_view_open();
}

void netpage_close(void) {
    in_lobby = 0;
}

int netpage_up(void) {
    return in_lobby;
}

void netpage_draw(uint32_t* frame, int w, int h) {
    look_scale(SCALE);
    lobby_view_draw(frame, w, h, (double)SDL_GetTicks());
}

static void lobby_do(int up, int down, int left, int right, int ok, int back) {
    if (ok && lobby_state() == LOBBY_CODE && lobby_asked() == NULL) {
        SDL_OpenURL(lobby_link(0));
        return;
    }
    if (!lobby_view_act(up, down, left, right, ok, back)) {
        in_lobby = 0;
        if (from_menu && !lobby_hosting()) {
            menu_open_netplay();
        }
    }
}

/* the players' own buttons that this event presses, for a private lobby's combo */
static uint32_t pressed(const SDL_Event* e) {
    static uint32_t axes[2];
    uint32_t bits = 0, held;
    int pl, a, i;
    for (pl = 0; pl < 2; pl++) {
        for (a = held = 0; a < ACTIONS; a++) {
            for (i = 0; i < MAX_BINDINGS && bindings[pl][a][i].type != BIND_NONE; i++) {
                const BINDING* b = &bindings[pl][a][i];
                if ((b->type == BIND_KEY && e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && b->code == (int)key_scancode(e)) ||
                    (b->type == BIND_BUTTON && e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && b->code == (int)e->gbutton.button &&
                     input_pad_player(e->gbutton.which) == pl)) {
                    bits |= input_actions[a].bit;
                } else if (b->type == BIND_AXIS && input_held(pl, b)) {
                    held |= input_actions[a].bit;
                }
            }
        }
        if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
            bits |= held & ~axes[pl];
            axes[pl] = held;
        }
    }
    return bits;
}

static void lobby_event(const SDL_Event* e) {
    uint32_t p = pressed(e);
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && key_sym(e) == SDLK_V && (key_mods(e) & SDL_KMOD_CTRL) != 0) {
        char* text = SDL_GetClipboardText();
        lobby_view_paste(text != NULL ? text : "");
        SDL_free(text);
        return;
    }
    if ((e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && key_scancode(e) == SDL_SCANCODE_F5) ||
        (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e->gbutton.button == SDL_GAMEPAD_BUTTON_NORTH && !lobby_view_moves())) {
        words_turn();
        return;
    }
    if (lobby_view_moves()) {
        SDL_Scancode k = e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat ? key_scancode(e) : SDL_SCANCODE_UNKNOWN;
        if (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1) {
            lobby_do(0, 0, 0, 0, 0, 1);
        } else if (k == SDL_SCANCODE_BACKSPACE || p != 0) {
            lobby_view_move(k == SDL_SCANCODE_BACKSPACE ? HOST_PAD_START : p);
        }
        return;
    }
    if (e->type == SDL_EVENT_KEY_DOWN) {
        SDL_Scancode k = key_scancode(e);
        int fresh = !e->key.repeat, ctrl = (key_mods(e) & SDL_KMOD_CTRL) != 0;
        SDL_Keycode c = key_sym(e);
        if (ctrl && c == SDLK_C && lobby_room()[0] != 0) {
            SDL_SetClipboardText(lobby_view_copy());
            lobby_say("Code and combo copied");
            return;
        }
        if (lobby_view_typing() && !ctrl && ((c >= SDLK_A && c <= SDLK_Z) || c == SDLK_BACKSPACE)) {
            lobby_view_type(c == SDLK_BACKSPACE ? 8 : (int)c);
            return;
        }
        lobby_do(k == SDL_SCANCODE_UP, k == SDL_SCANCODE_DOWN, k == SDL_SCANCODE_LEFT, k == SDL_SCANCODE_RIGHT,
                 (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_KP_ENTER) && fresh,
                 (k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_F1) && fresh);
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        int b = e->gbutton.button;
        lobby_do(b == SDL_GAMEPAD_BUTTON_DPAD_UP, b == SDL_GAMEPAD_BUTTON_DPAD_DOWN, b == SDL_GAMEPAD_BUTTON_DPAD_LEFT,
                 b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT, b == SDL_GAMEPAD_BUTTON_SOUTH, b == SDL_GAMEPAD_BUTTON_EAST);
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
               (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX || e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY)) {
        int way = e->gaxis.value > 24000 ? 1 : e->gaxis.value < -24000 ? -1 : 0;
        int y = e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY;
        if (way != nav_axis[y] && way != 0) {
            lobby_do(y && way < 0, y && way > 0, !y && way < 0, !y && way > 0, 0, 0);
        }
        nav_axis[y] = way;
    }
}

static void lobby_mouse(int click, int x, int y) {
    if (click == SDL_BUTTON_RIGHT) {
        lobby_do(0, 0, 0, 0, 0, 1);
    } else if (click == SDL_BUTTON_LEFT && look_language_at(x, y)) {
        words_turn();
    } else if (lobby_view_point(x, y) && click == SDL_BUTTON_LEFT) {
        lobby_do(0, 0, 0, 0, 1, 0);
    }
}

int netpage_event(const SDL_Event* e) {
    if (e->type == SDL_EVENT_QUIT) {
        return 0;
    }
    if (e->type == SDL_EVENT_MOUSE_MOTION) {
        lobby_mouse(0, (int)e->motion.x, (int)e->motion.y);
    } else if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        lobby_mouse(e->button.button, (int)e->button.x, (int)e->button.y);
    } else {
        lobby_event(e);
    }
    return 1;
}

/* ---- while connecting ---- */

static FIELD_TEXT theirs;      /* the host's: the other side's code, when its router keeps their hello out */

void netpage_connecting_fresh(void) {
    join_note[0] = 0;
    theirs.editing = 0;
}

void netpage_connecting_draw(uint32_t* frame, int w, int h) {
    int y = 4;
    look_scale(SCALE);
    if (lobby_meet_asks()) {
        lobby_view_ask_draw(frame, w, h);
        return;
    }
    begin(frame, w, h);
    if (lobby_meeting()) {
        text_at(0, 2, "PLAYING", WHITE);
        menu_text(dst, dst_w, dst_h, LEFT + menu_width(tr("PLAYING"), SCALE) + CW, line_top(2), lobby_meet_name(),
                  YELLOW, SCALE);
        text_at(0, 4, "CONNECTING...", WHITE);
        if (pc_net_waited()) {
            if (lobby_meet_direct()) {
                text_at(0, 7, "STILL TRYING. SOME ROUTERS BLOCK DIRECT PLAY.", GREY);
                text_at(0, 9, "THE RELAY CAN HELP: CANCEL, THEN PLAY BY RELAY.", YELLOW);
            } else {
                text_at(0, 7, "STILL TRYING. SOME ROUTERS BLOCK THIS.", GREY);
            }
        }
        if (net_other_version()) {
            text_at(0, 11, "BOTH NEED THE SAME RELEASE.", YELLOW);
        }
        hint_at(25, "ESC/B CANCEL");
        return;
    }
    text_at(0, 2, net_doing(), WHITE);
    if (net_hosting()) {
        text_at(0, y++, "YOUR CODE", WHITE);
        if (net_code()[0] != 0) {
            text_at(2, y++, net_code(), YELLOW);
        } else {
            int off = !net_relayed() && config_get("net_stun") != NULL && strcmp(config_get("net_stun"), "off") == 0;
            text_at(2, y++, off ? "NONE (NET_STUN IS OFF)" : "GETTING IT...", GREY);
        }
        if (!net_relayed()) {
            y++;
            text_at(0, y++, "THEIR CODE, IF THEY CAN'T JOIN", WHITE);
            field_draw(&theirs, y++, theirs.editing ? YELLOW : WHITE, 1);
        }
    } else if (net_code()[0] != 0) {
        text_at(0, y++, "YOUR CODE, IF THE HOST ASKS", WHITE);
        text_at(2, y++, net_code(), YELLOW);
    }
    if (join_note[0] != 0) {
        text_at(0, y + 1, join_note, YELLOW);
    }
    if (net_other_version()) {
        text_at(0, y + 3, net_hosting() ? "A PLAYER HERE HAS ANOTHER VERSION." : "A GAME HERE RUNS ANOTHER VERSION.",
                YELLOW);
        text_at(0, y + 4, "BOTH NEED THE SAME RELEASE.", YELLOW);
    }
    if (theirs.editing) {
        hint_at(24, "UP/DOWN LETTER   LEFT/RIGHT MOVE");
        hint_at(25, "A ENTER   B DONE");
    } else if (net_hosting() && !net_relayed()) {
        hint_at(24, net_code()[0] != 0 ? "CTRL+C/Y COPY   CTRL+V PASTE" : "CTRL+V PASTE");
        hint_at(25, "ESC/B CANCEL");
    } else {
        hint_at(25, net_code()[0] != 0 ? "CTRL+C/Y COPY   ESC/B CANCEL" : "ESC/B CANCEL");
    }
}

static void copy_code(void) {
    if (net_code()[0] != 0) {
        SDL_SetClipboardText(net_code());
        snprintf(join_note, sizeof join_note, "COPIED");
    }
}

static void open_way(void) {
    theirs.editing = 0;
    snprintf(join_note, sizeof join_note, "%s", net_open_way(theirs.text) ? "LETTING THEM IN" : "NOT A CODE");
}

int netpage_connecting_event(const SDL_Event* e) {
    int theirs_too = net_hosting() && !net_relayed();
    if (lobby_meet_asks()) {
        if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
            SDL_Keycode k = key_sym(e);
            return lobby_view_ask_act(k == SDLK_UP || k == SDLK_DOWN, k == SDLK_RETURN || k == SDLK_KP_ENTER, k == SDLK_ESCAPE);
        }
        if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            int b = e->gbutton.button;
            return lobby_view_ask_act(b == SDL_GAMEPAD_BUTTON_DPAD_UP || b == SDL_GAMEPAD_BUTTON_DPAD_DOWN,
                                      b == SDL_GAMEPAD_BUTTON_SOUTH, b == SDL_GAMEPAD_BUTTON_EAST);
        }
        return 1;
    }
    if (lobby_meeting()) {
        return !(e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && key_sym(e) == SDLK_ESCAPE) &&
               !(e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e->gbutton.button == SDL_GAMEPAD_BUTTON_EAST);
    }
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
        SDL_Keycode k = key_sym(e);
        if (k == SDLK_ESCAPE) {
            return 0;
        }
        if (k == SDLK_C && (key_mods(e) & SDL_KMOD_CTRL) != 0) {
            copy_code();
        } else if (theirs_too && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
            open_way();
        } else if (theirs_too && theirs.editing &&
                   (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) {
            if (k == SDLK_UP || k == SDLK_DOWN) {
                field_turn(&theirs, k == SDLK_UP ? 1 : -1);
            } else {
                theirs.cursor = (theirs.cursor + (k == SDLK_LEFT ? 17 : 1)) % 18;
            }
        } else if (theirs_too && field_key(&theirs, e)) {
            join_note[0] = 0;
            if (k == SDLK_V && (key_mods(e) & SDL_KMOD_CTRL) != 0 && theirs.text[0] != 0) {
                open_way();     /* pasted: let them in at once */
            }
        }
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        int b = e->gbutton.button;
        if (b == SDL_GAMEPAD_BUTTON_EAST) {
            if (!theirs.editing) {
                return 0;
            }
            theirs.editing = 0;
        } else if (b == SDL_GAMEPAD_BUTTON_NORTH) {
            copy_code();
        } else if (theirs_too && b == SDL_GAMEPAD_BUTTON_SOUTH) {
            if (theirs.editing) {
                open_way();
            } else {
                field_edit(&theirs);
            }
        } else if (theirs.editing && (b == SDL_GAMEPAD_BUTTON_DPAD_UP || b == SDL_GAMEPAD_BUTTON_DPAD_DOWN)) {
            field_turn(&theirs, b == SDL_GAMEPAD_BUTTON_DPAD_UP ? 1 : -1);
        } else if (theirs.editing && (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT || b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) {
            theirs.cursor = (theirs.cursor + (b == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? 17 : 1)) % 18;
        }
    }
    return 1;
}

/* ---- why it ended, or couldn't start ---- */

void netpage_said_draw(uint32_t* frame, int w, int h, const char* text, int back) {
    begin(frame, w, h);
    wrapped(2, text, WHITE);
    hint_at(25, lobby_meeting() ? "ENTER/A BACK TO THE LOBBY" : back ? "ENTER/A BACK TO THE GAME" : "ENTER/A OK");
}

int netpage_said_event(const SDL_Event* e) {
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) {
        SDL_Keycode k = key_sym(e);
        return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_ESCAPE || k == SDLK_SPACE;
    }
    return e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
           (e->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH || e->gbutton.button == SDL_GAMEPAD_BUTTON_EAST);
}
