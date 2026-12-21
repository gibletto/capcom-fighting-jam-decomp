/* psp_crash.h  A crash's report in the log (psp_crash.c) */
#ifndef PSP_CRASH_H
#define PSP_CRASH_H

/* the kernel's exception handlers made ours, through the custom firmware's kubridge, once the log is open; the log
   says whether they are */
void psp_crash_install(void);
/* and given back: before the program ends */
void psp_crash_release(void);

#endif
