/* The console's boot screens: the missing controller notice and the progressive scan offer (the European disc: its
   video mode menu). */
#include "bootsub.h"
#include "eestruct.h"
#include "flpad.h"
#include "flps2asm.h"
#include "flps2dma.h"
#include "flps2necfont.h"
#include "flps2ps.h"
#include "flps2render.h"
#include "foundaps2.h"
#include "key.h"
#include "screen.h"
#include "stdio.h"
#include "string.h"
#include "sub0.h"
#include "sysdemo.h"
#include "system.h"
#include "trans.h"

#pragma mpwc_relax on /* the unsigned char message lines */

#ifdef TARGET_EU
static void video_mode_ntsc(unsigned short tr);
static void video_mode_progre(unsigned short tr);
static void video_mode_adjust(unsigned short tr);
static void video_mode_trans(void);
static void video_mode_box(int no, int x0, int y0, int x1, int y1, int r0, int g0, int b0, int r1, int g1, int b1);

/* the GS packet video_mode_box builds in the scratchpad, and where its corners go: after the prim */
#define BOX_PACKET ((QWORD *)FL_SPR_ADRS)
#define BOX_WORK ((unsigned long *)(FL_SPR_ADRS + 0x28))
#define BOX_HEAD_QWC 3 /* the DMA tag, the GIF tag, and the prim with the first colour */
#else
static void progre_mode_trans(void);
#endif

#ifdef TARGET_JP
/* "The controller is not connected." "Connect a controller to controller port 1 properly again," "then press the
   \360 button." (\360: the font's circle; \377 switches the font to and from Shift-JIS) */
static unsigned char *pad_discon_msg[3] = {
    " \377\203R\203\223\203g\203\215\201[\203\211\202\252\220\332\221\261\202\263\202\352\202\304\202\242\202\334\202\271"
    "\202\361\201B\377",
    "\377\203R\203\223\203g\203\215\201[\203\211\222[\216q\202P\202\311\203R\203\223\203g\203\215\201[\203\211\202\360\377",
    "  \377\220\263\202\265\202\255\220\332\221\261\202\265\202\310\202\250\202\265\202\304\202\251\202\347\201A\377\360"
    "\377\203{\203^\203\223\202\360\211\237\202\265\202\304\202\255\202\276\202\263\202\242\201B\377",
};

/* "Switch to progressive mode?" "Is progressive mode really all right?" "Yes" "/" "No" */
static unsigned char *progre_mode_msg[5] = {
    "\203v\203\215\203O\203\214\203b\203V\203u\203\202\201[\203h\202\311\220\330\202\350\221\326\202\246\202\334\202\267\202"
    "\251\201H",
    "\203v\203\215\203O\203\214\203b\203V\203u\203\202\201[\203h\202\305\226{\223\226\202\311\227\307\202\242\202\305\202\267"
    "\202\251\201H",
    "\202\315\202\242",
    " \201^ ",
    "\202\242\202\242\202\246",
};
#else
static unsigned char *pad_discon_msg[3] = {
    "The controller is not detected.",
    "Please insert a controller to controller port 1,",
    "and press the \361 button to continue.", /* the font's cross */
};

#ifndef TARGET_EU
static unsigned char *progre_mode_msg[5] = {
    "Switch to Progressive Mode ?", "Progressive Mode selected,OK ?", "YES", " / ", "NO",
};
#endif
#endif

#ifdef TARGET_EU
static char *video_mode_msg[31] = {
    "Start Game",
    "Change video mode",
    "PAL/NTSC mode change menu option.",
    "Press \362 button to return from all menu options.", /* \362, \363: the cancel and reset buttons' glyphs */
    "Move Screen Display",
    "Using directional button",
    "Press \363 button to reset to default position",
    "OFFSETS : X = %d, Y = %d",
    "Test NTSC (60Hz) Output",
    "Test NTSC (Progressive) Output",
    "Set Video Mode to PAL (50Hz)",
    "Set Video Mode to NTSC (60Hz)",
    "Set Video Mode to NTSC (Progressive)",
    "Alter TV Display Position",
    "Test whether you can run this",
    "game in NTSC (60Hz) mode",
    "Test whether you can run this",
    "game in NTSC (Progressive) mode",
    "Allows you to adjust screen",
    "position, to suit your TV",
    "Current Mode: NTSC (60Hz)",
    "Current Mode: PAL (50Hz)",
    "Current Mode: NTSC (Progressive)",
    "Testing NTSC (60Hz) Video Mode",
    "If you can see this message,",
    "then your TV can support NTSC (60Hz).",
    "Press \361 button to keep this mode.",
    "Testing NTSC (Progressive) Video Mode",
    "If you can see this message,",
    "then your TV can support NTSC (Progressive).",
    "Press \361 button to keep this mode.",
};

static float video_mode_scale = 1.0f; /* the lines' size: set for each line, but nothing reads it */
static short video_mode_pal = 1;      /* the next line's palette: 4 the cursor's line, 14 the countdown */
static short offset_x;                /* the screen's offsets while the menu moves it */
static short offset_y;
#endif

/* Holds the boot until a controller is in port 1 or 2: 1 while it shows the notice, then 0. */
int PadDisconCheck(void)
{
    char **tbl;
    int i;

    switch (Sys->r_no_2) {
    case 0:
        if (flpad_adr[0][0].state != 1 || flpad_adr[0][1].state != 1) {
            break;
        }
        if (flpad_adr[0][0].kind == 1 || flpad_adr[0][0].kind == 2 || flpad_adr[0][1].kind == 1
            || flpad_adr[0][1].kind == 2) {
            return 0;
        }
        flfntInit();
        screen_fade_set(0xFF000000, 30, 0);
        Sys->r_no_2++;
        break;
    case 1:
    case 3:
        if (screen_fade_ck() == 0) {
            Sys->r_no_2++;
        }
        break;
    case 2:
        if (Psw[0].on & KEY_OK) {
            Sys->r_no_2++;
            screen_fade_set(0xFF000000, 30, 1);
        }
        break;
    case 4:
        return 0;
    }
    flfntSetSize(20, 20);
    tbl = pad_discon_msg;
    for (i = 0; i < 3; i++, tbl++) {
#ifdef TARGET_JP
        GTrPrint((640 - strlen(*tbl) * 10) / 2, 176 + i * 24, 1, *tbl);
#else
        GTrPrint((640 - strlen(*tbl) * 12) / 2, 176 + i * 24, 1, *tbl);
#endif
    }
    return 1;
}

#ifdef TARGET_EU
/* The European disc's boot menu: start the game, or change the video mode (test NTSC or progressive output, set a
   mode, move the screen). Pal_flag keeps the mode: 1 PAL, 0 NTSC, 2 progressive. 1 while the menu runs, then 0 when
   it ends on NTSC or progressive, 1 on PAL. */
int VideoModeSelect(void)
{
    int val;
    unsigned short tr = Psw[0].on | Psw[1].on;

    switch (Sys->r_no_2) {
    case 0:
        Sys->r_no_2++;
        Sys->cnt_0 = 0;
        Sys->cnt_1 = 0;
        Pal_flag = 1;
        screen_fade_set(0xFF000000, 30, 0);
        break;
    case 1:
    case 5:
        if (screen_fade_ck() == 0) {
            Sys->r_no_2++;
        }
        break;
    case 2:
        if (tr & KEY_OK) {
            if (Sys->cnt_1 == 0) {
                goto done;
            }
            Sys->r_no_2++;
            Sys->cnt_0 = 1;
            Sys->cnt_1 = 0;
            break;
        }
        if (tr & KEY_CANCEL) {
        done:
            Sys->r_no_2 = 5;
            screen_fade_set(0xFF000000, 30, 1);
            break;
        }
        val = Sys->cnt_1;
        if ((tr & KEY_DOWN) && ++val > 1) {
            val = 0;
        }
        if ((tr & KEY_UP) && --val < 0) {
            val = 1;
        }
        if (Sys->cnt_1 != val) {
            Sys->cnt_1 = val;
        }
        break;
    case 3:
        if (tr & KEY_OK) {
            Sys->r_no_2++;
            Sys->r_no_3 = 0;
            break;
        }
        if (tr & KEY_CANCEL) {
            Sys->r_no_2--;
            Sys->cnt_0 = 0;
            Sys->cnt_1 = 1;
            break;
        }
        val = Sys->cnt_1;
        if ((tr & KEY_DOWN) && ++val > 5) {
            val = 0;
        }
        if ((tr & KEY_UP) && --val < 0) {
            val = 5;
        }
        if (Sys->cnt_1 != val) {
            Sys->cnt_1 = val;
        }
        break;
    case 4:
        switch (Sys->cnt_1) {
        case 0:
            video_mode_ntsc(tr);
            break;
        case 1:
            video_mode_progre(tr);
            break;
        case 2:
            Sys->r_no_2--;
            if (Pal_flag != 1) {
                Pal_flag = 1;
                flPS2ChangeGraphicMode(4, 2, 1, 1, 0);
                flAdjustScreen(offset_x, offset_y);
            }
            break;
        case 3:
            Sys->r_no_2--;
            if (Pal_flag != 0) {
                Pal_flag = 0;
                flPS2ChangeGraphicMode(4, 2, 1, 0, 0);
                flAdjustScreen(offset_x, offset_y);
            }
            break;
        case 4:
            Sys->r_no_2--;
            if (Pal_flag != 2) {
                Pal_flag = 2;
                flPS2ChangeGraphicMode(4, 2, 2, 0, 0);
                flAdjustScreen(offset_x, offset_y);
            }
            break;
        case 5:
            video_mode_adjust(tr);
            break;
        }
        break;
    case 6:
        Pal_flag &= 1; /* progressive output runs at 60 Hz, as NTSC */
        return 0;
    }
    video_mode_trans();
    return 1;
}

/* Test NTSC (60Hz) Output: switches to NTSC for a 16-second countdown; OK keeps it, cancel or the end of the count
   goes back to PAL. */
static void video_mode_ntsc(unsigned short tr)
{
    switch (Sys->r_no_3) {
    case 0:
        Sys->r_no_3++;
        Sys->cnt_0 = 2;
        Sys->cnt_2 = 959;
        if (Pal_flag != 0) {
            Pal_flag = 0;
            flPS2ChangeGraphicMode(4, 2, 1, 0, 0);
            flAdjustScreen(offset_x, offset_y);
        }
        break;
    case 1:
        if (--Sys->cnt_2 < 949) {
            if (tr & KEY_OK) {
                Sys->r_no_2--;
                Sys->cnt_0 = 1;
            } else if (tr & KEY_CANCEL) {
                Sys->r_no_3++;
            } else if (Sys->cnt_2 <= 0) {
                Sys->r_no_3++;
            }
        }
        break;
    case 2:
        Sys->r_no_2--;
        Sys->cnt_0 = 1;
        Pal_flag = 1;
        flPS2ChangeGraphicMode(4, 2, 1, 1, 0);
        flAdjustScreen(offset_x, offset_y);
        break;
    }
}

/* Test NTSC (Progressive) Output, as video_mode_ntsc. */
static void video_mode_progre(unsigned short tr)
{
    switch (Sys->r_no_3) {
    case 0:
        Sys->r_no_3++;
        Sys->cnt_0 = 3;
        Sys->cnt_2 = 959;
        if (Pal_flag != 2) {
            Pal_flag = 2;
            flPS2ChangeGraphicMode(4, 2, 2, 0, 0);
            flAdjustScreen(offset_x, offset_y);
        }
        break;
    case 1:
        if (--Sys->cnt_2 < 949) {
            if (tr & KEY_OK) {
                Sys->r_no_2--;
                Sys->cnt_0 = 1;
            } else if (tr & KEY_CANCEL) {
                Sys->r_no_3++;
            } else if (Sys->cnt_2 <= 0) {
                Sys->r_no_3++;
            }
        }
        break;
    case 2:
        Sys->r_no_2--;
        Sys->cnt_0 = 1;
        Pal_flag = 1;
        flPS2ChangeGraphicMode(4, 2, 1, 1, 0);
        flAdjustScreen(offset_x, offset_y);
        break;
    }
}

/* Move Screen Display: the lever moves the screen 2 dots a step, within 16 each way; OK keeps the offsets
   (the options' adjust_x and adjust_y), cancel goes back to them, KEY_LP centres. */
static void video_mode_adjust(unsigned short tr)
{
    int x;
    int y;
    unsigned short rp = tr | Psw[0].repeat | Psw[1].repeat;

    switch (Sys->r_no_3) {
    case 0:
        Sys->r_no_3++;
        Sys->cnt_0 = 4;
        offset_x = CS_Option_Work.adjust_x;
        offset_y = CS_Option_Work.adjust_y;
        /* fall through */
    case 1:
        if (tr & KEY_OK) {
            CS_Option_Work.adjust_x = offset_x;
            CS_Option_Work.adjust_y = offset_y;
        back:
            Sys->r_no_2--;
            Sys->cnt_0 = 1;
            AdjustScreen();
            break;
        }
        if (tr & KEY_CANCEL) {
            goto back;
        }
        if ((tr & KEY_LP) && (offset_x || offset_y)) {
            offset_x = 0;
            offset_y = 0;
            flAdjustScreen(0, 0);
            break;
        }
        x = offset_x;
        y = offset_y;
        if ((rp & KEY_RIGHT) && x < 16) {
            x += 2;
        }
        if ((rp & KEY_LEFT) && x > -16) {
            x -= 2;
        }
        if ((rp & KEY_DOWN) && y < 16) {
            y += 2;
        }
        if ((rp & KEY_UP) && y > -16) {
            y -= 2;
        }
        if (x != offset_x || y != offset_y) {
            offset_x = x;
            offset_y = y;
            flAdjustScreen(x, y);
        }
        break;
    }
}

/* prints str centred at y in video_mode_pal (palette 14's letters are twice as wide) */
static inline void video_mode_print(short y, char *str)
{
    int w = (video_mode_pal == 14) ? 24 : 12;
    short x = (640 - w * strlen(str)) / 2;

    GTrPrint(x, y, video_mode_pal, str);
}

/* draws the menu's screen: the main menu (cnt_0 0), the video mode menu (1, with its help and the current mode),
   the two tests (2 and 3, with their countdown) and the screen mover (4, with its corner marks) */
static void video_mode_trans(void)
{
    char **msg = video_mode_msg;
    char **tbl;
    int i;
    char tmp[32];

    switch (Sys->cnt_0) {
    case 0:
        video_mode_pal = 1;
        video_mode_scale = 1.5f;
        for (i = 0; i < 2; i++) {
            video_mode_pal = (i == Sys->cnt_1) ? 4 : 1;
            video_mode_print(204 + i * 32, msg[i]);
        }
        video_mode_scale = 1.0f;
        video_mode_pal = 1;
        video_mode_print(360, msg[2]);
        video_mode_print(380, msg[3]);
        break;
    case 1:
        video_mode_box(1, 0, 66, 540, 68, 150, 150, 250, 20, 20, 64);
        video_mode_box(2, 25, 36, 28, 88, 150, 150, 250, 0, 0, 34);
        tbl = &msg[8];
        video_mode_scale = 1.2f;
        video_mode_pal = 1;
        for (i = 0; i < 6; i++) {
            video_mode_pal = (i == Sys->cnt_1) ? 4 : 1;
            GTrPrint(50, 106 + i * 30, video_mode_pal, tbl[i]);
        }
        video_mode_scale = 1.0f;
        video_mode_pal = 1;
        switch (Sys->cnt_1) {
        case 0:
            video_mode_print(384, tbl[6]);
            video_mode_print(402, tbl[7]);
            break;
        case 1:
            video_mode_print(384, tbl[8]);
            video_mode_print(402, tbl[9]);
            break;
        case 2:
            video_mode_print(384, tbl[2]);
            break;
        case 3:
            video_mode_print(384, tbl[3]);
            break;
        case 4:
            video_mode_print(384, tbl[4]);
            break;
        case 5:
            video_mode_print(384, tbl[10]);
            video_mode_print(402, tbl[11]);
            break;
        }
        video_mode_scale = 1.4f;
        video_mode_pal = 1;
        GTrPrint(40, 24, 1, msg[20 + Pal_flag]);
        break;
    case 2:
        tbl = &msg[23];
        video_mode_scale = 1.2f;
        video_mode_pal = 1;
        video_mode_print(160, tbl[0]);
        video_mode_scale = 1.0f;
        video_mode_pal = 1;
        video_mode_print(190, tbl[1]);
        video_mode_print(210, tbl[2]);
        video_mode_print(230, tbl[3]);
        video_mode_scale = 1.6f;
        if (video_mode_pal == 1) {
            video_mode_pal = 14;
        } else {
            video_mode_pal = 1;
        }
        sprintf(tmp, "%d", Sys->cnt_2 / 60);
        video_mode_print(260, tmp);
        break;
    case 3:
        tbl = &msg[27];
        video_mode_scale = 1.2f;
        video_mode_pal = 1;
        video_mode_print(160, tbl[0]);
        video_mode_scale = 1.0f;
        video_mode_pal = 1;
        video_mode_print(190, tbl[1]);
        video_mode_print(210, tbl[2]);
        video_mode_print(230, tbl[3]);
        video_mode_scale = 1.6f;
        if (video_mode_pal == 1) {
            video_mode_pal = 14;
        } else {
            video_mode_pal = 1;
        }
        sprintf(tmp, "%d", Sys->cnt_2 / 60);
        video_mode_print(260, tmp);
        break;
    case 4:
        video_mode_box(2, 20, 20, 22, 40, 128, 0, 0, 128, 0, 0);
        video_mode_box(3, 20, 20, 40, 22, 128, 0, 0, 128, 0, 0);
        video_mode_box(4, 620, 20, 618, 40, 128, 0, 0, 128, 0, 0);
        video_mode_box(5, 600, 20, 620, 22, 128, 0, 0, 128, 0, 0);
        video_mode_box(6, 20, 492, 22, 472, 128, 0, 0, 128, 0, 0);
        video_mode_box(7, 20, 20, 40, 22, 128, 0, 0, 128, 0, 0);
        video_mode_box(8, 20, 492, 40, 490, 128, 0, 0, 128, 0, 0);
        video_mode_box(9, 20, 492, 22, 472, 128, 0, 0, 128, 0, 0);
        video_mode_box(10, 620, 492, 600, 490, 128, 0, 0, 128, 0, 0);
        video_mode_box(11, 620, 492, 618, 472, 128, 0, 0, 128, 0, 0);
        tbl = &msg[4];
        video_mode_scale = 1.2f;
        video_mode_pal = 1;
        video_mode_print(160, tbl[0]);
        video_mode_print(184, tbl[1]);
        video_mode_scale = 1.0f;
        video_mode_pal = 1;
        video_mode_print(214, tbl[2]);
        video_mode_scale = 1.4f;
        video_mode_pal = 1;
        sprintf(tmp, tbl[3], offset_x, offset_y);
        video_mode_print(276, tmp);
        break;
    }
}

/* draws a box from (x0, y0) to (x1, y1) on a 640 x 512 screen, shaded from r0, g0, b0 at its first corner to
   r1, g1, b1 at the opposite one (no numbers the caller's boxes, unused) */
static void video_mode_box(int no, int x0, int y0, int x1, int y1, int r0, int g0, int b0, int r1, int g1, int b1)
{
    unsigned long *work_ptr;
    int ox;
    int oy;
    int sx0;
    int sy0;
    int sx3;
    int sy3;
    int sx1;
    int sy1;
    int sx2;
    int sy2;
    int r;
    int g;
    int b;
    static unsigned long box_data[13] = { /* the packet's head: four shaded corners as a triangle strip */
        DMA_TAG_END | 6,
        0,
        SCE_GIF_SET_TAG(1, 1, 0, 0, SCE_GIF_REGLIST, 9),
        SCE_GS_PRIM | SCE_GS_RGBAQ << 4 | SCE_GS_XYZ2 << 8 | SCE_GS_RGBAQ << 12 | SCE_GS_XYZ2 << 16 |
            SCE_GS_RGBAQ << 20 | SCE_GS_XYZ2 << 24 | SCE_GS_RGBAQ << 28 | (unsigned long)SCE_GS_XYZ2 << 32,
        SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 0, 0, 1, 0, 0, 0, 0),
    };

    if (flPs2State.DrawDisable) {
        return;
    }
    ox = (4096 - flWidth) / 2 << 4;
    oy = (4096 - flHeight) / 2 << 4;
    /* the strip's corners: 0 the first, 3 the opposite, 1 and 2 the two between, in the frame's 1/16 dots */
    sx0 = 16.0f * (x0 * (flWidth / 640.0f));
    sy0 = y0 * (flHeight / 512.0f);
    sx3 = 16.0f * (x1 * (flWidth / 640.0f));
    sy3 = y1 * (flHeight / 512.0f);
    sx1 = 16.0f * (x0 * (flWidth / 640.0f));
    sy1 = y1 * (flHeight / 512.0f);
    sx2 = 16.0f * (x1 * (flWidth / 640.0f));
    sy2 = y0 * (flHeight / 512.0f);
    sy0 <<= 4;
    sy3 <<= 4;
    sy1 <<= 4;
    sy2 <<= 4;
    if (!flPs2State.InterlaceMode) {
        sy0 >>= 1;
        sy3 >>= 1;
        sy1 >>= 1;
        sy2 >>= 1;
    }
    sx0 += ox;
    sy0 += oy;
    sx3 += ox;
    sy3 += oy;
    sx1 += ox;
    sy1 += oy;
    sx2 += ox;
    sy2 += oy;
    r = (r1 - r0) / 2; /* the corners between take the colour halfway */
    r = (r0 + r) & 0xFF;
    g = (g1 - g0) / 2;
    g = (g0 + g) & 0xFF;
    b = (b1 - b0) / 2;
    b = (b0 + b) & 0xFF;
    flPS2_Mem_move16_16A(box_data, BOX_PACKET, BOX_HEAD_QWC);
    work_ptr = BOX_WORK;
    *work_ptr++ = SCE_GS_SET_RGBAQ(r0, g0, b0, 0x80, 1);
    *work_ptr++ = SCE_GS_SET_XYZ(sx0, sy0, (unsigned int)flPs2State.ZBuffMax);
    *work_ptr++ = SCE_GS_SET_RGBAQ(r, g, b, 0x80, 1);
    *work_ptr++ = SCE_GS_SET_XYZ(sx1, sy1, (unsigned int)flPs2State.ZBuffMax);
    *work_ptr++ = SCE_GS_SET_RGBAQ(r, g, b, 0x80, 1);
    *work_ptr++ = SCE_GS_SET_XYZ(sx2, sy2, (unsigned int)flPs2State.ZBuffMax);
    *work_ptr++ = SCE_GS_SET_RGBAQ(r1, g1, b1, 0x80, 1);
    *work_ptr++ = SCE_GS_SET_XYZ(sx3, sy3, (unsigned int)flPs2State.ZBuffMax);
    flPS2psAddQueue(BOX_PACKET);
}
#else
/* Offers progressive scan to a player holding two buttons at boot: 1 while the screens run, then 0. */
int VideoModeSelect(void)
{
    int i;
    int val;
    unsigned short tr = Psw[0].on | Psw[1].on;

    switch (Sys->r_no_2) {
    case 0:
        val = 0;
        for (i = 0; i < 2; i++) {
            if (Psw[i].new == (KEY_LK | KEY_MP)) { /* both held (the US disc's decide and cancel) */
                val = 1;
            }
        }
        if (val == 0) {
            return 0;
        }
        Sys->r_no_2++;
        Sys->cnt_0 = 0;
        Sys->cnt_1 = 1;
        flfntInit();
        screen_fade_set(0xFF000000, 30, 0);
        break;
    case 1:
    case 4:
        if (screen_fade_ck() == 0) {
            Sys->r_no_2++;
        }
        break;
    case 2:
        if (tr & KEY_OK) {
            if (Sys->cnt_1 == 1) {
                goto done;
            }
            Sys->r_no_2++;
            Sys->cnt_0 = 1;
            Sys->cnt_1 = 1;
            Sys->cnt_2 = 359;
            flPS2ChangeGraphicMode(4, 2, 2, 0, 0);
            break;
        }
        if (tr & KEY_CANCEL) {
        done:
            Sys->r_no_2 = 4;
            screen_fade_set(0xFF000000, 30, 1);
            break;
        }
        val = Sys->cnt_1;
        if ((tr & 8) && Sys->cnt_1 == 0) {
            val = 1;
        }
        if ((tr & 4) && val == 1) {
            val = 0;
        }
        if (Sys->cnt_1 != val) {
            Sys->cnt_1 = val;
        }
        break;
    case 3:
        if (tr & KEY_OK) {
            if (Sys->cnt_1 == 1) {
                goto back;
            }
            goto done;
        }
        if (--Sys->cnt_2 <= 0 || (tr & KEY_CANCEL)) {
        back:
            Sys->r_no_2--;
            Sys->cnt_0 = 0;
            Sys->cnt_1 = 1;
            flPS2ChangeGraphicMode(4, 2, 1, 0, 0);
            break;
        }
        val = Sys->cnt_1;
        if ((tr & 8) && Sys->cnt_1 == 0) {
            val = 1;
        }
        if ((tr & 4) && val == 1) {
            val = 0;
        }
        if (Sys->cnt_1 != val) {
            Sys->cnt_1 = val;
        }
        break;
    case 5:
        return 0;
    }
    progre_mode_trans();
    return 1;
}

#ifdef TARGET_JP
/* the library font's palettes for a line and for the lit choice */
static int col[2] = { 0, 3 };

/* prints a line at (x, y) in the library font, 24 dots, palette col[c] (the Japanese disc's lines are Shift-JIS) */
static inline void progre_mode_print(int x, int y, int c, char *msg)
{
    flfntSetSize(24, 24);
    flfntSetPalette(col[c]);
    flfntLocate(x, y);
    flfntPrintf(msg);
}

/* the offer (cnt_0 0) or the check after the switch (1, with its countdown), and YES / NO with the choice
   (cnt_1: 0 yes, 1 no) lit; slash_dx and no_dx first place the question */
static void progre_mode_trans(void)
{
    char *msg;
    int x;
    char tmp[4];
    unsigned int slash_dx;
    int no_dx;
    int no_w;

    msg = progre_mode_msg[Sys->cnt_0];
    slash_dx = strlen(msg) * 12;
    no_dx = (640 - slash_dx) / 2;
    progre_mode_print(no_dx, 200, 0, msg);
    slash_dx = strlen(progre_mode_msg[2]) * 12;
    no_dx = slash_dx + strlen(progre_mode_msg[3]) * 12;
    no_w = strlen(progre_mode_msg[4]) * 12;
    x = (640 - (no_dx + no_w)) / 2;
    progre_mode_print(x, 240, Sys->cnt_1 ^ 1, progre_mode_msg[2]);
    progre_mode_print(x + slash_dx, 240, 0, progre_mode_msg[3]);
    progre_mode_print(x + no_dx, 240, Sys->cnt_1, progre_mode_msg[4]);
    if (Sys->cnt_0 > 0) {
        sprintf(tmp, "%d", Sys->cnt_2 / 60);
        progre_mode_print(314, 276, 0, tmp);
    }
}
#else
/* the offer (cnt_0 0) or the check after the switch (1, with its countdown), and YES / NO with the choice
   (cnt_1: 0 yes, 1 no) lit */
static void progre_mode_trans(void)
{
    char *msg;
    int x;
    char tmp[4];
    static int col[2] = { 1, 4 };
    int slash_dx;
    int no_dx;
    int no_w;

    msg = progre_mode_msg[Sys->cnt_0];
    GTrPrint((640 - strlen(msg) * 12) / 2, 200, col[0], msg);
    slash_dx = strlen(progre_mode_msg[2]) * 12;
    no_dx = slash_dx + strlen(progre_mode_msg[3]) * 12;
    no_w = strlen(progre_mode_msg[4]) * 12;
    x = (640 - (no_dx + no_w)) / 2;
    GTrPrint(x, 240, col[Sys->cnt_1 ^ 1], progre_mode_msg[2]);
    GTrPrint(x + slash_dx, 240, col[0], progre_mode_msg[3]);
    GTrPrint(x + no_dx, 240, col[Sys->cnt_1], progre_mode_msg[4]);
    if (Sys->cnt_0 > 0) {
        sprintf(tmp, "%d", Sys->cnt_2 / 60);
        GTrPrint(314, 276, col[0], tmp);
    }
}
#endif
#endif
