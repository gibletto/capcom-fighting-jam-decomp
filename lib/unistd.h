/* The system calls newlib's reentrant wrappers make (SCE's, in lib/glue), and the errno they set. */
#ifndef UNISTD_H
#define UNISTD_H

struct stat;

extern int errno;

void _exit(int status);
int open(const char *path, int flags);
int close(int fd);
int ioctl(int fd, int request, void *arg);
int fstat(int fd, struct stat *pstat);
int getpid(void);
int isatty(int fd);
int kill(int pid, int sig);
long lseek(int fd, long pos, int whence);
int read(int fd, void *buf, unsigned int cnt);
void *sbrk(unsigned int incr);
int stat(const char *path, struct stat *pstat);
int unlink(const char *path);
int write(int fd, const void *buf, unsigned int cnt);

#endif
