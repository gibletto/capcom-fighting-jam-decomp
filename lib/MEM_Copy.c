/* CRI MEM's copies: whatever the alignment they are told of, and whether or not the copy is in sequence, each is
   a memcpy, and returns its result. */
#include "cri_mem.h"
#include "string.h"

void *MEM_Copy(void *dst, const void *src, Sint32 nbyte)
{
    return memcpy(dst, src, nbyte);
}

void *MEM_Copy4(void *dst, const void *src, Sint32 nbyte)
{
    return memcpy(dst, src, nbyte);
}

void *MEM_Copy8(void *dst, const void *src, Sint32 nbyte)
{
    return memcpy(dst, src, nbyte);
}

void *MEM_Copy32(void *dst, const void *src, Sint32 nbyte)
{
    return memcpy(dst, src, nbyte);
}

void *MEM_CopySq(void *dst, const void *src, Sint32 nbyte)
{
    return MEM_Copy(dst, src, nbyte);
}

void *MEM_CopySq4(void *dst, const void *src, Sint32 nbyte)
{
    return MEM_Copy4(dst, src, nbyte);
}

void *MEM_CopySq8(void *dst, const void *src, Sint32 nbyte)
{
    return MEM_Copy8(dst, src, nbyte);
}

void *MEM_CopySq32(void *dst, const void *src, Sint32 nbyte)
{
    return MEM_Copy32(dst, src, nbyte);
}
