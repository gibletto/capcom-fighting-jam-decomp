/*
 * psp_video.c  The PSP's screen. With the GE drawing (psp_gu.c), the frame it drew is shown as it is; with the
 * reference renderer, two 32-bit buffers in VRAM, its picture scaled onto the one not shown (by the CPU, nearest),
 * then flipped
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <psputils.h>

#include "gpu_gs.h"
#include "host.h"
#include "menu.h"
#include "psp_gu.h"
#include "psp_video.h"

#define SCR_W 480
#define SCR_H 272
#define BUF_W 512
#define VRAM ((uint32_t *)0x04000000) /* cached */
#define PIC_W 640
#define PIC_H 512

static int stretch, shown, gu;
static uint32_t *pic; /* the reference renderer's picture */

static uint32_t *buffer(int i)
{
    return VRAM + (size_t)i * BUF_W * SCR_H;
}

void psp_video_start(void)
{
    memset(buffer(0), 0, BUF_W * SCR_H * 4 * 2);
    sceKernelDcacheWritebackAll();
    sceDisplaySetMode(0, SCR_W, SCR_H);
    sceDisplaySetFrameBuf(buffer(0), BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
}

void psp_video_renderer(int ge, int on)
{
    stretch = on;
    gu = ge;
    if (gu) {
        psp_gu_start(stretch);
    } else if ((pic = malloc(PIC_W * PIC_H * 4)) == NULL) {
        host_fatal("video: no room for the picture");
    }
}

void psp_video_present(int paced)
{
    uint32_t *to = buffer(!shown);
    int w, h, x, y, dw, dx;

    if (gu) {
        psp_gu_present(paced);
        return;
    }
    if (gs_host_picture(pic, PIC_W, PIC_H, &w, &h)) {
        dw = stretch ? SCR_W : SCR_H * 4 / 3;
        dx = (SCR_W - dw) / 2;
        for (y = 0; y < SCR_H; y++) {
            const uint32_t *from = pic + (size_t)(y * h / SCR_H) * w;
            uint32_t *row = to + (size_t)y * BUF_W;
            uint32_t step = ((uint32_t)w << 16) / (uint32_t)dw, u = 0;

            memset(row, 0, (size_t)dx * 4);
            for (x = 0; x < dw; x++, u += step) {
                uint32_t c = from[u >> 16];

                /* 0xRRGGBB to the display's A B G R bytes */
                row[dx + x] = (c >> 16 & 0xFF) | (c & 0xFF00) | (c & 0xFF) << 16;
            }
            memset(row + dx + dw, 0, (size_t)(SCR_W - dx - dw) * 4);
        }
        sceKernelDcacheWritebackRange(to, BUF_W * SCR_H * 4);
        shown = !shown;
        sceDisplaySetFrameBuf(to, BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888,
                              paced ? PSP_DISPLAY_SETBUF_NEXTFRAME : PSP_DISPLAY_SETBUF_IMMEDIATE);
    }
    if (paced) {
        sceDisplayWaitVblankStart();
    }
}

/* the menu's frame: the picture as the menu opened, the menu over it */
static uint32_t *menu_frame, *menu_back;

void psp_video_menu(int paced)
{
    int open = menu_active();

    if (!open) {
        if (menu_frame != NULL) {
            free(menu_frame);
            free(menu_back);
            menu_frame = menu_back = NULL;
            if (gu) {
                psp_gu_show(NULL, 0);
            }
        }
        return;
    }
    if (menu_frame == NULL) {
        menu_frame = malloc(SCR_W * SCR_H * 4);
        menu_back = malloc(SCR_W * SCR_H * 4);
        if (menu_frame == NULL || menu_back == NULL) {
            host_log("video: no room for the menu");
            menu_close();
            free(menu_frame);
            free(menu_back);
            menu_frame = menu_back = NULL;
            return;
        }
        if (gu) {
            psp_gu_grab(menu_back);
        } else {
            const uint32_t *from = buffer(shown);
            int i;

            for (i = 0; i < SCR_W * SCR_H; i++) {
                uint32_t c = from[(i / SCR_W) * BUF_W + i % SCR_W];

                menu_back[i] = (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
            }
        }
    }
    memcpy(menu_frame, menu_back, SCR_W * SCR_H * 4);
    menu_draw(menu_frame, SCR_W, SCR_H);
    if (gu) {
        psp_gu_show(menu_frame, paced);
    } else {
        uint32_t *to = buffer(!shown);
        int i;

        for (i = 0; i < SCR_W * SCR_H; i++) {
            uint32_t c = menu_frame[i];

            to[(i / SCR_W) * BUF_W + i % SCR_W] = (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
        }
        sceKernelDcacheWritebackRange(to, BUF_W * SCR_H * 4);
        shown = !shown;
        sceDisplaySetFrameBuf(to, BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888,
                              paced ? PSP_DISPLAY_SETBUF_NEXTFRAME : PSP_DISPLAY_SETBUF_IMMEDIATE);
        if (paced) {
            sceDisplayWaitVblankStart();
        }
    }
}

int psp_video_menu_shot(const char *path)
{
    return menu_frame != NULL && host_write_bmp(path, menu_frame, SCR_W, SCR_H);
}

void psp_video_report(void)
{
    if (gu) {
        gpu_gs_report();
        psp_gu_report();
    }
}

void psp_video_message(const char *text)
{
    if (gu) { /* (over whatever the GE drew there) */
        psp_gu_idle();
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
        shown = 0;
        sceDisplaySetFrameBuf(buffer(0), BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_IMMEDIATE);
    }
    pspDebugScreenInitEx(buffer(shown), PSP_DISPLAY_PIXEL_FORMAT_8888, 1);
    pspDebugScreenClear();
    pspDebugScreenPrintf("%s\n\nPress START to quit.\n", text);
}
