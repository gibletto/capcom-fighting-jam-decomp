/* SCE's libmpeg: the MPEG-2 video decoder over the IPU. */
#ifndef LIBMPEG_H
#define LIBMPEG_H

#include "eetypes.h"
#include "libipu.h"

/* a decoder: the picture it last gave, and its work area */
typedef struct {
    int width;
    int height;
    int frameCount;
    long pts;
    long dts;
    unsigned long flags;
    long pts2nd;
    long dts2nd;
    unsigned long flags2nd;
    void *sys;
} sceMpeg;

typedef enum {
    sceMpegCbError = 0,
    sceMpegCbNodata = 1,
    sceMpegCbStopDMA = 2,
    sceMpegCbRestartDMA = 3,
    sceMpegCbBackground = 4,
    sceMpegCbTimeStamp = 5,
    sceMpegCbStr = 6
} sceMpegCbType;

typedef struct {
    sceMpegCbType type;
    char *errMessage;
} sceMpegCbDataError;

typedef struct {
    sceMpegCbType type;
    long pts;
    long dts;
} sceMpegCbDataTimeStamp;

typedef struct {
    sceMpegCbType type;
    unsigned char *header;
    unsigned char *data;
    unsigned int len;
    long pts;
    long dts;
} sceMpegCbDataStr;

typedef union {
    sceMpegCbType type;
    sceMpegCbDataError error;
    sceMpegCbDataTimeStamp ts;
    sceMpegCbDataStr str;
} sceMpegCbData;

typedef int (*sceMpegCallback)(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);

int sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, unsigned char *work_area, int work_area_size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegAddBs(sceMpeg *mp, long128 *p, int size);
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount);
int sceMpegGetPictureRAW8(sceMpeg *mp, sceIpuRAW8 *raw8, int mbcount);
int sceMpegGetPictureRAW8xy(sceMpeg *mp, sceIpuRAW8 *raw8, int mbw, int mbh);
void sceMpegGetPictureAbort(sceMpeg *mp);
void sceMpegSetDecodeMode(sceMpeg *mp, int ni, int np, int nb);
void sceMpegGetDecodeMode(sceMpeg *mp, int *ni, int *np, int *nb);
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegIsRefBuffEmpty(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegClearRefBuff(sceMpeg *mp);
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData);
int sceMpegSetDefaultPtsGap(sceMpeg *mp, long gap);
int sceMpegResetDefaultPtsGap(sceMpeg *mp);
int sceMpegSetImageBuff(sceMpeg *mp, void *buff);
int sceMpegDispWidth(sceMpeg *mp);
int sceMpegDispHeight(sceMpeg *mp);
int *sceMpegDispCenterOffX(sceMpeg *mp);
int *sceMpegDispCenterOffY(sceMpeg *mp);
int sceSetBrokenLink(sceMpeg *mp, int brokenLink);
int sceSetPtm(sceMpeg *mp, long ptm);

#endif
