/* The debug font's text. */
#ifndef FONT_H
#define FONT_H

/* a string to print at a character position */
typedef struct {
    short cx;       /* 0x00 */
    short cy;       /* 0x02 */
    int type;       /* 0x04 */
    char str[56];   /* 0x08 */
} FONT_PRINT;

extern unsigned int SysFont; /* the system font's texture */

void FontPut(FONT_PRINT *tbl, float z);
void FontPutSysStart(void);
void FontPutSysExit(void);
void nfDisp(float x, float y, float z, char *str, ...);

#endif
