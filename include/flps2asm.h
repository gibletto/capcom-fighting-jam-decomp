/* The foundation library's memory moves, in assembly. */
#ifndef FLPS2ASM_H
#define FLPS2ASM_H

/* copies n quadwords, both addresses on 16 bytes */
void flPS2_Mem_move16_16A(void *src, void *dst, unsigned int n);
/* copies n blocks of 64 bytes */
void flPS2_Mem_move64(void *src, void *dst, unsigned int n);
/* zeroes n words */
void flPS2_Clear_Mem(void *adrs, int n);
/* zeroes n quadwords, the address on 16 bytes */
void flPS2_Clear_Mem16_16A(void *adrs, int n);

#endif
