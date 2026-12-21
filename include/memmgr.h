/* The foundation library's memory manager: blocks registered by handle in a memory area, compacted on request. */
#ifndef MEMMGR_H
#define MEMMGR_H

/* a registered block */
typedef struct {
    unsigned char *ptr;   /* 0x0 */
    unsigned int len;     /* 0x4 */
    unsigned short align; /* 0x8 */
    unsigned short id;    /* 0xA */
    unsigned short prev;  /* 0xC */
    unsigned short next;  /* 0xE */
} MEM_BLOCK;

/* a memory area and its blocks */
typedef struct {
    int cnt;                /* 0x00: the blocks it can hold */
    int memsize;            /* 0x04 */
    MEM_BLOCK *block;       /* 0x08 */
    int direction;          /* 0x0C */
    unsigned char *memnow;  /* 0x10 */
    unsigned char *memptr;  /* 0x14 */
    int memalign;           /* 0x18 */
    int used_size;          /* 0x1C */
    int tmemsize;           /* 0x20 */
    unsigned int blocklist; /* 0x24 */
#ifdef HOST_PORT
    /* a host's (memmgr.c): a block of the list up to which each lies where the one before it ends, aligned, from the
       first (PLMEM_NONE: the first); and the table's first entry that may be unused, those before it all in use */
    unsigned int packed;
    int free_from;
#endif
} MEM_MGR;

void *plmemCompact(MEM_MGR *memmgr);
int plmemRelease(MEM_MGR *memmgr, unsigned int handle);
void *plmemRetrieve(MEM_MGR *memmgr, unsigned int handle);
void *plmemTemporaryUse(MEM_MGR *memmgr, int len);
unsigned int plmemRegisterS(MEM_MGR *memmgr, int len);
unsigned int plmemRegisterC(MEM_MGR *memmgr, int len);
unsigned int plmemRegisterAlign(MEM_MGR *memmgr, int len, int align);
unsigned int plmemRegister(MEM_MGR *memmgr, int len);
void plmemInit(MEM_MGR *memmgr, MEM_BLOCK *block, int count, void *mem_ptr, int memsize, int memalign, int direction);

#endif
