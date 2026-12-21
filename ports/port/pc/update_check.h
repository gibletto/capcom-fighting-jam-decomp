/*
 * update_check.h  A newer release on GitHub: whether one is out (update_check.c), for the PC and Linux
 */

#ifndef UPDATE_CHECK_H
#define UPDATE_CHECK_H

#define UPDATE_REPO "gibletto/capcom-fighting-jam-decomp"

void update_start(void);        /* at the start: the check, in the background, unless update_check = off */
const char *update_newer(void); /* a newer release's version once it's known, else NULL */
const char *update_this(void);  /* this build's version, or "DEV" */
void update_open(void);         /* the releases page in the browser */
int update_remind(void);        /* cfj.cfg's update_remind: the note at the start, on unless it says off */
void update_remind_set(int on);
int update_note_due(void);      /* 1 once, in the first minute, when a newer one is out and the note is on */

#endif
