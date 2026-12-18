/* newlib's ctype.h: the character classes, looked up in _ctype_ (one entry for EOF, then one for each byte). */
#ifndef CTYPE_H
#define CTYPE_H

#define _U 01   /* upper case */
#define _L 02   /* lower case */
#define _N 04   /* digit */
#define _S 010  /* white space */
#define _P 020  /* punctuation */
#define _C 040  /* control */
#define _X 0100 /* hexadecimal digit */
#define _B 0200 /* blank */

extern const char _ctype_[];

#define isalpha(c) ((_ctype_ + 1)[(unsigned)(c)] & (_U | _L))
#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & _U)
#define islower(c) ((_ctype_ + 1)[(unsigned)(c)] & _L)
#define isdigit(c) ((_ctype_ + 1)[(unsigned)(c)] & _N)
#define isxdigit(c) ((_ctype_ + 1)[(unsigned)(c)] & (_X | _N))
#define isspace(c) ((_ctype_ + 1)[(unsigned)(c)] & _S)
#define ispunct(c) ((_ctype_ + 1)[(unsigned)(c)] & _P)
#define isalnum(c) ((_ctype_ + 1)[(unsigned)(c)] & (_U | _L | _N))
#define isprint(c) ((_ctype_ + 1)[(unsigned)(c)] & (_P | _U | _L | _N | _B))
#define isgraph(c) ((_ctype_ + 1)[(unsigned)(c)] & (_P | _U | _L | _N))
#define iscntrl(c) ((_ctype_ + 1)[(unsigned)(c)] & _C)

#define toupper(c) ({ int __x = (c); islower(__x) ? __x - 'a' + 'A' : __x; })
#define tolower(c) ({ int __x = (c); isupper(__x) ? __x - 'A' + 'a' : __x; })

#endif
