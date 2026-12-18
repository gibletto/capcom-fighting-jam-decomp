/* The stage's scenery. */
#ifndef SCRDISP_H
#define SCRDISP_H

extern int stex_tbl[]; /* each stage's texture list */

void stg_scr_init(void);
void stg_scr_load(void);
void draw_work_stage(unsigned char chain);

#endif
