/* The sound driver's requests. */
#ifndef SOUND_H
#define SOUND_H

extern const unsigned short pl_snd_tbl[50];

void sdStreamStartN(unsigned char req_no);
void sdStreamFadeInN(unsigned short timer);
void sdStreamFadeOutN(unsigned short timer);
void sdStreamStopN(void);
void sdStrVolumeSetN(); /* takes nothing, though akebono_pull passes it a volume of 0 */
void sdSoundModeSetN(unsigned int mode);
void sdAllSoundOffN(void);
void sdAllSeOffN(void);
void sdVolumePause(unsigned char vol);
#ifdef TARGET_PS2
void sdStreamPauseN(unsigned char sw);
void sdAllSoundOffN2(void);
void sdVolumeSet(unsigned char vol);
#endif
void sdRequestCom(unsigned int port, unsigned int code, int pan, int pl_id);

void sdStVoiceLoadN(void);
void sdContVoiceLoadN(void);
void sdPlVoiceLoadN(void);
void sdRequestEnableN(void);
void sdSoundServerN(void);
void sdInitN(void);
#endif
