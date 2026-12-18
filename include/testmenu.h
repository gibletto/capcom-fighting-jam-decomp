/* The arcade's test menu, which draws and plays sounds through the routines testmenu_init is given. */
#ifndef TESTMENU_H
#define TESTMENU_H

/* a colour, a byte each */
typedef struct {
    unsigned char r; /* 0x0 */
    unsigned char g; /* 0x1 */
    unsigned char b; /* 0x2 */
    unsigned char a; /* 0x3 */
} TM_COLOR;

/* a point on screen */
typedef struct {
    int x; /* 0x0 */
    int y; /* 0x4 */
} TM_POINT;

/* a line of text */
typedef struct {
    int x;      /* 0x00 */
    int y;      /* 0x04 */
    int size_x; /* 0x08 */
    int size_y; /* 0x0C */
    int pri;    /* 0x10 */
    int pal;    /* 0x14 */
    char *str;  /* 0x18 */
} TM_PRINT;

/* a line, shaded from one end's colour to the other's */
typedef struct {
    TM_POINT p[2]; /* 0x00 */
    int pri;       /* 0x10 */
    TM_COLOR c[2]; /* 0x14 */
} TM_LINE;

/* a four-cornered box, shaded between its corners' colours */
typedef struct {
    TM_POINT p[4]; /* 0x00 */
    int pri;       /* 0x20 */
    TM_COLOR c[4]; /* 0x24 */
} TM_BOX;

/* the sound callback's request: the top bit for monaural, the rest which speakers to test */
#define TM_SOUND_MONO 0x80000000

int testmenu_main(void); /* a frame of the test menu: 0 once it has closed */
int testmenu_active(void); /* nonzero while the test menu runs */
void testmenu_error(int no); /* error message no: 0 the backup RAM's */
void testmenu_jvs_disp(void); /* the I/O boards' names, versions and specifications */
void testmenu_init(int width, int height, void (*print)(TM_PRINT *), void (*line)(TM_LINE *), void (*box)(TM_BOX *),
                   void (*sound)(unsigned int));

#endif
