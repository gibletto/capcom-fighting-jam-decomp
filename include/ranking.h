/* The ranking screens. */
#ifndef RANKING_H
#define RANKING_H

#include "player.h"

void Ranking_demo(void);
void Rank_work_init(void);
void sort_survival(PLW *wp);
void sort_win(PLW *wp);
void sort_score(PLW *wp);
void rank_data_set(PLW *wp);

#endif
