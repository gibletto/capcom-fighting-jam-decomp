/* Variable arguments for the EE's ABI: the first eight arguments come in registers, and the callee spills the
   unnamed ones to the stack just above its named ones. */
#ifndef STDARG_H
#define STDARG_H

#ifdef HOST_PORT
/* the host's own */
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#else
typedef char *va_list;

#define va_start(ap, last)                                                                                        \
    ((ap) = (char *)__builtin_next_arg(last) -                                                                    \
            (__builtin_args_info(2) >= 8 ? 0 : (8 - __builtin_args_info(2)) * 8))
#if __GNUC__ == 2 && __GNUC_MINOR__ >= 96
/* ee-gcc 2.96's: the argument's address kept while ap moves past it */
#define va_arg(ap, type)       \
    ({                         \
        char *__va_p = (ap);   \
        (ap) = __va_p + 8;     \
        *(type *)__va_p;       \
    })
#else
/* ee-gcc 2.9's (libkernl's kprintf): ap moved first, the argument read 8 bytes back */
#define va_arg(ap, type) (*(type *)(((ap) += 8) - 8))
#endif
#define va_end(ap) ((void)0)
#endif /* HOST_PORT */

#endif
