/* SCE's libmpeg: a decoder's work area, and the routines its modules share. */
#ifndef MPEGSYS_H
#define MPEGSYS_H

#include "libipu.h"
#include "libmpeg.h"

#define CB_TYPES 7 /* sceMpegCbType's values */

/* a callback, and the gp of the module that added it */
typedef struct {
    sceMpegCallback func;
    void *anyData;
    void *gp;
} MpegCb;

/* the allocator over the rest of the work area: the block, the top of what is given out, and the top below
   which nothing is given back */
typedef struct {
    unsigned char *base;
    unsigned int size;
    unsigned char *cur;
    unsigned char *fixed;
} Alalc;

/* a decoded picture (a frame, or one field of it): its macroblocks, and the headers it was coded with */
typedef struct {
    sceIpuRAW8 *data;
    int width;
    int height;
    int mbWidth;
    int mbHeight;
    int unused;
    long pts;
    long dts;
    int decoded;
    int picture_coding_type;
    int picture_structure;
    int progressive_sequence;
    int progressive_frame;
    int top_field_first;
    int repeat_first_field;
    int frame_centre_horizontal_offset[3];
    int frame_centre_vertical_offset[3];
    int display_horizontal_size;
    int display_vertical_size;
} RefImage;

/* the pictures of one kind (frames, top fields or bottom fields) by role */
typedef struct {
    RefImage *forward;
    RefImage *backward;
    RefImage *current;
    RefImage *bidirectional;
} RefImages;

#define REF_IMAGES 9 /* three (two references and a B picture) of each kind */

/* one reference block's fetch, as the routines of _rix and _ri0 take it */
typedef struct {
    void *dst;
    int shift;
    int rows;
    int rows2;
    int stride;
    void *src0;
    void *src1;
} McRef;

#define MC_REFS 4 /* a macroblock's reference blocks, at most */

/* a macroblock's motion compensation. Each reference is two columns of two macroblocks, sent from the picture
   (left and right) to work in the scratchpad, where luma's and chroma's routines fetch its block from into the
   prediction; diff takes BDEC's blocks, and dst is the macroblock in the picture. */
typedef struct {
    void *work;
    void *diff;
    void *left[MC_REFS];
    void *right[MC_REFS];
    void (*luma[MC_REFS])(McRef *ref);
    void (*chroma[MC_REFS])(McRef *ref);
    McRef lumaRef[MC_REFS];
    McRef chromaRef[MC_REFS];
    sceIpuRAW8 *dst;
    int refs;
    int intra;
    int pattern; /* coded with a pattern; never read */
    int predicted;
    int skipped; /* no blocks from BDEC: the prediction alone */
} Mc;

typedef struct {
    int isEnd;
    int refFrames;
    int state;
    MpegCb cb[CB_TYPES];
    void *block;
    int unused;
    sceIpuDmaEnv dmaEnv;
    int ptsGapSet;
    long ptsGap;
    int lastPts;
    long lastShowCount;
    int ptsOdd;
    int ni;
    int np;
    int nb;
    int iCount;
    int pCount;
    int bCount;
    int frameBase;
    int csc;
    int centerOffX[3];
    int centerOffY[3];
    int dispWidth;
    int dispHeight;
    int first_picture_structure;
    void *image;
    int imageWidth;
    int imageHeight;
    int imageMbs;
    int brokenLink;
    long ptm;
    int ptmState;
    void *imageData[3];
    Alalc alalc;
    int frame;
    int error;
    int secondField;
    int horizontal_size;
    int vertical_size;
    int mbWidth;
    int mbHeight;
    int bit_rate;
    int vbv_buffer_size;
    int progressive_sequence;
    int chroma_format;
    int matrix_coefficients;
    int display_horizontal_size;
    int display_vertical_size;
    int picture_coding_type;
    int full_pel_forward_vector;
    int forward_f_code;
    int full_pel_backward_vector;
    int backward_f_code;
    int f_code[2][2];
    int picture_structure;
    int top_field_first;
    int frame_pred_frame_dct;
    int concealment_motion_vectors;
    int repeat_first_field;
    int progressive_frame;
    int frame_centre_horizontal_offset[3];
    int frame_centre_vertical_offset[3];
    int closed_gop;
    int broken_link;
    int temporal_reference;
    int dcReset; /* the next BDEC resets the DC predictors */
    int quantiser_scale_code;
    RefImages frames;
    RefImages topFields;
    RefImages bottomFields;
    RefImage images[REF_IMAGES];
    Mc mc[2];
    int mcNo;
    int reserved; /* cleared with each picture, never read */
    int dirty;
    void *pred; /* the prediction, in the scratchpad */
    int output;
    long pts;
    long dts;
    int bits;
    int bitCount;
    int load_intra_quantiser_matrix;
    int load_non_intra_quantiser_matrix;
    int mpeg2;
    int gopBase;
    int maxTemporalReference;
    int gopStart;
    sceMpeg *mp;
    long128 dmaTags[130] __attribute__((aligned(64)));
    int abort;
} MpegSys;

/* a pointer through the uncached segment: the IPU fills the pictures by DMA */
#define UNCACHED(p) ((void *)(((unsigned int)(p) & 0x0FFFFFFF) | 0x20000000))

/* picture_coding_type */
#define I_TYPE 1
#define P_TYPE 2
#define B_TYPE 3

/* picture_structure */
#define TOP_FIELD 1
#define BOTTOM_FIELD 2
#define FRAME_PICTURE 3

/* the decoder's state as sceMpegGetPicture goes on */
#define STATE_NONE 0
#define STATE_DECODING 1
#define STATE_OUTPUT 2

int _dispatchMpegCallback(sceMpeg *mp, sceMpegCbData *cbdata);
int _dispatchMpegCbNodata(sceMpeg *mp);
void _alalcInit(Alalc *alalc, unsigned char *base, unsigned int size);
void _alalcSetDynamic(Alalc *alalc);
void _alalcFree(Alalc *alalc);
unsigned char *_alalcAlloc(MpegSys *sys, Alalc *alalc, unsigned int size, unsigned int align);
int _alalcRest(Alalc *alalc);
int _sceMpegFlush(sceMpeg *mp);

void _initSeqAgain(MpegSys *sys);
void _lastFrame(MpegSys *sys);
void _clearOnce(MpegSys *sys);
void _clearEach(MpegSys *sys);
void _ErrMessage(char *message);
void _Error1(MpegSys *sys, char *format, int arg);
void _Error(MpegSys *sys, char *message);
void _sendDataToIPU(MpegSys *sys, void *data, int size);
void _sequenceHeader(MpegSys *sys);
void _initSeq(sceMpeg *mp);
void _sequenceExtension(MpegSys *sys);
void _sequenceDisplayExtension(MpegSys *sys);
void _sequenceScalableExtension(MpegSys *sys);
void _unknown_extension(MpegSys *sys);
void _pictureSpatialScalableExtension(MpegSys *sys);
void _pictureTemporalScalableExtension(MpegSys *sys);

extern unsigned char _defIQM[64];
extern unsigned char _defNIQM[64];

int _defStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);
int _defRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);

void _csc_storeRefImage(MpegSys *sys, RefImage *image);

void _ipuSetMPEG1(int mpeg1);
void _sendIpuCommand(MpegSys *sys, unsigned int cmd);
void _waitIpuIdle(MpegSys *sys);
unsigned int _nextBit(MpegSys *sys, int bits);
void _extensionAndUserData(MpegSys *sys);
void _dispRefImage(MpegSys *sys, RefImage *image, int frame);
void _dispRefImageField(MpegSys *sys, RefImage *top, RefImage *bottom, int frame);
int _nextHeader(MpegSys *sys);
int _updateRefImage(MpegSys *sys, int second);
int _decPicture(MpegSys *sys);
void _outputFrame(MpegSys *sys, int frame, int refFrames);

#endif
