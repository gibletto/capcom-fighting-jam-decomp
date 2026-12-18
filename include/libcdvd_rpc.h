/* libcdvd's own: the IOP's command servers its modules call, their buffers and semaphores, and the checks before
   a command. */
#ifndef LIBCDVD_RPC_H
#define LIBCDVD_RPC_H

#include "sifrpc.h"

#define UNCACHED(p) ((unsigned int)(p) | 0x20000000) /* an address read past the data cache */

extern int SCE_CD_debug;
extern volatile int _sceCd_ncmd_semid; /* the N commands' (reads, seeks): one at a time */
extern volatile int _sceCd_scmd_semid; /* the S commands' (status, the clock, breaks) */
extern volatile int _sceCd_c_cb_sem;   /* set while an N command's callback is due */
extern volatile int _sceCd_ee_read_mode;
extern volatile int sceCdCbfunc_num; /* the callback's reason: the command under way */
extern volatile int sceCdCbfunc_number; /* the last command the callback was told of */

extern unsigned int _sceCd_ncmdrdata[0x60 / 4];
extern unsigned int _sceCd_ncmdsdata[0x1000 / 4];
extern unsigned int _sceCd_rd_intr_data[0x90 / 4];
extern unsigned int _sceCd_Read_cur_pos[0x10 / 4];
extern sceSifClientData _sceCd_cd_ncmd;
extern unsigned int _sceCd_scmdrdata[0x420 / 4];
extern unsigned int _sceCd_scmdsdata[0x408 / 4];
extern unsigned int _sceCd_rcmdrdata[0x100 / 4];
extern sceSifClientData _sceCd_cd_scmd;

int _sceCd_ncmd_prechk(int cmd);
int _sceCd_scmd_prechk(int cmd);
int sceCdNcmdDiskReady(void);
void _sceCd_cd_callback(void *data);
void _sceCd_cd_read_intr(void *data);

#endif
