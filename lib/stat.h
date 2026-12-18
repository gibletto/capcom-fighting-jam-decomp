/* newlib's sys/stat.h, with the EE's sizes from its sys/types.h (long, so off_t and time_t, is 64 bits). */
#ifndef STAT_H
#define STAT_H

struct stat {
    short st_dev;
    unsigned short st_ino;
    unsigned int st_mode;
    unsigned short st_nlink;
    unsigned short st_uid;
    unsigned short st_gid;
    short st_rdev;
    long st_size;
    long st_atime;
    long st_spare1;
    long st_mtime;
    long st_spare2;
    long st_ctime;
    long st_spare3;
    long st_blksize;
    long st_blocks;
    long st_spare4[2];
};

#define S_IFMT 0170000  /* the type of file */
#define S_IFCHR 0020000 /* character special */
#define S_IFREG 0100000 /* regular */

#endif
