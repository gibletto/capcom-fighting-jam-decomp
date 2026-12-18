/* The C library's formatted input and output the game calls. */
#ifndef STDIO_H
#define STDIO_H

#include "stdarg.h"

int printf(const char *format, ...);
int sprintf(char *s, const char *format, ...);
int vsprintf(char *s, const char *format, va_list ap);
int sscanf(const char *s, const char *format, ...);

#endif
