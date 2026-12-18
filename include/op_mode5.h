/* The console's memory card saves made between modes. */
#ifndef OP_MODE5_H
#define OP_MODE5_H

int AutoSaveCheck(void);
void AutoSaveInit(int mode);
int AutoSave(void);
void AutoSaveKeep(void);
void memorycard_option_move(void);

#endif
