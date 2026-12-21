/* ctr_save.h  The game's saves written by a thread of their own (ctr_save.c) */

#ifndef CTR_SAVE_H
#define CTR_SAVE_H

void ctr_save_start(void); /* host_save's files to the writer */
void ctr_save_flush(void); /* each written; later ones are written at once */

#endif
