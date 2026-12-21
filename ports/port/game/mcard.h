/* mcard.h  The PS2 memory card in port 0 (mcard.c): a card image in PCSX2's .ps2 layout, its file system worked as
   the console's card manager does, for sce_host.c's libmc. The calls return libmc's results. */
#ifndef MCARD_H
#define MCARD_H

#include <stdint.h>

/* libmc's results */
#define MCARD_OK 0
#define MCARD_CHANGED (-1)     /* a card put in since the last look */
#define MCARD_NO_FORMAT (-2)
#define MCARD_FULL (-3)
#define MCARD_NO_ENTRY (-4)
#define MCARD_DENIED (-5)
#define MCARD_NOT_EMPTY (-6)
#define MCARD_HANDLES (-7)     /* no file handle free */
#define MCARD_NO_CARD (-10)

/* sceMcOpen's modes */
#define MCARD_RDONLY 0x0001
#define MCARD_WRONLY 0x0002
#define MCARD_RDWR 0x0003
#define MCARD_CREAT 0x0200
#define MCARD_TRUNC 0x0400

/* a directory entry as sceMcGetDir gives it (sceMcTblGetDir's fields) */
typedef struct {
    uint8_t created[8];  /* 0, second, minute, hour, day, month, year (16 bits, little-endian) */
    uint8_t modified[8];
    uint32_t size;
    uint16_t attr;       /* the entry's mode */
    char name[33];
} MCARD_DIRENT;

/* the card at path: loaded, or made (formatted, 8 MB with ECC) and written there if there's no file. A file that
   isn't a card is left as it is and a blank card is used in memory. NULL: no card. */
void mcard_load(const char *path);
/* the card image at from (PCSX2's .ps2, with or without ECC) copied over the file to, before the card is loaded:
   0, or -1 if it isn't one or can't be written */
int mcard_import(const char *from, const char *to);
int mcard_present(void);

int mcard_info(int *type, int *free_kb, int *format);
int mcard_getdir(const char *name, unsigned mode, int maxent, MCARD_DIRENT *table);
int mcard_open(const char *name, int mode);
int mcard_close(int fd);
int mcard_read(int fd, void *buf, int size);
int mcard_write(int fd, const void *buf, int size);
int mcard_mkdir(const char *name);
int mcard_delete(const char *name);
int mcard_format(void);
int mcard_unformat(void);

/* each vertical blank: the card written to its file half a second after the game last changed it */
void mcard_vsync(void);
/* written now if it's changed (the program's end) */
void mcard_flush(void);

#endif
