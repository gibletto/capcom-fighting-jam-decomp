/* SCE's libkernl: kprintf, a printf of its own to the serial port, and scePrintf, the same to the host over DECI2. */
#include "eekernel.h"
#include "deci2.h"
#include "stdarg.h"
#include "stddef.h"

#define SIO_ISR ((volatile unsigned int *)0x1000F130)
#define SIO_TXFIFO ((volatile unsigned char *)0x1000F180)
#define SIO_ISR_TXFULL 0x8000

#define LINE_MAX 0x80

static int count = 0; /* the characters in linebuf */
static void serialPutchar(int c);
static void (*_putchar)(int c) = serialPutchar;
static char linebuf[LINE_MAX];

static int kputchar(int c)
{
    while (*SIO_ISR & SIO_ISR_TXFULL) {
    }
    *SIO_TXFIFO = c;
    return c;
}

/* scePrintf's: a line at a time to kputs */
static void deci2Putchar(int c)
{
    if (count >= LINE_MAX - 2) {
        count = 0;
        linebuf[LINE_MAX - 1] = '\0';
        kputs(linebuf);
    }
    if (c == '\n') {
        linebuf[count] = c;
        linebuf[count + 1] = '\0';
        count = 0;
        kputs(linebuf);
    } else {
        linebuf[count++] = c;
    }
}

static void serialPutchar(int c)
{
    if (c == '\n') {
        kputchar('\r');
        kputchar('\n');
    } else {
        kputchar(c);
    }
}

/* the double whose bits are d, rounded to an integer: 9999 when it's too big */
static int ftoi(unsigned long d)
{
    long exp;

    exp = (d << 1) >> 53;
    exp -= 1075;
    if (exp < -53) {
        return 0;
    }
    if (exp >= 13) {
        return 9999;
    }
    d = (d << 12) >> 12;
    d |= 1UL << 52;
    if (exp < 0) {
        exp = -exp;
        d >>= exp - 2;
        if ((d & 3) == 3) {
            d = (d >> 2) + 1;
        } else {
            d >>= 2;
        }
    } else {
        d <<= exp;
    }
    return d;
}

/* x as 0.dddddd and its exponent of 10 */
static void printfloat(double x)
{
    int exp = 0;
    int n;

    if (x < 0) {
        x = -x;
        _putchar('-');
    }
    if (x < 0.1) {
        while (x < 0.1) {
            x *= 10;
            exp--;
        }
    } else if (x >= 1) {
        while (x >= 1) {
            x /= 10;
            exp++;
        }
    }
    n = ftoi(x * 1000000);
    kprintf("0.%d", n);
    if (exp >= 0) {
        kprintf("e+%d", exp);
    } else {
        kprintf("e%d", exp);
    }
}

/* kprintf's and scePrintf's formatting, through _putchar with interrupts off */
void _printf(const char *fmt, va_list ap)
{
    char buf[32];
    char *p;
    char *pad;
    char *s;
    unsigned long u;
    long n;
    float f;
    int size;
    int digit;
    int width;
    int intr;

    intr = DIntr();
    while (*fmt != '\0') {
        pad = NULL;
        size = 0;
        if (*fmt == '%') {
        next:
            fmt++;
            switch (*fmt) {
            case '0':
                width = fmt[1] - '0';
                digit = fmt[2];
                if ((unsigned char)width <= 9) {
                    if (digit >= '0' && digit <= '9') {
                        width = width * 10 + (digit - '0');
                        fmt += 2;
                        if (width > 31) {
                            width = 31;
                        }
                    } else {
                        fmt++;
                    }
                    pad = &buf[31 - width];
                    for (; width > 0; width--) {
                        buf[31 - width] = '0';
                    }
                }
                goto next;
            case 'l':
                size = 'l';
                goto next;
            case 'h':
                size = 'h';
                goto next;
            case 'o':
                if (size == 'l') {
                    u = va_arg(ap, unsigned long);
                } else if (size == 'h') {
                    u = va_arg(ap, unsigned short);
                } else {
                    u = va_arg(ap, unsigned int);
                }
                p = &buf[31];
                *p = '\0';
                if (u == 0) {
                    *--p = '0';
                } else {
                    while (u != 0) {
                        *--p = (u & 7) + '0';
                        u >>= 3;
                    }
                }
                if (pad != NULL && pad < p) {
                    p = pad;
                }
                while (*p != '\0') {
                    _putchar(*p++);
                }
                break;
            case 'x':
                if (size == 'l') {
                    u = va_arg(ap, unsigned long);
                } else if (size == 'h') {
                    u = va_arg(ap, unsigned short);
                } else {
                    u = va_arg(ap, unsigned int);
                }
                p = &buf[31];
                *p = '\0';
                if (u == 0) {
                    *--p = '0';
                } else {
                    while (u != 0) {
                        unsigned long d = u & 0xF;

                        if (d < 10) {
                            *--p = d + '0';
                        } else {
                            *--p = d - 10 + 'a';
                        }
                        u >>= 4;
                    }
                }
                if (pad != NULL && pad < p) {
                    p = pad;
                }
                while (*p != '\0') {
                    _putchar(*p++);
                }
                break;
            case 'd':
                if (size == 'l') {
                    n = va_arg(ap, long);
                } else if (size == 'h') {
                    n = va_arg(ap, short);
                } else {
                    n = va_arg(ap, int);
                }
                p = &buf[31];
                *p = '\0';
                if (n == 0) {
                    *--p = '0';
                } else {
                    if (n < 0) {
                        n = -n;
                        _putchar('-');
                    }
                    while (n != 0) {
                        *--p = n % 10 + '0';
                        n /= 10;
                    }
                }
                if (pad != NULL && pad < p) {
                    p = pad;
                }
                while (*p != '\0') {
                    _putchar(*p++);
                }
                break;
            case 'u':
                if (size == 'l') {
                    u = va_arg(ap, unsigned long);
                } else if (size == 'h') {
                    u = va_arg(ap, unsigned short);
                } else {
                    u = va_arg(ap, unsigned int);
                }
                p = &buf[31];
                *p = '\0';
                if (u == 0) {
                    *--p = '0';
                } else {
                    while (u != 0) {
                        *--p = u % 10 + '0';
                        u /= 10;
                    }
                }
                if (pad != NULL && pad < p) {
                    p = pad;
                }
                while (*p != '\0') {
                    _putchar(*p++);
                }
                break;
            case 'e':
            case 'f':
                f = va_arg(ap, double);
                if (f == 0) {
                    _putchar('0');
                } else {
                    printfloat(f);
                }
                break;
            case 's':
                s = va_arg(ap, char *);
                if (*s == '\0') {
                    _putchar('(');
                    _putchar('n');
                    _putchar('u');
                    _putchar('l');
                    _putchar('l');
                    _putchar(')');
                } else {
                    for (p = s; *p != '\0'; p++) {
                        _putchar(*p);
                    }
                }
                break;
            case 'c':
                n = va_arg(ap, char);
                _putchar(n);
                break;
            default:
                break;
            }
        } else {
            _putchar(*fmt);
        }
        fmt++;
    }
    if (intr) {
        EIntr();
    }
}

int kprintf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    _printf(fmt, ap);
}

/* kprintf to the host's console */
void scePrintf(const char *fmt, ...)
{
    va_list ap;
    void (*old)(int c) = _putchar;

    _putchar = deci2Putchar;
    va_start(ap, fmt);
    _printf(fmt, ap);
    _putchar = old;
}
