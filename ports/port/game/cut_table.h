/*
 * cut_table.h  The game's data the decomp's build cuts from the user's program (its config cutdata.txt): the sound
 * banks and the VU1 microcode, filled at start-up from the user's FJMLOAD or SLUS_209.50 (cut_data.c).
 */

#ifndef CUT_TABLE_H
#define CUT_TABLE_H

typedef struct {
    const char *name;
    char *data;            /* the game's array */
    unsigned int adrs;     /* its address in the program */
    unsigned int size;
    const char *sha1;
} CUT_DATA;

extern const CUT_DATA cut_table[];
extern const int cut_count;

#endif
