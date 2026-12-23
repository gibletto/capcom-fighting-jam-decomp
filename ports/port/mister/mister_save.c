/* mister_save.c  The game's saves (the memory card, the arcade's backup memory) written by a thread of their own on
   the second CPU (host_save_hook). The card is mounted to write at once, so a file written there holds its writer:
   the 8 MB memory card for seconds. A small file's bytes are copied for the writer; the card's are written from the
   game's own image (no 8 MB copy on the game's thread), and a save asked for while it's being written makes it due
   again, so the last write is whole. Each write goes to NAME.new and is renamed over NAME (host_save_file), so a
   file on the card is always a whole one. mister_save_flush writes what's due before the program ends. */
#define _GNU_SOURCE /* pthread_setname_np */

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "mister_save.h"
#include "mister_sched.h"

#define SLOTS 4
#define COPY_MOST (64 << 10) /* the bytes copied for the writer at most (the arcade's backup memory) */

static struct {
    char name[600];
    char *copy;       /* the bytes, when copied */
    const void *data; /* what's written: copy, or the game's own */
    uint32_t size;
    int due;
} slot[SLOTS];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static pthread_t writer_thread;
static pthread_cond_t idle = PTHREAD_COND_INITIALIZER;
static int started, quitting, writing;

static void *writer(void *arg)
{
    static char name[sizeof slot[0].name];
    char *bytes = NULL;
    uint32_t room = 0;

    (void)arg;
    pthread_setname_np(pthread_self(), "cfj-save");
    mister_on_cpu(1);
    pthread_mutex_lock(&lock);
    for (;;) {
        const void *data;
        uint32_t size;
        int i;

        for (i = 0; i < SLOTS && !slot[i].due; i++) {
        }
        if (i == SLOTS) {
            pthread_cond_broadcast(&idle);
            if (quitting) {
                break;
            }
            pthread_cond_wait(&wake, &lock);
            continue;
        }
        memcpy(name, slot[i].name, sizeof name);
        size = slot[i].size;
        data = slot[i].data;
        if (slot[i].copy != NULL) {
            /* (copied again, so the lock isn't held while the card writes) */
            if (size > room) {
                char *more = realloc(bytes, size);

                if (more == NULL) {
                    slot[i].due = 0;
                    continue;
                }
                bytes = more;
                room = size;
            }
            memcpy(bytes, slot[i].copy, size);
            data = bytes;
        }
        slot[i].due = 0;
        writing = 1;
        pthread_mutex_unlock(&lock);
        host_save_file(name, data, size);
        pthread_mutex_lock(&lock);
        writing = 0;
    }
    pthread_mutex_unlock(&lock);
    free(bytes);
    return NULL;
}

static void save_later(const char *path, const void *data, uint32_t size)
{
    int i, free_slot = -1;

    pthread_mutex_lock(&lock);
    for (i = 0; i < SLOTS && strcmp(slot[i].name, path) != 0; i++) {
        if (slot[i].name[0] == 0 && free_slot < 0) {
            free_slot = i;
        }
    }
    if (i == SLOTS) {
        i = free_slot;
    }
    if (i < 0 || strlen(path) >= sizeof slot[0].name) {
        pthread_mutex_unlock(&lock);
        host_save_file(path, data, size); /* (no slot: written here) */
        return;
    }
    strcpy(slot[i].name, path);
    slot[i].data = data;
    slot[i].size = size;
    if (size <= COPY_MOST) {
        char *copy = slot[i].copy != NULL ? slot[i].copy : malloc(COPY_MOST);

        slot[i].copy = copy;
        if (copy != NULL) {
            memcpy(copy, data, size);
            slot[i].data = copy;
        }
    } else {
        free(slot[i].copy);
        slot[i].copy = NULL;
    }
    slot[i].due = 1;
    pthread_cond_signal(&wake);
    pthread_mutex_unlock(&lock);
}

void mister_save_start(void)
{
    if (started || pthread_create(&writer_thread, NULL, writer, NULL) != 0) {
        return;
    }
    started = 1;
    host_save_hook = save_later;
    atexit(mister_save_flush);
}

void mister_save_wait(void)
{
    int i, due = started;

    pthread_mutex_lock(&lock);
    while (due) {
        due = writing;
        for (i = 0; i < SLOTS; i++) {
            due |= slot[i].due;
        }
        if (due) {
            pthread_cond_wait(&idle, &lock);
        }
    }
    pthread_mutex_unlock(&lock);
}

void mister_save_flush(void)
{
    if (!started) {
        return;
    }
    started = 0;
    host_save_hook = NULL; /* (saves from here on are written where they're asked for) */
    pthread_mutex_lock(&lock);
    quitting = 1;
    pthread_cond_signal(&wake);
    pthread_mutex_unlock(&lock);
    pthread_join(writer_thread, NULL);
}
