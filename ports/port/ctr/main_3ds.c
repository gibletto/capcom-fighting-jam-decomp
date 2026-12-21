/*
 * main_3ds.c  The 3DS front end: the game on the top screen, the log on the bottom one and the menu there when it's
 * touched (ctr_menu.c), the buttons as a DUALSHOCK 2 (the arcade's: its switches, SELECT a coin) through the
 * controls the menu sets, the sound through NDSP, the saves by a thread of their own (ctr_save.c).
 *
 * The files are in sdmc:/3ds/cfj/: cfj.cfg (port/front's, with the 3DS's renderer and scale, and its controls),
 * the disc's or DVD's image in us/ or arcade/ when cfj.cfg names none (the first .iso, .bin or .img there), the
 * security card arcade/fghtjam.zip, the saves (cfj_memcard1.ps2, cfj_backup.bin), and the log cfj_us.log or
 * cfj_arcade.log. args.txt there, if any, holds host options for test runs (--frames, --press, --check, --shot,
 * --log...), split at white space: a run with --frames ends there, and saves nothing.
 * --menu-test N opens the menu after N frames and writes each page as menu_1.bmp to menu_3.bmp. SELECT and B
 * together end the program. The hands-free test build (CFJ_TEST_RUN) plays the program's route for that many
 * seconds with the frame profiler on (port/sys/prof.h), silent, and logs to cfj_us_test.log or cfj_arcade_test.log
 * (CFJ_TEST_TAG's name after "test", and _o3ds for the Old 3DS one).
 *
 * Old 3DS mode (args.txt's --old3ds, cfj.cfg's old3ds = on, or the Old 3DS test build, OLD_3DS_TEST) runs a New 3DS
 * as an Old 3DS: 268 MHz without the L2 cache (no speed-up), no second core for the GS side, the room for the kept
 * transfers and textures an Old 3DS has, and the memory past an Old 3DS's (64 MB for a 3dsx, 80 for the CIA) held
 * out of the heap, so a New 3DS shows how the program runs on an Old one.
 */

#include <stdio.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <3ds.h>

#include "ctr_audio.h"
#include "ctr_gpu.h"
#include "ctr_menu.h"
#include "ctr_save.h"
#include "ctr_video.h"
#include "front.h"
#include "gs.h"
#include "gs_pipe.h"
#include "host.h"
#include "menu.h"
#include "prof.h"
#include "snd.h"

#ifdef CFJ_ARCADE
#define PROGRAM "arcade"
#define FRONT_PROGRAM_ID FRONT_ARCADE
#else
#define PROGRAM "us"
#define FRONT_PROGRAM_ID FRONT_US
#endif
#define HOME "sdmc:/3ds/cfj/"
#define TICKS_MS (SYSCLOCK_ARM11 / 1000.0)

/* the main thread's stack (libctru's is 32 KB): the host's side reads the movies' data a 64 KB piece at a time on it */
u32 __stacksize__ = 256 * 1024;

static PrintConsole console;

const char *front_base(void)
{
    return HOME;
}

/* the 3DS's own settings in cfj.cfg (the controls' are written as they're set); the renderer first, a choice only in
   an exact program (the soft picture is GS memory's, which a native program doesn't draw into) */
static const FRONT_SETTING ctr_settings[] = {
    { "renderer", "gpu", "The picture: gpu (the 3DS's GPU) or soft (the exact software renderer, slow), from the next start" },
    { "scale", "fit", "fit (4:3, the screen's height) or stretch (the screen's width)" },
};

/* the first disc image in folder dir (HOME's; the arcade's MAME CHD first), or the folder itself (the disc's files) */
static const char *find_image(const char *dir)
{
    static char path[512];
    DIR *d;
    struct dirent *e;
#ifdef CFJ_ARCADE
    struct stat st;

    snprintf(path, sizeof path, HOME "%s/jam1-dvd0.chd", dir); /* (MAME's, first) */
    if (stat(path, &st) == 0) {
        return path;
    }
#endif
    snprintf(path, sizeof path, HOME "%s", dir);
    d = opendir(path);
    if (d == NULL) {
        return NULL;
    }
    while ((e = readdir(d)) != NULL) {
        const char *dot = strrchr(e->d_name, '.');

        if (dot != NULL && (!strcasecmp(dot, ".chd") || !strcasecmp(dot, ".iso") || !strcasecmp(dot, ".bin") ||
                            !strcasecmp(dot, ".img"))) {
            snprintf(path, sizeof path, HOME "%s/%s", dir, e->d_name);
            closedir(d);
            return path;
        }
    }
    closedir(d);
    return path;
}

static int menu_test = -1; /* --menu-test's frame */
#ifdef OLD_3DS_TEST
static int old3ds = 1; /* Old 3DS mode */
#else
static int old3ds;
#endif

/* args.txt's options, given to host_option: whether --frames is one */
/* the GS side's thread (gs_pipe): on the New 3DS's second core for the game */
static void (*pipe_fn)(void);

static void pipe_main(void *arg)
{
    (void)arg;
    pipe_fn();
}

static int spawn_core2(void (*fn)(void))
{
    s32 prio = 0x30;

    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    pipe_fn = fn;
    return threadCreate(pipe_main, NULL, 256 << 10, prio, 2, true) != NULL;
}

/* the frame shown, on the GS side's thread when it has one */
static void present_job(void *data, size_t n)
{
    (void)data;
    (void)n;
    prof_in(PROF_WAIT);
    ctr_menu_draw();
    ctr_video_present();
    prof_out(PROF_WAIT);
}

static int test_options(void)
{
    static char text[4096];
    char *argv[256];
    int argc = 1, i;
    size_t n;
    FILE *f = fopen(HOME "args.txt", "r");

    if (f == NULL) {
        return host_test_run != 0; /* (the hands-free build's, with no args.txt) */
    }
    n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = '\0';
    argv[0] = "cfj";
    for (char *t = strtok(text, " \t\r\n"); t != NULL && argc < 256; t = strtok(NULL, " \t\r\n")) {
        argv[argc++] = t;
    }
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--renderer") && i + 1 < argc) {
            i++; /* (main's) */
        } else if (!strcmp(argv[i], "--old3ds")) {
            old3ds = 1;
        } else if (!strcmp(argv[i], "--menu-test") && i + 1 < argc) {
            menu_test = atoi(argv[++i]);
        } else if (!host_option(argc, argv, &i)) {
            host_log("args.txt: unknown option %s", argv[i]);
        }
    }
    for (i = 1; i < argc && strcmp(argv[i], "--frames") != 0; i++) {
    }
    return i < argc || host_test_run;
}

static int args_renderer_soft(void)
{
    char line[4096];
    size_t n;
    FILE *f = fopen(HOME "args.txt", "r");

    if (f == NULL) {
        return 0;
    }
    n = fread(line, 1, sizeof line - 1, f);
    fclose(f);
    line[n] = '\0';
    return strstr(line, "--renderer soft") != NULL || strstr(line, "--gs-plain") != NULL;
}

/* the heap's free bytes now (mallinfo's arena is what the heap has given malloc so far) */
static long heap_free(void)
{
    struct mallinfo mi = mallinfo();

    return (long)envGetHeapSize() - (long)mi.arena + (long)mi.fordblks;
}

/* a hold of up to n bytes from alloc, in MB steps down: the bytes held */
static u32 hold(void *(*alloc)(size_t), s64 n)
{
    static void *volatile held[2]; /* (volatile: else GCC drops an allocation whose result is only tested) */
    static int k;
    u32 m;

    for (m = n > 0 ? (u32)n & ~0xFFFFFu : 0; m != 0 && k < 2; m -= 1u << 20) {
        held[k] = alloc(m);
        if (held[k] != NULL) {
            k++;
            return m;
        }
    }
    return 0;
}

/* Old 3DS mode's memory: what the process has past an Old 3DS's (64 MB for a 3dsx, 80 for the CIA), held out of the
   heap and linear memory as libctru would have split an Old 3DS's (the memory left after the program, half of it
   linear up to 32 MB); the bytes held. The process's memory is what it has committed (the heap, linear memory, the
   program), not its limit */
static u32 old_memory(void)
{
    ResourceLimitType commit = RESLIMIT_COMMIT;
    Handle rl = 0;
    s64 used = 0, old = (s64)(envIsHomebrew() ? 64 : 80) << 20, left, linear, heap;

    if (R_FAILED(svcGetResourceLimit(&rl, CUR_PROCESS_HANDLE))) {
        return 0;
    }
    svcGetResourceLimitCurrentValues(&used, rl, &commit, 1);
    svcCloseHandle(rl);
    left = (s64)envGetHeapSize() + envGetLinearHeapSize() - (used > old ? used - old : 0);
    linear = left / 2 < 32 << 20 ? left / 2 : 32 << 20;
    heap = left - linear;
    heap = envGetHeapSize() - heap < heap_free() ? envGetHeapSize() - heap : heap_free();
    linear = envGetLinearHeapSize() - linear < linearSpaceFree() ? envGetLinearHeapSize() - linear : linearSpaceFree();
    return hold(malloc, heap) + hold(linearAlloc, linear);
}

/* the profiler's clock: the system tick */
static uint64_t ticks(void)
{
    return svcGetSystemTick();
}

/* a chase through n bytes of lines in a random order: nanoseconds a step (a 1 MB chase is L2's speed if it's on,
   the memory's if not; 8 KB is the first-level cache's) */
static volatile size_t chase_end;

static double chase_ns(size_t n)
{
    size_t lines = n / 32, i, at = 0;
    uint32_t *mem = malloc(n), seed = 1;
    uint32_t *order = malloc(lines * sizeof *order);
    u64 t;
    double ns;

    if (mem == NULL || order == NULL) {
        free(mem);
        free(order);
        return 0.0;
    }
    for (i = 0; i < lines; i++) {
        order[i] = (uint32_t)i;
    }
    for (i = lines - 1; i > 0; i--) {
        size_t j;
        uint32_t x;

        seed = seed * 1103515245u + 12345u;
        j = (seed >> 8) % (i + 1);
        x = order[i];
        order[i] = order[j];
        order[j] = x;
    }
    for (i = 0; i < lines; i++) {
        mem[order[i] * 8] = order[(i + 1) % lines] * 8;
    }
    for (i = 0; i < lines; i++) { /* (once round first) */
        at = mem[at];
    }
    t = svcGetSystemTick();
    for (i = 0; i < 200000; i++) {
        at = mem[at];
    }
    t = svcGetSystemTick() - t;
    chase_end = at; /* (the chase kept) */
    ns = (double)t * 1e9 / SYSCLOCK_ARM11 / 200000;
    free(mem);
    free(order);
    return ns;
}

static void show_fatal(const char *message)
{
    printf("\n%s\n\nPress START to quit.\n", message);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) {
            break;
        }
        gspWaitForVBlank();
    }
    gfxExit();
}

/* ---- a crash ----
   A CPU exception on any thread (the handler set from the main thread is every thread's): its kind, the registers
   and the return addresses found on the faulting stack into the log, then the system's own report (err:f). */

extern char __start__[], __end__[]; /* (the program's code and data: 3dsx.ld) */
static u8 crash_stack[16 << 10] __attribute__((aligned(8)));

/* a, the word after a call: BL, BLX to an address or BLX to a register just before it */
static int after_call(u32 a)
{
    u32 insn;

    if ((a & 3) != 0 || a < (u32)__start__ + 4 || a >= (u32)__end__) {
        return 0;
    }
    insn = ((const u32 *)a)[-1];
    return (insn & 0x0F000000u) == 0x0B000000u || (insn & 0xFE000000u) == 0xFA000000u ||
           (insn & 0x0FFFFFF0u) == 0x012FFF30u;
}

static void crash(ERRF_ExceptionInfo *e, CpuRegisters *r)
{
    static const char *const kinds[4] = { "prefetch abort", "data abort", "undefined instruction", "VFP exception" };
    char line[400];
    u32 sp = r->sp, words = 1024, k;
    int n = 0, found = 0;

    host_log("crash: %s at pc %08lX (lr %08lX, sp %08lX, cpsr %08lX): address %08lX, status %08lX",
             kinds[e->type & 3], (unsigned long)r->pc, (unsigned long)r->lr, (unsigned long)sp,
             (unsigned long)r->cpsr, (unsigned long)e->far, (unsigned long)e->fsr);
    host_log("crash: r0 %08lX r1 %08lX r2 %08lX r3 %08lX r4 %08lX r5 %08lX r6 %08lX r7 %08lX r8 %08lX r9 %08lX "
             "r10 %08lX r11 %08lX r12 %08lX", (unsigned long)r->r[0], (unsigned long)r->r[1], (unsigned long)r->r[2],
             (unsigned long)r->r[3], (unsigned long)r->r[4], (unsigned long)r->r[5], (unsigned long)r->r[6],
             (unsigned long)r->r[7], (unsigned long)r->r[8], (unsigned long)r->r[9], (unsigned long)r->r[10],
             (unsigned long)r->r[11], (unsigned long)r->r[12]);
    if ((sp & 3) == 0 && sp >= 0x08000000u && sp < 0x10000000u) {
        if (sp >= 0x0F000000u && (0x10000000u - sp) / 4 < words) { /* (the main stack ends at 0x10000000) */
            words = (0x10000000u - sp) / 4;
        }
        for (k = 0; k < words && found < 24; k++) {
            u32 a = ((const u32 *)sp)[k];

            if (after_call(a)) {
                n += snprintf(line + n, sizeof line - (size_t)n, " %08lX", (unsigned long)a);
                found++;
            }
        }
    }
    host_log("crash: return addresses on the stack, nearest first:%s", found ? line : " none found");
    host_log_release();
    errfInit();
    ERRF_ExceptionHandler(e, r);
}

/* the frame's buttons: 0 when SELECT and B together end the program; *paused while the menu's open */
static int read_pad(int *paused)
{
    u32 held;

    hidScanInput();
    held = hidKeysHeld();
    if ((held & (KEY_SELECT | KEY_B)) == (KEY_SELECT | KEY_B) && !menu_active()) {
        return 0;
    }
    *paused = ctr_menu_input(hidKeysDown(), hidKeysUp(), held);
    host_pad[0].buttons = *paused ? 0 : ctr_controls_read(held);
    return !ctr_menu_exit_asked();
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
        ctr_menu_shot(names[k - 1]);
        if (k < 3) {
            menu_button(MENU_PAGE_ON);
        } else {
            menu_close();
        }
    }
    ctr_menu_draw();
    return 1;
}

int main(int argc, char **argv)
{
    char log_path[256], path[512];
    const char *data, *s;
    int soft, exact, frames_given, frame = 0;
    u64 t_game = 0, t_shown = 0, t_second;
    unsigned frames_second = 0;
    uint64_t waited_s = 0, waited_r = 0;

    (void)argc;
    (void)argv;
#ifndef OLD_3DS_TEST
    osSetSpeedupEnable(true);
#endif
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, &console);
    host_fatal_hook = show_fatal;
    mkdir(HOME, 0777);
    chdir(HOME); /* (the shots') */
#ifdef CFJ_TEST_RUN
#ifndef CFJ_TEST_TAG
#define CFJ_TEST_TAG ""
#endif
    snprintf(log_path, sizeof log_path, HOME "cfj_%s_test%s%s.log", PROGRAM, CFJ_TEST_TAG, old3ds ? "_o3ds" : "");
#else
    snprintf(log_path, sizeof log_path, HOME "cfj_%s.log", PROGRAM);
#endif
    {
        char *opt[] = { "", "--log", log_path };
        int k = 1;

        host_option(3, opt, &k);
    }
    threadOnException(crash, crash_stack + sizeof crash_stack, WRITE_DATA_TO_HANDLER_STACK);
#ifdef CFJ_TEST_RUN
    {
        /* the hands-free test build: the program's route for CFJ_TEST_RUN seconds, the profiler on, no sound out
           (args.txt's options after these) */
        char secs[16], *opt[] = { "", "--test-run", secs, "--no-sound" };
        int k = 1;

        snprintf(secs, sizeof secs, "%d", CFJ_TEST_RUN);
        host_option(4, opt, &k);
        k = 3;
        host_option(4, opt, &k);
    }
#endif
    bool new3ds = false;

    APT_CheckNew3DS(&new3ds);
    host_log("cfj %s on a%s 3DS: heap %lu KB, linear %lu KB free", PROGRAM, new3ds ? " New" : "n original",
             (unsigned long)(envGetHeapSize() >> 10), (unsigned long)(linearSpaceFree() >> 10));
    gs_threads = 1;
    host_gs_pipe = new3ds; /* (args.txt's --gs-pipe on or off overrides) */
    host_gs_spawn = spawn_core2;
    front_program = FRONT_PROGRAM_ID;
    frames_given = test_options(); /* a test run: ends after --frames */
    front_test_run = frames_given;
    exact = !strcmp(host_render, "exact");
    config_start(ctr_settings + !exact, (int)(sizeof ctr_settings / sizeof ctr_settings[0]) - !exact);
    old3ds |= config_flag("old3ds", "on", "off", 0);
    if (old3ds) {
        u32 held = new3ds ? old_memory() : 0;

        if (new3ds) {
            osSetSpeedupEnable(false);
        }
        host_gs_pipe = 0; /* (an Old 3DS has no second core for the game) */
        host_log("Old 3DS mode%s: 268 MHz without the L2 cache, the GS side on the game's thread, %lu KB of memory "
                 "held back (an Old 3DS's %s has %d MB); heap %ld KB, linear %lu KB free",
                 new3ds ? " on a New 3DS" : " (an Old 3DS already)", (unsigned long)(held >> 10),
                 envIsHomebrew() ? "3dsx" : "CIA", envIsHomebrew() ? 64 : 80,
                 heap_free() >> 10, (unsigned long)(linearSpaceFree() >> 10));
    }
    /* the kept transfers and decoded textures: what the heap leaves (an original 3DS's is 19 MB) */
    gs_trx_room(new3ds && !old3ds ? 16 << 20 : 8 << 20);
    gs_draw_room(new3ds && !old3ds ? 8 << 20 : 4 << 20);
    {
        /* the CPU's speed: 20 million instructions (a two-instruction loop) timed by the 268 MHz system tick */
        u64 t = svcGetSystemTick();
        unsigned n = 10000000;

        __asm__ volatile("1: subs %0, %0, #1\n\tbne 1b" : "+r"(n) : : "cc");
        t = svcGetSystemTick() - t;
        host_log("cpu: 20M instructions in %.1f ms", (double)t * 1000.0 / SYSCLOCK_ARM11);
        {
            /* (a loop step two cycles) */
            double mhz = 20.0 * SYSCLOCK_ARM11 / (double)t, near = chase_ns(8 << 10), far = chase_ns(1 << 20);
            char text[96];

            host_prof_clock(ticks, SYSCLOCK_ARM11);
            prof_note("model", !new3ds ? "Old 3DS" : old3ds ? "New 3DS in Old 3DS mode" : "New 3DS");
            snprintf(text, sizeof text, "%.0f MHz (a timed loop; the speed-up %s)", mhz,
                     !new3ds ? "not there" : old3ds ? "off (Old 3DS mode)" : "asked for");
            prof_note("clock", text);
            snprintf(text, sizeof text, "%s (a 1 MB chase %.0f ns a step, 8 KB %.0f ns)",
                     !new3ds ? "none" : far < near * 3.0 ? "on" : "off", far, near);
            prof_note("l2", text);
            host_log("memory: a 1 MB chase %.0f ns a step, 8 KB %.0f ns", far, near);
        }
    }
    data = config_get(PROGRAM "_data");
    if (data != NULL) {
        struct stat st;

        data = front_path(data, path, sizeof path);
        if (stat(data, &st) != 0) {
            data = NULL;
        }
    }
    if (data == NULL) {
        data = find_image(PROGRAM);
    }
    if (data == NULL) {
        host_fatal("No game data: put the %s in " HOME "%s/ or name it in " HOME "cfj.cfg as %s_data.",
#ifdef CFJ_ARCADE
                   "arcade's DVD (MAME's jam1-dvd0.chd, or an ISO of it)",
#else
                   "US disc's image",
#endif
                   PROGRAM, PROGRAM);
    }
    {
        static char data_copy[512], card_copy[512];
        char *opt[] = { "", "--data", data_copy, "--card", card_copy };
        int k = 1;

        snprintf(data_copy, sizeof data_copy, "%s", data);
        host_option(3, opt, &k);
#ifdef CFJ_ARCADE
        s = config_get("arcade_card");
        if (s != NULL) {
            front_path(s, card_copy, sizeof card_copy);
        } else {
            snprintf(card_copy, sizeof card_copy, HOME "arcade/fghtjam.zip");
        }
        k = 3;
        host_option(5, opt, &k);
#endif
    }
    if (!front_test_run) {
        /* the saves: the card (none on an original 3DS unless cfj.cfg names one: its heap hasn't the 8 MB) and the
           arcade's backup */
        static char card[512], backup[512];
        const char *c = config_get("memcard"), *b = config_get("backup");

        if ((c != NULL && strcmp(c, "off") != 0) || (c == NULL && new3ds && !old3ds)) {
            front_path(c != NULL ? c : "cfj_memcard1.ps2", card, sizeof card);
            host_memcard_path = card;
        }
        if (b == NULL || strcmp(b, "off") != 0) {
            front_path(b != NULL ? b : "cfj_backup.bin", backup, sizeof backup);
            host_backup_path = backup;
        }
        host_clock_live = 1;
        ctr_save_start();
    }
    soft = args_renderer_soft();
    if (exact) {
        soft |= !strcmp(config_word("renderer", (const char *const[]){ "gpu", "soft" }, 2), "soft");
    } else if (soft) {
        host_log("renderer: soft is an exact program's (this one is native), so the GPU's");
        soft = 0;
    }
    s = config_word("scale", (const char *const[]){ "fit", "stretch" }, 2);
    ctr_video_scale(!strcmp(s, "stretch") ? CTR_SCALE_STRETCH : CTR_SCALE_ASPECT);
    if (!config_flag("sound", "on", "off", 1)) {
        snd_disable();
    }
    ctr_menu_init();
    ctr_video_start(soft);
    if (!soft) {
        ctr_gpu_scale(!strcmp(s, "stretch"));
        ctr_gpu_start();
    }
    host_log("renderer: %s", soft ? "soft" : "gpu (citro3d)");
    host_start();
    host_log("gs pipe: %s", host_gs_pipe ? "on, the GS side on core 2" : "off");
    prof_note("renderer", soft ? "soft" : gs_native != NULL ? "native, citro3d" : "exact, citro3d");
    prof_note("gs_pipe", host_gs_pipe ? "on" : "off");
    ctr_audio_start();
    t_second = svcGetSystemTick();
    while (aptMainLoop()) {
        u64 t0, t1, t2;
        int paused;

        if (!read_pad(&paused)) {
            break;
        }
        paused |= menu_test_step(frame++);
        t0 = svcGetSystemTick();
        if (!paused) {
            if (!host_frame() || (frames_given && host_vsyncs >= (unsigned)host_frames())) {
                break;
            }
            prof_in(PROF_SOUND);
            ctr_audio_frame();
            prof_out(PROF_SOUND);
        }
        t1 = svcGetSystemTick();
        if (gs_pipe_away()) {
            gs_pipe_post(present_job, NULL, 0);
            if (paused) {
                gs_pipe_drain(); /* (the menu's state is this thread's again) */
            }
        } else {
            present_job(NULL, 0);
        }
        t2 = svcGetSystemTick();
        t_game += t1 - t0;
        t_shown += t2 - t1;
        frames_second++;
        if (t2 - t_second >= SYSCLOCK_ARM11) {
            double secs = (double)(t2 - t_second) / SYSCLOCK_ARM11;

            if (host_gs_pipe) {
                uint64_t ws, wr;

                gs_pipe_waits(&ws, &wr);
                host_log("vsync %u: %.1f fps, %.2f ms a frame: the game's thread waited %.2f ms of it, the GS side's "
                         "%.2f ms", host_vsyncs, frames_second / secs, secs * 1000.0 / frames_second,
                         (ws - waited_s) / 1e6 / frames_second, (wr - waited_r) / 1e6 / frames_second);
                waited_s = ws;
                waited_r = wr;
            } else {
                host_log("vsync %u: %.1f fps, game and drawing %.2f ms a frame, picture and wait %.2f ms", host_vsyncs,
                         frames_second / secs, t_game / TICKS_MS / frames_second, t_shown / TICKS_MS / frames_second);
            }
            frames_second = 0;
            t_game = t_shown = 0;
            t_second = t2;
        }
    }
    gs_pipe_stop();
    ctr_audio_end();
    ctr_save_flush();
    ctr_gpu_report();
    {
        struct mallinfo mi = mallinfo();

        host_log("heap: %lu KB in use at the end, %ld KB free", (unsigned long)(mi.uordblks >> 10), heap_free() >> 10);
    }
    host_end();
    host_log("exit after %u vsyncs", host_vsyncs);
    ctr_video_end();
    gfxExit();
    return 0;
}
