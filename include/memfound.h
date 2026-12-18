/* The foundation library's system memory: the memory manager's routines on its one area. */
#ifndef MEMFOUND_H
#define MEMFOUND_H

#include "memmgr.h"

#define SYSMEM_BLOCK_MAX 8192

extern MEM_MGR sysmemmgr;
extern MEM_BLOCK sysmemblock[SYSMEM_BLOCK_MAX];

void *mflCompact(void);
int mflRelease(unsigned int handle);
void *mflRetrieve(unsigned int handle);
void *mflTemporaryUse(int len);
unsigned int mflRegister(int len);
unsigned int mflRegisterS(int len);
unsigned int mflRegisterC(int len);
void mflInit(void *mem_ptr, int memsize, int memalign);

#endif
