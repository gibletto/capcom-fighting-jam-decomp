/* ctr_save.c  The game's saves (the arcade's backup memory, the PS2 memory card) written by a thread below the
   game's priority (host_save_hook): a file written through the SD card takes 70 ms or more, the 8 MB card seconds.
   A small file's bytes are copied for the writer; the card's are written from the game's own image, since an
   original 3DS's heap has no room for a second: the card is written 30 blanks after the game's last change to it,
   and a change while it's being written makes it due again. */

#include <stdlib.h>
#include <string.h>

#include <3ds.h>

#include "ctr_save.h"
#include "host.h"

#define SLOTS 4
#define COPY_MOST (64 << 10)

static struct {
    char name[256];
    char *copy;           /* the bytes, when they're copied (COPY_MOST) */
    const void *data;     /* else the game's own */
    uint32_t size, due;
} slot[SLOTS];
static LightLock lock;
static LightEvent wake;
static Thread writer;
static volatile int quit;

static void writer_main(void *arg)
{
    static char name[256], copy[COPY_MOST];

    (void)arg;
    for (;;) {
        const void *data = NULL;
        uint32_t size = 0;
        int i;

        LightLock_Lock(&lock);
        for (i = 0; i < SLOTS && !slot[i].due; i++) {
        }
        if (i < SLOTS) {
            memcpy(name, slot[i].name, sizeof name);
            size = slot[i].size;
            if (slot[i].copy != NULL) {
                memcpy(copy, slot[i].copy, size);
                data = copy;
            } else {
                data = slot[i].data;
            }
            slot[i].due = 0;
        }
        LightLock_Unlock(&lock);
        if (i < SLOTS) {
            host_save_file(name, data, size);
        } else if (quit) {
            break;
        } else {
            LightEvent_Wait(&wake);
        }
    }
}

/* the file given to the writer, or written now when it can't take it */
static void save_later(const char *name, const void *data, uint32_t size)
{
    int i, free_at = -1;

    if (quit || strlen(name) >= sizeof slot[0].name) {
        host_save_file(name, data, size);
        return;
    }
    if (writer == NULL) {
        s32 prio = 0x30;

        LightLock_Init(&lock);
        LightEvent_Init(&wake, RESET_ONESHOT);
        svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
        writer = threadCreate(writer_main, NULL, 8 << 10, prio + 2 <= 0x3F ? prio + 2 : 0x3F, 0, false);
        if (writer == NULL) {
            quit = 1;
            host_save_file(name, data, size);
            return;
        }
    }
    LightLock_Lock(&lock);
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
    if (i >= 0 && size <= COPY_MOST && slot[i].copy == NULL) {
        slot[i].copy = malloc(COPY_MOST);
    }
    if (i >= 0) {
        strcpy(slot[i].name, name);
        if (size <= COPY_MOST && slot[i].copy != NULL) {
            memcpy(slot[i].copy, data, size);
        } else {
            free(slot[i].copy);
            slot[i].copy = NULL;
            slot[i].data = data;
        }
        slot[i].size = size;
        slot[i].due = 1;
    }
    LightLock_Unlock(&lock);
    if (i < 0) {
        host_save_file(name, data, size);
        return;
    }
    LightEvent_Signal(&wake);
}

void ctr_save_start(void)
{
    host_save_hook = save_later;
}

/* every save written and the writer stopped; later ones are written as they come */
void ctr_save_flush(void)
{
    quit = 1;
    if (writer != NULL) {
        LightEvent_Signal(&wake);
        if (R_SUCCEEDED(threadJoin(writer, 4000000000ull))) {
            threadFree(writer);
        }
        writer = NULL;
    }
}
