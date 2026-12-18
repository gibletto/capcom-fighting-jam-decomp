/* The pause menu held over a fight. */
#ifndef PAUSE_H
#define PAUSE_H

void CS_TrainInit(void);
void CS_PauseMove(void);
void CS_PauseInit(void);
#ifdef TARGET_PS2
void CS_Music_Pause(int sw);
void CS_PauseCheck(void);
void gcgrv_init(void);
#endif

#endif
