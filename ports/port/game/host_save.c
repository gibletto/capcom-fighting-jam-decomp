/* host_save.c  The game's saves as whole files (the memory card, the arcade's backup memory), and the date its clock
   reads. A file is written to PATH.new and renamed over PATH, so a failed write leaves the old one; a front end may
   take the writes on a thread of its own (host_save_hook). */
#include <stdio.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

#include "host.h"

void (*host_save_hook)(const char *path, const void *data, uint32_t size);
int host_clock_live;

int host_save_file(const char *path, const void *data, uint32_t size)
{
    char tmp[1110];
    FILE *f;
    int whole;

    snprintf(tmp, sizeof tmp, "%s.new", path);
    f = fopen(tmp, "wb");
    if (f == NULL) {
        host_log("could not write %s", tmp);
        return -1;
    }
    whole = fwrite(data, 1, size, f) == size;
    if (fclose(f) != 0 || !whole) {
        host_log("could not write %s", tmp);
        remove(tmp); /* a full disk: the old file kept */
        return -1;
    }
#ifdef _WIN32
    if (!MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
#else
#if defined(__3DS__) || defined(PSP)
    remove(path); /* the SD card's and the Memory Stick's rename won't replace a file */
#endif
    if (rename(tmp, path) != 0) {
#endif
        host_log("could not rename %s to %s", tmp, path);
        return -1;
    }
    return 0;
}

void host_save(const char *path, const void *data, uint32_t size)
{
    if (host_save_hook != NULL) {
        host_save_hook(path, data, size);
    } else {
        host_save_file(path, data, size);
    }
}

void host_date(HOST_DATE *d)
{
    time_t t;
    struct tm *tm;

    memset(d, 0, sizeof *d);
    if (!host_clock_live || (t = time(NULL)) == (time_t)-1 || (tm = localtime(&t)) == NULL) {
        d->year = 2005;
        d->month = 1;
        d->day = 1;
        d->hour = 12;
        return;
    }
    d->year = tm->tm_year + 1900;
    d->month = tm->tm_mon + 1;
    d->day = tm->tm_mday;
    d->hour = tm->tm_hour;
    d->minute = tm->tm_min;
    d->second = tm->tm_sec > 59 ? 59 : tm->tm_sec;
}
