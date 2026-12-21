/*
 * pc_save.c  The game's saves (the memory card, the arcade's backup memory) written by a thread of their own
 * (host_save_hook): the arcade updates its book-keeping as it's played, and an 8 MB card took several milliseconds
 * of the game's frame. Each file's newest bytes are kept until the thread writes them; pc_save_flush writes the
 * rest before the program ends.
 */

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "mcard.h"
#include "pc_save.h"

#define SLOTS 4

static struct {
    char name[1100];
    void *data;
    uint32_t size, cap;
    int due;
} slot[SLOTS];
static SDL_Mutex *lock;
static SDL_Condition *wake;
static SDL_Thread *writer;
static int quit;

static int writer_main(void *arg)
{
    static char name[sizeof slot[0].name];
    void *data = NULL;
    uint32_t cap = 0;

    (void)arg;
    for (;;) {
        int i;
        uint32_t size = 0;

        SDL_LockMutex(lock);
        for (;;) {
            for (i = 0; i < SLOTS && !slot[i].due; i++) {
            }
            if (i < SLOTS || quit) {
                break;
            }
            SDL_WaitCondition(wake, lock);
        }
        if (i < SLOTS) {
            if (slot[i].size > cap) {
                void *d = realloc(data, slot[i].size);

                if (d != NULL) {
                    data = d;
                    cap = slot[i].size;
                }
            }
            if (slot[i].size <= cap) {
                memcpy(name, slot[i].name, sizeof name);
                memcpy(data, slot[i].data, slot[i].size);
                size = slot[i].size;
            }
            slot[i].due = 0;
        }
        SDL_UnlockMutex(lock);
        if (i == SLOTS) {
            free(data);
            return 0;
        }
        if (size != 0) {
            host_save_file(name, data, size);
        }
    }
}

/* a copy of the file's bytes for the writer, the newest for each file; written at once when it can't take them */
static void save_later(const char *name, const void *data, uint32_t size)
{
    int i, free_at = -1, taken = 0;

    if (strlen(name) >= sizeof slot[0].name) {
        return;
    }
    if (lock == NULL) {
        lock = SDL_CreateMutex();
        wake = SDL_CreateCondition();
    }
    if (writer == NULL && lock != NULL && wake != NULL) {
        quit = 0;
        writer = SDL_CreateThread(writer_main, "save", NULL);
    }
    if (writer == NULL) {
        host_save_file(name, data, size);
        return;
    }
    SDL_LockMutex(lock);
    for (i = 0; i < SLOTS; i++) {
        if (strcmp(slot[i].name, name) == 0) {
            break;
        }
        if (slot[i].name[0] == '\0' && free_at < 0) {
            free_at = i;
        }
    }
    if (i == SLOTS) {
        i = free_at;
    }
    if (i >= 0) {
        if (size > slot[i].cap) {
            void *d = realloc(slot[i].data, size);

            if (d != NULL) {
                slot[i].data = d;
                slot[i].cap = size;
            }
        }
        if (size <= slot[i].cap) {
            strcpy(slot[i].name, name);
            memcpy(slot[i].data, data, size);
            slot[i].size = size;
            slot[i].due = 1;
            taken = 1;
            SDL_SignalCondition(wake);
        }
    }
    SDL_UnlockMutex(lock);
    if (!taken) {
        host_save_file(name, data, size);
    }
}

void pc_save_start(const char *base, const char *(*config)(const char *key), int test_run, const char *import)
{
    static char card[1100], backup[1100];
    const char *c = config("memcard"), *b = config("backup");

    if (host_memcard_path == NULL && !test_run && (c == NULL || strcmp(c, "off") != 0)) {
        if (c != NULL) {
            snprintf(card, sizeof card, "%s", c);
        } else {
            snprintf(card, sizeof card, "%scfj_memcard1.ps2", base);
        }
        host_memcard_path = card;
    }
    if (host_backup_path == NULL && !test_run && (b == NULL || strcmp(b, "off") != 0)) {
        if (b != NULL) {
            snprintf(backup, sizeof backup, "%s", b);
        } else {
            snprintf(backup, sizeof backup, "%scfj_backup.bin", base);
        }
        host_backup_path = backup;
    }
    if (import != NULL) {
        if (host_memcard_path == NULL) {
            host_fatal("--import-card: no memory card to import into (cfj.cfg's memcard is off)");
        }
        if (mcard_import(import, host_memcard_path) != 0) {
            host_fatal("--import-card %s: not a PS2 memory card image (PCSX2's .ps2, 8 MB or more)", import);
        }
    }
    host_clock_live = !test_run;
    host_save_hook = save_later;
}

void pc_save_flush(void)
{
    if (writer == NULL) {
        return;
    }
    SDL_LockMutex(lock);
    quit = 1;
    SDL_SignalCondition(wake);
    SDL_UnlockMutex(lock);
    SDL_WaitThread(writer, NULL);
    writer = NULL;
}
