/* spu.h  The SPU2's voices (spu.c): 48 of them, PS ADPCM from its 2 MB of RAM, each with its ADSR envelope and
   pitch, mixed at 48 kHz */
#ifndef SPU_H
#define SPU_H

#include <stdint.h>

#define SPU_VOICES 48
#define SPU_CORE_VOICES 24 /* core 0's are voices 0 to 23, core 1's 24 to 47 */
#define SPU_RATE 48000

/* a voice's settings: its pitch (0x1000 plays at 48 kHz), its volumes as the SPU2's registers (0 to 0x3FFF, or from
   0x4000 the phase turned over: 15 bits of two's complement) and its envelope */
typedef struct {
    uint32_t pitch;
    uint32_t voll, volr;
    uint16_t adsr1, adsr2;
} SpuVoiceConf;

void spu_reset(void);
/* size bytes from src into the SPU's RAM at byte dst */
void spu_upload(uint32_t dst, const void *src, uint32_t size);
/* n samples, each core's voices summed into core0's and core1's (left and right in turn), before the core's mix
   (snd.c): a voice at a time, its samples in a row (the driver changes them only between) */
void spu_mix(int32_t *core0, int32_t *core1, int n);
/* start at halfword start; its settings are set first */
void spu_voice_start(int v, uint32_t start);
void spu_voice_set(int v, const SpuVoiceConf *conf);
/* its envelope has ended (released to silence or stopped) */
int spu_voice_finished(int v);
void spu_voice_key_off(int v);
void spu_voice_stop(int v);

#endif
