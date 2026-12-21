/*
 * front.h  The front end every platform shares (port/front): cfj.cfg, the versions' table, OSC (osc.h), the menu's
 * font and look (menu_font.h, menu_look.h). A platform gives front_base; the rest is plain C
 */

#ifndef FRONT_H
#define FRONT_H

#include <stddef.h>

/* ---- the platform's: the folder cfj.cfg and the saves are in, with its separator (pc_start.c on the PC) ---- */
const char *front_base(void);

/* ---- front_config.c: cfj.cfg, one "key = value" a line ---- */

/* name in front_base's folder (a full path as it is) */
const char *front_path(const char *name, char *buf, size_t size);
/* a setting as cfj.cfg's template shows it */
typedef struct {
    const char *key;
    const char *value; /* its default */
    const char *note;  /* lines, each written after "# " */
} FRONT_SETTING;
/* cfj.cfg read, and each setting it doesn't name added to it, commented out, with its default and a note: those
   every platform reads, then the n of the platform's own */
void config_start(const FRONT_SETTING *own, int n);
/* key's value, or NULL when cfj.cfg has none (or it's empty) */
const char *config_get(const char *key);
/* key's line set in cfj.cfg (in place, or after its commented line, or at the end), and kept */
void config_set(const char *key, const char *value);
/* a yes or no setting: yes or no as given, on, yes, true or 1, off, no, false or 0; else def */
int config_flag(const char *key, const char *yes, const char *no, int def);
/* key's value if it's one of words, else words[0] (the default) */
const char *config_word(const char *key, const char *const *words, int n);
/* the next of words after key's value (way 1) or the one before (-1), set */
void config_turn(const char *key, const char *const *words, int n, int way);

/* ---- the versions ---- */

enum { FRONT_ARCADE, FRONT_US, FRONT_JP, FRONT_EU, FRONT_PROGRAMS };

typedef struct {
    const char *name;  /* cfj.cfg's NAME_data and version = NAME (and the PC's binary, cfj_NAME) */
    const char *title; /* the window's */
    const char *label; /* the start screen's and F1's */
    const char *note;  /* what it is */
    const char *data;  /* what NAME_data names */
} FRONT_PROGRAM;

extern const FRONT_PROGRAM front_programs[FRONT_PROGRAMS];
/* the version running (a FRONT_), or -1 for a launcher */
extern int front_program;
/* a test run (--frames): cfj.cfg read but not written, no screens, nothing asked */
extern int front_test_run;

#endif
