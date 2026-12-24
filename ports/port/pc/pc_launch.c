/*
 * pc_launch.c  The launcher, cfj: the version cfj.cfg names started (cfj_arcade, cfj_us, cfj_jp or cfj_eu beside it),
 * or the start screen's choice, with this run's options. Its log is cfj.log beside it.
 *
 *   cfj [--arcade | --us | --jp | --eu] [the version's options...]
 */

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "host.h"
#include "pad_fix.h"
#include "pc_front.h"

static FILE *log_file;

void host_log(const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    vfprintf(stderr, format, ap);
    va_end(ap);
    fputc('\n', stderr);
    if (log_file != NULL) {
        va_start(ap, format);
        vfprintf(log_file, format, ap);
        va_end(ap);
        fputc('\n', log_file);
        fflush(log_file);
    }
}

void host_fatal(const char *format, ...)
{
    char text[1024];
    va_list ap;

    va_start(ap, format);
    vsnprintf(text, sizeof text, format, ap);
    va_end(ap);
    host_log("%s", text);
    start_stop(text);
    exit(1);
}

int main(int argc, char **argv)
{
    char path[1100];

    SDL_SetMainReady();
    log_file = fopen(front_path("cfj.log", path, sizeof path), "w");
#ifdef _WIN32
    pad_fix();
#endif
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        host_log("SDL_Init: %s", SDL_GetError());
        return 1;
    }
    front_start(&argc, argv);
    SDL_Quit();
    front_end();
    if (log_file != NULL) {
        fclose(log_file);
    }
    return 0;
}
