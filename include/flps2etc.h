#ifndef FLPS2ETC_H
#define FLPS2ETC_H

#include "fbms.h"

void flCompact(void);
unsigned int flCreateTextureFromTim2_mem(void *mem, unsigned int flag);
void *flAllocMemory(int size);
void flMemset(void *dst, unsigned int pat, int size);
int flFileSize(char *filename); /* the file's size, or 0 when it can't be opened */
int flFileRead(char *filename, void *buf, int len);
unsigned int flPS2GetSystemMemoryHandle(); /* takes the length alone, though most callers pass a type too */
void *flPS2GetSystemBuffAdrs(unsigned int handle);
unsigned int flPS2GetSystemTmpBuff(int len, int align);
int flGetFrame(FMS_FRAME *frame);
void flReleaseFrame(FMS_FRAME *frame);
void flPS2IopModuleLoad(char *fname, int args, char *argp, int type);
int flFileWrite(char *filename, void *buf, int len);
int flFileAppend(char *filename, void *buf, int len);
void flMemcpy(void *dst, void *src, int size);
void *flAllocMemoryS(int size);
void flPS2ReleaseSystemMemory(unsigned int handle);
void flPS2SystemTmpBuffInit(void);
void flPS2SystemTmpBuffFlush(void);
void flPS2ConvertAlpha(void *lpPtr, int width, int height);

#endif
