/* The console's sound page; it also keeps the screen position page's offsets. */
#ifndef OP_MODE3_H
#define OP_MODE3_H

extern char op_sound_buff[3];       /* the sound page's settings */
extern char display_adjust_buff[2]; /* the screen position page's offsets */
extern char display_adjust_old[2];  /* the offsets as they were before the change */
extern unsigned char volume_lv_tbl[2][5]; /* each music, then sound effect, level's volume */

void sound_option_move(void);

#endif
