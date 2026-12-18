/* The C library's NULL and offsetof. */
#ifndef STDDEF_H
#define STDDEF_H

#define NULL 0

#define offsetof(type, member) ((unsigned int)&((type *)0)->member)

#endif
