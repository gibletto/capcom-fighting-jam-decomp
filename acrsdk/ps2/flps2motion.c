/* The foundation library's motions: releasing an initial motion set. */
#include "flps2etc.h"
#include "flps2motion.h"

/* Frees the memory of the motion set hMotion: 1. */
int flReleaseInitMotionSetHandle(unsigned int hMotion)
{
    flPS2ReleaseSystemMemory(hMotion);
    return 1;
}
