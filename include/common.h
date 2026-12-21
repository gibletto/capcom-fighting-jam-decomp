/* Macros the game's modules share. */
#ifndef COMMON_H
#define COMMON_H

/* An endless loop that stops the program after a fatal error. It is written as the arcade's compiler emits one,
   five nops and the branch padded for the R5900's short-loop erratum; the sixth nop is the one the scheduler moves
   into the delay slot of the branch before the loop. */
#ifdef HOST_PORT
#define HANG() host_hang() /* the host reports the stop and ends the game */
#else
#define HANG() while (1) { asm { nop; nop; nop; nop; nop; nop } }
#endif

#define PI 3.1415927f
#define DEG_RAD(n) (PI * (float)(n) / 180.0f) /* degrees to radians */
#define ANG_DEG(n) ((n) * 360.0f / 65536.0f) /* a 16-bit angle (0x10000 a full turn) to degrees */

#define ABS(n) ((n) < 0 ? -(n) : (n))

#endif
