/* newlib's sys/errno.h: the errors its C library sets in errno, and where the running thread's errno is. */
#ifndef ERRNO_H
#define ERRNO_H

#define EIO 5     /* an I/O error */
#define ENOMEM 12 /* not enough space */
#define ERANGE 34 /* result too large */

int *__errno(void);

#endif
