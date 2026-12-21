/* mcard.c  The PS2 memory card: an image of its flash as PCSX2 keeps one (.ps2), 512-byte pages each followed by 16
   bytes holding the Hamming codes of its four 128-byte quarters (an image without them is taken too, and written
   back as it came). The file system is the console's: a superblock, a FAT reached through an indirect list,
   clusters of two pages, and directories of 512-byte entries whose count is in their parent's entry (the root's in
   its own "."). A card made here is laid out as the console's format makes an 8 MB one, so the console, PCSX2 and
   other tools read it; one from them is read as it is. Every call finishes at once. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "mcard.h"
#include "state.h"

#define PAGE 512
#define SPARE 16
#define CLUSTER 1024 /* two pages */
#define EPC (CLUSTER / 4) /* FAT entries a cluster */
#define CARD_PAGES 16384 /* 8 MB */
#define PAGES_PER_BLOCK 16
#define FAT_FREE 0x7FFFFFFFu
#define FAT_END 0xFFFFFFFFu
#define FAT_USED 0x80000000u
#define FD_MAX 8
#define SAVE_DELAY 30 /* vertical blanks */

/* an entry's mode bits */
#define DF_READ 0x0001
#define DF_WRITE 0x0002
#define DF_EXECUTE 0x0004
#define DF_FILE 0x0010
#define DF_DIR 0x0020
#define DF_0080 0x0080
#define DF_0400 0x0400
#define DF_HIDDEN 0x2000
#define DF_EXISTS 0x8000
#define MODE_DIR (DF_EXISTS | DF_0400 | DF_DIR | DF_EXECUTE | DF_WRITE | DF_READ) /* 0x8427 */
#define MODE_FILE (DF_EXISTS | DF_0400 | DF_0080 | DF_FILE | DF_EXECUTE | DF_WRITE | DF_READ) /* 0x8497 */

static const char MAGIC[] = "Sony PS2 Memory Card Format ";

static uint8_t *img;
static uint32_t img_size, stride; /* stride: a page's bytes in the image, 528 with the codes */
static uint32_t pages;
static int present, keep, told, dirty, quiet;
static char path[1100];

/* the superblock's */
static int formatted;
static uint32_t clusters, alloc_off, alloc_end, root, ifc[32];

/* a directory: its entries' first cluster (from alloc_off) and count, and the entry holding the count */
typedef struct {
    uint32_t first, count;
    uint32_t count_first, count_index;
} DIR;

typedef struct {
    uint16_t mode;
    uint32_t length;
    uint8_t created[8];
    uint32_t cluster;
    uint32_t dir_entry;
    uint8_t modified[8];
    uint32_t attr;
    char name[33];
} ENT;

static struct {
    int used, wrote, mode;
    DIR dir;        /* where its entry is */
    uint32_t index;
    uint32_t first; /* its first cluster, FAT_END while empty */
    uint32_t length, pos;
} fds[FD_MAX];

static struct {
    DIR dir;
    uint32_t next;
    char pat[33];
    int open;
} listing;

static uint32_t get32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* the Hamming code of 128 bytes, as the card manager checks it */
static void ecc128(const uint8_t *d, uint8_t out[3])
{
    static const uint8_t masks[7] = { 0x55, 0x33, 0x0F, 0x00, 0xAA, 0xCC, 0xF0 };
    int cp = 0x77, lp0 = 0x7F, lp1 = 0x7F, i, k;

    for (i = 0; i < 128; i++) {
        int b = d[i], col = 0;

        for (k = 0; k < 7; k++) {
            col |= __builtin_parity(b & masks[k]) << k;
        }
        cp ^= col;
        if (__builtin_parity(b)) {
            lp0 ^= ~i;
            lp1 ^= i;
        }
    }
    out[0] = (uint8_t)cp;
    out[1] = (uint8_t)(lp0 & 0x7F);
    out[2] = (uint8_t)lp1;
}

static uint8_t *page(uint32_t n)
{
    return img + n * stride;
}

static void page_done(uint32_t n)
{
    if (stride != PAGE) {
        uint8_t *p = page(n);
        int q;

        for (q = 0; q < 4; q++) {
            ecc128(p + q * 128, p + PAGE + q * 3);
        }
        memset(p + PAGE + 12, 0, 4);
    }
    dirty = 1;
    quiet = 0;
}

/* bytes of cluster c (from the card's start) */
static void cl_read(uint32_t c, uint32_t off, void *dst, uint32_t n)
{
    uint8_t *d = dst;

    while (n > 0) {
        uint32_t pg = c * 2 + off / PAGE, at = off % PAGE, take = PAGE - at < n ? PAGE - at : n;

        if (pg >= pages) {
            memset(d, 0xFF, take);
        } else {
            memcpy(d, page(pg) + at, take);
        }
        d += take;
        off += take;
        n -= take;
    }
}

static void cl_write(uint32_t c, uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;

    while (n > 0) {
        uint32_t pg = c * 2 + off / PAGE, at = off % PAGE, take = PAGE - at < n ? PAGE - at : n;

        if (pg < pages) {
            memcpy(page(pg) + at, s, take);
            page_done(pg);
        }
        s += take;
        off += take;
        n -= take;
    }
}

static uint32_t cl_word(uint32_t c, uint32_t w)
{
    uint8_t b[4];

    cl_read(c, w * 4, b, 4);
    return get32(b);
}

static uint32_t fat_get(uint32_t n)
{
    uint32_t fc = cl_word(ifc[n / EPC / EPC % 32], n / EPC % EPC);

    return cl_word(fc, n % EPC);
}

static void fat_set(uint32_t n, uint32_t v)
{
    uint32_t fc = cl_word(ifc[n / EPC / EPC % 32], n / EPC % EPC);
    uint8_t b[4];

    put32(b, v);
    cl_write(fc, (n % EPC) * 4, b, 4);
}

/* a free cluster taken as a chain's end, or FAT_END */
static uint32_t alloc_cluster(void)
{
    uint32_t n;

    for (n = 0; n < alloc_end; n++) {
        if (!(fat_get(n) & FAT_USED)) {
            static const uint8_t blank[CLUSTER] = { 0 };

            fat_set(n, FAT_END);
            cl_write(alloc_off + n, 0, blank, CLUSTER);
            return n;
        }
    }
    return FAT_END;
}

static void free_chain(uint32_t n)
{
    uint32_t steps = 0;

    while (n < alloc_end && steps++ <= alloc_end) {
        uint32_t e = fat_get(n);

        fat_set(n, FAT_FREE);
        if (e == FAT_END || !(e & FAT_USED)) {
            break;
        }
        n = e & ~FAT_USED;
    }
}

/* the k-th cluster of the chain from first, or FAT_END past its end */
static uint32_t chain_at(uint32_t first, uint32_t k)
{
    uint32_t n = first;

    while (k-- > 0) {
        uint32_t e;

        if (n >= alloc_end) {
            return FAT_END;
        }
        e = fat_get(n);
        if (e == FAT_END || !(e & FAT_USED)) {
            return FAT_END;
        }
        n = e & ~FAT_USED;
    }
    return n < alloc_end ? n : FAT_END;
}

static void now(uint8_t t[8])
{
    HOST_DATE d;

    host_date(&d);
    t[0] = 0;
    t[1] = (uint8_t)d.second;
    t[2] = (uint8_t)d.minute;
    t[3] = (uint8_t)d.hour;
    t[4] = (uint8_t)d.day;
    t[5] = (uint8_t)d.month;
    t[6] = (uint8_t)d.year;
    t[7] = (uint8_t)(d.year >> 8);
}

/* entry i of a directory starting at first: its cluster, or FAT_END */
static uint32_t ent_cluster(uint32_t first, uint32_t i)
{
    uint32_t n = chain_at(first, i / 2);

    return n == FAT_END ? FAT_END : alloc_off + n;
}

static int ent_read(uint32_t first, uint32_t i, ENT *e)
{
    uint8_t b[PAGE];
    uint32_t c = ent_cluster(first, i);

    memset(e, 0, sizeof *e);
    if (c == FAT_END) {
        return -1;
    }
    cl_read(c, (i % 2) * PAGE, b, PAGE);
    e->mode = (uint16_t)(b[0] | b[1] << 8);
    e->length = get32(b + 4);
    memcpy(e->created, b + 8, 8);
    e->cluster = get32(b + 0x10);
    e->dir_entry = get32(b + 0x14);
    memcpy(e->modified, b + 0x18, 8);
    e->attr = get32(b + 0x20);
    memcpy(e->name, b + 0x40, 32);
    e->name[32] = 0;
    return 0;
}

/* whole: the entry's other bytes cleared (a new one), else kept */
static void ent_write(uint32_t first, uint32_t i, const ENT *e, int whole)
{
    uint8_t b[PAGE];
    uint32_t c = ent_cluster(first, i);

    if (c == FAT_END) {
        return;
    }
    if (whole) {
        memset(b, 0, sizeof b);
    } else {
        cl_read(c, (i % 2) * PAGE, b, PAGE);
    }
    b[0] = (uint8_t)e->mode;
    b[1] = (uint8_t)(e->mode >> 8);
    put32(b + 4, e->length);
    memcpy(b + 8, e->created, 8);
    put32(b + 0x10, e->cluster);
    put32(b + 0x14, e->dir_entry);
    memcpy(b + 0x18, e->modified, 8);
    put32(b + 0x20, e->attr);
    memset(b + 0x40, 0, 32);
    memcpy(b + 0x40, e->name, strlen(e->name) < 32 ? strlen(e->name) : 32);
    cl_write(c, (i % 2) * PAGE, b, PAGE);
}

static void root_dir(DIR *d)
{
    ENT dot;

    ent_read(root, 0, &dot);
    d->first = root;
    d->count = dot.length;
    d->count_first = root;
    d->count_index = 0;
}

/* the next component of *p into name: 0 at the end */
static int component(const char **p, char name[33])
{
    const char *s = *p;
    size_t n = 0;

    while (*s == '/') {
        s++;
    }
    if (*s == 0) {
        return 0;
    }
    while (s[n] != 0 && s[n] != '/') {
        n++;
    }
    if (n > 32) {
        n = 32;
    }
    memcpy(name, s, n);
    name[n] = 0;
    s += n;
    while (*s != 0 && *s != '/') {
        s++;
    }
    *p = s;
    return 1;
}

static int find(const DIR *d, const char *name, ENT *e)
{
    uint32_t i;

    for (i = 0; i < d->count; i++) {
        if (ent_read(d->first, i, e) == 0 && (e->mode & DF_EXISTS) && strcmp(e->name, name) == 0) {
            return (int)i;
        }
    }
    return -1;
}

/* path's directory into *d and its last component into last: 0, or MCARD_NO_ENTRY if a directory on the way isn't
   there */
static int walk(const char *name, DIR *d, char last[33])
{
    char part[33];
    const char *p = name;

    root_dir(d);
    last[0] = 0;
    while (component(&p, part)) {
        const char *rest = p;
        char more[33];
        ENT e;
        int i;

        if (!component(&rest, more)) {
            strcpy(last, part);
            return 0;
        }
        i = find(d, part, &e);
        if (i < 0 || !(e.mode & DF_DIR)) {
            return MCARD_NO_ENTRY;
        }
        d->count_first = d->first;
        d->count_index = (uint32_t)i;
        d->first = e.cluster;
        d->count = e.length;
    }
    return 0;
}

static void set_count(DIR *d, uint32_t count)
{
    ENT e;

    ent_read(d->count_first, d->count_index, &e);
    e.length = count;
    ent_write(d->count_first, d->count_index, &e, 0);
    d->count = count;
}

/* a slot for a new entry: a deleted one's, or one more at the end (a cluster added for each two): its index, or -1
   when the card is full */
static int new_slot(DIR *d)
{
    uint32_t i;
    ENT e;

    for (i = 0; i < d->count; i++) {
        if (ent_read(d->first, i, &e) == 0 && !(e.mode & DF_EXISTS)) {
            return (int)i;
        }
    }
    if (i % 2 == 0) {
        uint32_t last = chain_at(d->first, i / 2 - 1), n = alloc_cluster();

        if (n == FAT_END || last == FAT_END) {
            if (n != FAT_END) {
                fat_set(n, FAT_FREE);
            }
            return -1;
        }
        fat_set(last, FAT_USED | n);
    }
    set_count(d, i + 1);
    return (int)i;
}

static int card_ready(void)
{
    if (!present) {
        return MCARD_NO_CARD;
    }
    return formatted ? MCARD_OK : MCARD_NO_FORMAT;
}

static int read_superblock(void)
{
    uint8_t sb[0x154];
    int i;

    formatted = 0;
    if (img == NULL || pages < 2) {
        return 0;
    }
    cl_read(0, 0, sb, sizeof sb);
    if (memcmp(sb, MAGIC, sizeof MAGIC - 1) != 0 || (sb[0x28] | sb[0x29] << 8) != PAGE ||
        (sb[0x2A] | sb[0x2B] << 8) != 2) {
        return 0;
    }
    clusters = get32(sb + 0x30);
    alloc_off = get32(sb + 0x34);
    alloc_end = get32(sb + 0x38);
    root = get32(sb + 0x3C);
    for (i = 0; i < 32; i++) {
        ifc[i] = get32(sb + 0x50 + i * 4);
    }
    if (clusters * 2 > pages || alloc_off + alloc_end > clusters || root >= alloc_end) {
        return 0;
    }
    formatted = 1;
    return 1;
}

/* the console's format for a card of the image's pages */
static void format_image(void)
{
    uint32_t blocks = pages / PAGES_PER_BLOCK, fat_clusters, c, n;
    uint8_t buf[CLUSTER];
    ENT e;
    int i;

    memset(img, 0xFF, img_size);
    clusters = pages / 2;
    fat_clusters = (clusters + EPC - 1) / EPC;
    alloc_off = 9 + fat_clusters;
    alloc_end = clusters - alloc_off - 2 * (PAGES_PER_BLOCK / 2);
    root = 0;
    memset(ifc, 0, sizeof ifc);
    ifc[0] = 8;
    /* the superblock */
    memset(buf, 0, sizeof buf);
    memcpy(buf, MAGIC, sizeof MAGIC - 1);
    memcpy(buf + 0x1C, "1.2.0.0", 7);
    buf[0x28] = PAGE & 0xFF;
    buf[0x29] = PAGE >> 8;
    buf[0x2A] = 2;
    buf[0x2C] = PAGES_PER_BLOCK;
    buf[0x2E] = 0x00;
    buf[0x2F] = 0xFF;
    put32(buf + 0x30, clusters);
    put32(buf + 0x34, alloc_off);
    put32(buf + 0x38, alloc_end);
    put32(buf + 0x3C, root);
    put32(buf + 0x40, blocks - 1);
    put32(buf + 0x44, blocks - 2);
    put32(buf + 0x50, ifc[0]);
    memset(buf + 0xD0, 0xFF, 0x80);
    buf[0x150] = 2;
    buf[0x151] = 0x2B;
    cl_write(0, 0, buf, CLUSTER);
    /* the indirect list, then the FAT: the allocatable clusters free, the rest ends */
    memset(buf, 0xFF, sizeof buf);
    for (c = 0; c < fat_clusters; c++) {
        put32(buf + c * 4, 9 + c);
    }
    cl_write(8, 0, buf, CLUSTER);
    for (c = 0; c < fat_clusters; c++) {
        for (i = 0; i < EPC; i++) {
            n = c * EPC + (uint32_t)i;
            put32(buf + i * 4, n < alloc_end ? FAT_FREE : FAT_END);
        }
        cl_write(9 + c, 0, buf, CLUSTER);
    }
    formatted = 1;
    /* the root: "." and a hidden ".." */
    fat_set(root, FAT_END);
    memset(&e, 0, sizeof e);
    e.mode = MODE_DIR;
    e.length = 2;
    now(e.created);
    memcpy(e.modified, e.created, 8);
    strcpy(e.name, ".");
    ent_write(root, 0, &e, 1);
    e.mode = DF_EXISTS | DF_HIDDEN | DF_0400 | DF_DIR | DF_EXECUTE | DF_WRITE;
    e.length = 0;
    strcpy(e.name, "..");
    ent_write(root, 1, &e, 1);
}

static void reset_handles(void)
{
    memset(fds, 0, sizeof fds);
    memset(&listing, 0, sizeof listing);
}

static void save_now(void)
{
    if (keep && dirty) {
        host_save(path, img, img_size);
    }
    dirty = 0;
}

void mcard_vsync(void)
{
    if (dirty && ++quiet >= SAVE_DELAY) {
        save_now();
        quiet = 0;
    }
}

void mcard_flush(void)
{
    save_now();
}

/* bytes as a card image: their page stride, or 0 */
static uint32_t image_stride(uint32_t size)
{
    if (size >= PAGE * 2 && size % (PAGE + SPARE) == 0 && size / (PAGE + SPARE) % PAGES_PER_BLOCK == 0) {
        return PAGE + SPARE;
    }
    if (size >= PAGE * 2 && size % PAGE == 0 && size / PAGE % PAGES_PER_BLOCK == 0) {
        return PAGE;
    }
    return 0;
}

static uint8_t *read_file(const char *name, uint32_t *size)
{
    FILE *f = fopen(name, "rb");
    uint8_t *d = NULL;
    long n;

    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) > 0 && n <= 0x8000000 && fseek(f, 0, SEEK_SET) == 0) {
        d = malloc((size_t)n);
        if (d != NULL && fread(d, 1, (size_t)n, f) != (size_t)n) {
            free(d);
            d = NULL;
        }
        *size = (uint32_t)n;
    }
    fclose(f);
    return d;
}

static void blank_card(void)
{
    free(img);
    stride = PAGE + SPARE;
    pages = CARD_PAGES;
    img_size = pages * stride;
    img = malloc(img_size);
    if (img == NULL) {
        host_fatal("no memory for the memory card");
    }
    format_image();
}

void mcard_load(const char *name)
{
    uint8_t *d;
    uint32_t size = 0;

    reset_handles();
    free(img);
    img = NULL;
    present = keep = dirty = told = 0;
    if (name == NULL || strlen(name) >= sizeof path) {
        return;
    }
    snprintf(path, sizeof path, "%s", name);
    present = 1;
    d = read_file(path, &size);
    if (d == NULL) {
        FILE *f = fopen(path, "rb");

        if (f != NULL) {
            fclose(f);
            host_log("memory card %s: unreadable; a blank card is used, and the file left as it is", path);
            blank_card();
            dirty = 0;
            return;
        }
        blank_card();
        keep = 1;
        host_log("memory card %s: made (8 MB, formatted)", path);
        save_now();
        return;
    }
    stride = image_stride(size);
    if (stride == 0) {
        free(d);
        host_log("memory card %s: not a card image (%u bytes); a blank card is used, and the file left as it is",
                 path, size);
        blank_card();
        dirty = 0;
        return;
    }
    img = d;
    img_size = size;
    pages = size / stride;
    keep = 1;
    read_superblock();
    host_log("memory card %s: %u KB%s, %s", path, pages / 2, stride == PAGE ? " without ECC" : "",
             formatted ? "formatted" : "not formatted");
}

int mcard_import(const char *from, const char *to)
{
    uint32_t size = 0;
    uint8_t *d = read_file(from, &size);
    int r;

    if (d == NULL || image_stride(size) == 0) {
        free(d);
        host_log("memory card import %s: not a card image", from);
        return -1;
    }
    if (memcmp(d, MAGIC, sizeof MAGIC - 1) != 0) {
        host_log("memory card import %s: an unformatted card, taken as it is", from);
    }
    r = host_save_file(to, d, size);
    free(d);
    if (r == 0) {
        host_log("memory card %s: imported from %s", to, from);
    }
    return r;
}

int mcard_present(void)
{
    return present;
}

int mcard_info(int *type, int *free_kb, int *format)
{
    uint32_t n, nfree = 0;

    *type = 0;
    *free_kb = 0;
    *format = 0;
    if (!present) {
        return MCARD_NO_CARD;
    }
    *type = 2; /* a PS2 card */
    if (!formatted) {
        told = 1;
        return MCARD_NO_FORMAT;
    }
    for (n = 0; n < alloc_end; n++) {
        if (!(fat_get(n) & FAT_USED)) {
            nfree++;
        }
    }
    *free_kb = (int)nfree;
    *format = 1;
    if (!told) {
        told = 1;
        return MCARD_CHANGED;
    }
    return MCARD_OK;
}

/* a name against a pattern of '*' and '?' */
static int match(const char *pat, const char *s)
{
    if (*pat == 0) {
        return *s == 0;
    }
    if (*pat == '*') {
        return match(pat + 1, s) || (*s != 0 && match(pat, s + 1));
    }
    return *s != 0 && (*pat == '?' || *pat == *s) && match(pat + 1, s + 1);
}

int mcard_getdir(const char *name, unsigned mode, int maxent, MCARD_DIRENT *table)
{
    int r = card_ready(), n = 0;

    if (r != MCARD_OK) {
        return r;
    }
    if (mode == 0 || !listing.open) {
        r = walk(name, &listing.dir, listing.pat);
        if (r != MCARD_OK) {
            listing.open = 0;
            return r;
        }
        listing.next = 0;
        listing.open = 1;
    }
    while (n < maxent && listing.next < listing.dir.count) {
        ENT e;

        if (ent_read(listing.dir.first, listing.next++, &e) == 0 && (e.mode & DF_EXISTS) && match(listing.pat, e.name)) {
            MCARD_DIRENT *t = &table[n++];

            memcpy(t->created, e.created, 8);
            memcpy(t->modified, e.modified, 8);
            t->size = e.length;
            t->attr = e.mode;
            memcpy(t->name, e.name, sizeof t->name);
        }
    }
    return n;
}

int mcard_open(const char *name, int mode)
{
    int r = card_ready(), fd, i;
    char last[33];
    DIR d;
    ENT e;

    if (r != MCARD_OK) {
        return r;
    }
    r = walk(name, &d, last);
    if (r != MCARD_OK || last[0] == 0) {
        return MCARD_NO_ENTRY;
    }
    for (fd = 0; fd < FD_MAX && fds[fd].used; fd++) {
    }
    if (fd == FD_MAX) {
        return MCARD_HANDLES;
    }
    i = find(&d, last, &e);
    if (i >= 0 && (e.mode & DF_DIR)) {
        return MCARD_DENIED;
    }
    if (i < 0) {
        if (!(mode & MCARD_CREAT)) {
            return MCARD_NO_ENTRY;
        }
        i = new_slot(&d);
        if (i < 0) {
            return MCARD_FULL;
        }
        memset(&e, 0, sizeof e);
        e.mode = MODE_FILE;
        e.cluster = FAT_END;
        now(e.created);
        memcpy(e.modified, e.created, 8);
        snprintf(e.name, sizeof e.name, "%s", last);
        ent_write(d.first, (uint32_t)i, &e, 1);
    } else if (mode & MCARD_TRUNC) {
        if (e.cluster != FAT_END) {
            free_chain(e.cluster);
        }
        e.cluster = FAT_END;
        e.length = 0;
        ent_write(d.first, (uint32_t)i, &e, 0);
    }
    memset(&fds[fd], 0, sizeof fds[fd]);
    fds[fd].used = 1;
    fds[fd].mode = mode;
    fds[fd].dir = d;
    fds[fd].index = (uint32_t)i;
    fds[fd].first = e.cluster;
    fds[fd].length = e.length;
    return fd;
}

static int fd_ok(int fd)
{
    return present && fd >= 0 && fd < FD_MAX && fds[fd].used;
}

int mcard_close(int fd)
{
    ENT e;

    if (!fd_ok(fd)) {
        return MCARD_NO_ENTRY;
    }
    if (fds[fd].wrote && ent_read(fds[fd].dir.first, fds[fd].index, &e) == 0) {
        e.length = fds[fd].length;
        e.cluster = fds[fd].first;
        now(e.modified);
        ent_write(fds[fd].dir.first, fds[fd].index, &e, 0);
    }
    fds[fd].used = 0;
    return MCARD_OK;
}

int mcard_read(int fd, void *buf, int size)
{
    uint8_t *d = buf;
    int done = 0;

    if (!fd_ok(fd) || !(fds[fd].mode & MCARD_RDONLY)) {
        return fd_ok(fd) ? MCARD_DENIED : MCARD_NO_ENTRY;
    }
    while (done < size && fds[fd].pos < fds[fd].length) {
        uint32_t pos = fds[fd].pos, n = chain_at(fds[fd].first, pos / CLUSTER), at = pos % CLUSTER;
        uint32_t take = CLUSTER - at;

        if (n == FAT_END) {
            break;
        }
        if (take > fds[fd].length - pos) {
            take = fds[fd].length - pos;
        }
        if (take > (uint32_t)(size - done)) {
            take = (uint32_t)(size - done);
        }
        cl_read(alloc_off + n, at, d + done, take);
        done += (int)take;
        fds[fd].pos += take;
    }
    return done;
}

int mcard_write(int fd, const void *buf, int size)
{
    const uint8_t *s = buf;
    int done = 0;

    if (!fd_ok(fd) || !(fds[fd].mode & MCARD_WRONLY)) {
        return fd_ok(fd) ? MCARD_DENIED : MCARD_NO_ENTRY;
    }
    while (done < size) {
        uint32_t pos = fds[fd].pos, k = pos / CLUSTER, at = pos % CLUSTER, take = CLUSTER - at, n;

        if (take > (uint32_t)(size - done)) {
            take = (uint32_t)(size - done);
        }
        if (fds[fd].first == FAT_END) {
            n = alloc_cluster();
            if (n == FAT_END) {
                break;
            }
            fds[fd].first = n;
        } else {
            n = chain_at(fds[fd].first, k);
            if (n == FAT_END) {
                uint32_t last = chain_at(fds[fd].first, k - 1);

                n = alloc_cluster();
                if (n == FAT_END || last == FAT_END) {
                    break;
                }
                fat_set(last, FAT_USED | n);
            }
        }
        cl_write(alloc_off + n, at, s + done, take);
        done += (int)take;
        fds[fd].pos += take;
        if (fds[fd].pos > fds[fd].length) {
            fds[fd].length = fds[fd].pos;
        }
        fds[fd].wrote = 1;
    }
    if (done == 0 && size > 0) {
        return MCARD_FULL;
    }
    return done;
}

int mcard_mkdir(const char *name)
{
    int r = card_ready(), i;
    char last[33];
    uint32_t n;
    DIR d;
    ENT e;

    if (r != MCARD_OK) {
        return r;
    }
    r = walk(name, &d, last);
    if (r != MCARD_OK || last[0] == 0) {
        return MCARD_NO_ENTRY;
    }
    if (find(&d, last, &e) >= 0) {
        return MCARD_NO_ENTRY; /* there already (libmc's answer) */
    }
    n = alloc_cluster();
    if (n == FAT_END) {
        return MCARD_FULL;
    }
    i = new_slot(&d);
    if (i < 0) {
        fat_set(n, FAT_FREE);
        return MCARD_FULL;
    }
    /* its "." (its place in its parent) and "..", the count kept in the parent's entry */
    memset(&e, 0, sizeof e);
    e.mode = MODE_DIR;
    now(e.created);
    memcpy(e.modified, e.created, 8);
    e.dir_entry = (uint32_t)i;
    strcpy(e.name, ".");
    ent_write(n, 0, &e, 1);
    e.dir_entry = 0;
    strcpy(e.name, "..");
    ent_write(n, 1, &e, 1);
    e.length = 2;
    e.cluster = n;
    snprintf(e.name, sizeof e.name, "%s", last);
    ent_write(d.first, (uint32_t)i, &e, 1);
    return MCARD_OK;
}

int mcard_delete(const char *name)
{
    int r = card_ready(), i, fd;
    char last[33];
    DIR d;
    ENT e;

    if (r != MCARD_OK) {
        return r;
    }
    r = walk(name, &d, last);
    if (r != MCARD_OK || last[0] == 0 || (i = find(&d, last, &e)) < 0) {
        return MCARD_NO_ENTRY;
    }
    for (fd = 0; fd < FD_MAX; fd++) {
        if (fds[fd].used && fds[fd].dir.first == d.first && fds[fd].index == (uint32_t)i) {
            return MCARD_DENIED;
        }
    }
    if (e.mode & DF_DIR) {
        uint32_t k;
        ENT f;

        for (k = 2; k < e.length; k++) {
            if (ent_read(e.cluster, k, &f) == 0 && (f.mode & DF_EXISTS)) {
                return MCARD_NOT_EMPTY;
            }
        }
    }
    if (e.cluster != FAT_END && e.cluster < alloc_end) {
        free_chain(e.cluster);
    }
    e.mode &= (uint16_t)~DF_EXISTS;
    ent_write(d.first, (uint32_t)i, &e, 0);
    return MCARD_OK;
}

int mcard_format(void)
{
    if (!present) {
        return MCARD_NO_CARD;
    }
    reset_handles();
    format_image();
    dirty = 1;
    return MCARD_OK;
}

int mcard_unformat(void)
{
    if (!present) {
        return MCARD_NO_CARD;
    }
    reset_handles();
    memset(img, 0xFF, img_size);
    formatted = 0;
    dirty = 1;
    return MCARD_OK;
}

/* the state's card: what the game sees change (its first info, the open files, a listing). The contents change only
   by the game's writes, which netplay keeps off, with the same card on both sides; the write-back to the file is the
   host's and stays out */
void mcard_state(void)
{
    state_add(&told, sizeof told, "card told");
    state_add(fds, sizeof fds, "card files");
    state_add(&listing, sizeof listing, "card listing");
}
