/* newlib's errno: where the system calls leave their error (unistd.h), which the reentrant wrappers copy into the
   thread's state. A common symbol: the link puts it after every module's .bss. */
int errno;
