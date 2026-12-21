/*
 * mister_osd.c  The game's side of the OSD's Pause and Game settings page, MiSTer_CFJ's (the wrapper's page,
 * cfj_joy_shm.h version 3): each setting published as cfj.cfg has it now and as this run started with it, the
 * wrapper's asks to turn one carried out here (this program is cfj.cfg's one writer, the wrapper only asks), and
 * the hold the Pause asks for said back.
 */
#include <stdio.h>
#include <stdlib.h>

#include "front.h"
#include "host.h"
#include "mister_menu.h"
#include "mister_osd.h"

#define CROP_MOST 112 /* a quarter of the picture's 448 lines */
#define CROP_STEP 8
#define DELAY_MOST 6  /* netplay's delay from the page: auto, or 1 to this */

static volatile CfjJoyShm *page;
static uint32_t asks_done;

/* the rates the page steps through, in hundredths */
static const int rates[] = { 5700, 5800, 5900, 5994, 6000, 6100 };
#define RATES ((int)(sizeof rates / sizeof rates[0]))

static int on(const char *key, int def)
{
    return config_flag(key, "on", "off", def);
}

/* setting k as cfj.cfg has it now */
static int value(int k)
{
    const char *v;
    int n;

    switch (k) {
    case CFJ_SET_VOLUME:
        return mister_menu_volume();
    case CFJ_SET_STEREO:
        return on("stereo", 0);
    case CFJ_SET_FILTER:
        return !mister_menu_linear();
    case CFJ_SET_SOUND:
        return on("sound", 1);
    case CFJ_SET_RATE: {
        double r = (v = config_get("rate")) != NULL ? atof(v) : 59.94;

        return r >= 57.0 && r <= 61.0 ? (int)(r * 100.0 + 0.5) : 5994;
    }
    case CFJ_SET_VSYNC:
        return on("vsync", 1);
    case CFJ_SET_VRR:
        return on("vrr", 0);
    case CFJ_SET_CROP:
        n = (v = config_get("crop")) != NULL ? atoi(v) : 0;
        return n < 0 ? 0 : n > CROP_MOST ? CROP_MOST : n;
    case CFJ_SET_LOG:
        return on("log", 1);
    }
    return 0;
}

/* setting k turned a step: those with two values change over, the others go up or down */
static void turn(int k, int step)
{
    char text[16];
    int v = value(k), i;

    switch (k) {
    case CFJ_SET_VOLUME:
        mister_menu_set_volume((v + 2) / 5 * 5 + step * 5);
        return;
    case CFJ_SET_STEREO:
        config_set("stereo", v ? "off" : "on");
        break;
    case CFJ_SET_FILTER:
        config_set("filter", v ? "linear" : "nearest");
        break;
    case CFJ_SET_SOUND:
        config_set("sound", v ? "off" : "on");
        break;
    case CFJ_SET_RATE:
        for (i = 0; i < RATES - 1 && rates[i] < v; i++) {
        }
        i = rates[i] != v ? (step > 0 ? i : i - 1) : i + step; /* (a rate between two: the next one either way) */
        i = i < 0 ? 0 : i >= RATES ? RATES - 1 : i;
        snprintf(text, sizeof text, "%d.%02d", rates[i] / 100, rates[i] % 100);
        config_set("rate", text);
        break;
    case CFJ_SET_VSYNC:
        config_set("vsync", v ? "off" : "on");
        break;
    case CFJ_SET_VRR:
        config_set("vrr", v ? "off" : "on");
        break;
    case CFJ_SET_CROP:
        v += step * CROP_STEP;
        snprintf(text, sizeof text, "%d", v < 0 ? 0 : v > CROP_MOST ? CROP_MOST : v);
        config_set("crop", text);
        break;
    case CFJ_SET_LOG:
        config_set("log", v ? "off" : "on");
        break;
    default:
        return;
    }
    mister_menu_refresh(); /* (the filter and stereo at once, as the game's own menu sets them) */
}

/* netplay's delay as cfj.cfg has it: 0 auto (or a word: auto's own), else frames */
static int net_delay(void)
{
    const char *v = config_get("net_delay");
    int n = v != NULL ? atoi(v) : 0;

    return n < 0 ? 0 : n > 10 ? 10 : n;
}

static void turn_delay(int step)
{
    char text[8];
    int n = net_delay() + step;

    n = n < 0 ? 0 : n > DELAY_MOST ? DELAY_MOST : n;
    snprintf(text, sizeof text, "%d", n);
    config_set("net_delay", n != 0 ? text : "auto");
}

static void publish(void)
{
    int k;

    for (k = 0; k < CFJ_SETS; k++) {
        page->set_value[k] = (int16_t)value(k);
    }
    if (page->version >= 4) {
        page->net_delay = net_delay();
    }
    __atomic_add_fetch(&page->set_serial, 1, __ATOMIC_RELEASE);
}

void mister_osd_open(volatile CfjJoyShm *p)
{
    int k;

    if (p == NULL || p->version < 3) {
        return;
    }
    page = p;
    asks_done = __atomic_load_n(&page->set_asked, __ATOMIC_ACQUIRE); /* (a run before's are done with) */
    page->pause_state = 0;
    for (k = 0; k < CFJ_SETS; k++) {
        page->set_running[k] = (int16_t)value(k);
    }
    publish();
}

int mister_osd_poll(void)
{
    uint32_t asked;
    int turned = 0;

    if (page == NULL) {
        return 0;
    }
    asked = __atomic_load_n(&page->set_asked, __ATOMIC_ACQUIRE);
    if (asked - asks_done > CFJ_SET_ASKS) {
        asks_done = asked - CFJ_SET_ASKS; /* (more than the ring holds: the oldest are lost) */
    }
    for (; asks_done != asked; asks_done++) {
        int k = page->set_ask[asks_done % CFJ_SET_ASKS].row, step = page->set_ask[asks_done % CFJ_SET_ASKS].step;

        if (k >= 0 && k < CFJ_SETS) {
            turn(k, step < 0 ? -1 : 1);
            turned = 1;
        } else if (k == CFJ_SET_NET_DELAY) {
            turn_delay(step < 0 ? -1 : 1);
            turned = 1;
        }
    }
    if (turned) {
        publish();
    }
    return page->pause_asked != 0;
}

void mister_osd_held(int held)
{
    if (page != NULL && page->pause_state != (uint32_t)held) {
        page->pause_state = (uint32_t)held;
        host_log("osd: the game %s at vsync %u", held ? "held" : "goes on", host_vsyncs);
    }
}
