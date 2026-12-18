/* The C library's general routines (newlib's, lib/). */
#ifndef STDLIB_H
#define STDLIB_H

void *malloc(unsigned int size);
void free(void *ptr);
int abs(int n);
void exit(int status);
double atof(const char *s);
int atoi(const char *s);
long atol(const char *s);
double strtod(const char *s, char **ptr);
long strtol(const char *s, char **ptr, int base);
unsigned long strtoul(const char *s, char **ptr, int base);

/* the most bytes a multibyte character takes in the locale */
extern int __mb_cur_max;
#define MB_CUR_MAX __mb_cur_max

struct _reent;
int _mbtowc_r(struct _reent *r, int *pwc, const char *s, unsigned int n, int *state);

#endif
