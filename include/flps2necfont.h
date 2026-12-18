#ifndef FLPS2NECFONT_H
#define FLPS2NECFONT_H

/* a string waiting to be drawn */
typedef struct _NF_DATA {
    short cx;            /* 0x0 */
    short cy;            /* 0x2 */
    float cz;            /* 0x4 */
    unsigned char size_x; /* 0x8 */
    unsigned char size_y; /* 0x9 */
    short pal;           /* 0xA */
    char *str;           /* 0xC */
} NF_DATA;

/* the system font's work */
typedef struct _NF_WORK {
    unsigned int handle;           /* 0x0000 */
    int width;                     /* 0x0004 */
    int height;                    /* 0x0008 */
    unsigned char *font_adrs;      /* 0x000C */
    short pos_x;                   /* 0x0010 */
    short pos_y;                   /* 0x0012 */
    float pos_z;                   /* 0x0014 */
    short cur_x;                   /* 0x0018 */
    short cur_y;                   /* 0x001A */
    unsigned char size_x;          /* 0x001C */
    unsigned char size_y;          /* 0x001D */
    short pal;                     /* 0x001E */
    unsigned char *pal_adrs;       /* 0x0020 */
    int stack_num[5];              /* 0x0024 */
    NF_DATA *stack_ptr[5];         /* 0x0038 */
    unsigned int heap_num;         /* 0x004C */
    unsigned char *heap_adrs;      /* 0x0050 */
    int half_type;                 /* 0x0054 */
    int pal_keep;                  /* 0x0058 */
    int update_ptr;                /* 0x005C */
    int update_next;               /* 0x0060 */
    unsigned short update[242];    /* 0x0064 */
    unsigned short chk[7808];      /* 0x0248 */
    int ptr;                       /* 0x3F48 */
    unsigned int tex_hd[2];        /* 0x3F4C */
    unsigned int pal_hd[16];       /* 0x3F54 */
    unsigned char *padrs_top;      /* 0x3F94 */
    unsigned char *padrs_cur;      /* 0x3F98 */
    unsigned int disp_str;         /* 0x3F9C */
    unsigned int old_th;           /* 0x3FA0 */
    unsigned int old_sampling;     /* 0x3FA4 */
} NF_WORK;

extern NF_WORK *np;

unsigned int flfntGetSystemMemorySize(void);
void flfntCreate(char *free_work);
void flfntSetPalData(int no, unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3);

void FontDrawAll_sub(int no);
void flfntDrawAll(void);
void FontViewSet(void);
void flfntSetPalette(short pal);
void flfntSetZ(float z);
void flfntSetSize(unsigned char size_x, unsigned char size_y);
void flfntInit(void);
void flfntLocate(short x, short y);
void flfntPrintf(char *fmt, ...);
void flfntStackReset(void);

#endif
