/* System routines: the controllers' vibration and the screen. */
#ifndef SUB0_H
#define SUB0_H

void Vib_req(int plid, int kind);
#ifdef TARGET_PS2
void Vib_execute(void);
void Vib_stop(void);
void Vib_init(void);
#endif
void CS_SoftReset(int flag); /* callers pass 1, but the routine never reads it */
#ifdef TARGET_PS2
int CS_SoftResetCheck(int no);
#endif

void bg_set(unsigned char type);
void SetOpeMode(unsigned char mode);
void SetFilterMode(unsigned char mode);
void SetTrnslMode(unsigned char src, unsigned char dst);
/* an empty routine in the arcade: callers pass a message and up to three numbers */
void system_error(char *msg, short num1, short num2, short num3);

/* the date and time, as flMISCGetDate reads them from the clock */
typedef struct {
    unsigned short year;     /* 0x0 */
    unsigned char month;     /* 0x2 */
    unsigned char day;       /* 0x3 */
    unsigned char hour;      /* 0x4 */
    unsigned char minute;    /* 0x5 */
    unsigned char second;    /* 0x6 */
    unsigned char dayofweek; /* 0x7 */
} MISC_DATE;

int flMISCGetDate(MISC_DATE *date);
void AdjustScreen(void);
int VBlankInIrq(void);
void CS_ConfDefault(void);
void CS_SoundDefault(void);
void CS_InitLoad(void);
void CS_InitLoad2(void);
#endif
