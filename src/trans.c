/* The display list's transfer: each frame's registered transfer routines, and the debug font's text. */
#include "flps2necfont.h"
#include "flps2render.h"
#include "font.h"
#include "stdarg.h"
#include "stdio.h"
#include "trans.h"

#define FADE_TRANS_MAX 8
#define SYS_TRANS_MAX 16
#define GAME_TRANS_MAX 16
#define GAME_TR_PRINT_MAX 128

int game_trans_num;
int game_tr_print_num;
int sys_tr_print_num;
int sys_trans_num;
int fade_tr_print_num;
int fade_trans_num;
FONT_PRINT game_tr_print_buff[GAME_TR_PRINT_MAX];
void (*game_trans_func[GAME_TRANS_MAX])();
void (*sys_trans_func[SYS_TRANS_MAX])();
void (*fade_trans_func[FADE_TRANS_MAX])();

void GameTransReset(void)
{
    game_trans_num = 0;
    game_tr_print_num = 0;
}

void GameTransSet(void (*func)())
{
    if (game_trans_num == GAME_TRANS_MAX) return;
    game_trans_func[game_trans_num] = func;
    game_trans_num++;
}

/* Keeps a line of debug text to print at the frame's end. */
void GTrPrint(short cx, short cy, int pal, char *fmt, ...)
{
    FONT_PRINT *ptr;
    char *cptr;
    va_list ap;

    if (game_tr_print_num == GAME_TR_PRINT_MAX) return;
    va_start(ap, fmt);
    ptr = &game_tr_print_buff[game_tr_print_num];
    ptr->cx = cx;
    ptr->cy = cy;
    ptr->type = pal;
    cptr = ptr->str;
    cptr += vsprintf(cptr, fmt, ap);
    *cptr = 0;
    game_tr_print_num++;
    va_end(ap);
}

/* Prints a line of debug text now. */
void GTrPrint2(short cx, short cy, int pal, char *fmt, ...)
{
    FONT_PRINT tmp;
    char *cptr;
    va_list ap;

    if (game_tr_print_num == GAME_TR_PRINT_MAX) return;
    va_start(ap, fmt);
    tmp.cx = cx;
    tmp.cy = cy;
    tmp.type = pal;
    cptr = tmp.str;
    cptr += vsprintf(cptr, fmt, ap);
    *cptr = 0;
    va_end(ap);
    FontPut(&tmp, 0.9f);
}

void GameTrans(void)
{
    void (**fptr)();
    FONT_PRINT *tbl;
    int tmp;

    tmp = game_trans_num;
    fptr = game_trans_func;
    while (tmp) {
        (*fptr)();
        tmp--;
        fptr++;
    }
    FontPutSysStart();
    tmp = game_tr_print_num;
    tbl = game_tr_print_buff;
    while (tmp) {
        FontPut(tbl, 0.9f);
        tmp--;
        tbl++;
    }
    FontPutSysExit();
}

void SysTransReset(void)
{
    sys_trans_num = 0;
    sys_tr_print_num = 0;
    fade_trans_num = 0;
    fade_tr_print_num = 0;
    flfntStackReset();
    flfntSetSize(22, 22);
    flfntSetZ(900.0f);
    flfntSetPalette(0);
}

void SysTransSet(void (*func)())
{
    if (sys_trans_num == SYS_TRANS_MAX) return;
    sys_trans_func[sys_trans_num] = func;
    sys_trans_num++;
}

void FadeTransSet(void (*func)())
{
    if (fade_trans_num == FADE_TRANS_MAX) return;
    fade_trans_func[fade_trans_num] = func;
    fade_trans_num++;
}

/* Draws the NEC font's text, its five layers back to front. */
static inline void FontDrawAll(void)
{
    flSetRenderState(FLRENDER_ALPHABLENDENABLE, 0x1000000);
    flSetRenderState(FLRENDER_ALPHABLENDMODE, 50);
    flSetRenderState(FLRENDER_ALPHATEST, 5);
    flSetRenderState(FLRENDER_ALPHAREF, 0);
    flSetRenderState(FLRENDER_ZWRITE, 0);
    FontViewSet();
    FontDrawAll_sub(4);
    FontDrawAll_sub(3);
    FontDrawAll_sub(2);
    FontDrawAll_sub(1);
    FontDrawAll_sub(0);
    flSetRenderState(FLRENDER_ZWRITE, 1);
}

void SysTrans(void)
{
    void (**fptr)();
    int tmp;

    tmp = sys_trans_num;
    fptr = sys_trans_func;
    while (tmp) {
        (*fptr)();
        tmp--;
        fptr++;
    }
    FontDrawAll();
    tmp = fade_trans_num;
    fptr = fade_trans_func;
    while (tmp) {
        (*fptr)();
        tmp--;
        fptr++;
    }
}
