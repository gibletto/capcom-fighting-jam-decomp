/* The soft DIP switches. */
#ifndef SOFTDIP_H
#define SOFTDIP_H

extern char SD[56];  /* the soft DIP switches */

/* whether soft DIP switch sw has bit on; none has, in this build */
char _isdip(int sw, int bit);
void softdip_init(void);

#endif
