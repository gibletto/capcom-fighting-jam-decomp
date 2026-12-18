/* SCE's libmpeg: the decoder's resets, its error reports, the bit stream's DMA and the sequence headers. */
#include "eekernel.h"
#include "eeregs.h"
#include "eestruct.h"
#include "libipu.h"
#include "libmpeg.h"
#include "mpegsys.h"
#include "stddef.h"
#include "stdio.h"

#define SPR ((unsigned char *)0x70000000)

/* the largest piece of bit stream one DMA tag sends */
#define TAG_BYTES 0xFFF40

static int _RefImageInit(RefImage *image, int width, int height);
static void _initRefImages(RefImage *frame0, RefImage *frame1, RefImage *frame2, RefImage *top0, RefImage *top1,
                           RefImage *top2, RefImage *bottom0, RefImage *bottom1, RefImage *bottom2, sceIpuRAW8 *data0,
                           sceIpuRAW8 *data1, sceIpuRAW8 *data2, int width, int height);
static void _setDefaultQM(MpegSys *sys, unsigned int cmd, unsigned char *qm);

/* the default quantiser matrices, in the order the IPU takes them */
unsigned char _defIQM[64] __attribute__((aligned(64))) = {
    8,  16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27, 27, 27, 26, 26, 26, 26,
    27, 27, 27, 29, 29, 29, 34, 34, 34, 29, 29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38,
    37, 35, 35, 34, 35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83,
};
unsigned char _defNIQM[64] __attribute__((aligned(64))) = {
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
};

/* a new sequence is MPEG-1 until its extension says otherwise */
void _initSeqAgain(MpegSys *sys)
{
    sys->mpeg2 = 0;
    _ipuSetMPEG1(1);
}

/* gives out the last reference picture */
void _lastFrame(MpegSys *sys)
{
    int frame = sys->frame;

    if (sys->secondField) {
        _Error(sys, "the second field is missing");
    } else if (sys->picture_structure == FRAME_PICTURE) {
        _dispRefImage(sys, sys->frames.backward, frame - 1);
    } else {
        _dispRefImageField(sys, sys->topFields.backward, sys->bottomFields.backward, frame - 1);
    }
    sys->secondField = 0;
}

/* a new decoder: the scratchpad's blocks of its two motion compensations */
void _clearOnce(MpegSys *sys)
{
    unsigned char *spr = SPR;

    _ipuSetMPEG1(1);
    sys->mc[0].work = spr;
    sys->mc[0].diff = spr + 0x1800;
    sys->mc[1].work = spr + 0x1B00;
    sys->mc[1].diff = spr + 0x3300;
    sys->mcNo = 0;
}

/* a reset: the IPU's channels and the scratchpad's stopped, and the IPU reset */
void _clearEach(MpegSys *sys)
{
    int intr;

    sys->dirty = 1;
    sys->dcReset = 0;
    intr = DIntr();
    *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
    *D3_CHCR = 0;
    *D4_CHCR = 0;
    *D9_CHCR = 0;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
    if (intr) {
        EIntr();
    }
    *D3_QWC = 0;
    *D4_QWC = 0;
    *D9_QWC = 0;
    *IPU_CTRL = IPU_CTRL_RST_M;
    sceIpuSync(SCE_IPU_SYNC_WAIT, 0);
}

void _ErrMessage(char *message)
{
    scePrintf("[MPEG ERROR]%s\n", message);
}

void _Error1(MpegSys *sys, char *format, int arg)
{
    char message[256];

    sprintf(message, format, arg);
    _Error(sys, message);
}

/* an error goes to the decoder's error callback, or to the console if it has none */
void _Error(MpegSys *sys, char *message)
{
    sceMpegCbDataError cbdata;

    if (sys->mp != NULL && sys != NULL && sys->cb[sceMpegCbError].func != NULL) {
        cbdata.type = sceMpegCbError;
        cbdata.errMessage = message;
        _dispatchMpegCallback(sys->mp, (sceMpegCbData *)&cbdata);
    } else {
        _ErrMessage(message);
    }
}

/* sends size bytes of bit stream to the IPU, by a chain of tags built in the decoder's work area */
void _sendDataToIPU(MpegSys *sys, void *data, int size)
{
    unsigned long *tags = (unsigned long *)(((unsigned int)sys->dmaTags + 15) / 16 * 16);
    unsigned char *p = data;
    int rest = size;
    unsigned long *tag = tags;
    int intr;

    while (rest > 0) {
        int n = rest > TAG_BYTES ? TAG_BYTES : rest;
        unsigned int addr = (unsigned int)p & 0x0FFFFFFF;
        int id;

        rest -= n;
        id = rest ? DMA_TAG_REF >> 28 : DMA_TAG_REFE >> 28;
        *tag = ((unsigned long)addr << 32) | ((unsigned long)id << 28) | (unsigned int)((n + 15) / 16);
        __asm__ __volatile__("sync.l");
        p += n;
        tag += 2;
    }
    FlushCache(WRITEBACK_DCACHE);
    intr = DIntr();
    *D4_TADR = (unsigned int)tags & 0x0FFFFFFF;
    *D4_QWC = 0;
    *D4_CHCR = D_CHCR_STR_M | D_CHCR_MOD_CHAIN | D_CHCR_DIR_M;
    if (intr) {
        EIntr();
    }
}

static int _RefImageInit(RefImage *image, int width, int height)
{
    image->width = width;
    image->mbWidth = width >> 4;
    image->height = height;
    image->mbHeight = height >> 4;
    return 1;
}

/* a sequence header: the picture's size, the bit rate, and the quantiser matrices sent to the IPU */
void _sequenceHeader(MpegSys *sys)
{
    unsigned int val;

    sys->first_picture_structure = 0;
    val = _nextBit(sys, 32);
    sys->horizontal_size = val >> 20;
    sys->vertical_size = (val >> 8) & 0xFFF;
    if (sys->vertical_size > 2800) {
        _Error(sys, "vertical size > 2800");
    }
    val = _nextBit(sys, 30);
    sys->bit_rate = val >> 12;
    sys->vbv_buffer_size = (val >> 1) & 0x3FF;
    sys->load_intra_quantiser_matrix = _nextBit(sys, 1);
    if (sys->load_intra_quantiser_matrix) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, SCE_IPU_SETIQ);
        _waitIpuIdle(sys);
    } else {
        _setDefaultQM(sys, SCE_IPU_SETIQ, _defIQM);
    }
    sys->load_non_intra_quantiser_matrix = _nextBit(sys, 1);
    if (sys->load_non_intra_quantiser_matrix) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, SCE_IPU_SETIQ | SCE_IPU_SETIQ_NONINTRA);
        _waitIpuIdle(sys);
    } else {
        _setDefaultQM(sys, SCE_IPU_SETIQ | SCE_IPU_SETIQ_NONINTRA, _defNIQM);
    }
    _extensionAndUserData(sys);
    _initSeq(sys->mp);
}

/* the sequence's headers are read: the pictures are allocated again if their size changed */
void _initSeq(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;
    int width;
    int height;
    unsigned int size;
    RefImage *last;

    if (!sys->mpeg2) {
        sys->progressive_sequence = 1;
        sys->chroma_format = 1;
        sys->progressive_frame = 1;
        sys->picture_structure = FRAME_PICTURE;
        sys->frame_pred_frame_dct = 1;
        sys->matrix_coefficients = 5;
    }
    sys->mbWidth = (sys->horizontal_size + 15) >> 4;
    sys->mbHeight = (sys->mpeg2 && !sys->progressive_sequence) ? ((sys->vertical_size + 31) >> 5) << 1
                                                               : (sys->vertical_size + 15) >> 4;
    height = sys->mbHeight << 4;
    width = sys->mbWidth << 4;
    if (width != mp->width || height != mp->height) {
        last = &sys->images[8];
        __asm__("" : : "r"(last)); /* the last picture's address is worked out ahead of the rest */
        last = 0;
        mp->width = width;
        mp->height = height;
        size = width * sizeof(sceIpuRAW8) * height >> 8;
        _alalcFree(&sys->alalc);
        sys->imageData[0] = _alalcAlloc(sys, &sys->alalc, size, 64);
        sys->imageData[1] = _alalcAlloc(sys, &sys->alalc, size, 64);
        sys->imageData[2] = _alalcAlloc(sys, &sys->alalc, size, 64);
        _initRefImages(&sys->images[0], &sys->images[1], &sys->images[2], &sys->images[3], &sys->images[4],
                       &sys->images[5], &sys->images[6], &sys->images[7], &sys->images[8], sys->imageData[0],
                       sys->imageData[1], sys->imageData[2], width, height);
        _RefImageInit(&sys->images[0], width, height);
        _RefImageInit(&sys->images[1], width, height);
        _RefImageInit(&sys->images[2], width, height);
        _RefImageInit(&sys->images[3], width, height >> 1);
        _RefImageInit(&sys->images[4], width, height >> 1);
        _RefImageInit(&sys->images[5], width, height >> 1);
        _RefImageInit(&sys->images[6], width, height >> 1);
        _RefImageInit(&sys->images[7], width, height >> 1);
        _RefImageInit(&sys->images[8], width, height >> 1);
    }
}

/* a frame and its top field start at the same macroblocks; its bottom field takes their second half */
static void _initRefImages(RefImage *frame0, RefImage *frame1, RefImage *frame2, RefImage *top0, RefImage *top1,
                           RefImage *top2, RefImage *bottom0, RefImage *bottom1, RefImage *bottom2, sceIpuRAW8 *data0,
                           sceIpuRAW8 *data1, sceIpuRAW8 *data2, int width, int height)
{
    unsigned int half0;
    unsigned int half1;
    unsigned int half2;

    frame0->data = UNCACHED(data0);
    frame1->data = UNCACHED(data1);
    frame2->data = UNCACHED(data2);
    top0->data = UNCACHED(data0);
    top1->data = UNCACHED(data1);
    top2->data = UNCACHED(data2);
    half0 = width * height / 512 * sizeof(sceIpuRAW8);
    half0 += (unsigned int)data0;
    half1 = width * height / 512 * sizeof(sceIpuRAW8);
    half1 += (unsigned int)data1;
    half2 = width * height / 512 * sizeof(sceIpuRAW8);
    half2 += (unsigned int)data2;
    bottom0->data = UNCACHED(half0);
    bottom1->data = UNCACHED(half1);
    bottom2->data = UNCACHED(half2);
}

/* sends the IPU one of the default matrices, with the bit stream's DMA held meanwhile */
static void _setDefaultQM(MpegSys *sys, unsigned int cmd, unsigned char *qm)
{
    sceMpegCbData cbdata;
    int intr;

    cbdata.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(sys->mp, &cbdata);
    _waitIpuIdle(sys);
    *IPU_CMD = SCE_IPU_BCLR;
    _waitIpuIdle(sys);
    intr = DIntr();
    *D4_MADR = (unsigned int)qm & 0x0FFFFFFF;
    *D4_QWC = 4;
    *D4_CHCR = D_CHCR_STR_M | D_CHCR_DIR_M;
    if (intr) {
        EIntr();
    }
    _sendIpuCommand(sys, cmd);
    _waitIpuIdle(sys);
    cbdata.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(sys->mp, &cbdata);
}

/* MPEG-2's sequence extension: the high bits of the sizes and rates */
void _sequenceExtension(MpegSys *sys)
{
    unsigned int val;
    unsigned int profile_and_level;
    unsigned int horizontal_size_extension;
    unsigned int vertical_size_extension;
    unsigned int bit_rate_extension;
    unsigned int vbv_buffer_size_extension;

    sys->mpeg2 = 1;
    _ipuSetMPEG1(0);
    val = _nextBit(sys, 28);
    bit_rate_extension = (val >> 1) & 0xFFF;
    vertical_size_extension = (val >> 13) & 3;
    horizontal_size_extension = (val >> 15) & 3;
    sys->chroma_format = (val >> 17) & 3;
    if (sys->chroma_format != 1) {
        _Error(sys, "_chroma_format needs to be 1: 420");
    }
    sys->progressive_sequence = (val >> 19) & 1;
    profile_and_level = val >> 20;
    val = _nextBit(sys, 16);
    vbv_buffer_size_extension = val >> 8;
    if (profile_and_level != 0x48 && profile_and_level != 0x58 && profile_and_level != 0x44) {
        _Error(sys, "Unsupported profile/level");
    }
    sys->horizontal_size = (horizontal_size_extension << 12) | (sys->horizontal_size & 0xFFF);
    sys->vertical_size = (vertical_size_extension << 12) | (sys->vertical_size & 0xFFF);
    sys->bit_rate += bit_rate_extension << 18;
    sys->vbv_buffer_size += vbv_buffer_size_extension << 10;
}

void _sequenceDisplayExtension(MpegSys *sys)
{
    _nextBit(sys, 3);
    if (_nextBit(sys, 1)) {
        _nextBit(sys, 8);
        _nextBit(sys, 8);
        sys->matrix_coefficients = _nextBit(sys, 8);
    }
    sys->display_horizontal_size = _nextBit(sys, 14);
    _nextBit(sys, 1);
    sys->display_vertical_size = _nextBit(sys, 14);
}

void _sequenceScalableExtension(MpegSys *sys)
{
    _Error(sys, "_sequenceScalableExtension() is not implemented");
}

void _unknown_extension(MpegSys *sys)
{
    _Error(sys, "Unknown Extension");
}

void _pictureSpatialScalableExtension(MpegSys *sys)
{
    _Error(sys, "_pictureSpatialScalableExtension is not supported");
}

void _pictureTemporalScalableExtension(MpegSys *sys)
{
    _Error(sys, "_pictureTemporalScalableExtension is not supported");
}
