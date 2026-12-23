/* state_log.h  The undo log under the state's zones (state_log.c), for state.c */
#ifndef STATE_LOG_H
#define STATE_LOG_H

#include <stddef.h>
#include <stdint.h>

#define LOG_PAGE 4096

/* a zone's whole pages, listed before log_start; restored (or NULL) told the runs of them a load puts back */
void log_zone(unsigned char *p, size_t pages, void (*restored)(void *p, size_t n));
/* 1 when the log keeps the zones from now on (they're read-only between marks); 0: copy them whole */
int log_start(void);
/* whether log_start would start the log, asked before the zones are listed (this host can watch pages, and
   CFJ_STATE_LOG isn't 0) */
int log_can(void);
/* the zones as they are now marked: the mark's number */
uint32_t log_mark(void);
/* 1 when the log can go back to mark m */
int log_has(uint32_t m);
/* the zones put back as they were at mark m (log_has(m) first), which is now the newest mark */
void log_back(uint32_t m);
/* the zones' pages as at mark m: each page's bytes then (where the log has them, else the live ones), in order,
   to fn; zone by zone */
void log_then(uint32_t m, int zone, void (*fn)(void *arg, const unsigned char *page), void *arg);
/* a moment's number (never 0), and whether n bytes at p have stayed as they were at that moment, as far as the log
   can tell (0: written or put back since, or not known) */
uint32_t log_moment(void);
int log_untouched(const void *p, size_t n, uint32_t moment);
/* before a write the log's watch doesn't see (a system call's into a zone): its pages logged */
void log_touch(void *p, size_t n);

#endif
