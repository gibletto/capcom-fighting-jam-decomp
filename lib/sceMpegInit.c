/* SCE's libmpeg: the decoder's interface, its callbacks, its allocator and the picture loop. */
#include "eekernel.h"
#include "eeregs.h"
#include "libdma.h"
#include "libipu.h"
#include "libmpeg.h"
#include "mpegsys.h"
#include "stddef.h"
#include "string.h"

static int _getpic(sceMpeg *mp);
static int _decodeOrSkip(sceMpeg *mp, int count, int n);

/* stops the IPU's channels and resets the IPU */
int sceMpegInit(void)
{
    int intr = DIntr();

    *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
    *D3_CHCR &= ~D_CHCR_STR_M;
    *D4_CHCR &= ~D_CHCR_STR_M;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
    if (intr) {
        EIntr();
    }
    *D3_QWC = 0;
    *D4_QWC = 0;
    sceIpuInit();
    return 1;
}

/* makes a decoder in work_area: its state first, the pictures allocated from the rest as sequences need them */
int sceMpegCreate(sceMpeg *mp, unsigned char *work_area, int work_area_size)
{
    MpegSys *sys;
    Alalc *alalc;
    unsigned int size;

    memset(work_area, 0, work_area_size);
    sys = (MpegSys *)(((unsigned int)work_area + 3) / 4 * 4);
    size = work_area_size - ((unsigned char *)sys - work_area);
    if (size < sizeof(MpegSys)) {
        _Error(sys, "The size of work area is too small");
        return 0;
    }
    mp->sys = sys;
    alalc = &sys->alalc;
    _alalcInit(alalc, (unsigned char *)(sys + 1), size - sizeof(MpegSys));
    mp->width = 0;
    mp->height = 0;
    mp->frameCount = 0;
    mp->pts = -1;
    mp->dts = -1;
    mp->flags = 0;
    mp->pts2nd = -1;
    mp->dts2nd = -1;
    mp->flags2nd = 0;
    sys->centerOffX[0] = 0;
    sys->centerOffX[1] = 0;
    sys->centerOffX[2] = 0;
    sys->centerOffY[0] = 0;
    sys->centerOffY[1] = 0;
    sys->centerOffY[2] = 0;
    sys->dispWidth = 0;
    sys->dispHeight = 0;
    sys->first_picture_structure = 0;
    sys->image = NULL;
    sys->imageWidth = 0;
    sys->imageHeight = 0;
    sys->imageMbs = 0;
    sys->brokenLink = 0;
    sys->ptmState = 0;
    sys->cb[sceMpegCbError].func = NULL;
    sys->cb[sceMpegCbNodata].func = NULL;
    sys->cb[sceMpegCbBackground].func = NULL;
    sys->cb[sceMpegCbTimeStamp].func = NULL;
    sys->cb[sceMpegCbStr].func = NULL;
    sys->ptm = -1;
    sys->cb[sceMpegCbStopDMA].func = _defStopDMA;
    sys->cb[sceMpegCbRestartDMA].func = _defRestartDMA;
    sys->block = _alalcAlloc(sys, alalc, 0x800, 8);
    sys->unused = 0;
    sys->imageData[0] = NULL;
    sys->imageData[1] = NULL;
    sys->imageData[2] = NULL;
    sys->ptsGapSet = 0;
    sys->ptsGap = 0;
    sys->lastPts = -1;
    sys->lastShowCount = 0;
    sys->ptsOdd = 0;
    sys->frameBase = 0;
    sys->ni = -1;
    sys->np = -1;
    sys->nb = -1;
    sys->mp = mp;
    sys->csc = 1;
    _clearOnce(sys);
    sceMpegReset(mp);
    sceMpegClearRefBuff(mp);
    sys->frames.forward = &sys->images[0];
    sys->frames.backward = &sys->images[1];
    sys->frames.bidirectional = &sys->images[2];
    sys->topFields.forward = &sys->images[3];
    sys->topFields.backward = &sys->images[4];
    sys->topFields.bidirectional = &sys->images[5];
    sys->bottomFields.forward = &sys->images[6];
    sys->bottomFields.backward = &sys->images[7];
    sys->bottomFields.bidirectional = &sys->images[8];
    _alalcSetDynamic(alalc);
    sys->maxTemporalReference = -1;
    sys->gopBase = 0;
    sys->pred = (void *)0x70003600;
    sys->gopStart = 0;
    return 1;
}

int sceMpegDelete(sceMpeg *mp)
{
    return 1;
}

/* gives the decoder size bytes of bit stream at p */
int sceMpegAddBs(sceMpeg *mp, long128 *p, int size)
{
    _sendDataToIPU(mp->sys, p, (size + 3 + 16) / 16 * 16);
    return 1;
}

/* decodes the next picture into rgb32, mbcount macroblocks at most */
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount)
{
    MpegSys *sys = mp->sys;

    sys->csc = 1;
    sys->image = UNCACHED(rgb32);
    sys->imageMbs = mbcount;
    sys->imageHeight = 0;
    sys->imageWidth = 0;
    return _getpic(mp);
}

/* decodes the next picture into raw8, without colour conversion */
int sceMpegGetPictureRAW8(sceMpeg *mp, sceIpuRAW8 *raw8, int mbcount)
{
    MpegSys *sys = mp->sys;

    sys->imageMbs = mbcount;
    sys->image = UNCACHED(raw8);
    sys->csc = 0;
    sys->imageHeight = 0;
    sys->imageWidth = 0;
    return _getpic(mp);
}

/* the same into a buffer mbw macroblocks wide and mbh high */
int sceMpegGetPictureRAW8xy(sceMpeg *mp, sceIpuRAW8 *raw8, int mbw, int mbh)
{
    MpegSys *sys = mp->sys;

    sys->imageHeight = mbh * 16;
    sys->image = UNCACHED(raw8);
    sys->imageMbs = mbw * mbh;
    sys->imageWidth = mbw * 16;
    sys->csc = 0;
    return _getpic(mp);
}

void sceMpegGetPictureAbort(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    sys->abort = 1;
}

/* how many I, P and B pictures of each group to decode (-1 all) */
void sceMpegSetDecodeMode(sceMpeg *mp, int ni, int np, int nb)
{
    MpegSys *sys = mp->sys;

    sys->ni = ni;
    sys->np = np;
    sys->nb = nb;
}

void sceMpegGetDecodeMode(sceMpeg *mp, int *ni, int *np, int *nb)
{
    MpegSys *sys = mp->sys;

    *ni = sys->ni;
    *np = sys->np;
    *nb = sys->nb;
}

int sceMpegIsEnd(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    return sys->isEnd;
}

int sceMpegIsRefBuffEmpty(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    return sys->refFrames == 0;
}

int sceMpegReset(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    sys->abort = 0;
    sys->isEnd = 0;
    sys->refFrames = 0;
    sys->state = STATE_NONE;
    mp->frameCount = 0;
    sys->frameBase = 0;
    sys->lastPts = -1;
    _clearEach(sys);
    sys->frame = 0;
    _initSeqAgain(sys);
    return 1;
}

int sceMpegClearRefBuff(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    if (sys->frames.forward) {
        sys->frames.forward->decoded = 0;
    }
    if (sys->topFields.forward) {
        sys->topFields.forward->decoded = 0;
    }
    if (sys->bottomFields.forward) {
        sys->bottomFields.forward->decoded = 0;
    }
    if (sys->frames.backward) {
        sys->frames.backward->decoded = 0;
    }
    if (sys->topFields.backward) {
        sys->topFields.backward->decoded = 0;
    }
    if (sys->bottomFields.backward) {
        sys->bottomFields.backward->decoded = 0;
    }
    return 1;
}

/* sets the callback of one type; returns the one it had */
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData)
{
    MpegSys *sys = mp->sys;
    sceMpegCallback old = sys->cb[type].func;

    sys->cb[type].func = callback;
    sys->cb[type].anyData = anyData;
    sys->cb[type].gp = GetGP();
    return old;
}

/* calls the callback of cbdata's type, if there is one, with its module's gp */
int _dispatchMpegCallback(sceMpeg *mp, sceMpegCbData *cbdata)
{
    int ret = 0;
    MpegSys *sys;

    if (mp != NULL && (sys = mp->sys) != NULL) {
        sceMpegCallback func = sys->cb[cbdata->type].func;

        if (func != NULL) {
            void *gp = SetGP(sys->cb[cbdata->type].gp);

            ret = func(mp, cbdata, sys->cb[cbdata->type].anyData);
            __asm__ __volatile__("move $gp, %0" : : "r"(gp));
        }
    }
    return ret;
}

int _dispatchMpegCbNodata(sceMpeg *mp)
{
    sceMpegCbData cbdata;

    cbdata.type = sceMpegCbNodata;
    _dispatchMpegCallback(mp, &cbdata);
    return 1;
}

int sceMpegSetDefaultPtsGap(sceMpeg *mp, long gap)
{
    MpegSys *sys = mp->sys;

    sys->ptsGapSet = 1;
    sys->ptsGap = gap;
    return 1;
}

int sceMpegResetDefaultPtsGap(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    sys->ptsGapSet = 0;
    sys->ptsGap = 0;
    return 1;
}

int sceMpegSetImageBuff(sceMpeg *mp, void *buff)
{
    MpegSys *sys = mp->sys;

    sys->image = buff;
    return 1;
}

int sceMpegDispWidth(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    return sys->dispWidth;
}

int sceMpegDispHeight(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    return sys->dispHeight;
}

int *sceMpegDispCenterOffX(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    return sys->centerOffX;
}

/* returns centerOffX, as sceMpegDispCenterOffX does */
int *sceMpegDispCenterOffY(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    return sys->centerOffX;
}

int sceSetBrokenLink(sceMpeg *mp, int brokenLink)
{
    MpegSys *sys = mp->sys;
    int old = sys->brokenLink;

    sys->brokenLink = brokenLink;
    return old;
}

/* the time stamp the next picture given out takes */
int sceSetPtm(sceMpeg *mp, long ptm)
{
    MpegSys *sys = mp->sys;

    sys->ptm = ptm;
    sys->ptmState = 1;
    return 1;
}

void _alalcInit(Alalc *alalc, unsigned char *base, unsigned int size)
{
    alalc->base = base;
    alalc->size = size;
    alalc->cur = base;
    alalc->fixed = base;
}

/* what is allocated from now on, _alalcFree gives back */
void _alalcSetDynamic(Alalc *alalc)
{
    alalc->fixed = alalc->cur;
}

void _alalcFree(Alalc *alalc)
{
    alalc->cur = alalc->fixed;
}

unsigned char *_alalcAlloc(MpegSys *sys, Alalc *alalc, unsigned int size, unsigned int align)
{
    unsigned char *p = (unsigned char *)(((unsigned int)alalc->cur + align - 1) / align * align);
    unsigned char *end = p + size;

    if (end <= alalc->base + alalc->size) {
        alalc->cur = end;
    } else {
        _Error(sys, "work area size is too small");
        p = NULL;
    }
    return p;
}

int _alalcRest(Alalc *alalc)
{
    return alalc->base + alalc->size - alalc->cur;
}

/* decodes or skips pictures until one is given out or the stream ends */
static int _getpic(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;
    int ret = 0;
    int code = 1;

    sys->isEnd = 0;
    if ((unsigned int)sys->image & 0x3F) {
        _Error1(sys, "image buffer needs to be aligned to 64byte boundary(0x%08x)", (int)sys->image);
        return -1;
    }
    if (sys->abort) {
        scePrintf("Need to re-setup libipu since sceMpegGetPicture was aborted\n");
        return -1;
    }
    sys->output = 0;
    do {
        if (ret != -1) {
            do {
                code = _nextHeader(sys);
                if (code < 0) {
                    return -1;
                }
            } while (code != 0 && sys->picture_structure != sys->first_picture_structure && sys->mpeg2);
        }
        switch (code) {
        case 0:
            _sceMpegFlush(mp);
            sys->isEnd = 1;
            break;
        case 1:
            sys->bCount = 0;
            sys->pCount = 0;
            sys->iCount = 0;
            ret = _decodeOrSkip(mp, 0, sys->ni);
            sys->iCount++;
            break;
        case 2:
            ret = _decodeOrSkip(mp, sys->pCount, sys->np);
            sys->pCount++;
            break;
        case 3:
        case 4:
            ret = _decodeOrSkip(mp, sys->bCount, sys->nb);
            sys->bCount++;
            break;
        }
        if (sys->abort) {
            scePrintf("sceMpegGetPicture is aborted\n");
            return -1;
        }
        if (sys->output) {
            return 1;
        }
    } while (!sys->isEnd);
    return 1;
}

/* a frame picture: decoded if it is among the first n of its type, else skipped */
static int _decodeOrSkipFrame(sceMpeg *mp, int count, int n)
{
    MpegSys *sys = mp->sys;
    int skip = 0;
    int ret;

    if (n == -1 || count < n) {
        if (sys->state == STATE_NONE) {
            mp->frameCount = 0;
            sys->state = STATE_DECODING;
        }
        ret = _updateRefImage(sys, 0);
        ret = ret && _decPicture(sys);
    } else {
        ret = _updateRefImage(sys, 0);
        skip = 1;
        _dispatchMpegCbNodata(mp);
    }
    if (sys->abort) {
        return 0;
    }
    _outputFrame(sys, sys->frame, sys->refFrames);
    if (sys->picture_structure != FRAME_PICTURE && !skip) {
        sys->secondField = !sys->secondField;
    }
    mp->frameCount = sys->frame - sys->frameBase;
    if (!sys->secondField) {
        sys->frame++;
        sys->refFrames++;
    }
    return ret;
}

static int _decodeOrSkipField(sceMpeg *mp, int count, int n);

static int _decodeOrSkip(sceMpeg *mp, int count, int n)
{
    MpegSys *sys = mp->sys;

    if (sys->picture_structure != FRAME_PICTURE) {
        return _decodeOrSkipField(mp, count, n);
    }
    return _decodeOrSkipFrame(mp, count, n);
}

/* a field picture and the field that completes its frame */
static int _decodeOrSkipField(sceMpeg *mp, int count, int n)
{
    MpegSys *sys = mp->sys;
    int decode = 0;
    int ret;
    int code;
    int other;

    sys->secondField = 0;
    if (n == -1 || count < n) {
        decode = 1;
    }
    if (sys->state == STATE_NONE) {
        mp->frameCount = 0;
        sys->state = STATE_DECODING;
    }
    if (_updateRefImage(sys, 0) && decode) {
        _decPicture(sys);
    }
    if (sys->abort) {
        return 0;
    }
    sys->secondField = 1;
    code = _nextHeader(sys);
    if (code == 0) {
        _sceMpegFlush(mp);
        sys->isEnd = 1;
        return 0;
    }
    other = sys->first_picture_structure == TOP_FIELD ? BOTTOM_FIELD : TOP_FIELD;
    if (sys->picture_structure != other) {
        return -1;
    }
    ret = _updateRefImage(sys, 1);
    if (ret) {
        ret = 1;
    }
    ret = ret && decode && _decPicture(sys);
    if (sys->abort) {
        return 0;
    }
    _outputFrame(sys, sys->frame, sys->refFrames);
    sys->secondField = 0;
    mp->frameCount = sys->frame - sys->frameBase;
    sys->frame++;
    sys->refFrames++;
    if (!decode) {
        _dispatchMpegCbNodata(mp);
    }
    return ret;
}

/* gives out the last reference picture at the stream's end */
int _sceMpegFlush(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;
    int ret = 0;

    if (sys->refFrames && sys->state) {
        _lastFrame(sys);
        ret = 1;
        mp->frameCount = sys->frame - sys->frameBase;
        sys->refFrames = 0;
    }
    return ret;
}
