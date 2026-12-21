/* mister_log.h  The MiSTer's log written on a thread of its own (mister_log.c) */
#ifndef MISTER_LOG_H
#define MISTER_LOG_H

/* from now on the log's lines are written by the writer's thread (once --log's file is open) */
void mister_log_start(void);
/* every line written, and the lines from now on written where they're logged (also at exit) */
void mister_log_stop(void);

#endif
