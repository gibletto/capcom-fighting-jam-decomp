/*
 * main_psp.c  The PSP front end: the frame loop, the game's buttons and the menu (psp_menu.c), the saves, the log and
 * the test switches.
 *
 * The program's folder (ms0:/PSP/GAME/cfj_us, the EBOOT.PBP's) holds cfj.cfg, as the PC's (us_data names the disc's
 * image or a folder of its files, in that folder or a full path; the arcade's arcade_data and arcade_card, its
 * DVD's image and MAME's zip; with none named, cfe_us.iso, cfj_jp.iso, cfj_eu.iso or jam1-dvd0.iso there), the saves
 * and the log cfj_us.log. args.txt there, if any, holds host options for
 * test runs (--frames, --press, --check, --shot..., --menu-test N for the menu's pages as BMPs, and --prof for a
 * timed run whose log is kept in memory until the end), split at white space: with any there the run ends after
 * --frames, isn't paced and saves nothing. With no image named, a test folder (cfj_us_test) finds it in the
 * version's folder beside it. cfj.cfg's clock (222 or 333 MHz, 333 unless set) is the CPU's; args.txt's --clock N
 * sets it for a test run and --clock-at VSYNC:MHZ (as often as wanted) changes it from that vsync, so one run times a
 * fight at both; --ge-sync waits for the GE at each pass, as the exact renderer does, to time the GE beside the CPU
 * against it; --crash-at VSYNC stores through a null pointer there, to try the crash handler. SELECT and START
 * together open the menu; its EXIT THE GAME, or HOME, ends the program.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspkernel.h>
#include <psppower.h>
#include <kubridge.h>

#include "build_id.h"
#include "front.h"
#include "gs.h"
#include "host.h"
#include "psp_audio.h"
#include "psp_crash.h"
#include "psp_gu.h"
#include "psp_menu.h"
#include "menu.h"
#include "prof.h"
#include "psp_video.h"
#include "snd.h"

#ifdef CFJ_ARCADE
#define FRONT FRONT_ARCADE
#elif defined(CFJ_JP)
#define FRONT FRONT_JP
#elif defined(CFJ_EU)
#define FRONT FRONT_EU
#else
#define FRONT FRONT_US
#endif

PSP_MODULE_INFO("cfj", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
/* the heap: all the memory the program's image leaves but 3 MB, kept for the threads' stacks (the game's 1 MB) */
PSP_HEAP_THRESHOLD_SIZE_KB(3072);

static char home[256]; /* the EBOOT.PBP's folder, with its '/' */
static volatile int exiting;

const char *front_base(void)
{
    return home;
}

/* ---- the HOME button's exit ---- */

static int exit_callback(int arg1, int arg2, void *common)
{
    (void)arg1;
    (void)arg2;
    (void)common;
    exiting = 1;
    return 0;
}

static int callback_thread(SceSize args, void *argp)
{
    int id = sceKernelCreateCallback("exit", exit_callback, NULL);

    (void)args;
    (void)argp;
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}

static void callbacks_start(void)
{
    int t = sceKernelCreateThread("callbacks", callback_thread, 0x11, 0x1000, PSP_THREAD_ATTR_USER, NULL);

    if (t >= 0) {
        sceKernelStartThread(t, 0, NULL);
    }
}

/* ---- the test switches ---- */

static int menu_test = -1; /* --menu-test's frame */
static int prof;           /* --prof [on|off]: a timed test run (the profiler on), its log kept in memory until the end */
static unsigned crash_at;  /* --crash-at VSYNC: a null pointer's store there, to try the crash handler */
static volatile uintptr_t crash_at_null; /* (0, which the compiler can't see) */

/* ---- the clock ---- */

#define CLOCK_STEPS 8

static int clock_asked;   /* --clock's, 0 for cfj.cfg's */
static struct {
    unsigned vsync;
    int mhz;
} clock_steps[CLOCK_STEPS]; /* --clock-at's, in args.txt's order */
static int clock_nsteps;
static double loop_rate0; /* the busy loop's rate at the start, at the clock the PSP started the program at */
static int mhz0;

/* a fixed loop of the CPU's alone (no memory), timed by the system clock: its turns a microsecond, which follow the
   CPU's clock whatever scePower says */
static double loop_rate(void)
{
    unsigned n = 300000;
    uint64_t t = sceKernelGetSystemTimeWide();

    __asm__ volatile(".set push\n.set noreorder\n1: addiu %0, %0, -1\nbnez %0, 1b\nnop\n.set pop" : "+r"(n));
    t = sceKernelGetSystemTimeWide() - t;
    return t != 0 ? 300000.0 / (double)t : 0;
}

/* the CPU at mhz (222 or 333), the bus at half, and what it gave in the log */
static void clock_set(int mhz)
{
    double r;

    if (mhz != 222 && mhz != 333) {
        host_log("clock: %d MHz isn't one of 222 and 333; 333", mhz);
        mhz = 333;
    }
    scePowerSetClockFrequency(mhz, mhz, mhz / 2);
    r = loop_rate();
    host_log("clock: %d MHz from vsync %u; scePower says CPU %d MHz, bus %d MHz; a busy loop at %.2f times its start's "
             "speed (%d MHz then), so about %.0f MHz", mhz, host_vsyncs, scePowerGetCpuClockFrequency(),
             scePowerGetBusClockFrequency(), loop_rate0 > 0 ? r / loop_rate0 : 0.0, mhz0,
             loop_rate0 > 0 ? mhz0 * r / loop_rate0 : 0.0);
}

/* args.txt's options, given to host_option: how many */
static int test_options(void)
{
    static char text[4096];
    static char *argv[256];
    char path[300];
    int argc = 1, i;
    size_t n;
    FILE *f = fopen(front_path("args.txt", path, sizeof path), "r");

    if (f == NULL) {
        return 0;
    }
    n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = '\0';
    argv[0] = "cfj";
    for (char *t = strtok(text, " \t\r\n"); t != NULL && argc < 256; t = strtok(NULL, " \t\r\n")) {
        argv[argc++] = t;
    }
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--menu-test") && i + 1 < argc) {
            menu_test = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--prof")) {
            char *opt[] = { "", "--prof", "on" };
            int k = 1;

            /* (on unless off follows; the host's own takes on or off) */
            prof = i + 1 >= argc || strcmp(argv[i + 1], "off") != 0;
            i += i + 1 < argc && (!strcmp(argv[i + 1], "on") || !strcmp(argv[i + 1], "off"));
            opt[2] = prof ? "on" : "off";
            host_option(3, opt, &k);
        } else if (!strcmp(argv[i], "--crash-at") && i + 1 < argc) {
            crash_at = (unsigned)atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--ge-sync")) {
            psp_gu_overlap = 0;
        } else if (!strcmp(argv[i], "--clock") && i + 1 < argc) {
            clock_asked = atoi(argv[++i]);
        } else if (!strcmp(argv[i], "--clock-at") && i + 1 < argc && clock_nsteps < CLOCK_STEPS &&
                   sscanf(argv[i + 1], "%u:%d", &clock_steps[clock_nsteps].vsync, &clock_steps[clock_nsteps].mhz) == 2) {
            clock_nsteps++;
            i++;
        } else if (!host_option(argc, argv, &i)) {
            host_log("args.txt: unknown option %s", argv[i]);
        }
    }
    return argc - 1;
}

/* --menu-test: the menu opened, each page drawn and written, then closed; 1 while it runs */
static int menu_test_step(int frame)
{
    static const char *const names[] = { "menu_1.bmp", "menu_2.bmp", "menu_3.bmp" };
    int k = frame - menu_test;

    if (menu_test < 0 || k < 0 || k > 3) {
        return 0;
    }
    if (k == 0) {
        menu_open(0);
    } else {
        psp_video_menu_shot(names[k - 1]);
        if (k < 3) {
            menu_button(MENU_PAGE_ON);
        } else {
            menu_close();
        }
    }
    return 1;
}

static void show_fatal(const char *message)
{
    int shown = 0;

    psp_video_message(message);
    /* (until START; a test run's, which no one may be watching, for 10 seconds) */
    while (!exiting && !(front_test_run && shown++ >= 600)) {
        SceCtrlData pad;

        sceCtrlReadBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) {
            break;
        }
        sceDisplayWaitVblankStart();
    }
    psp_crash_release();
    sceKernelExitGame();
}

/* ---- the run ---- */

static uint64_t now_us(void)
{
    return sceKernelGetSystemTimeWide();
}

/* the profile's header: what the run was on */
static void prof_notes(void)
{
    static const char *const models[] = { "PSP-1000", "PSP-2000", "PSP-3000", "PSP-3000", "PSP Go", "?",
                                          "PSP-3000", "?", "PSP-3000", "?", "PSP Street (E1000)" };
    int model = kuKernelGetModel();
    char text[160];
    int n = 0, k;

    snprintf(text, sizeof text, "%s (kubridge's model %d), firmware %08X",
             model >= 0 && model < (int)(sizeof models / sizeof models[0]) ? models[model] : "?", model,
             (unsigned)sceKernelDevkitVersion());
    prof_note("model", text);
    n = snprintf(text, sizeof text, "%d MHz from the start", scePowerGetCpuClockFrequency());
    for (k = 0; k < clock_nsteps && n > 0 && n < (int)sizeof text; k++) {
        n += snprintf(text + n, sizeof text - (size_t)n, ", %d from vsync %u", clock_steps[k].mhz == 222 ? 222 : 333,
                      clock_steps[k].vsync);
    }
    prof_note("clock", text);
    snprintf(text, sizeof text, "%s, %s", host_render,
             config_flag("renderer", "soft", "gu", 0) ? "soft"
             : psp_gu_overlap                         ? "gu, the GE beside the CPU"
                                                      : "gu, each pass waited for (--ge-sync)");
    prof_note("renderer", text);
    prof_note("me", "unused");
}

/* a test run's watchdog: one still going after WATCHDOG_S seconds is ended, its log written first with where it
   was, so a run left alone on a PSP always ends */
#define WATCHDOG_S (20 * 60)

static int watchdog(SceSize args, void *argp)
{
    (void)args;
    (void)argp;
    sceKernelDelayThread(WATCHDOG_S * 1000000u);
    host_log("watchdog: still running after %d minutes, at vsync %u: ended", WATCHDOG_S / 60, host_vsyncs);
    psp_gu_state();
    host_log_release();
    psp_crash_release();
    sceKernelExitGame();
    return 0;
}

/* the most the heap gives in one block, in KB */
static unsigned heap_free(void)
{
    unsigned lo = 0, hi = 64u << 10;

    while (lo < hi) {
        unsigned mid = (lo + hi + 1) / 2;
        void *volatile p = malloc((size_t)mid << 10); /* (volatile: else the compiler drops the pair) */

        if (p != NULL) {
            free(p);
            lo = mid;
        } else {
            hi = mid - 1;
        }
    }
    return lo;
}

static const FRONT_SETTING psp_settings[] = {
    { "renderer", "gu", "The PSP's drawing: gu (its GE) or soft (the reference renderer, slow)" },
    { "scale", "aspect", "The picture: aspect (4:3, bars at the sides) or stretch (the whole screen)" },
};

int main(int argc, char **argv)
{
    char log_path[300], data_path[512];
    const char *data, *s;
    int test_run, frame = 0;
    uint64_t t_game = 0, t_shown = 0, t_second;
    unsigned frames_second = 0;

    mhz0 = scePowerGetCpuClockFrequency();
    loop_rate0 = loop_rate();
    callbacks_start();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    if (argc > 0 && argv[0] != NULL && strrchr(argv[0], '/') != NULL) {
        size_t n = (size_t)(strrchr(argv[0], '/') - argv[0]) + 1;

        snprintf(home, sizeof home, "%.*s", (int)n, argv[0]);
    } else {
        snprintf(home, sizeof home, "ms0:/PSP/GAME/cfj_%s/", front_programs[FRONT].name);
    }
    chdir(home); /* (the shots') */
    front_program = FRONT;
    psp_video_start();
    host_fatal_hook = show_fatal;
    snprintf(log_path, sizeof log_path, "%scfj_%s.log", home, front_programs[FRONT].name);
    {
        char *opt[] = { "", "--log", log_path };
        int k = 1;

        host_option(3, opt, &k);
    }
    host_log("cfj %s on the PSP: %d MHz, the heap %u KB, the kernel's %u KB free", front_programs[FRONT].name,
             scePowerGetCpuClockFrequency(), heap_free(), (unsigned)(sceKernelTotalFreeMemSize() >> 10));
    psp_crash_install();
    /* the kept transfers and decoded textures: what the heap leaves */
    gs_trx_room(2 << 20);
    gs_draw_room(3 << 20);
    test_run = test_options() > 0;
    front_test_run = test_run;
    if (test_run) {
        SceUID th = sceKernelCreateThread("watchdog", watchdog, 0x11, 0x1000, PSP_THREAD_ATTR_USER, NULL);

        if (th < 0 || sceKernelStartThread(th, 0, NULL) < 0) {
            host_log("watchdog: not started");
        }
    }
    config_start(psp_settings, (int)(sizeof psp_settings / sizeof psp_settings[0]));
    {
        char key[32];

        snprintf(key, sizeof key, "%s_data", front_programs[FRONT].name);
        data = config_get(key);
        if (data == NULL) {
            /* none named: the image under its usual name in the program's folder, or in the version's own folder
               beside it (a test folder's, cfj_us_test's: cfj_us) (no CHDs here) */
            static const char *usual[] = { "jam1-dvd0.iso", "cfe_us.iso", "cfj_jp.iso", "cfj_eu.iso" };
            static const char *programs[] = { "arcade", "us", "jp", "eu" };
            static char beside[400];
            int i;

            for (i = 0; i < 4; i++) {
                if (strcmp(front_programs[FRONT].name, programs[i]) != 0) {
                    continue;
                }
                if (access(usual[i], F_OK) == 0) {
                    data = usual[i];
                } else {
                    size_t n = strlen(home);
                    const char *up;

                    while (n > 0 && home[n - 1] == '/') {
                        n--;
                    }
                    for (up = home + n; up > home && up[-1] != '/'; up--) {
                    }
                    snprintf(beside, sizeof beside, "%.*scfj_%s/%s", (int)(up - home), home, programs[i], usual[i]);
                    if (access(beside, F_OK) == 0) {
                        data = beside;
                    }
                }
            }
        }
        if (data == NULL) {
            host_fatal("No game data: name the %s in %scfj.cfg as %s.", front_programs[FRONT].data, home, key);
        }
        front_path(data, data_path, sizeof data_path);
    }
    {
        char *opt[] = { "", "--data", data_path };
        int k = 1;

        host_option(3, opt, &k);
    }
#ifdef CFJ_ARCADE
    {
        static char card_path[512];
        char *opt[] = { "", "--card", card_path };
        int k = 1;

        s = config_get("arcade_card");
        front_path(s != NULL ? s : "fghtjam.zip", card_path, sizeof card_path);
        host_option(3, opt, &k);
    }
#endif
    if (!front_test_run) {
        /* the saves: the arcade's backup; the PS2's card only where cfj.cfg names one (its 8 MB image is more than
           the heap has to spare) */
        static char card[512], backup[512];
        const char *c = config_get("memcard"), *b = config_get("backup");

        if (c != NULL && strcmp(c, "off") != 0) {
            front_path(c, card, sizeof card);
            host_memcard_path = card;
        }
        if (b == NULL || strcmp(b, "off") != 0) {
            front_path(b != NULL ? b : "cfj_backup.bin", backup, sizeof backup);
            host_backup_path = backup;
        }
        host_clock_live = 1;
    }
    s = config_get("scale");
    psp_video_renderer(!config_flag("renderer", "soft", "gu", 0), s != NULL && !strcmp(s, "stretch"));
    psp_menu_init();
    if (!config_flag("sound", "on", "off", 1)) {
        snd_disable();
    }
    s = config_get("clock");
    clock_set(clock_asked != 0 ? clock_asked : s != NULL ? atoi(s) : 333);
    /* (a 64 MB model: the program's memory (MEMSIZE 1) is none of the PSP-1000's; the ME isn't used) */
    host_log("PSP: firmware %08X; a 64 MB model; build %s; renderer %s, %s; the ME unused",
             (unsigned)sceKernelDevkitVersion(), CFJ_BUILD_ID, host_render,
             config_flag("renderer", "soft", "gu", 0) ? "soft" : "gu");
    prof |= host_test_run != 0; /* (--test-run's profiler on too) */
    if (prof) {
        host_log("--prof: the profiler on, the log kept in memory until the end");
        host_log_hold(512 << 10);
    }
    host_prof_clock(now_us, 1000000);
    host_start();
    if (prof) {
        prof_notes();
    }
    psp_audio_start(psp_menu_volume());
    t_second = sceKernelGetSystemTimeWide();
    while (!exiting && !psp_menu_exit_asked()) {
        uint64_t t0, t1, t2;
        int paused;

        host_pad[0].buttons = psp_menu_pad();
        paused = menu_test_step(frame++) || menu_active();
        for (int k = 0; k < clock_nsteps; k++) {
            if (clock_steps[k].vsync == host_vsyncs && !paused) {
                clock_set(clock_steps[k].mhz);
            }
        }
        t0 = sceKernelGetSystemTimeWide();
        if (crash_at != 0 && host_vsyncs == crash_at) {
            *(volatile int *)(uintptr_t)crash_at_null = 0;
        }
        if (!paused) {
            if (!host_frame() || (test_run && host_vsyncs >= (unsigned)host_frames())) {
                break;
            }
            prof_in(PROF_SOUND);
            psp_audio_frame();
            prof_out(PROF_SOUND);
            if (host_vsyncs == 1) {
                files_card_done(); /* (8 MB: the arcade's program and modules are read) */
            }
        }
        t1 = sceKernelGetSystemTimeWide();
        psp_video_menu(!test_run);
        if (!menu_active()) {
            psp_video_present(!test_run);
        }
        t2 = sceKernelGetSystemTimeWide();
        t_game += t1 - t0;
        t_shown += t2 - t1;
        frames_second++;
        if (t2 - t_second >= 1000000) {
            double secs = (double)(t2 - t_second) / 1e6;

            host_log("vsync %u: %.1f fps, game and drawing %.2f ms a frame (the GE's %.2f), picture and wait %.2f ms",
                     host_vsyncs, frames_second / secs, t_game / 1000.0 / frames_second,
                     psp_gu_waited() / 1000.0 / frames_second, t_shown / 1000.0 / frames_second);
            frames_second = 0;
            t_game = t_shown = 0;
            t_second = t2;
        }
    }
    psp_audio_end();
    host_log("the heap's most in one block at the end: %u KB", heap_free());
    host_end();
    psp_video_report();
    host_log("exit after %u vsyncs", host_vsyncs);
    if (prof) {
        uint64_t t = sceKernelGetSystemTimeWide();

        host_log_release();
        host_log("the log written in %.1f ms", (double)(sceKernelGetSystemTimeWide() - t) / 1000.0);
    }
    psp_crash_release();
    sceKernelExitGame();
    return 0;
}
