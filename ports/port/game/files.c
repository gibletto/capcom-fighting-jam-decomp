/*
 * files.c  The user's copy: the disc's (or the arcade DVD's) files from an ISO image (2048- or 2352-byte
 * sectors), a CHD of one (MAME's arcade DVD, a hard disk's CHD of 512-byte units, or a DVD's: the image's bytes in
 * order, through libchdr), or a folder; and the security card's from MAME's zip (its pages file, a PS2 memory
 * card's file system). docs/DATA.md has the plan.
 */

#define _FILE_OFFSET_BITS 64 /* a DVD's image passes 2 GB */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "host.h"
#include "prof.h"
#include "state.h"
#include "libchdr/chd.h"

#ifdef PSP
#include <pspiofilemgr.h>
#endif

#define MAX_FILES 64
#define MAX_OPEN 16

typedef struct {
    char path[64];   /* upper case, '/' between folders, no version */
    uint32_t lba;
    uint32_t size;
} DISC_FILE;

static int have_image;         /* an image (in a file or a CHD), else a folder */
#ifdef PSP
/* newlib's file offsets are 32 bits there: the image's file is read through the kernel's 64-bit ones */
static SceUID image_fd = -1;
#endif
static uint32_t sector_size;   /* 2048, or 2352 (the data at 16) */

/* the image open to one reader: the game's, and the background's of its own (disc_hold_run) */
#define HUNKS 32
typedef struct {
    FILE *file;                /* the image's file, or NULL */
    chd_file *chd;             /* or its CHD, and the hunks last decompressed, by number modulo HUNKS */
    uint8_t *hunks;
    uint32_t hunk_held[HUNKS];
} IMAGE;

static IMAGE image;
static uint32_t hunk_bytes;
static char image_path[600];
static char folder[512];
static DISC_FILE disc_files[MAX_FILES];
static int disc_count;

/* a folder's files, opened once and kept open: the open files are in the state, and a load may go back to before
   a close (or an open), so they name a folder's file by its place here, never by its FILE */
static struct {
    char path[600];
#ifdef PSP
    SceUID fd; /* (read through the kernel, as the image is: newlib's FILE costs a copy and a refill a seek) */
#else
    FILE *f;
#endif
    uint32_t size;
} folder_files[MAX_FILES];
static int folder_count;

static struct {
    int used;
    int kept;                  /* a folder's file: its place in folder_files, or -1 */
    const DISC_FILE *file;     /* an image's */
    uint32_t size;
} opened[MAX_OPEN];

static uint8_t *card;          /* the security card's pages (8 MB), or NULL */
static char card_path[512];    /* its zip, to read it again after files_card_done */

/* a path as the table keeps it: upper case, '/', no leading '/', no ";1" */
static void canon(char *out, size_t n, const char *in)
{
    size_t i = 0;

    while (*in == '\\' || *in == '/') {
        in++;
    }
    if (!strncmp(in, "cdrom0:", 7)) {
        in += 7;
        while (*in == '\\' || *in == '/') {
            in++;
        }
    }
    for (; *in && *in != ';' && i + 1 < n; in++) {
        out[i++] = *in == '\\' ? '/' : (char)toupper((unsigned char)*in);
    }
    out[i] = 0;
}

/* n bytes of the image from at: 1 when all are there */
static int image_read(IMAGE *im, uint64_t at, uint8_t *buf, uint32_t n)
{
    if (im->chd == NULL) {
#ifdef PSP
        /* (PPSSPP takes an absolute offset past 2 GB as a negative one: those are reached in two steps) */
        if (at < 0x80000000u ? sceIoLseek(image_fd, (SceOff)at, PSP_SEEK_SET) != (SceOff)at
                             : sceIoLseek(image_fd, 0x40000000, PSP_SEEK_SET) != 0x40000000 ||
                                   sceIoLseek(image_fd, (SceOff)(at - 0x40000000), PSP_SEEK_CUR) != (SceOff)at) {
            return 0;
        }
        return sceIoRead(image_fd, buf, n) == (int)n;
#else
        if (im == &image) {
            state_touch(buf, n); /* (a read into a page the undo log holds read-only would fail) */
        }
        return fseeko(im->file, (off_t)at, SEEK_SET) == 0 && fread(buf, 1, n, im->file) == n;
#endif
    }
    while (n > 0) {
        uint32_t k = (uint32_t)(at / hunk_bytes), in = (uint32_t)(at % hunk_bytes);
        uint32_t m = hunk_bytes - in < n ? hunk_bytes - in : n;
        uint8_t *h = im->hunks + (size_t)(k % HUNKS) * hunk_bytes;

        if (im->hunk_held[k % HUNKS] != k + 1) {
            chd_error e = chd_read(im->chd, k, h);

            if (e != CHDERR_NONE) {
                im->hunk_held[k % HUNKS] = 0;
                host_log("the CHD's hunk %u: %s", k, chd_error_string(e));
                return 0;
            }
            im->hunk_held[k % HUNKS] = k + 1;
        }
        memcpy(buf, h + in, m);
        buf += m, at += m, n -= m;
    }
    return 1;
}

static int read_sector(IMAGE *im, uint32_t lba, uint8_t *buf)
{
    return image_read(im, (uint64_t)lba * sector_size + (sector_size == 2352 ? 16 : 0), buf, 2048);
}

/* the CHD has a piece of metadata tagged so */
static int chd_meta(chd_file *chd, uint32_t tag)
{
    char text[256];
    uint32_t len, got;
    uint8_t flags;

    return chd_get_metadata(chd, tag, 0, text, sizeof text, &len, &got, &flags) == CHDERR_NONE;
}

/* path's CHD, if it is one: a DVD's or a hard disk's (MAME's arcade DVD), whose hunks hold the image's bytes in
   order. 0 for another file; -1 for a CHD that can't be read so */
static int open_chd(IMAGE *im, const char *path)
{
    chd_file *chd;
    const chd_header *h;
    chd_error e;
    FILE *f = fopen(path, "rb");
    char magic[8];

    if (f == NULL) {
        return 0;
    }
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, "MComprHD", 8) != 0) {
        fclose(f);
        return 0;
    }
    fclose(f);
    e = chd_open(path, CHD_OPEN_READ, NULL, &chd);
    if (e != CHDERR_NONE) {
        host_log("%s: a CHD that can't be read (%s)", path, chd_error_string(e));
        return -1;
    }
    h = chd_get_header(chd);
    if (chd_meta(chd, CDROM_TRACK_METADATA_TAG) || chd_meta(chd, CDROM_TRACK_METADATA2_TAG) ||
        chd_meta(chd, CDROM_OLD_METADATA_TAG) || h->hunkbytes == 0 || h->hunkbytes > (1u << 20)) {
        host_log("%s: a CD's CHD (or of %u-byte hunks); a DVD's or a hard disk's is read", path, h->hunkbytes);
        chd_close(chd);
        return -1;
    }
    hunk_bytes = h->hunkbytes;
    im->hunks = malloc((size_t)hunk_bytes * HUNKS);
    if (im->hunks == NULL) {
        chd_close(chd);
        return -1;
    }
    im->chd = chd;
    memset(im->hunk_held, 0, sizeof im->hunk_held);
    if (im != &image) {
        return 1;
    }
    host_log("%s: a CHD of %u-byte hunks, %llu bytes", path, hunk_bytes, (unsigned long long)h->logicalbytes);
    return 1;
}

static void walk(uint32_t lba, uint32_t size, const char *path, int depth)
{
    uint8_t sec[2048];
    uint32_t done;

    for (done = 0; done < size; done += 2048) {
        uint32_t i = 0;

        if (!read_sector(&image, lba + done / 2048, sec)) {
            return;
        }
        while (i < 2048 && sec[i] != 0) {
            const uint8_t *rec = sec + i;
            uint32_t elba = rec[2] | rec[3] << 8 | rec[4] << 16 | (uint32_t)rec[5] << 24;
            uint32_t esize = rec[10] | rec[11] << 8 | rec[12] << 16 | (uint32_t)rec[13] << 24;
            int nl = rec[32];
            char name[64];
            char full[64];

            i += rec[0];
            if (nl == 1 && (rec[33] == 0 || rec[33] == 1)) {
                continue;
            }
            memcpy(name, rec + 33, nl < 63 ? nl : 63);
            name[nl < 63 ? nl : 63] = 0;
            snprintf(full, sizeof full, "%s%s", path, name);
            if (rec[25] & 2) {
                char sub[72];

                if (depth < 4) {
                    snprintf(sub, sizeof sub, "%s/", full);
                    walk(elba, esize, sub, depth + 1);
                }
            } else if (disc_count < MAX_FILES) {
                DISC_FILE *f = &disc_files[disc_count++];

                canon(f->path, sizeof f->path, full);
                f->lba = elba;
                f->size = esize;
            }
        }
    }
}

static int open_image(const char *path)
{
    uint8_t pvd[2048];

    int c = open_chd(&image, path);

    if (c < 0) {
        return 0;
    }
#ifdef PSP
    if (c == 0 && (image_fd = sceIoOpen(path, PSP_O_RDONLY, 0)) < 0) {
        return 0;
    }
#else
    if (c == 0 && (image.file = fopen(path, "rb")) == NULL) {
        return 0;
    }
#endif
    have_image = 1;
    snprintf(image_path, sizeof image_path, "%s", path);
    for (sector_size = 2048; sector_size <= 2352; sector_size += 304) {
        if (read_sector(&image, 16, pvd) && !memcmp(pvd + 1, "CD001", 5)) {
            const uint8_t *root = pvd + 156;

            walk(root[2] | root[3] << 8 | root[4] << 16 | (uint32_t)root[5] << 24,
                 root[10] | root[11] << 8 | root[12] << 16 | (uint32_t)root[13] << 24, "", 0);
            host_log("%s: an ISO image of %u-byte sectors, %d files", path, sector_size, disc_count);
            return 1;
        }
    }
    host_log("%s: no ISO 9660 volume in it", path);
    return 0;
}

int disc_open(const char *path)
{
    char want[64];
    int h;

    canon(want, sizeof want, path);
    for (h = 0; h < MAX_OPEN && opened[h].used; h++) {
    }
    if (h == MAX_OPEN) {
        host_log("disc_open %s: too many files open", path);
        return -1;
    }
    if (have_image) {
        int i;

        for (i = 0; i < disc_count; i++) {
            if (!strcmp(disc_files[i].path, want)) {
                opened[h].used = 1;
                opened[h].kept = -1;
                opened[h].file = &disc_files[i];
                opened[h].size = disc_files[i].size;
                return h;
            }
        }
        return -1;
    } else {
        char full[600];
        struct stat st;
#ifndef PSP
        FILE *f;
#endif
        char *p;
        int k;

        /* the folder's names as the disc has them (upper case), then as given in lower case */
        snprintf(full, sizeof full, "%s/%s", folder, want);
        for (k = 0; k < folder_count; k++) {
            if (!strcmp(folder_files[k].path, full)) {
                opened[h].used = 1;
                opened[h].kept = k;
                opened[h].file = NULL;
                opened[h].size = folder_files[k].size;
                return h;
            }
        }
#ifdef PSP
        SceUID fd = sceIoOpen(full, PSP_O_RDONLY, 0);

        if (fd < 0) {
            for (p = full + strlen(folder) + 1; *p; p++) {
                *p = (char)tolower((unsigned char)*p);
            }
            fd = sceIoOpen(full, PSP_O_RDONLY, 0);
        }
        if (fd < 0 || stat(full, &st) != 0 || folder_count == MAX_FILES) {
            if (fd >= 0) {
                sceIoClose(fd);
            }
            return -1;
        }
#else
        f = fopen(full, "rb");
        if (f == NULL) {
            for (p = full + strlen(folder) + 1; *p; p++) {
                *p = (char)tolower((unsigned char)*p);
            }
            f = fopen(full, "rb");
        }
        if (f == NULL || stat(full, &st) != 0 || folder_count == MAX_FILES) {
            if (f != NULL) {
                fclose(f);
            }
            return -1;
        }
#endif
        snprintf(folder_files[folder_count].path, sizeof folder_files[folder_count].path, "%s/%s", folder, want);
#ifdef PSP
        folder_files[folder_count].fd = fd;
#else
        folder_files[folder_count].f = f;
#endif
        folder_files[folder_count].size = (uint32_t)st.st_size;
        opened[h].used = 1;
        opened[h].kept = folder_count++;
        opened[h].file = NULL;
        opened[h].size = (uint32_t)st.st_size;
        return h;
    }
}

uint32_t disc_size(int h)
{
    return h >= 0 && h < MAX_OPEN && opened[h].used ? opened[h].size : 0;
}

/* size bytes of the image's file f from offset: those read */
static uint32_t image_file_read(IMAGE *im, const DISC_FILE *f, uint32_t offset, uint8_t *dst, uint32_t size)
{
    uint32_t done = 0;

    if (sector_size == 2048) {
        return image_read(im, (uint64_t)f->lba * 2048 + offset, dst, size) ? size : 0;
    }
    while (done < size) {
        uint8_t sec[2048];
        uint32_t at = offset + done;
        uint32_t in = at % 2048;
        uint32_t n = 2048 - in < size - done ? 2048 - in : size - done;

        if (!read_sector(im, f->lba + at / 2048, sec)) {
            break;
        }
        memcpy(dst + done, sec + in, n);
        done += n;
    }
    return done;
}

/* A file held in memory, read by a thread of the front end's (disc_hold, disc_hold_run) while the game plays: the
   game's reads of what's there are copies, the rest it reads itself as without. The game sees the same bytes at the
   same frame either way */
#define HOLD_STEP (128u << 10)

static struct {
    char path[64];
    uint8_t *bytes;
    uint32_t size, steps;
    uint8_t *got;              /* each step's bytes are there (set by the thread, after them) */
    uint32_t next;             /* the step to read next: moved to where the game reads first */
    uint32_t copied, missed;   /* the game's reads (KB) */
} held;

/* offset..offset+size of the file at path copied from memory: 0 when it isn't all there */
static int hold_copy(const char *path, uint32_t offset, uint8_t *dst, uint32_t size)
{
    uint32_t k, last;

    if (held.bytes == NULL || size == 0 || strcmp(path, held.path) != 0) {
        return 0;
    }
    last = (offset + size - 1) / HOLD_STEP;
    for (k = offset / HOLD_STEP; k <= last; k++) {
        if (!__atomic_load_n(&held.got[k], __ATOMIC_ACQUIRE)) {
            __atomic_store_n(&held.next, last + 1, __ATOMIC_RELAXED); /* (what follows is likely asked for next) */
            held.missed += size >> 10;
            return 0;
        }
    }
    state_touch(dst, size); /* (one call, not a fault a page) */
    memcpy(dst, held.bytes + offset, size);
    held.copied += size >> 10;
    return 1;
}

int disc_hold(const char *path)
{
    int i;

    canon(held.path, sizeof held.path, path);
    for (i = 0; have_image && i < disc_count; i++) {
        if (!strcmp(disc_files[i].path, held.path)) {
            held.size = disc_files[i].size;
            held.steps = (held.size + HOLD_STEP - 1) / HOLD_STEP;
            held.got = calloc(held.steps, 1);
            held.bytes = held.got != NULL ? malloc(held.size) : NULL;
            return held.bytes != NULL;
        }
    }
    return 0;
}

uint32_t disc_hold_run(void)
{
    IMAGE im;
    const DISC_FILE *f = disc_files;
    uint32_t left = held.steps, k, n;
    int c;

    memset(&im, 0, sizeof im);
    while (strcmp(f->path, held.path) != 0) {
        f++;
    }
    c = open_chd(&im, image_path);
    if (c < 0 || (c == 0 && (im.file = fopen(image_path, "rb")) == NULL)) {
        return 0;
    }
    while (left > 0) {
        k = __atomic_load_n(&held.next, __ATOMIC_RELAXED) % held.steps;
        while (held.got[k]) {
            k = (k + 1) % held.steps;
        }
        __atomic_store_n(&held.next, k + 1, __ATOMIC_RELAXED);
        n = held.size - k * HOLD_STEP < HOLD_STEP ? held.size - k * HOLD_STEP : HOLD_STEP;
        if (image_file_read(&im, f, k * HOLD_STEP, held.bytes + (size_t)k * HOLD_STEP, n) != n) {
            break; /* (the game's own reads say what's wrong) */
        }
        __atomic_store_n(&held.got[k], 1, __ATOMIC_RELEASE);
        left--;
    }
    if (im.chd != NULL) {
        chd_close(im.chd);
        free(im.hunks);
    } else {
        fclose(im.file);
    }
    return held.steps - left;
}

/* the reads asked for ahead (disc_ahead), each by the file it's of, as its handle may be closed since */
#define AHEAD_BYTES (16u << 10)
enum { AHEAD_NONE, AHEAD_ASKED, AHEAD_READING, AHEAD_THERE };

static struct {
    int state;                 /* the game's thread's to change but from AHEAD_ASKED on, till it's there or failed */
    const DISC_FILE *file;
    int kept;
    uint32_t offset, size;
    uint8_t bytes[AHEAD_BYTES];
} asked[4];
static uint32_t ahead_copied, ahead_late;

void (*disc_ahead_wake)(void);

void disc_ahead(int h, uint32_t offset, uint32_t size)
{
    int k;

    if (disc_ahead_wake == NULL || h < 0 || h >= MAX_OPEN || !opened[h].used || offset >= opened[h].size) {
        return;
    }
    if (size > opened[h].size - offset) {
        size = opened[h].size - offset;
    }
    if (size > AHEAD_BYTES) {
        return;
    }
    /* (a free one, else one there that was never read: a music's that stopped) */
    for (k = 0; k < 4 && __atomic_load_n(&asked[k].state, __ATOMIC_ACQUIRE) != AHEAD_NONE; k++) {
    }
    if (k == 4) {
        for (k = 0; k < 4 && __atomic_load_n(&asked[k].state, __ATOMIC_ACQUIRE) != AHEAD_THERE; k++) {
        }
        if (k == 4) {
            return;
        }
    }
    asked[k].file = opened[h].file;
    asked[k].kept = opened[h].kept;
    asked[k].offset = offset;
    asked[k].size = size;
    __atomic_store_n(&asked[k].state, AHEAD_ASKED, __ATOMIC_RELEASE);
    disc_ahead_wake();
}

/* the game's read of open file h: copied from one asked for ahead, 0 when it isn't there */
static int ahead_copy(int h, uint32_t offset, uint8_t *dst, uint32_t size)
{
    int k, state;

    for (k = 0; k < 4; k++) {
        state = __atomic_load_n(&asked[k].state, __ATOMIC_ACQUIRE);
        if (state == AHEAD_NONE || asked[k].file != opened[h].file || asked[k].kept != opened[h].kept ||
            asked[k].offset != offset || asked[k].size != size) {
            continue;
        }
        if (state != AHEAD_THERE) {
            ahead_late++;
            continue;
        }
        state_touch(dst, size);
        memcpy(dst, asked[k].bytes, size);
        __atomic_store_n(&asked[k].state, AHEAD_NONE, __ATOMIC_RELEASE);
        ahead_copied++;
        return 1;
    }
    return 0;
}

void disc_hold_report(void)
{
    if (disc_ahead_wake != NULL) {
        host_log("disc: %u of the music's reads made ahead, %u not in time", ahead_copied, ahead_late);
    }
    if (held.bytes != NULL) {
        host_log("disc: %u KB of the game's reads from memory, %u KB from the disc before they were there", held.copied,
                 held.missed);
    }
}

#ifndef PSP
struct DISC_READER {
    IMAGE im;
    FILE *file;                /* a folder's file, and its place in folder_files */
    int kept;
};

DISC_READER *disc_reader_open(void)
{
    DISC_READER *r = calloc(1, sizeof *r);

    if (r != NULL && have_image && open_chd(&r->im, image_path) == 0) {
        r->im.file = fopen(image_path, "rb");
    }
    return r;
}

static int reader_read(DISC_READER *r, const DISC_FILE *f, int kept, uint32_t offset, void *buf, uint32_t size)
{
    if (kept >= 0) {
        if (r->file == NULL || r->kept != kept) {
            if (r->file != NULL) {
                fclose(r->file);
            }
            r->kept = kept;
            r->file = fopen(folder_files[r->kept].path, "rb");
        }
        return r->file != NULL && fseeko(r->file, (off_t)offset, SEEK_SET) == 0 ? (int)fread(buf, 1, size, r->file)
                                                                                : 0;
    }
    if (r->im.chd == NULL && r->im.file == NULL) {
        return 0;
    }
    return (int)image_file_read(&r->im, f, offset, buf, size);
}

int disc_reader_read(DISC_READER *r, int h, uint32_t offset, void *buf, uint32_t size)
{
    if (r == NULL || h < 0 || h >= MAX_OPEN || !opened[h].used || offset >= opened[h].size) {
        return 0;
    }
    if (size > opened[h].size - offset) {
        size = opened[h].size - offset;
    }
    return reader_read(r, opened[h].file, opened[h].kept, offset, buf, size);
}

void disc_ahead_run(DISC_READER *r)
{
    int k, state;

    for (k = 0; k < 4; k++) {
        state = AHEAD_ASKED;
        if (__atomic_compare_exchange_n(&asked[k].state, &state, AHEAD_READING, 0, __ATOMIC_ACQUIRE,
                                        __ATOMIC_RELAXED)) {
            state = reader_read(r, asked[k].file, asked[k].kept, asked[k].offset, asked[k].bytes, asked[k].size) ==
                            (int)asked[k].size
                        ? AHEAD_THERE
                        : AHEAD_NONE; /* (the game's own read says what's wrong) */
            __atomic_store_n(&asked[k].state, state, __ATOMIC_RELEASE);
        }
    }
}
#endif

static int read_at(int h, uint32_t offset, void *buf, uint32_t size)
{
    uint8_t *dst = buf;

    if (h < 0 || h >= MAX_OPEN || !opened[h].used || offset >= opened[h].size) {
        return 0;
    }
    if (size > opened[h].size - offset) {
        size = opened[h].size - offset;
    }
    if (disc_ahead_wake != NULL && ahead_copy(h, offset, dst, size)) {
        return (int)size;
    }
    if (opened[h].kept >= 0) {
#ifdef PSP
        SceUID fd = folder_files[opened[h].kept].fd;
        int n;

        if (sceIoLseek32(fd, (int)offset, PSP_SEEK_SET) != (int)offset) {
            return 0;
        }
        n = sceIoRead(fd, dst, size);
        return n > 0 ? n : 0;
#else
        FILE *f = folder_files[opened[h].kept].f;

        fseeko(f, (off_t)offset, SEEK_SET);
        state_touch(dst, size);
        return (int)fread(dst, 1, size, f);
#endif
    }
    if (hold_copy(opened[h].file->path, offset, dst, size)) {
        return (int)size;
    }
    return (int)image_file_read(&image, opened[h].file, offset, dst, size);
}

int disc_read(int h, uint32_t offset, void *buf, uint32_t size)
{
    int n;

    prof_in(PROF_READ);
    n = read_at(h, offset, buf, size);
    prof_out(PROF_READ);
    return n;
}

int disc_same(int a, int b)
{
    return a >= 0 && a < MAX_OPEN && b >= 0 && b < MAX_OPEN && opened[a].used && opened[b].used &&
           opened[a].file == opened[b].file && opened[a].kept == opened[b].kept;
}

void disc_close(int h)
{
    if (h >= 0 && h < MAX_OPEN && opened[h].used) {
        opened[h].used = 0; /* (a folder's file stays open: see folder_files) */
    }
}

/* the security card: MAME's zip, its pages file (the spare bytes' file isn't needed to read it) */
static int open_card(const char *zip_path)
{
    SET_ZIP *zip = set_zip_open(zip_path);
    const uint32_t size = 8u << 20;

    if (zip == NULL || !set_zip_has(zip, "jam1vera.ic002", size)) {
        host_log("%s: no jam1vera.ic002 (the security card) in it", zip_path);
        if (zip != NULL) {
            set_zip_close(zip);
        }
        return 0;
    }
    card = malloc(size);
    if (!set_zip_read(zip, "jam1vera.ic002", card, size, NULL)) {
        host_log("%s: jam1vera.ic002 can't be read", zip_path);
        set_zip_close(zip);
        free(card);
        card = NULL;
        return 0;
    }
    set_zip_close(zip);
    if (memcmp(card, "Sony PS2 Memory Card Format", 27) != 0) {
        host_log("%s: jam1vera.ic002 is not a memory card's pages", zip_path);
        return 0;
    }
    return 1;
}

static uint32_t get32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

/* the card's file system (as the decomp's tools/ps2mc.py): its clusters, the FAT through the indirect FAT */
static uint32_t card_csize(void)
{
    return (uint32_t)(card[0x28] | card[0x29] << 8) * (uint32_t)(card[0x2A] | card[0x2B] << 8);
}

static uint32_t card_fat(uint32_t n)
{
    uint32_t csize = card_csize();
    uint32_t epc = csize / 4;
    uint32_t ifc = get32(card + 0x50 + 4 * (n / epc / epc));
    uint32_t fat_cluster = get32(card + ifc * csize + 4 * ((n / epc) % epc));

    return get32(card + fat_cluster * csize + 4 * (n % epc));
}

/* length bytes of the chain from cluster first: malloc'd */
static uint8_t *card_read(uint32_t first, uint32_t length)
{
    uint32_t csize = card_csize();
    uint32_t alloc = get32(card + 0x34);
    uint32_t clusters = get32(card + 0x30);
    uint8_t *out = malloc(length + csize);
    uint32_t done = 0;
    uint32_t n = first;
    uint32_t steps = 0;

    while (done < length) {
        uint32_t e;

        if ((uint64_t)(n + alloc + 1) * csize > (8u << 20) || ++steps > clusters) {
            free(out);
            return NULL;
        }
        memcpy(out + done, card + (n + alloc) * csize, csize);
        done += csize;
        e = card_fat(n);
        if (e == 0xFFFFFFFF || !(e & 0x80000000)) {
            break;
        }
        n = e & 0x7FFFFFFF;
    }
    return out;
}

uint8_t *card_file(const char *name, uint32_t *size)
{
    uint32_t root;
    uint8_t *dir;
    uint32_t count;
    uint32_t i;

    if (card == NULL && (card_path[0] == '\0' || !open_card(card_path))) {
        return NULL;
    }
    root = get32(card + 0x3C);
    /* the root's "." entry gives the root's count of entries */
    dir = card_read(root, 512);
    if (dir == NULL) {
        return NULL;
    }
    count = get32(dir + 4);
    free(dir);
    dir = card_read(root, count * 512);
    if (dir == NULL) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *e = dir + i * 512;
        uint16_t mode = e[0] | e[1] << 8;

        if ((mode & 0x8000) && !(mode & 0x20) && !strncmp((const char *)e + 0x40, name, 32)) {
            uint32_t length = get32(e + 4);
            uint8_t *data = card_read(get32(e + 0x10), length);

            free(dir);
            if (data != NULL) {
                *size = length;
            }
            return data;
        }
    }
    free(dir);
    return NULL;
}

int files_open(const char *data, const char *card_zip)
{
    struct stat st;

    if (stat(data, &st) != 0) {
        host_log("%s: not there", data);
        return 0;
    }
    if (S_ISDIR(st.st_mode)) {
        snprintf(folder, sizeof folder, "%s", data);
        host_log("%s: the disc's files in a folder", data);
    } else if (!open_image(data)) {
        return 0;
    }
    if (card_zip != NULL && !open_card(card_zip)) {
        return 0;
    }
    if (card_zip != NULL) {
        snprintf(card_path, sizeof card_path, "%s", card_zip);
    }
    return 1;
}

void files_card_done(void)
{
    free(card);
    card = NULL;
}

void files_state(void)
{
    state_add(opened, sizeof opened, "open files");
}
