/* The shared sound bank in one unit, as the console builds it: the requests emlTSB plays (the arcade's tsb_com_e.c),
   then the programs and samples (its phd_com_e.c). */
char tsb_com_e[8208] = {
#include "snd/tsb_com_e.inc"
};

char phd_com_e[7504] = {
#include "snd/phd_com_e.inc"
};
