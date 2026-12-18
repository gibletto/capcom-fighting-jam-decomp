/* Streams and disc loads through CRI ADX. */
#ifndef ADXSUB_H
#define ADXSUB_H

/* A file number for load_bin and load_bin_req: the AFS partition in the high half, the file in the low. AFS_DATA is
   partition 1, the game's data archive (afs_data.afs, a_data_e.afs on the overseas discs). */
#define AFS_DATA 0x10000

extern short adx_vol_tbl[128];         /* the stream volume for each step, in 0.1 dB */
extern unsigned char adx_cnfvol_tbl[8]; /* the volume option's settings as steps of adx_vol_tbl */

void str_fadein(int port, int timer);
void str_fadeout(int port, int timer);
void str_vol_demo(void);
void str_master_vol(int type);
void str_stop(int port);
void str_pause(int port, int mode);
void str_play(int port, int fid);
void load_task(void);
void load_req_kill(void);
int load_busy_ck(void);
void load_bin_req(unsigned int no, char *adrs);
int load_bin(unsigned int no, char *adrs);
void Adx_server(void);
void Adx_init(void);

#endif
