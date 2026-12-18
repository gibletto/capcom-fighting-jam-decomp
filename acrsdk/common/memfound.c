/* The foundation library's system memory: the memory manager's routines on its one area. */
#include "memfound.h"
#include "memmgr.h"

MEM_MGR sysmemmgr;
MEM_BLOCK sysmemblock[SYSMEM_BLOCK_MAX];

void mflInit(void *mem_ptr, int memsize, int memalign)
{
    plmemInit(&sysmemmgr, sysmemblock, SYSMEM_BLOCK_MAX, mem_ptr, memsize, memalign, 1);
}

unsigned int mflRegisterC(int len)
{
    return plmemRegisterC(&sysmemmgr, len);
}

unsigned int mflRegisterS(int len)
{
    return plmemRegisterS(&sysmemmgr, len);
}

unsigned int mflRegister(int len)
{
    return plmemRegister(&sysmemmgr, len);
}

void *mflTemporaryUse(int len)
{
    return plmemTemporaryUse(&sysmemmgr, len);
}

void *mflRetrieve(unsigned int handle)
{
    return plmemRetrieve(&sysmemmgr, handle);
}

int mflRelease(unsigned int handle)
{
    return plmemRelease(&sysmemmgr, handle);
}

void *mflCompact(void)
{
    return plmemCompact(&sysmemmgr);
}
