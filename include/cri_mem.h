/* CRI MEM: the memory copies Sofdec makes, all of them memcpy, which return dst. */
#ifndef CRI_MEM_H
#define CRI_MEM_H

#include "cri_xpt.h"

void *MEM_Copy(void *dst, const void *src, Sint32 nbyte);
void *MEM_Copy4(void *dst, const void *src, Sint32 nbyte);
void *MEM_Copy8(void *dst, const void *src, Sint32 nbyte);
void *MEM_Copy32(void *dst, const void *src, Sint32 nbyte);
void *MEM_CopySq(void *dst, const void *src, Sint32 nbyte);
void *MEM_CopySq4(void *dst, const void *src, Sint32 nbyte);
void *MEM_CopySq8(void *dst, const void *src, Sint32 nbyte);
void *MEM_CopySq32(void *dst, const void *src, Sint32 nbyte);

#endif
