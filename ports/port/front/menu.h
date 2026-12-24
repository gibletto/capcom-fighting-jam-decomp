/*
 * menu.h  The in-game menu, every platform's (menu.c): its tabs, rows and update note, drawn in menu_look.c's look
 * into a frame of the platform's, worked by logical buttons and a pointer. The platform gives its rows and hooks
 * (MENU_HOOKS) and turns its own input into menu_button, menu_point and menu_wheel
 */

#ifndef MENU_H
#define MENU_H

#include <stddef.h>
#include <stdint.h>

/* a page with no rows shown on this platform has no tab */
enum { MENU_PAGE_CONTROLS, MENU_PAGE_SETTINGS, MENU_PAGE_DISPLAY, MENU_PAGE_SOUND, MENU_PAGE_NETPLAY, MENU_PAGES };

/* a row's flags */
enum {
    MENU_NEXT_START = 1, /* taken at the next start: "(NEW)" once changed, and the page's footnote */
    MENU_DO = 2,         /* a thing to do: OK closes the menu and leaves its ask for menu_take_ask */
    MENU_METER = 4,      /* the hooks' level (0 to 100) as a meter after the value; OK doesn't turn it */
    MENU_SHOWN = 8,      /* the hooks' value, shown alone: the row can't be chosen */
    MENU_CHECK = 16,     /* with MENU_DO, the update's: OK is the hooks' turn, or UPDATE NOW once a newer one is known */
};

typedef struct {
    int id;                   /* the platform's, for its hooks */
    int page;                 /* a MENU_PAGE_ after CONTROLS */
    const char *name;         /* "RENDERER*" */
    const char *group;        /* a group begins here: its name, or "" for a gap alone; NULL: in the group above */
    uint32_t accent;          /* the group's colour, on its first row */
    const char *key;          /* cfj.cfg's, turned through words; NULL: the hooks' value and turn */
    const char *const *words;
    int words_n;
    int flags;                /* MENU_* */
    int ask;                  /* MENU_DO's */
    const char *note;         /* after the value, dim */
} MENU_ROW;

enum { MENU_UPDATE_IDLE, MENU_UPDATE_GETTING, MENU_UPDATE_READY, MENU_UPDATE_FAILED };

typedef struct {
    const MENU_ROW *rows;
    int rows_n;
    /* each may be NULL */
    int (*visible)(int id);                                /* 0: not on this platform (no line) */
    int (*off)(int id);                                    /* 1: dim, can't be chosen */
    const char *(*name)(int id);                           /* NULL: the row's */
    /* NULL: the key's word; a MENU_DO row's note. In English, or put together from words already translated */
    const char *(*value)(int id, char *buf, size_t size);
    void (*turn)(int id, int way);                         /* a row with no key */
    void (*changed)(int id);                               /* after any row's turn */
    void (*reset)(int id);                                 /* MENU_RESET on a setting */
    int (*is_new)(int id);                                 /* a MENU_NEXT_START row with no key */
    int (*level)(int id);                                  /* MENU_METER's */
    /* CONTROLS: players, each with actions rows and DEFAULT CONTROLS */
    int players;
    int actions;
    const char *(*label)(int action);
    const char *(*bound)(int pl, int action, char *buf, size_t size); /* "" for none */
    const char *(*pad)(int pl);                                         /* the player's controller's name */
    void (*capture)(int pl, int action);   /* from that row down, each in turn: then menu_captured */
    const char *(*capture_text)(void);     /* the row's value while it waits */
    void (*defaults)(int pl, int action);
    void (*closed)(void);                  /* the menu closed: keep what changed */
    /* the hints under each page: settings (2 lines), controls (2), capturing (2) */
    const char *hints[6];
    /* a newer release: its version or NULL, this build's, the releases page, no more reminders */
    const char *(*newer)(void);
    const char *(*mine)(void);
    void (*get)(void);
    void (*remind_off)(void);
    /* the newer release put in by the game itself; all NULL where it can't be: GET IT opens the page */
    const char *(*cannot)(void);                      /* why not here, or NULL */
    void (*install)(void);
    int (*install_status)(int *percent, const char **why); /* MENU_UPDATE_* */
    void (*install_stop)(void);                       /* the download stopped, or a failure put away */
} MENU_HOOKS;

/* the hooks, and the MENU_NEXT_START settings as they start */
void menu_init(const MENU_HOOKS *hooks);
int menu_active(void);
void menu_open(int player);
void menu_open_netplay(void); /* at its NETPLAY page, as the lobby is left */
/* the note at the start: a newer release is out; now: UPDATE NOW picked in it (tests) */
void menu_open_update(int now);
void menu_close(void);
/* the frame, w by h (its pitch w), with the game in it or 0 (black): 640 by 448 or more takes the full look, less
   the half */
void menu_draw(uint32_t *frame, int w, int h);

enum { MENU_UP, MENU_DOWN, MENU_LEFT, MENU_RIGHT, MENU_OK, MENU_BACK, MENU_RESET, MENU_PAGE_BACK, MENU_PAGE_ON,
       MENU_LANGUAGE };
void menu_button(int button);
/* a pointer at x, y in the frame last drawn: button 0 moved, 1 the main (a tap), 2 the other */
void menu_point(int x, int y, int button);
void menu_wheel(int way);

/* a control capturing: taken or skipped, on to the next row; finished */
int menu_capturing(void);
void menu_captured(void);
void menu_capture_end(void);

/* a MENU_NEXT_START row changed since the start */
int menu_changes_waiting(void);
/* the ask of the MENU_DO row that closed it, once; 0 for none */
int menu_take_ask(void);

#endif
