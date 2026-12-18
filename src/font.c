/* The system font: the FONT_PRINT strings drawn a character at a time as sprites, with the control codes for the
   double-size digits and the button marks. */
#include "camera.h"
#include "drawsub.h"
#include "flps2math.h"
#include "flps2necfont.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "flps2vram.h"
#include "font.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"
#include "sub0.h"

/* a print type: its colour, the character size and the step to the next */
typedef struct {
    char col_type[4]; /* 0x0 */
    float zm;         /* 0x4 */
    float pitch;      /* 0x8 */
    int flag;         /* 0xC */
} FONT_ATRB;

static const FONT_ATRB font_atrb_tbl[31] = {
    { { 0, 0, 0, 0 }, 12.0f, 9.0f, 0 },      { { 0, 0, 0, 0 }, 16.0f, 12.0f, 0 },
    { { 1, 1, 1, 1 }, 16.0f, 12.0f, 0 },     { { 2, 2, 2, 2 }, 16.0f, 12.0f, 0 },
    { { 3, 3, 3, 3 }, 16.0f, 12.0f, 0 },     { { 4, 4, 4, 4 }, 16.0f, 12.0f, 0 },
    { { 5, 5, 5, 5 }, 16.0f, 12.0f, 0 },     { { 6, 6, 6, 6 }, 16.0f, 12.0f, 0 },
    { { 0, 0, 0, 0 }, 16.0f, 14.0f, 0 },     { { 4, 4, 4, 4 }, 16.0f, 14.0f, 0 },
    { { 8, 9, 8, 9 }, 16.0f, 14.0f, 0 },     { { 8, 9, 8, 9 }, 16.0f, 14.0f, 0 },
    { { 8, 9, 8, 9 }, 16.0f, 14.0f, 0 },     { { 0, 0, 0, 0 }, 24.0f, 18.0f, 0 },
    { { 0, 0, 0, 0 }, 32.0f, 24.0f, 0 },     { { 0, 0, 0, 0 }, 32.0f, 24.0f, 0 },
    { { 0, 0, 0, 0 }, 16.0f, 14.0f, 1 },     { { 4, 4, 4, 4 }, 16.0f, 14.0f, 1 },
    { { 8, 9, 8, 9 }, 16.0f, 14.0f, 1 },     { { 10, 10, 10, 10 }, 16.0f, 14.0f, 1 },
    { { 18, 18, 18, 18 }, 16.0f, 14.0f, 1 }, { { 1, 1, 1, 1 }, 16.0f, 14.0f, 1 },
    { { 2, 2, 2, 2 }, 16.0f, 14.0f, 1 },     { { 5, 5, 5, 5 }, 16.0f, 14.0f, 1 },
    { { 12, 12, 12, 12 }, 16.0f, 14.0f, 0 }, { { 13, 13, 13, 13 }, 16.0f, 14.0f, 0 },
    { { 14, 14, 14, 14 }, 16.0f, 14.0f, 0 }, { { 15, 15, 15, 15 }, 16.0f, 14.0f, 0 },
    { { 16, 16, 16, 16 }, 16.0f, 14.0f, 0 }, { { 17, 17, 17, 17 }, 16.0f, 14.0f, 0 },
    { { 11, 11, 11, 11 }, 16.0f, 14.0f, 0 },
};

/* the colours a print type's col_type picks, ABGR */
unsigned int atrb_col_tbl[20] = {
    0xFFFFFFFF, 0xFFFF0000, 0xFF00FF00, 0xFFFF9900, 0xFFFFFFA2, 0xFF0000FF, 0xFFFF00FF,
    0xFFFFA000, 0xFFB000FF, 0xFF00FFFF, 0xFFA0A0A0, 0xFFB2B2B2, 0xFF26FF00, 0xFF00D2FF,
    0xFF00FFBF, 0xFFC36DFF, 0xFFFAFF19, 0xFFFF0C0C, 0xFF808080, 0xFFFFFFFF,
};

/* Prints with the library's font at screen position (x, y). */
void nfDisp(float x, float y, float z, char *str, ...)
{
    static char tmpstr[256];
    va_list va_ptr;

    flfntLocate(x, y);
    flfntSetZ(z);
    va_start(va_ptr, str);
    vsprintf(tmpstr, str, va_ptr);
    flfntPrintf("%s", tmpstr);
}

void FontPutSysStart(void)
{
    camera_set_on_cockpit_grid();
    draw_bilinear_set(0);
    SetTrnslMode(4, 5);
    flSetRenderState(FLRENDER_ZOPE, 7);
    flReloadTexture(1, &SysFont);
    flSetRenderState(FLRENDER_TEXSTAGE0, SysFont);
}

void FontPutSysExit(void)
{
}

#define FONT_UV(n) ((n) / 16.0f) /* the font texture is 16 characters a side */

/* Draws tbl's string from its character position at depth z. A '^' makes the next letter a button mark; codes 144
   to 239 are the double-size digits and marks, 240 to 253 the wide ones, and 254 or 255 start a run printed with
   the library's font. */
void FontPut(FONT_PRINT *tbl, float z)
{
    FLSprite font_strip;
    FLSprite *font;
    const FONT_ATRB *atrb;
    float f;
    unsigned char ch;
    char *ptr;
    unsigned int *color;
    MTX mat;
    Vec3 tmp_vec;
    Vec4 trn;

    if (tbl->type == 0) {
        return;
    }
    flmatInit(&mat);
    flSetRenderState(FLRENDER_WORLD0, (unsigned int)&mat);
    tmp_vec.x = 0.0f;
    tmp_vec.y = 0.0f;
    tmp_vec.z = -z;
    flvecrRotTransPers(&trn, &tmp_vec);
    z = trn.z;
    ptr = tbl->str;
    atrb = &font_atrb_tbl[tbl->type];
    color = atrb_col_tbl;
    font_strip.v1.x = tbl->cx;
    font_strip.v1.y = tbl->cy;
    font_strip.v1.z = z;
    font_strip.v1.w = 1.0f;
    font_strip.v2.x = font_strip.v1.x + (float)atrb->zm;
    font_strip.v2.y = font_strip.v1.y + (float)atrb->zm;
    font_strip.v2.z = z;
    font_strip.v2.w = 1.0f;
    font_strip.c = color[atrb->col_type[0]];
    font = &font_strip;
    while ((ch = *ptr) != '\0') {
        if (ch == '^') {
            ptr++;
            ch = *ptr + 60;
            if (*ptr == 'Z') {
                ch = 92;
            }
            if (*ptr == 'Y') {
                ch = 94;
            }
            if (*ptr == 'M') {
                ch = 34;
            }
            if (*ptr == 'N') {
                ch = 96;
            }
        }
        if (ch < 144) {
            unsigned char code;
#ifdef TARGET_PS2
            int oy;

            switch (ch) {
            default:
                oy = 0;
                break;
            case 'g':
            case 'j':
            case 'p':
            case 'q':
            case 'y':
                oy = 1;
                break;
            }
#endif

            code = ch;
            code -= ' ';
            f = FONT_UV(code & 15);
            font->t1.s = f;
            font->t2.s = f + FONT_UV(1);
            f = FONT_UV(code >> 4);
            if (atrb->flag == 1) {
                f = (float)(f + FONT_UV(7));
            }
            font->t1.t = f;
            font->t2.t = f + FONT_UV(1);
#ifdef TARGET_PS2
            font->v1.y += oy;  /* g j p q y sit one pixel lower */
            font->v2.y += oy;
#endif
            flps0F00(font);
            font->v1.x = (float)(font->v1.x + atrb->pitch);
            font->v2.x = (float)(font->v2.x + atrb->pitch);
#ifdef TARGET_PS2
            font->v1.y -= oy;
            font->v2.y -= oy;
#endif
        } else if (ch >= 254) {
            char tmp[64];
            unsigned char *p;
            int ox;
            int oy;
            int ms;

            ptr++;
            p = (unsigned char *)tmp;
            while (1) {
                *p = *ptr;
                if (*p == '\0' || *p >= 254) {
                    break;
                }
                p++;
                ptr++;
            }
            *p = '\0';
            if (ch == 255) {
                ox = 4;
                oy = -3;
                ms = 20;
            } else {
                ox = 1;
                oy = 1;
                ms = 10;
            }
            nfDisp((int)(font->v1.x + ox), (int)(font->v1.y + (oy + 1)), 0.9f, tmp);
            flReloadTexture(1, &SysFont);
            flSetRenderState(FLRENDER_TEXSTAGE0, SysFont);
            font->v1.x += strlen(tmp) * ms / 2 + 4;
            font->v2.x += strlen(tmp) * ms / 2 + 4;
        } else if (ch >= 240) {
            unsigned char code;

            code = ch + 12;
            f = FONT_UV(code & 15);
            font->t1.s = f;
            font->t2.s = f + FONT_UV(1);
            f = FONT_UV(code >> 4);
            font->t1.t = f;
            font->t2.t = f + FONT_UV(1);
            flps0F00(font);
            font->v1.x = (float)(font->v1.x + 12.0f);
            font->v2.x = (float)(font->v2.x + 12.0f);
        } else {
            unsigned char code;
            float s1;
            float s2;
            float t1;
            float t2;

            code = ch & 15;
            if (ch < 158) {
                s1 = ((code % 8) * 24 + 1) / 256.0f;
                s2 = ((code % 8) * 24 + 23) / 256.0f;
                t1 = ((code / 8) * 24 + 209) / 256.0f;
                t2 = ((code / 8) * 24 + 231) / 256.0f;
            } else {
                code -= 14;
                s1 = (code * 32 + 193) / 256.0f;
                s2 = (code * 32 + 223) / 256.0f;
                t1 = 209 / 256.0f;
                t2 = 239 / 256.0f;
            }
            if (ch & 0x20) {
                font->t1.s = s2;
                font->t2.s = s1;
            } else {
                font->t1.s = s1;
                font->t2.s = s2;
            }
            if (ch & 0x40) {
                font->t1.t = t2;
                font->t2.t = t1;
            } else {
                font->t1.t = t1;
                font->t2.t = t2;
            }
            f = 32.0f;
            font->v2.x = font->v1.x + f;
            font->v1.y -= 8.0f;
            font->v2.y = font->v1.y + f;
            draw_bilinear_set(1);
            flps0F00(font);
            draw_bilinear_set(0);
            font->v1.x += f;
            font->v1.y += 8.0f;
            font->v2.x = font->v1.x + (float)atrb->zm;
            font->v2.y = font->v1.y + (float)atrb->zm;
            font->c = color[atrb->col_type[0]];
        }
        ptr++;
    }
}
