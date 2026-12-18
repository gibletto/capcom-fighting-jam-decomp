/* The display list's transfer. */
#ifndef TRANS_H
#define TRANS_H

void SysTrans(void);
void FadeTransSet(void (*func)());
void SysTransSet(void (*func)());
void SysTransReset(void);
void GameTrans(void);
void GameTransSet(void (*func)());
void GameTransReset(void);

void GTrPrint(short cx, short cy, int pal, char *fmt, ...);
void GTrPrint2(short cx, short cy, int pal, char *fmt, ...);
#endif
