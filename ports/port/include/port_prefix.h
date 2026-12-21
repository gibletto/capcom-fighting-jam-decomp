/* port_prefix.h: included before every file of the game's (the decomp's C) in a host build. It stands in for what
   Metrowerks' compiler for the EE gave the code. */
#ifndef PORT_PREFIX_H
#define PORT_PREFIX_H

#define HOST_PORT 1

/* The EE's long is 64 bits, as the GS's registers in the headers' bitfields and the TIM2 headers' fields need. The
   game's own code has no long of its own, and no long long. A host file that includes the decomp's headers does so
   through decomp.h, which keeps this to them. */
#define long long long

/* HANG(): the game stopped on an error it can't recover from (common.h) */
void host_hang(void);

#endif
