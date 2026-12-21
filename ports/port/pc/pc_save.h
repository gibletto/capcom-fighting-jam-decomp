/* pc_save.h  The saves' writer thread (pc_save.c) */
#ifndef PC_SAVE_H
#define PC_SAVE_H

/* the saves' files, unless the command line gave them: cfj.cfg's memcard (a .ps2 image; off for none) and backup,
   else cfj_memcard1.ps2 and cfj_backup.bin in the folder base; import, if given, copied over the card first (a
   PCSX2 card). A test run (--frames) keeps the fixed clock and has no card unless --memcard gives one. The saves are
   then taken by the thread (host_save_hook), and the clock is the host's. */
void pc_save_start(const char *base, const char *(*config)(const char *key), int test_run, const char *import);
/* every save written and the thread stopped: before a restart reads them again, and at the end */
void pc_save_flush(void);

#endif
