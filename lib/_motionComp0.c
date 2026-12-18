/* SCE's libmpeg: the picture layer and below. The headers are read through the IPU's bit stream commands, the
   macroblocks' coefficients come from BDEC, and the motion compensation runs on the scratchpad with routines
   written for the EE's multimedia instructions. The macroblock layer follows the MPEG Software Simulation Group's
   mpeg2decode, whose names its variables keep. */
#include "eekernel.h"
#include "eeregs.h"
#include "eestruct.h"
#include "libipu.h"
#include "libmpeg.h"
#include "mpegsys.h"
#include "stddef.h"
#include "stdio.h"

#define NODATA_COUNT 5000 /* turns of a wait for the IPU before the caller is asked for data */

/* the start codes */
#define PICTURE_START_CODE 0x100
#define SLICE_START_CODE_MIN 0x101
#define SLICE_START_CODE_MAX 0x1AF
#define USER_DATA_START_CODE 0x1B2
#define SEQUENCE_HEADER_CODE 0x1B3
#define EXTENSION_START_CODE 0x1B5
#define SEQUENCE_END_CODE 0x1B7
#define GROUP_START_CODE 0x1B8

/* macroblock_type's bits */
#define MACROBLOCK_INTRA 1
#define MACROBLOCK_PATTERN 2
#define MACROBLOCK_MOTION_BACKWARD 4
#define MACROBLOCK_MOTION_FORWARD 8
#define MACROBLOCK_QUANT 16

/* motion_type: frame pictures have no 16x8 and field pictures no frame prediction */
#define MC_FIELD 1
#define MC_FRAME 2
#define MC_16X8 2
#define MC_DMV 3

/* mv_format */
#define MV_FIELD 0
#define MV_FRAME 1

/* VDEC's macroblock_address_increment codes past 33 */
#define MBAI_STUFFING 34
#define MBAI_ESCAPE 35

/* a source chain tag */
typedef struct {
    unsigned long tag;
    unsigned long data;
} DmaTag;

#define REF_QWC (2 * sizeof(sceIpuRAW8) / 16) /* a reference's transfer: two macroblocks of a column */

void _getAllRefs(MpegSys *sys, int bx, int by, int macroblock_type, int motion_type, int PMV[2][2][2],
                 int motion_vertical_field_select[2][2], int dmvector[2]);
void _getRef0(MpegSys *sys, RefImage *image, int srcField, int dstField, int yoff, int h, int bx, int by, int dx,
              int dy, int field, int average);
static void _doMC(MpegSys *sys, int no);
void _rix_000(McRef *ref);
void _ri0_000(McRef *ref);
void _rix_001(McRef *ref);
void _ri0_001(McRef *ref);
void _rix_010(McRef *ref);
void _ri0_010(McRef *ref);
void _rix_011(McRef *ref);
void _ri0_011(McRef *ref);
void _rix_100(McRef *ref);
void _ri0_100(McRef *ref);
void _rix_101(McRef *ref);
void _ri0_101(McRef *ref);
void _rix_110(McRef *ref);
void _ri0_110(McRef *ref);
void _rix_111(McRef *ref);
void _ri0_111(McRef *ref);
void _copyAddRefImage(sceIpuRAW8 *dst, void *pred, void *diff);
void _copyRefImage(sceIpuRAW8 *dst, void *src);
int _waitBdecOut(MpegSys *sys);
int _dmVector(MpegSys *sys);
void _dualPrimeVector(MpegSys *sys, int DMV[2][2], int dmvector[2], int mvx, int mvy);
int _mbAddressIncrement(MpegSys *sys);
int _pictureData0(MpegSys *sys);
static int _slice0(MpegSys *sys, int MBAmax);
static int _skipMB0(MpegSys *sys, int PMV[2][2][2], int *motion_type, int motion_vertical_field_select[2][2],
                    int *macroblock_type);
static int _decMB0(MpegSys *sys, int *macroblock_type, int *motion_type, int *dct_type, int PMV[2][2][2],
                   int motion_vertical_field_select[2][2], int dmvector[2]);
void _motionVectors(MpegSys *sys, int PMV[2][2][2], int dmvector[2], int motion_vertical_field_select[2][2], int s,
                    int motion_vector_count, int mv_format, int h_r_size, int v_r_size, int dmv, int mvscale);
void _motionVector(MpegSys *sys, int *PMV, int *dmvector, int h_r_size, int v_r_size, int dmv, int mvscale,
                   int full_pel_vector);
unsigned long _waitIpuIdle64(MpegSys *sys);
int _ipuVdec(MpegSys *sys, int table);
unsigned int _peepBit(MpegSys *sys, int bits);
void _flushBuf(MpegSys *sys, int bits);
void _nextStartCode(MpegSys *sys);
int _sliceB(MpegSys *sys);
void _pictureHeader(MpegSys *sys);
void _pictureCodingExtension(MpegSys *sys);
void _extrainfo(MpegSys *sys);
static void _updateTempTackData(MpegSys *sys, int temporal_reference);
void _groupOfPicturesHeader(MpegSys *sys);
void _quantMatrixExtension(MpegSys *sys);
void _pictureDisplayExtension(MpegSys *sys);
void _copyrightExtension(MpegSys *sys);
static int _isOutSizeOK(MpegSys *sys, RefImage *image);
void _cpr8(MpegSys *sys, RefImage *image);
static void _markOutput(MpegSys *sys);
static void _getPtsDtsFlags(MpegSys *sys, RefImage *image, long *pts, long *dts, unsigned long *flags);
static void dmaRefImage(MpegSys *sys);
static void receiveDataFromIPU(void *dst, int size);

/* the fetches by (averaged << 2) | (half a pel across << 1) | half a pel down */
static void (*_rix[8])(McRef *ref) = {
    _rix_000, _rix_001, _rix_010, _rix_011, _rix_100, _rix_101, _rix_110, _rix_111,
};
static void (*_ri0[8])(McRef *ref) = {
    _ri0_000, _ri0_001, _ri0_010, _ri0_011, _ri0_100, _ri0_101, _ri0_110, _ri0_111,
};

/* by command: after it the bits kept in the work area are not the stream's next ones */
int _isDirty[10] = { 1, 1, 0, 0, 0, 1, 1, 1, 1, 1 };

/* the field times a frame is shown for, by progressive_sequence, progressive_frame, top_field_first and
   repeat_first_field; 0 for what the standard forbids */
unsigned int _showCount[16] = { 2, 0, 2, 0, 2, 3, 2, 3, 0, 0, 0, 0, 2, 4, 0, 6 };

/* waits while the IPU runs a command with no error, unless the picture is aborted */
static inline void waitIdle(MpegSys *sys)
{
    int count = 0;

    while ((*IPU_CTRL & (IPU_CTRL_BUSY_M | IPU_CTRL_ECD_M)) == IPU_CTRL_BUSY_M && !sys->abort) {
        if (count++ > NODATA_COUNT) {
            _dispatchMpegCbNodata(sys->mp);
            count = 0;
        }
    }
}

/* starts a command */
static inline void sendCommand(MpegSys *sys, unsigned int cmd)
{
    *IPU_CMD = cmd;
    sys->dirty = _isDirty[cmd >> 28];
}

/* stops the IPU's two channels and resets it: the picture was given up */
static inline void abortIpu(void)
{
    int intr = DIntr();

    *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
    *D4_CHCR = 0;
    *D3_CHCR = 0;
    *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
    if (intr) {
        EIntr();
    }
    *D3_QWC = 0;
    *D4_QWC = 0;
    *IPU_CTRL = IPU_CTRL_RST_M;
}

/* the bit stream's next 32 bits, and how many of them are there */
static inline void readTop(MpegSys *sys)
{
    unsigned int bp = *IPU_BP;
    long top = *IPU_TOP;

    sys->bits = top;
    if (top < 0) {
        sys->bitCount = -(bp & 0x1F) & 0x1F;
    } else {
        sys->bitCount = 32;
    }
}


/* sets a macroblock's motion compensation up: its references go to the scratchpad while BDEC decodes its
   blocks. 0 when its motion type is wrong. */
static int _motionComp0(MpegSys *sys, int MBA, int MBAinc, int macroblock_type, int motion_type, int PMV[2][2][2],
                 int motion_vertical_field_select[2][2], int dmvector[2])
{
    int intra = macroblock_type & MACROBLOCK_INTRA;
    int row = MBA / sys->mbWidth;
    int column = MBA % sys->mbWidth;
    int bx = column << 4;
    int by = row << 4;
    RefImage *image;

    if (intra) {
        while ((*D9_CHCR >> 8) & 1) {
        }
        sys->mc[sys->mcNo].predicted = 0;
    } else {
        if (motion_type < MC_FIELD || motion_type > MC_DMV) {
            _Error1(sys, "Invalid modion type -- ignored(%d)", motion_type);
            sys->error = 1;
            return 0;
        }
        _getAllRefs(sys, bx, by, macroblock_type, motion_type, PMV, motion_vertical_field_select,
                    dmvector);
        while ((*D9_CHCR >> 8) & 1) {
        }
        dmaRefImage(sys);
        sys->mc[sys->mcNo].predicted = 1;
    }
    if (MBAinc == 1 && (macroblock_type & MACROBLOCK_PATTERN)) {
        sys->mc[sys->mcNo].pattern = 1;
    } else {
        sys->mc[sys->mcNo].pattern = 0;
    }
    sys->mc[sys->mcNo].intra = intra;
    if (sys->picture_structure == FRAME_PICTURE) {
        sys->mc[sys->mcNo].dst = &sys->frames.current->data[column * sys->frames.current->mbHeight + row];
    } else {
        image = sys->picture_structure == BOTTOM_FIELD ? sys->bottomFields.current : sys->topFields.current;
        sys->mc[sys->mcNo].dst = &image->data[column * image->mbHeight + row];
    }
    return 1;
}

/* fetches the references a macroblock's motion type takes: the forward ones, then the backward ones averaged in */
void _getAllRefs(MpegSys *sys, int bx, int by, int macroblock_type, int motion_type, int PMV[2][2][2],
                        int motion_vertical_field_select[2][2], int dmvector[2])
{
    int DMV[2][2];
    RefImage *fields[2][2];
    int average = 0;
    int currentfield;
    int same = 1;

    sys->mc[sys->mcNo].refs = 0;
    if ((macroblock_type & MACROBLOCK_MOTION_FORWARD) || sys->picture_coding_type == P_TYPE) {
        if (sys->picture_structure == FRAME_PICTURE) {
            if (motion_type == MC_FRAME || !(macroblock_type & MACROBLOCK_MOTION_FORWARD)) {
                _getRef0(sys, sys->frames.forward, 0, 0, 0, 16, bx, by, PMV[0][0][0], PMV[0][0][1], 0, 0);
            } else if (motion_type == MC_FIELD) {
                _getRef0(sys, sys->frames.forward, motion_vertical_field_select[0][0], 0, 0, 8, bx, by,
                         PMV[0][0][0], PMV[0][0][1] >> 1, 1, 0);
                _getRef0(sys, sys->frames.forward, motion_vertical_field_select[1][0], 1, 0, 8, bx, by,
                         PMV[1][0][0], PMV[1][0][1] >> 1, 1, 0);
            } else if (motion_type == MC_DMV) {
                _dualPrimeVector(sys, DMV, dmvector, PMV[0][0][0], PMV[0][0][1] >> 1);
                _getRef0(sys, sys->frames.forward, 0, 0, 0, 8, bx, by, PMV[0][0][0], PMV[0][0][1] >> 1, 1, 0);
                _getRef0(sys, sys->frames.forward, 1, 0, 0, 8, bx, by, DMV[0][0], DMV[0][1], 1, 1);
                _getRef0(sys, sys->frames.forward, 1, 1, 0, 8, bx, by, PMV[0][0][0], PMV[0][0][1] >> 1, 1, 0);
                _getRef0(sys, sys->frames.forward, 0, 1, 0, 8, bx, by, DMV[1][0], DMV[1][1], 1, 1);
            } else {
                _Error1(sys, "(a) invalid motion_type(%d)-0", motion_type);
            }
        } else {
            currentfield = sys->picture_structure == BOTTOM_FIELD;
            fields[0][0] = sys->topFields.forward;
            fields[0][1] = sys->bottomFields.forward;
            fields[1][0] = sys->topFields.backward;
            fields[1][1] = sys->bottomFields.backward;
            /* a P picture's second field may take the first, which is in the same frame */
            if (sys->picture_coding_type == P_TYPE && sys->secondField &&
                currentfield != motion_vertical_field_select[0][0]) {
                same = 1;
            } else {
                same = 0;
            }
            if (motion_type == MC_FIELD || !(macroblock_type & MACROBLOCK_MOTION_FORWARD)) {
                _getRef0(sys, fields[same][motion_vertical_field_select[0][0]], 0, 0, 0, 16, bx, by, PMV[0][0][0],
                         PMV[0][0][1], 0, 0);
            } else if (motion_type == MC_16X8) {
                _getRef0(sys, fields[same][motion_vertical_field_select[0][0]], 0, 0, 0, 8, bx, by, PMV[0][0][0],
                         PMV[0][0][1], 0, 0);
                if (sys->picture_coding_type == P_TYPE && sys->secondField &&
                    currentfield != motion_vertical_field_select[1][0]) {
                    same = 1;
                } else {
                    same = 0;
                }
                _getRef0(sys, fields[same][motion_vertical_field_select[1][0]], 0, 0, 8, 8, bx, by, PMV[1][0][0],
                         PMV[1][0][1], 0, 0);
            } else if (motion_type == MC_DMV) {
                if (sys->secondField) {
                    same = 1;
                } else {
                    same = 0;
                }
                _dualPrimeVector(sys, DMV, dmvector, PMV[0][0][0], PMV[0][0][1]);
                _getRef0(sys, fields[0][currentfield], 0, 0, 0, 16, bx, by, PMV[0][0][0], PMV[0][0][1], 0, 0);
                _getRef0(sys, fields[same][!currentfield], 0, 0, 0, 16, bx, by, DMV[0][0], DMV[0][1], 0, 1);
            } else {
                _Error1(sys, "(b) invalid motion_type(%d)-1", motion_type);
            }
        }
        average = 1;
    }
    if (macroblock_type & MACROBLOCK_MOTION_BACKWARD) {
        if (sys->picture_structure == FRAME_PICTURE) {
            int field = 1;

            if (motion_type == MC_FRAME) {
                _getRef0(sys, sys->frames.backward, 0, 0, 0, 16, bx, by, PMV[0][1][0], PMV[0][1][1], 0, average);
            } else {
                _getRef0(sys, sys->frames.backward, motion_vertical_field_select[0][1], 0, 0, 8, bx, by,
                         PMV[0][1][0], PMV[0][1][1] >> 1, field, average);
                _getRef0(sys, sys->frames.backward, motion_vertical_field_select[1][1], 1, 0, 8, bx, by,
                         PMV[1][1][0], PMV[1][1][1] >> 1, field, average);
            }
        } else {
            if (motion_type == MC_FIELD) {
                _getRef0(sys, motion_vertical_field_select[0][1] ? sys->bottomFields.backward : sys->topFields.backward,
                         0, 0, 0, 16, bx, by, PMV[0][1][0], PMV[0][1][1], 0, average);
            } else if (motion_type == MC_16X8) {
                _getRef0(sys, motion_vertical_field_select[0][1] ? sys->bottomFields.backward : sys->topFields.backward,
                         0, 0, 0, 8, bx, by, PMV[0][1][0], PMV[0][1][1], 0, average);
                _getRef0(sys, motion_vertical_field_select[1][1] ? sys->bottomFields.backward : sys->topFields.backward,
                         0, 0, 8, 8, bx, by, PMV[1][1][0], PMV[1][1][1], 0, average);
            } else {
                _Error1(sys, "(c) invalid motion_type(%d)-2", motion_type);
            }
        }
    }
}

/* one reference block: where its two columns are in the picture, and how its luma and chroma are fetched
   from them into the prediction */
void _getRef0(MpegSys *sys, RefImage *image, int srcField, int dstField, int yoff, int h, int bx, int by, int dx,
              int dy, int field, int average)
{
    int n;
    McRef *luma;
    McRef *chroma;
    unsigned char *pred;
    unsigned char *block;
    unsigned char *cblock;
    int lumaOp;
    int chromaOp;
    int x;
    int y;
    int mbx;
    int mby;
    int mb;
    int hx;
    int hy;
    int cdx;
    int cdy;
    int ch;
    int cyoff;
    int cmbx;
    int cmby;
    int which;

    n = sys->mc[sys->mcNo].refs;
    luma = &sys->mc[sys->mcNo].lumaRef[n];
    chroma = &sys->mc[sys->mcNo].chromaRef[n];
    pred = sys->pred;

    /* the luma block: its macroblock in the picture, and where it starts in that */
    x = (dx >> 1) + bx;
    if (field) {
        y = ((dy >> 1) << 1) + (yoff + srcField) + by;
    } else {
        y = (dy >> 1) + (yoff + srcField) + by;
    }
    mbx = x >> 4;
    mby = y >> 4;
    mb = mbx * image->mbHeight + mby;
    y -= mby << 4;
    hx = dx & 1;
    hy = dy & 1;
    luma->shift = x - (mbx << 4);
    luma->dst = pred + ((dstField + yoff) << 5);
    /* the rows the macroblock has, and those from the one below it; half a pel down reads a row more */
    if (hy) {
        if (y + (h << field) >= 16) {
            luma->rows = (16 >> field) - (y >> field) - 1;
            luma->rows2 = h - luma->rows;
        } else {
            luma->rows = h;
            luma->rows2 = 0;
        }
    } else {
        if (y + (h << field) > 16) {
            luma->rows = (16 >> field) - (y >> field);
            luma->rows2 = h - luma->rows;
        } else {
            luma->rows = h;
            luma->rows2 = 0;
        }
    }
    block = (unsigned char *)sys->mc[sys->mcNo].work + n * (4 * sizeof(sceIpuRAW8));
    luma->src0 = block + y * 16;
    luma->src1 = block + (y * 16 + 2 * sizeof(sceIpuRAW8));
    luma->stride = 16 << field;
    lumaOp = (average << 2) | (hx << 1) | hy;

    /* the chroma block, at half the vector: it may start in another of the four macroblocks */
    cdx = dx / 2;
    cdy = dy / 2;
    ch = h >> 1;
    cyoff = yoff >> 1;
    x = (cdx >> 1) + (bx >> 1);
    if (field) {
        y = ((cdy >> 1) << 1) + (cyoff + srcField) + (by >> 1);
    } else {
        y = (cdy >> 1) + (cyoff + srcField) + (by >> 1);
    }
    cmbx = x >> 3;
    cmby = y >> 3;
    y -= cmby << 3;
    hx = cdx & 1;
    hy = cdy & 1;
    chroma->shift = x - (cmbx << 3);
    /* the prediction's samples are 16 bits wide: its chroma rows follow the 16 of luma */
    chroma->dst = pred + (((dstField + cyoff) << 4) + 0x200);
    if (hy) {
        if (y + (ch << field) >= 8) {
            chroma->rows = (8 >> field) - (y >> field) - 1;
            chroma->rows2 = ch - chroma->rows;
        } else {
            chroma->rows = ch;
            chroma->rows2 = 0;
        }
    } else {
        if (y + (ch << field) > 8) {
            chroma->rows = (8 >> field) - (y >> field);
            chroma->rows2 = ch - chroma->rows;
        } else {
            chroma->rows = ch;
            chroma->rows2 = 0;
        }
    }
    which = ((cmbx - mbx) << 1) + (cmby - mby);
    cblock = block + which * sizeof(sceIpuRAW8);
    chroma->src0 = cblock + (y * 8 + offsetof(sceIpuRAW8, cb));
    chroma->src1 = cblock + (y * 8 + (2 * sizeof(sceIpuRAW8) + offsetof(sceIpuRAW8, cb)));
    chroma->stride = 8 << field;
    chromaOp = (average << 2) | (hx << 1) | hy;

    sys->mc[sys->mcNo].left[n] = &image->data[mb];
    sys->mc[sys->mcNo].right[n] = &image->data[mb + image->mbHeight];
    sys->mc[sys->mcNo].luma[n] = _rix[lumaOp];
    sys->mc[sys->mcNo].chroma[n] = _ri0[chromaOp];
    sys->mc[sys->mcNo].refs++;
}

/* builds a macroblock in the picture: its references are fetched into the prediction, and BDEC's blocks added */
static void _doMC(MpegSys *sys, int no)
{
    int i;

    if (sys->mc[no].predicted) {
        for (i = 0; i < sys->mc[no].refs; i++) {
            sys->mc[no].luma[i](&sys->mc[no].lumaRef[i]);
            sys->mc[no].chroma[i](&sys->mc[no].chromaRef[i]);
        }
    }
    if (sys->mc[no].intra && sys->mc[no].skipped) {
        _Error(sys, "intra && skip MB");
    }
    if (sys->mc[no].intra) {
        _copyRefImage(sys->mc[no].dst, sys->mc[no].diff);
    } else if (sys->mc[no].skipped) {
        _copyRefImage(sys->mc[no].dst, sys->pred);
    } else {
        _copyAddRefImage(sys->mc[no].dst, sys->pred, sys->mc[no].diff);
    }
}

/* the fetches, hand-written with the EE's multimedia instructions. _rix's take a luma block and _ri0's a chroma
   block; the digits are the table's index: averaged with the prediction, half a pel across, half a pel down. */
void _rix_000(McRef *ref)
{
    __asm__(".set noreorder\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "sll $11, $12, 1\n"
            "addiu $15, $0, -1\n"
            "mtsab $13, 0\n"
            "1:\n"
            "lq $8, 0($5)\n"
            "addi $7, $7, -1\n"
            "lq $9, 0($6)\n"
            "addu $5, $5, $12\n"
            "qfsrv $10, $9, $8\n"
            "pextlb $8, $0, $10\n"
            "pextub $9, $0, $10\n"
            "sq $8, 0($14)\n"
            "addu $6, $6, $12\n"
            "sq $9, 16($14)\n"
            "bgtz $7, 1b\n"
            "addu $14, $14, $11\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $10, $15, $7\n"
            "bnez $10, 1b\n"
            "move $15, $0\n"
            ".set reorder\n");
}

void _ri0_000(McRef *ref)
{
    __asm__(".set noreorder\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "sll $11, $12, 1\n"
            "mtsab $13, 0\n"
            "addiu $24, $0, -1\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "addiu $15, $0, -1\n"
            "2:\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "qfsrv $9, $8, $8\n"
            "pextlb $8, $0, $9\n"
            "sq $8, 0($14)\n"
            "addi $7, $7, -1\n"
            "addu $5, $5, $12\n"
            "addu $14, $14, $11\n"
            "bgtz $7, 2b\n"
            "addu $6, $6, $12\n"
            "addiu $5, $5, 320\n"
            "addiu $6, $6, 320\n"
            "lw $7, 12($4)\n"
            "and $10, $15, $7\n"
            "bnez $10, 2b\n"
            "move $15, $0\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "bnez $24, 1b\n"
            "move $24, $0\n"
            ".set reorder\n");
}

void _rix_001(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $24, 16($4)\n"
            "lq $8, 0($5)\n"
            "sll $12, $24, 1\n"
            "lq $9, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $10, $9, $8\n"
            "pextlb $8, $0, $10\n"
            "addiu $11, $0, -1\n"
            "beqz $7, 2f\n"
            "pextub $9, $0, $10\n"
            "1:\n"
            "addu $5, $5, $24\n"
            "addu $6, $6, $24\n"
            "lq $10, 0($5)\n"
            "lq $15, 0($6)\n"
            "qfsrv $2, $15, $10\n"
            "pextlb $10, $0, $2\n"
            "addi $7, $7, -1\n"
            "pextub $15, $0, $2\n"
            "paddh $2, $8, $10\n"
            "paddh $3, $9, $15\n"
            "por $8, $10, $0\n"
            "por $9, $15, $0\n"
            "paddh $2, $2, $25\n"
            "paddh $3, $3, $25\n"
            "psrlh $2, $2, 1\n"
            "psrlh $3, $3, 1\n"
            "sq $2, 0($14)\n"
            "sq $3, 16($14)\n"
            "bgtz $7, 1b\n"
            "addu $14, $14, $12\n"
            "2:\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $10, $11, $7\n"
            "bnez $10, 1b\n"
            "move $11, $0\n"
            ".set reorder\n");
}

void _ri0_001(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "addiu $11, $0, 1\n"
            "sll $24, $12, 1\n"
            "mtsab $13, 0\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "qfsrv $8, $8, $8\n"
            "ori $11, $11, 32768\n"
            "beqz $7, 3f\n"
            "pextlb $15, $0, $8\n"
            "2:\n"
            "addu $5, $5, $12\n"
            "addu $6, $6, $12\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $10, $0, $8\n"
            "addi $7, $7, -1\n"
            "paddh $9, $10, $15\n"
            "por $15, $10, $0\n"
            "paddh $10, $9, $25\n"
            "psrlh $10, $10, 1\n"
            "sq $10, 0($14)\n"
            "bgtz $7, 2b\n"
            "addu $14, $14, $24\n"
            "3:\n"
            "psrah $10, $11, 15\n"
            "addiu $5, $5, 320\n"
            "lw $7, 12($4)\n"
            "addiu $6, $6, 320\n"
            "and $10, $10, $7\n"
            "bnez $10, 2b\n"
            "andi $11, $11, 32767\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "andi $10, $11, 1\n"
            "bnez $10, 1b\n"
            "andi $11, $11, 65534\n"
            ".set reorder\n");
}

void _rix_010(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "addiu $24, $0, 1\n"
            "lw $9, 16($4)\n"
            "sll $8, $9, 1\n"
            "addiu $11, $0, -1\n"
            "1:\n"
            "lq $10, 0($5)\n"
            "lq $15, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $2, $15, $10\n"
            "qfsrv $3, $10, $15\n"
            "pextlb $10, $0, $2\n"
            "addi $7, $7, -1\n"
            "pextub $15, $0, $2\n"
            "mtsab $24, 0\n"
            "qfsrv $3, $3, $2\n"
            "pextlb $2, $0, $3\n"
            "pextub $3, $0, $3\n"
            "paddh $10, $10, $2\n"
            "paddh $15, $15, $3\n"
            "paddh $2, $10, $25\n"
            "paddh $3, $15, $25\n"
            "psrlh $2, $2, 1\n"
            "psrlh $3, $3, 1\n"
            "sq $2, 0($14)\n"
            "sq $3, 16($14)\n"
            "addu $5, $5, $9\n"
            "addu $6, $6, $9\n"
            "bgtz $7, 1b\n"
            "addu $14, $14, $8\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $12, $11, $7\n"
            "bnez $12, 1b\n"
            "move $11, $0\n"
            ".set reorder\n");
}

void _ri0_010(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "addiu $24, $0, 1\n"
            "addiu $12, $0, -1\n"
            "lw $3, 16($4)\n"
            "sll $2, $3, 1\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "addiu $11, $0, -1\n"
            "2:\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "mtsab $13, 0\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $9, $0, $8\n"
            "addi $7, $7, -1\n"
            "addu $5, $5, $3\n"
            "addu $6, $6, $3\n"
            "mtsab $24, 0\n"
            "qfsrv $10, $0, $8\n"
            "pextlb $8, $0, $10\n"
            "paddh $10, $9, $8\n"
            "paddh $10, $10, $25\n"
            "psrlh $10, $10, 1\n"
            "sq $10, 0($14)\n"
            "bgtz $7, 2b\n"
            "addu $14, $14, $2\n"
            "addiu $5, $5, 320\n"
            "addiu $6, $6, 320\n"
            "lw $7, 12($4)\n"
            "and $10, $11, $7\n"
            "bnez $10, 2b\n"
            "move $11, $0\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "bnez $12, 1b\n"
            "move $12, $0\n"
            ".set reorder\n");
}

void _rix_011(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "psllh $25, $25, 1\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "addiu $24, $0, 1\n"
            "lq $8, 0($5)\n"
            "lq $9, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $10, $9, $8\n"
            "qfsrv $15, $8, $9\n"
            "pextlb $8, $0, $10\n"
            "pextub $9, $0, $10\n"
            "addiu $11, $0, -1\n"
            "mtsab $24, 0\n"
            "qfsrv $15, $15, $10\n"
            "pextlb $10, $0, $15\n"
            "pextub $15, $0, $15\n"
            "paddh $8, $8, $10\n"
            "beqz $7, 2f\n"
            "paddh $9, $9, $15\n"
            "1:\n"
            "addu $5, $5, $12\n"
            "addu $6, $6, $12\n"
            "lq $10, 0($5)\n"
            "lq $15, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $2, $15, $10\n"
            "qfsrv $3, $10, $15\n"
            "pextlb $10, $0, $2\n"
            "addi $7, $7, -1\n"
            "pextub $15, $0, $2\n"
            "mtsab $24, 0\n"
            "qfsrv $3, $3, $2\n"
            "pextlb $2, $0, $3\n"
            "pextub $3, $0, $3\n"
            "paddh $10, $10, $2\n"
            "paddh $15, $15, $3\n"
            "paddh $2, $8, $10\n"
            "paddh $3, $9, $15\n"
            "por $8, $10, $0\n"
            "por $9, $15, $0\n"
            "paddh $2, $2, $25\n"
            "paddh $3, $3, $25\n"
            "psrlh $2, $2, 2\n"
            "psrlh $3, $3, 2\n"
            "sq $2, 0($14)\n"
            "sll $10, $12, 1\n"
            "sq $3, 16($14)\n"
            "bgtz $7, 1b\n"
            "addu $14, $14, $10\n"
            "2:\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $10, $11, $7\n"
            "bnez $10, 1b\n"
            "move $11, $0\n"
            ".set reorder\n");
}

void _ri0_011(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "psllh $25, $25, 1\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "addiu $24, $0, 1\n"
            "addiu $11, $0, 1\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "mtsab $13, 0\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $9, $0, $8\n"
            "addu $5, $5, $12\n"
            "ori $11, $11, 32768\n"
            "mtsab $24, 0\n"
            "qfsrv $10, $0, $8\n"
            "pextlb $8, $0, $10\n"
            "beqz $7, 3f\n"
            "paddh $15, $9, $8\n"
            "2:\n"
            "addu $6, $6, $12\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "mtsab $13, 0\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $9, $0, $8\n"
            "addi $7, $7, -1\n"
            "addu $5, $5, $12\n"
            "mtsab $24, 0\n"
            "qfsrv $10, $0, $8\n"
            "pextlb $8, $0, $10\n"
            "paddh $10, $9, $8\n"
            "paddh $9, $10, $15\n"
            "por $15, $10, $0\n"
            "paddh $10, $9, $25\n"
            "sll $8, $12, 1\n"
            "psrlh $10, $10, 2\n"
            "sq $10, 0($14)\n"
            "bgtz $7, 2b\n"
            "addu $14, $14, $8\n"
            "3:\n"
            "psrah $10, $11, 15\n"
            "addiu $5, $5, 320\n"
            "lw $7, 12($4)\n"
            "addiu $6, $6, 320\n"
            "and $10, $10, $7\n"
            "bnez $10, 2b\n"
            "andi $11, $11, 32767\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "andi $10, $11, 1\n"
            "bnez $10, 1b\n"
            "andi $11, $11, 65534\n"
            ".set reorder\n");
}

void _rix_100(McRef *ref)
{
    __asm__(".set noreorder\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $9, 16($4)\n"
            "sll $8, $9, 1\n"
            "addiu $11, $0, -1\n"
            "mtsab $13, 0\n"
            "1:\n"
            "lq $10, 0($5)\n"
            "lq $15, 0($6)\n"
            "qfsrv $2, $15, $10\n"
            "pextlb $10, $0, $2\n"
            "pextub $15, $0, $2\n"
            "lq $2, 0($14)\n"
            "lq $3, 16($14)\n"
            "paddh $2, $2, $10\n"
            "paddh $3, $3, $15\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "paddh $10, $2, $25\n"
            "psrlh $2, $10, 1\n"
            "paddh $10, $3, $25\n"
            "psrlh $3, $10, 1\n"
            "sq $2, 0($14)\n"
            "sq $3, 16($14)\n"
            "addi $7, $7, -1\n"
            "addu $5, $5, $9\n"
            "addu $14, $14, $8\n"
            "bgtz $7, 1b\n"
            "addu $6, $6, $9\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $12, $11, $7\n"
            "bnez $12, 1b\n"
            "move $11, $0\n"
            ".set reorder\n");
}

void _ri0_100(McRef *ref)
{
    __asm__(".set noreorder\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "addiu $12, $0, -1\n"
            "lw $3, 16($4)\n"
            "sll $2, $3, 1\n"
            "mtsab $13, 0\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "addiu $11, $0, -1\n"
            "2:\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $9, $0, $8\n"
            "addi $7, $7, -1\n"
            "addu $5, $5, $3\n"
            "addu $6, $6, $3\n"
            "lq $8, 0($14)\n"
            "paddh $10, $9, $8\n"
            "pcgth $9, $10, $0\n"
            "psrlh $9, $9, 15\n"
            "paddh $10, $10, $9\n"
            "psrlh $10, $10, 1\n"
            "sq $10, 0($14)\n"
            "bgtz $7, 2b\n"
            "addu $14, $14, $2\n"
            "addiu $5, $5, 320\n"
            "addiu $6, $6, 320\n"
            "lw $7, 12($4)\n"
            "and $10, $11, $7\n"
            "bnez $10, 2b\n"
            "move $11, $0\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "bnez $12, 1b\n"
            "move $12, $0\n"
            ".set reorder\n");
}

void _rix_101(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "lq $8, 0($5)\n"
            "lq $9, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $10, $9, $8\n"
            "sll $24, $12, 1\n"
            "pextlb $8, $0, $10\n"
            "addiu $11, $0, -1\n"
            "beqz $7, 2f\n"
            "pextub $9, $0, $10\n"
            "1:\n"
            "addu $5, $5, $12\n"
            "addu $6, $6, $12\n"
            "lq $10, 0($5)\n"
            "lq $15, 0($6)\n"
            "qfsrv $2, $15, $10\n"
            "pextlb $10, $0, $2\n"
            "addi $7, $7, -1\n"
            "pextub $15, $0, $2\n"
            "paddh $2, $8, $10\n"
            "paddh $3, $9, $15\n"
            "por $8, $10, $0\n"
            "por $9, $15, $0\n"
            "paddh $2, $2, $25\n"
            "paddh $3, $3, $25\n"
            "psrlh $2, $2, 1\n"
            "psrlh $3, $3, 1\n"
            "lq $10, 0($14)\n"
            "lq $15, 16($14)\n"
            "paddh $2, $2, $10\n"
            "paddh $3, $3, $15\n"
            "paddh $10, $2, $25\n"
            "psrlh $2, $10, 1\n"
            "pcgth $10, $3, $0\n"
            "psrlh $10, $10, 15\n"
            "paddh $10, $3, $10\n"
            "psrlh $3, $10, 1\n"
            "sq $2, 0($14)\n"
            "sq $3, 16($14)\n"
            "bgtz $7, 1b\n"
            "addu $14, $14, $24\n"
            "2:\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $10, $11, $7\n"
            "bnez $10, 1b\n"
            "move $11, $0\n"
            ".set reorder\n");
}

void _ri0_101(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "addiu $11, $0, 1\n"
            "sll $24, $12, 1\n"
            "mtsab $13, 0\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "qfsrv $8, $8, $8\n"
            "ori $11, $11, 32768\n"
            "beqz $7, 3f\n"
            "pextlb $15, $0, $8\n"
            "2:\n"
            "addu $5, $5, $12\n"
            "addu $6, $6, $12\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $10, $0, $8\n"
            "addi $7, $7, -1\n"
            "paddh $9, $10, $15\n"
            "por $15, $10, $0\n"
            "paddh $10, $9, $25\n"
            "psrlh $10, $10, 1\n"
            "lq $8, 0($14)\n"
            "paddh $10, $10, $8\n"
            "pcgth $9, $10, $0\n"
            "psrlh $9, $9, 15\n"
            "paddh $10, $10, $9\n"
            "psrlh $10, $10, 1\n"
            "sq $10, 0($14)\n"
            "bgtz $7, 2b\n"
            "addu $14, $14, $24\n"
            "3:\n"
            "psrah $10, $11, 15\n"
            "addiu $5, $5, 320\n"
            "lw $7, 12($4)\n"
            "addiu $6, $6, 320\n"
            "and $10, $10, $7\n"
            "bnez $10, 2b\n"
            "andi $11, $11, 32767\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "andi $10, $11, 1\n"
            "bnez $10, 1b\n"
            "andi $11, $11, 65534\n"
            ".set reorder\n");
}

void _rix_110(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "addiu $24, $0, 1\n"
            "lw $9, 16($4)\n"
            "sll $8, $9, 1\n"
            "addiu $11, $0, -1\n"
            "1:\n"
            "lq $10, 0($5)\n"
            "lq $15, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $2, $15, $10\n"
            "qfsrv $3, $10, $15\n"
            "pextlb $10, $0, $2\n"
            "addi $7, $7, -1\n"
            "pextub $15, $0, $2\n"
            "mtsab $24, 0\n"
            "qfsrv $3, $3, $2\n"
            "pextlb $2, $0, $3\n"
            "pextub $3, $0, $3\n"
            "paddh $10, $10, $2\n"
            "paddh $15, $15, $3\n"
            "paddh $2, $10, $25\n"
            "paddh $3, $15, $25\n"
            "psrlh $2, $2, 1\n"
            "psrlh $3, $3, 1\n"
            "lq $10, 0($14)\n"
            "lq $15, 16($14)\n"
            "paddh $2, $2, $10\n"
            "paddh $3, $3, $15\n"
            "paddh $10, $2, $25\n"
            "psrlh $2, $10, 1\n"
            "pcgth $10, $3, $0\n"
            "psrlh $10, $10, 15\n"
            "paddh $10, $3, $10\n"
            "psrlh $3, $10, 1\n"
            "sq $2, 0($14)\n"
            "sq $3, 16($14)\n"
            "addu $5, $5, $9\n"
            "addu $6, $6, $9\n"
            "bgtz $7, 1b\n"
            "addu $14, $14, $8\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $12, $11, $7\n"
            "bnez $12, 1b\n"
            "move $11, $0\n"
            ".set reorder\n");
}

void _ri0_110(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "addiu $24, $0, 1\n"
            "addiu $12, $0, -1\n"
            "lw $3, 16($4)\n"
            "sll $2, $3, 1\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "addiu $11, $0, -1\n"
            "2:\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "mtsab $13, 0\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $9, $0, $8\n"
            "addi $7, $7, -1\n"
            "addu $5, $5, $3\n"
            "addu $6, $6, $3\n"
            "mtsab $24, 0\n"
            "qfsrv $10, $0, $8\n"
            "pextlb $8, $0, $10\n"
            "paddh $10, $9, $8\n"
            "paddh $10, $10, $25\n"
            "psrlh $10, $10, 1\n"
            "lq $8, 0($14)\n"
            "paddh $10, $10, $8\n"
            "pcgth $9, $10, $0\n"
            "psrlh $9, $9, 15\n"
            "paddh $10, $10, $9\n"
            "psrlh $10, $10, 1\n"
            "sq $10, 0($14)\n"
            "bgtz $7, 2b\n"
            "addu $14, $14, $2\n"
            "addiu $5, $5, 320\n"
            "addiu $6, $6, 320\n"
            "lw $7, 12($4)\n"
            "and $10, $11, $7\n"
            "bnez $10, 2b\n"
            "move $11, $0\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "bnez $12, 1b\n"
            "move $12, $0\n"
            ".set reorder\n");
}

void _rix_111(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "psllh $25, $25, 1\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $7, 8($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $24, 16($4)\n"
            "addiu $12, $0, 1\n"
            "lq $8, 0($5)\n"
            "lq $9, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $10, $9, $8\n"
            "qfsrv $15, $8, $9\n"
            "pextlb $8, $0, $10\n"
            "pextub $9, $0, $10\n"
            "addiu $11, $0, -1\n"
            "mtsab $12, 0\n"
            "qfsrv $15, $15, $10\n"
            "pextlb $10, $0, $15\n"
            "pextub $15, $0, $15\n"
            "paddh $8, $8, $10\n"
            "beqz $7, 2f\n"
            "paddh $9, $9, $15\n"
            "1:\n"
            "addu $5, $5, $24\n"
            "addu $6, $6, $24\n"
            "lq $10, 0($5)\n"
            "lq $15, 0($6)\n"
            "mtsab $13, 0\n"
            "qfsrv $2, $15, $10\n"
            "qfsrv $3, $10, $15\n"
            "pextlb $10, $0, $2\n"
            "addi $7, $7, -1\n"
            "pextub $15, $0, $2\n"
            "mtsab $12, 0\n"
            "qfsrv $3, $3, $2\n"
            "pextlb $2, $0, $3\n"
            "pextub $3, $0, $3\n"
            "paddh $10, $10, $2\n"
            "paddh $15, $15, $3\n"
            "paddh $2, $8, $10\n"
            "paddh $3, $9, $15\n"
            "por $8, $10, $0\n"
            "por $9, $15, $0\n"
            "paddh $2, $2, $25\n"
            "paddh $3, $3, $25\n"
            "psrlh $2, $2, 2\n"
            "psrlh $3, $3, 2\n"
            "lq $10, 0($14)\n"
            "lq $15, 16($14)\n"
            "paddh $2, $2, $10\n"
            "paddh $3, $3, $15\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "paddh $10, $2, $25\n"
            "psrlh $2, $10, 1\n"
            "paddh $10, $3, $25\n"
            "psrlh $3, $10, 1\n"
            "sq $2, 0($14)\n"
            "sll $10, $24, 1\n"
            "sq $3, 16($14)\n"
            "bgtz $7, 1b\n"
            "addu $14, $14, $10\n"
            "2:\n"
            "addiu $5, $5, 128\n"
            "addiu $6, $6, 128\n"
            "lw $7, 12($4)\n"
            "and $10, $11, $7\n"
            "bnez $10, 1b\n"
            "move $11, $0\n"
            ".set reorder\n");
}

void _ri0_111(McRef *ref)
{
    __asm__(".set noreorder\n"
            "pnor $25, $0, $0\n"
            "psrlh $25, $25, 15\n"
            "psllh $25, $25, 1\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "lw $13, 4($4)\n"
            "lw $12, 16($4)\n"
            "addiu $24, $0, 1\n"
            "addiu $11, $0, 1\n"
            "1:\n"
            "lw $7, 8($4)\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "mtsab $13, 0\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $9, $0, $8\n"
            "addu $5, $5, $12\n"
            "ori $11, $11, 32768\n"
            "mtsab $24, 0\n"
            "qfsrv $10, $0, $8\n"
            "pextlb $8, $0, $10\n"
            "beqz $7, 3f\n"
            "paddh $15, $9, $8\n"
            "2:\n"
            "addu $6, $6, $12\n"
            "ld $8, 0($5)\n"
            "ld $9, 0($6)\n"
            "pcpyld $8, $9, $8\n"
            "mtsab $13, 0\n"
            "qfsrv $8, $8, $8\n"
            "pextlb $9, $0, $8\n"
            "addi $7, $7, -1\n"
            "addu $5, $5, $12\n"
            "mtsab $24, 0\n"
            "qfsrv $10, $0, $8\n"
            "pextlb $8, $0, $10\n"
            "paddh $10, $9, $8\n"
            "paddh $9, $10, $15\n"
            "por $15, $10, $0\n"
            "paddh $10, $9, $25\n"
            "psrlh $10, $10, 2\n"
            "lq $8, 0($14)\n"
            "paddh $10, $10, $8\n"
            "pcgth $9, $10, $0\n"
            "psrlh $9, $9, 15\n"
            "paddh $10, $10, $9\n"
            "sll $8, $12, 1\n"
            "psrlh $10, $10, 1\n"
            "sq $10, 0($14)\n"
            "bgtz $7, 2b\n"
            "addu $14, $14, $8\n"
            "3:\n"
            "psrah $10, $11, 15\n"
            "addiu $5, $5, 320\n"
            "lw $7, 12($4)\n"
            "addiu $6, $6, 320\n"
            "and $10, $10, $7\n"
            "bnez $10, 2b\n"
            "andi $11, $11, 32767\n"
            "lw $5, 20($4)\n"
            "lw $6, 24($4)\n"
            "lw $14, 0($4)\n"
            "addiu $5, $5, 64\n"
            "addiu $6, $6, 64\n"
            "addiu $14, $14, 128\n"
            "andi $10, $11, 1\n"
            "bnez $10, 1b\n"
            "andi $11, $11, 65534\n"
            ".set reorder\n");
}

/* the prediction plus the difference blocks, clamped, into the picture */
void _copyAddRefImage(sceIpuRAW8 *dst, void *pred, void *diff)
{
    __asm__(".set noreorder\n"
            "addiu $12, $0, 24\n"
            "la $10, _maxval\n"
            "lq $11, 0($10)\n"
            "1:\n"
            "lq $8, 0($5)\n"
            "addi $12, $12, -1\n"
            "lq $13, 0($6)\n"
            "addiu $4, $4, 16\n"
            "lq $9, 16($5)\n"
            "paddh $8, $8, $13\n"
            "lq $2, 16($6)\n"
            "pminh $8, $8, $11\n"
            "paddh $9, $9, $2\n"
            "pmaxh $8, $8, $0\n"
            "pminh $9, $9, $11\n"
            "addiu $5, $5, 32\n"
            "pmaxh $9, $9, $0\n"
            "addiu $6, $6, 32\n"
            "ppacb $10, $9, $8\n"
            "bnez $12, 1b\n"
            "sq $10, -16($4)\n"
            ".set reorder\n");
}

/* a macroblock into the picture as it is. _maxval, the clamp both copies load, lies in its code before the return. */
void _copyRefImage(sceIpuRAW8 *dst, void *src)
{
    __asm__(".set noreorder\n"
            "addiu $12, $0, 24\n"
            "la $10, _maxval\n"
            "lq $11, 0($10)\n"
            "1:\n"
            "lq $8, 0($5)\n"
            "addi $12, $12, -1\n"
            "pminh $8, $8, $11\n"
            "lq $9, 16($5)\n"
            "pmaxh $8, $8, $0\n"
            "pminh $9, $9, $11\n"
            "addiu $5, $5, 32\n"
            "pmaxh $9, $9, $0\n"
            "addiu $4, $4, 16\n"
            "ppacb $10, $9, $8\n"
            "bnez $12, 1b\n"
            "sq $10, -16($4)\n"
            ".set reorder\n"
            ".align 4\n"
            "_maxval:\n"
            ".word 0x00ff00ff, 0x00ff00ff, 0x00ff00ff, 0x00ff00ff\n");
}

/* the IPU decodes MPEG-1's blocks or MPEG-2's */
void _ipuSetMPEG1(int mpeg1)
{
    *IPU_CTRL = (*IPU_CTRL & ~IPU_CTRL_MP1_M) | (mpeg1 << 23);
}

/* waits for BDEC's blocks. 0 when the picture is aborted, or the bit stream has an error and the IPU is reset. */
int _waitBdecOut(MpegSys *sys)
{
    sceMpegCbData cbdata;
    sceMpegCbData dma;
    int ret = 1;
    int intr;
    unsigned int bp;
    long top;

    _waitIpuIdle(sys);
    while (*D3_QWC != 0 && !(*IPU_CTRL & IPU_CTRL_ECD_M)) {
        if (*D4_QWC == 0 && !(*D4_CHCR & D_CHCR_STR_M)) {
            cbdata.type = sceMpegCbNodata;
            _dispatchMpegCallback(sys->mp, &cbdata);
        }
        if (sys->abort) {
            abortIpu();
            return 0;
        }
    }
    bp = *IPU_BP;
    top = *IPU_TOP;
    sys->bits = top;
    if (top < 0) {
        sys->bitCount = (bp & 0x1F) ? 32 - (bp & 0x1F) : 0;
    } else {
        sys->bitCount = 32;
    }
    if (*IPU_CTRL & IPU_CTRL_ECD_M) {
        _Error(sys, "Error code detected(BDEC)");
        dma.type = sceMpegCbStopDMA;
        _dispatchMpegCallback(sys->mp, &dma);
        *IPU_CTRL = IPU_CTRL_RST_M;
        dma.type = sceMpegCbRestartDMA;
        _dispatchMpegCallback(sys->mp, &dma);
        intr = DIntr();
        *D_ENABLEW = *D_ENABLER | D_ENABLE_CPND_M;
        *D3_CHCR = 0;
        *D_ENABLEW = *D_ENABLER & ~D_ENABLE_CPND_M;
        if (intr) {
            EIntr();
        }
        ret = 0;
        *D3_QWC = 0;
    }
    return ret;
}

/* a dual prime vector's difference */
int _dmVector(MpegSys *sys)
{
    return _ipuVdec(sys, 3);
}

/* the dual prime vectors for the fields of opposite parity, from the one coded and its small difference */
void _dualPrimeVector(MpegSys *sys, int DMV[2][2], int dmvector[2], int mvx, int mvy)
{
    if (sys->picture_structure == FRAME_PICTURE) {
        if (sys->top_field_first) {
            /* the top field from the bottom one, then the bottom field from the top one */
            DMV[0][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[0][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1] - 1;
            DMV[1][0] = ((3 * mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[1][1] = ((3 * mvy + (mvy > 0)) >> 1) + dmvector[1] + 1;
        } else {
            DMV[0][0] = ((3 * mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[0][1] = ((3 * mvy + (mvy > 0)) >> 1) + dmvector[1] - 1;
            DMV[1][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
            DMV[1][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1] + 1;
        }
    } else {
        DMV[0][0] = ((mvx + (mvx > 0)) >> 1) + dmvector[0];
        DMV[0][1] = ((mvy + (mvy > 0)) >> 1) + dmvector[1];
        /* the fields are a line apart */
        if (sys->picture_structure == TOP_FIELD) {
            DMV[0][1]--;
        } else {
            DMV[0][1]++;
        }
    }
}

/* macroblock_address_increment: VDEC's codes summed over the escapes */
int _mbAddressIncrement(MpegSys *sys)
{
    int inc = 0;
    unsigned int code;
    unsigned int bits;
    int more;

    do {
        code = _ipuVdec(sys, 0);
        switch (code) {
        case MBAI_ESCAPE:
            more = 1;
            inc += 33;
            break;
        case 0:
            /* MPEG-1's macroblock_stuffing */
            bits = _peepBit(sys, 11);
            if (sys->mpeg2 && bits == 15) {
                _flushBuf(sys, 11);
                more = 1;
                break;
            }
            _Error1(sys, "Invalid macroblock_address_increment code(0x%08x)", code);
            sys->error = 1;
            return 1;
        case MBAI_STUFFING:
            more = 1;
            break;
        default:
            inc += code;
            more = 0;
            break;
        }
    } while (more);
    return inc;
}

/* a picture's slices: 1 when it is decoded, 4 when aborted */
int _pictureData0(MpegSys *sys)
{
    int MBAmax;
    int ret;

    sys->mcNo = 0;
    MBAmax = sys->mbWidth * sys->mbHeight;
    sys->reserved = 0;
    if (sys->picture_structure != FRAME_PICTURE) {
        MBAmax >>= 1;
    }
    do {
        ret = _slice0(sys, MBAmax);
    } while (ret == 1 || ret == 3);
    _waitIpuIdle(sys);
    if (!_waitBdecOut(sys)) {
        if (sys->abort) {
            return 4;
        }
        ret = 2;
    }
    while ((*D9_CHCR >> 8) & 1) {
    }
    if (ret == 0) {
        _doMC(sys, sys->mcNo == 0);
    }
    if (ret == 1 || ret == 2) {
        _Error(sys, "= Skip to the next picture =");
    }
    return ret == 0;
}

/* a slice's header and its first macroblock's address: 0, or as _slice0 returns */
static int _sliceA0(MpegSys *sys, int MBAmax, int *MBA, int *MBAinc, int PMV[2][2][2])
{
    unsigned int code;
    int ext;

    sys->error = 0;
    _nextStartCode(sys);
    code = _peepBit(sys, 32);
    if (code < SLICE_START_CODE_MIN || code > SLICE_START_CODE_MAX) {
        _Error1(sys, "slice_start_code(0x%08x) out of range", code);
        return 2;
    }
    _flushBuf(sys, 32);
    ext = _sliceB(sys);
    *MBAinc = _mbAddressIncrement(sys);
    if (sys->error) {
        _Error(sys, "_sliceA0(): error happens");
        return 1;
    }
    *MBA = ((ext << 7) + (code & 0xFF) - 1) * sys->mbWidth + *MBAinc - 1;
    *MBAinc = 1;
    sys->dcReset = 1;
    PMV[0][0][0] = PMV[0][0][1] = PMV[1][0][0] = PMV[1][0][1] = 0;
    PMV[0][1][0] = PMV[0][1][1] = PMV[1][1][0] = PMV[1][1][1] = 0;
    return 0;
}

/* a slice's macroblocks: 0 at the picture's end, 1 to go on with the next slice after an error, 2 to give the
   picture up, 3 at the slice's end, 4 when aborted */
static int _slice0(MpegSys *sys, int MBAmax)
{
    int PMV[2][2][2];
    int motion_vertical_field_select[2][2];
    int dmvector[2];
    int MBA = 0;
    int MBAinc = 0;
    int macroblock_type;
    int motion_type;
    int dct_type;
    int ret;

    ret = _sliceA0(sys, MBAmax, &MBA, &MBAinc, PMV);
    if (ret) {
        return ret;
    }
    sys->error = 0;
    for (;;) {
        if (MBA >= MBAmax) {
            return 0;
        }
        sys->mc[sys->mcNo].skipped = 0;
        if (!_waitBdecOut(sys)) {
            return !sys->abort ? 2 : 4;
        }
        if (MBAinc == 0) {
            if (!_peepBit(sys, 23) || sys->error) {
                sys->error = 0;
                return 3;
            }
            MBAinc = _mbAddressIncrement(sys);
            if (sys->error) {
                sys->error = 0;
                return 1;
            }
        }
        if (MBA >= MBAmax) {
            _Error(sys, "Too many macroblocks in picture");
            return 2;
        }
        if (MBAinc == 1) {
            if (!_decMB0(sys, &macroblock_type, &motion_type, &dct_type, PMV, motion_vertical_field_select,
                         dmvector)) {
                sys->error = 0;
                return 1;
            }
        } else {
            if (!_skipMB0(sys, PMV, &motion_type, motion_vertical_field_select, &macroblock_type)) {
                sys->error = 0;
                return 2;
            }
        }
        if (!_motionComp0(sys, MBA, MBAinc, macroblock_type, motion_type, PMV, motion_vertical_field_select,
                          dmvector)) {
            sys->error = 0;
            return 2;
        }
        if (MBA != 0) {
            _doMC(sys, sys->mcNo ^ 1);
        }
        sys->mcNo ^= 1;
        MBA++;
        MBAinc--;
    }
}

/* a skipped macroblock's prediction, as the picture's type gives it */
static int _skipMB0(MpegSys *sys, int PMV[2][2][2], int *motion_type, int motion_vertical_field_select[2][2],
             int *macroblock_type)
{
    int ret = 1;

    sys->mc[sys->mcNo].skipped = 1;
    sys->dcReset = 1;
    if (sys->picture_coding_type == P_TYPE) {
        PMV[0][0][0] = PMV[0][0][1] = PMV[1][0][0] = PMV[1][0][1] = 0;
    }
    if (sys->picture_structure == FRAME_PICTURE) {
        *motion_type = MC_FRAME;
    } else {
        *motion_type = MC_FIELD;
        motion_vertical_field_select[0][0] = motion_vertical_field_select[0][1] =
            sys->picture_structure == BOTTOM_FIELD;
    }
    if (sys->picture_coding_type == I_TYPE) {
        _Error(sys, "skiped macroblock in I picure is not allowed");
        ret = 0;
    }
    *macroblock_type &= ~MACROBLOCK_INTRA;
    return ret;
}

/* a macroblock's modes and motion vectors, and the BDEC command for its blocks */
static int _decMB0(MpegSys *sys, int *macroblock_type, int *motion_type, int *dct_type, int PMV[2][2][2],
            int motion_vertical_field_select[2][2], int dmvector[2])
{
    int motion_vector_count;
    int mv_format;
    int dmv;
    int mvscale;

    *IPU_CTRL = (*IPU_CTRL & ~IPU_CTRL_PCT_M) | (sys->picture_coding_type << 24);
    *macroblock_type = _ipuVdec(sys, 1);
    if (*macroblock_type == 0) {
        _Error(sys, "Invalid macroblock_type code: 0");
        sys->error = 1;
        return 0;
    }
    if (*macroblock_type & (MACROBLOCK_MOTION_FORWARD | MACROBLOCK_MOTION_BACKWARD)) {
        if (sys->picture_structure == FRAME_PICTURE && sys->frame_pred_frame_dct) {
            *motion_type = MC_FRAME;
        } else {
            *motion_type = _nextBit(sys, 2);
        }
    } else if ((*macroblock_type & MACROBLOCK_INTRA) && sys->concealment_motion_vectors) {
        *motion_type = sys->picture_structure == FRAME_PICTURE ? MC_FRAME : MC_FIELD;
    }
    if (sys->picture_structure == FRAME_PICTURE) {
        motion_vector_count = *motion_type == MC_FIELD ? 2 : 1;
        mv_format = *motion_type == MC_FRAME ? MV_FRAME : MV_FIELD;
    } else {
        motion_vector_count = *motion_type == MC_16X8 ? 2 : 1;
        mv_format = MV_FIELD;
    }
    dmv = *motion_type == MC_DMV;
    /* a field's vector in a frame picture is halved before it is predicted */
    mvscale = mv_format == MV_FIELD && sys->picture_structure == FRAME_PICTURE;
    *dct_type = sys->picture_structure == FRAME_PICTURE && !sys->frame_pred_frame_dct &&
                        (*macroblock_type & (MACROBLOCK_PATTERN | MACROBLOCK_INTRA))
                    ? _nextBit(sys, 1)
                    : 0;
    if (*macroblock_type & MACROBLOCK_QUANT) {
        sys->quantiser_scale_code = _nextBit(sys, 5);
    }
    if ((*macroblock_type & MACROBLOCK_MOTION_FORWARD) ||
        ((*macroblock_type & MACROBLOCK_INTRA) && sys->concealment_motion_vectors)) {
        if (sys->mpeg2) {
            _motionVectors(sys, PMV, dmvector, motion_vertical_field_select, 0, motion_vector_count, mv_format,
                           sys->f_code[0][0] - 1, sys->f_code[0][1] - 1, dmv, mvscale);
        } else {
            _motionVector(sys, PMV[0][0], dmvector, sys->forward_f_code - 1, sys->forward_f_code - 1, 0, 0,
                          sys->full_pel_forward_vector);
        }
    }
    if (sys->error) {
        return 0;
    }
    if (*macroblock_type & MACROBLOCK_MOTION_BACKWARD) {
        if (sys->mpeg2) {
            _motionVectors(sys, PMV, dmvector, motion_vertical_field_select, 1, motion_vector_count, mv_format,
                           sys->f_code[1][0] - 1, sys->f_code[1][1] - 1, 0, mvscale);
        } else {
            _motionVector(sys, PMV[0][1], dmvector, sys->backward_f_code - 1, sys->backward_f_code - 1, 0, 0,
                          sys->full_pel_backward_vector);
        }
    }
    if (sys->error) {
        return 0;
    }
    if ((*macroblock_type & MACROBLOCK_INTRA) && sys->concealment_motion_vectors) {
        /* marker_bit */
        _flushBuf(sys, 1);
    }
    if (*macroblock_type & (MACROBLOCK_PATTERN | MACROBLOCK_INTRA)) {
        receiveDataFromIPU(sys->mc[sys->mcNo].diff, 6 * 64 * sizeof(short));
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, SCE_IPU_BDEC | ((*macroblock_type & MACROBLOCK_INTRA) << 27) | (sys->dcReset << 26) |
                                 (*dct_type << 25) | (sys->quantiser_scale_code << 16));
    } else {
        sys->mc[sys->mcNo].skipped = 1;
    }
    sys->dcReset = 0;
    if (sys->error) {
        return 0;
    }
    if (!(*macroblock_type & MACROBLOCK_INTRA)) {
        sys->dcReset = 1;
    }
    if ((*macroblock_type & MACROBLOCK_INTRA) && !sys->concealment_motion_vectors) {
        PMV[0][0][0] = PMV[0][0][1] = PMV[1][0][0] = PMV[1][0][1] = 0;
        PMV[0][1][0] = PMV[0][1][1] = PMV[1][1][0] = PMV[1][1][1] = 0;
    }
    /* a P picture's macroblock with no vector is predicted from the same place */
    if (sys->picture_coding_type == P_TYPE && !(*macroblock_type & (MACROBLOCK_MOTION_FORWARD | MACROBLOCK_INTRA))) {
        PMV[0][0][0] = PMV[0][0][1] = PMV[1][0][0] = PMV[1][0][1] = 0;
        if (sys->picture_structure == FRAME_PICTURE) {
            *motion_type = MC_FRAME;
        } else {
            *motion_type = MC_FIELD;
            motion_vertical_field_select[0][0] = sys->picture_structure == BOTTOM_FIELD;
        }
    }
    return 1;
}

/* a vector's component from its predictor, code and residual */
static void _decode_motion_vector(int *pred, int r_size, int motion_code, int motion_residual, int full_pel_vector)
{
    int lim = 16 << r_size;
    int vec = full_pel_vector ? *pred >> 1 : *pred;

    if (motion_code > 0) {
        vec += ((motion_code - 1) << r_size) + motion_residual + 1;
        if (vec >= lim) {
            vec -= lim + lim;
        }
    } else if (motion_code < 0) {
        vec -= ((-motion_code - 1) << r_size) + motion_residual + 1;
        if (vec < -lim) {
            vec += lim + lim;
        }
    }
    *pred = full_pel_vector ? vec << 1 : vec;
}

/* one direction's vectors, with the fields they select */
void _motionVectors(MpegSys *sys, int PMV[2][2][2], int dmvector[2], int motion_vertical_field_select[2][2], int s,
                    int motion_vector_count, int mv_format, int h_r_size, int v_r_size, int dmv, int mvscale)
{
    if (motion_vector_count == 1) {
        if (mv_format == MV_FIELD && !dmv) {
            motion_vertical_field_select[1][s] = motion_vertical_field_select[0][s] = _nextBit(sys, 1);
        }
        _motionVector(sys, PMV[0][s], dmvector, h_r_size, v_r_size, dmv, mvscale, 0);
        /* the other vector's predictor follows */
        PMV[1][s][0] = PMV[0][s][0];
        PMV[1][s][1] = PMV[0][s][1];
    } else {
        motion_vertical_field_select[0][s] = _nextBit(sys, 1);
        _motionVector(sys, PMV[0][s], dmvector, h_r_size, v_r_size, dmv, mvscale, 0);
        motion_vertical_field_select[1][s] = _nextBit(sys, 1);
        _motionVector(sys, PMV[1][s], dmvector, h_r_size, v_r_size, dmv, mvscale, 0);
    }
}

/* one vector: each component's code and residual, and its dual prime difference */
void _motionVector(MpegSys *sys, int *PMV, int *dmvector, int h_r_size, int v_r_size, int dmv, int mvscale,
                   int full_pel_vector)
{
    int motion_code;
    int motion_residual;

    motion_code = _ipuVdec(sys, 2);
    motion_residual = h_r_size != 0 && motion_code != 0 ? _nextBit(sys, h_r_size) : 0;
    _decode_motion_vector(&PMV[0], h_r_size, motion_code, motion_residual, full_pel_vector);
    if (dmv) {
        dmvector[0] = _dmVector(sys);
    }
    motion_code = _ipuVdec(sys, 2);
    motion_residual = v_r_size != 0 && motion_code != 0 ? _nextBit(sys, v_r_size) : 0;
    if (mvscale) {
        PMV[1] >>= 1;
    }
    _decode_motion_vector(&PMV[1], v_r_size, motion_code, motion_residual, full_pel_vector);
    if (mvscale) {
        PMV[1] <<= 1;
    }
    if (dmv) {
        dmvector[1] = _dmVector(sys);
    }
}

/* starts a command */
void _sendIpuCommand(MpegSys *sys, unsigned int cmd)
{
    *IPU_CMD = cmd;
    sys->dirty = _isDirty[cmd >> 28];
}

/* waits while the IPU runs a command with no error; an abort stops it */
void _waitIpuIdle(MpegSys *sys)
{
    int count = 0;

    while ((*IPU_CTRL & (IPU_CTRL_BUSY_M | IPU_CTRL_ECD_M)) == IPU_CTRL_BUSY_M) {
        if (sys->abort) {
            abortIpu();
            return;
        }
        if (count++ > NODATA_COUNT) {
            _dispatchMpegCbNodata(sys->mp);
            count = 0;
        }
    }
}

/* waits for a command's result */
unsigned long _waitIpuIdle64(MpegSys *sys)
{
    int count = 0;
    unsigned long ret;

    while ((long)(ret = *IPU_CMD_RESULT) < 0 && !(*IPU_CTRL & IPU_CTRL_ECD_M)) {
        if (sys->abort) {
            abortIpu();
            break;
        }
        if (count++ > NODATA_COUNT) {
            _dispatchMpegCbNodata(sys->mp);
            count = 0;
        }
    }
    return ret;
}

/* decodes a code with one of VDEC's tables; sets error when the code is invalid */
int _ipuVdec(MpegSys *sys, int table)
{
    int count = 0;
    int cmd;
    unsigned long ret;

    waitIdle(sys);
    cmd = SCE_IPU_VDEC | (table << 26);
    *IPU_CMD = cmd;
    sys->dirty = _isDirty[cmd >> 28];
    while ((long)(ret = *IPU_CMD_RESULT) < 0) {
        if (sys->abort) {
            abortIpu();
            return 0;
        }
        if (count++ > NODATA_COUNT) {
            _dispatchMpegCbNodata(sys->mp);
            count = 0;
        }
    }
    readTop(sys);
    sys->error = (int)ret == 0;
    return (short)ret;
}

/* the stream's next bits, left in place */
unsigned int _peepBit(MpegSys *sys, int bits)
{
    if (sys->dirty || sys->bitCount < bits) {
        waitIdle(sys);
        sendCommand(sys, SCE_IPU_FDEC);
        sys->bits = _waitIpuIdle64(sys);
        sys->bitCount = 32;
    }
    return (unsigned int)sys->bits >> (32 - bits);
}

/* skips bits */
void _flushBuf(MpegSys *sys, int bits)
{
    waitIdle(sys);
    sendCommand(sys, SCE_IPU_FDEC | bits);
    sys->bits = _waitIpuIdle64(sys);
    sys->bitCount = 32;
}

/* the stream's next bits, taken */
unsigned int _nextBit(MpegSys *sys, int bits)
{
    unsigned int val;

    waitIdle(sys);
    if (sys->dirty || sys->bitCount < bits) {
        sendCommand(sys, SCE_IPU_FDEC);
        sys->bits = _waitIpuIdle64(sys);
    }
    val = (unsigned int)sys->bits >> (32 - bits);
    sys->bitCount = 32;
    sendCommand(sys, SCE_IPU_FDEC | bits);
    sys->bits = _waitIpuIdle64(sys);
    return val;
}

/* skips to the next start code */
void _nextStartCode(MpegSys *sys)
{
    int bits;

    _waitIpuIdle(sys);
    bits = -(*IPU_BP & 7) & 7;
    if (bits) {
        _flushBuf(sys, bits);
    }
    while (_peepBit(sys, 24) != 1 && !sys->abort) {
        _flushBuf(sys, 8);
    }
}

/* the rest of a slice's header */
int _sliceB(MpegSys *sys)
{
    sys->quantiser_scale_code = _nextBit(sys, 5);
    if (_nextBit(sys, 1)) {
        _nextBit(sys, 1);
        _flushBuf(sys, 7);
        _extrainfo(sys);
    }
    return 0;
}

/* reads headers up to a picture's: its coding type, 0 at the sequence's end, -1 when aborted */
int _nextHeader(MpegSys *sys)
{
    sceMpegCbData cbdata;

    for (;;) {
        if (sys->abort) {
            return -1;
        }
        _nextStartCode(sys);
        switch (_nextBit(sys, 32)) {
        case SEQUENCE_HEADER_CODE:
            _sequenceHeader(sys);
            break;
        case GROUP_START_CODE:
            _groupOfPicturesHeader(sys);
            break;
        case PICTURE_START_CODE:
            _pictureHeader(sys);
            cbdata.type = sceMpegCbTimeStamp;
            cbdata.ts.pts = -1;
            cbdata.ts.dts = -1;
            _dispatchMpegCallback(sys->mp, &cbdata);
            sys->pts = cbdata.ts.pts;
            sys->dts = cbdata.ts.dts;
            return sys->picture_coding_type;
        case SEQUENCE_END_CODE:
            return 0;
        }
    }
}

void _pictureHeader(MpegSys *sys)
{
    int temporal_reference = _nextBit(sys, 10);

    sys->picture_coding_type = _nextBit(sys, 3);
    _nextBit(sys, 16);
    if (sys->picture_coding_type == P_TYPE || sys->picture_coding_type == B_TYPE) {
        sys->full_pel_forward_vector = _nextBit(sys, 1);
        sys->forward_f_code = _nextBit(sys, 3);
    }
    if (sys->picture_coding_type == B_TYPE) {
        sys->full_pel_backward_vector = _nextBit(sys, 1);
        sys->backward_f_code = _nextBit(sys, 3);
    }
    _extrainfo(sys);
    _extensionAndUserData(sys);
    _updateTempTackData(sys, temporal_reference);
}

/* the extensions after a header, each by its id; user data is skipped */
void _extensionAndUserData(MpegSys *sys)
{
    void (*extension[])(MpegSys *sys) = {
        _unknown_extension,
        _sequenceExtension,
        _sequenceDisplayExtension,
        _quantMatrixExtension,
        _copyrightExtension,
        _sequenceScalableExtension,
        _unknown_extension,
        _pictureDisplayExtension,
        _pictureCodingExtension,
        _pictureSpatialScalableExtension,
        _pictureTemporalScalableExtension,
    };
    unsigned int code;

    _nextStartCode(sys);
    while ((code = _peepBit(sys, 32)) == EXTENSION_START_CODE || code == USER_DATA_START_CODE) {
        if (code == EXTENSION_START_CODE) {
            unsigned int id;

            _flushBuf(sys, 32);
            id = _nextBit(sys, 4);
            id = id > 10 ? 0 : id;
            extension[id](sys);
            _nextStartCode(sys);
        } else {
            _flushBuf(sys, 32);
            _nextStartCode(sys);
        }
    }
}

void _pictureCodingExtension(MpegSys *sys)
{
    sys->f_code[0][0] = _nextBit(sys, 4);
    sys->f_code[0][1] = _nextBit(sys, 4);
    sys->f_code[1][0] = _nextBit(sys, 4);
    sys->f_code[1][1] = _nextBit(sys, 4);
    *IPU_CTRL = (*IPU_CTRL & ~IPU_CTRL_IDP_M) | (_nextBit(sys, 2) << 16);
    sys->picture_structure = _nextBit(sys, 2);
    if (sys->first_picture_structure == 0) {
        sys->first_picture_structure = sys->picture_structure;
    }
    sys->top_field_first = _nextBit(sys, 1);
    sys->frame_pred_frame_dct = _nextBit(sys, 1);
    sys->concealment_motion_vectors = _nextBit(sys, 1);
    *IPU_CTRL = (*IPU_CTRL & ~IPU_CTRL_QST_M) | (_nextBit(sys, 1) << 22);
    *IPU_CTRL = (*IPU_CTRL & ~IPU_CTRL_IVF_M) | (_nextBit(sys, 1) << 21);
    *IPU_CTRL = (*IPU_CTRL & ~IPU_CTRL_AS_M) | (_nextBit(sys, 1) << 20);
    sys->repeat_first_field = _nextBit(sys, 1);
    _nextBit(sys, 1);
    sys->progressive_frame = _nextBit(sys, 1);
    if (_nextBit(sys, 1)) {
        _nextBit(sys, 1);
        _nextBit(sys, 3);
        _nextBit(sys, 1);
        _nextBit(sys, 7);
        _nextBit(sys, 8);
    }
}

/* extra_information, skipped */
void _extrainfo(MpegSys *sys)
{
    while (_nextBit(sys, 1)) {
        _flushBuf(sys, 8);
    }
}

/* the picture's temporal_reference, made to go on rising across the groups of pictures */
static void _updateTempTackData(MpegSys *sys, int temporal_reference)
{
    int wrapped = 0;
    int last = 0;

    if (sys->picture_coding_type != B_TYPE) {
        if (temporal_reference != 0) {
            if (temporal_reference < 0) {
                wrapped = sys->gopStart == 0;
            }
            sys->gopStart = 0;
            last = temporal_reference;
        }
    }
    sys->temporal_reference = sys->gopBase + temporal_reference;
    if (wrapped && temporal_reference <= last) {
        sys->temporal_reference += 1024;
    }
    sys->maxTemporalReference =
        sys->maxTemporalReference < sys->temporal_reference ? sys->temporal_reference : sys->maxTemporalReference;
}

void _groupOfPicturesHeader(MpegSys *sys)
{
    sys->brokenLink = 0;
    sys->gopStart = 1;
    sys->gopBase = sys->maxTemporalReference + 1;
    _nextBit(sys, 1);
    _nextBit(sys, 5);
    _nextBit(sys, 6);
    _nextBit(sys, 1);
    _nextBit(sys, 6);
    _nextBit(sys, 6);
    sys->closed_gop = _nextBit(sys, 1);
    sys->broken_link = _nextBit(sys, 1);
    _extensionAndUserData(sys);
}

/* the matrices follow in the stream: SETIQ reads them */
void _quantMatrixExtension(MpegSys *sys)
{
    sys->load_intra_quantiser_matrix = _nextBit(sys, 1);
    if (sys->load_intra_quantiser_matrix) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, SCE_IPU_SETIQ);
        _waitIpuIdle(sys);
    }
    sys->load_non_intra_quantiser_matrix = _nextBit(sys, 1);
    if (sys->load_non_intra_quantiser_matrix) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, SCE_IPU_SETIQ | SCE_IPU_SETIQ_NONINTRA);
        _waitIpuIdle(sys);
    }
    if (_nextBit(sys, 1)) {
        _Error(sys, "load_chroma_intra_quantizer_matrix == 1");
    }
    if (_nextBit(sys, 1)) {
        _Error(sys, "load_chroma_non_intra_quantizer_matrix == 1");
    }
}

void _pictureDisplayExtension(MpegSys *sys)
{
    int n;
    int i;

    if (sys->progressive_sequence) {
        if (sys->repeat_first_field) {
            n = sys->top_field_first ? 3 : 2;
        } else {
            n = 1;
        }
    } else if (sys->picture_structure != FRAME_PICTURE) {
        n = 1;
    } else {
        n = sys->repeat_first_field ? 3 : 2;
    }
    for (i = 0; i < n; i++) {
        sys->frame_centre_horizontal_offset[i] = _nextBit(sys, 16);
        _nextBit(sys, 1);
        sys->frame_centre_vertical_offset[i] = _nextBit(sys, 16);
        _nextBit(sys, 1);
    }
}

/* read and dropped */
void _copyrightExtension(MpegSys *sys)
{
    _nextBit(sys, 1);
    _nextBit(sys, 8);
    _nextBit(sys, 1);
    _nextBit(sys, 7);
    _nextBit(sys, 1);
    _nextBit(sys, 20);
    _nextBit(sys, 1);
    _nextBit(sys, 22);
    _nextBit(sys, 1);
    _nextBit(sys, 22);
}

/* decodes the picture into its place: 1 when it is whole */
int _decPicture(MpegSys *sys)
{
    RefImage *image;
    int ret;

    if (sys->picture_structure == FRAME_PICTURE && sys->secondField) {
        _Error(sys, "odd number of field pictures");
        sys->secondField = 0;
    }
    switch (sys->picture_structure) {
    case FRAME_PICTURE:
        image = sys->frames.current;
        break;
    case TOP_FIELD:
        image = sys->topFields.current;
        break;
    case BOTTOM_FIELD:
        image = sys->bottomFields.current;
        break;
    default:
        image = sys->frames.current;
        _Error(sys, "unknown picture sutructure");
        break;
    }
    ret = _pictureData0(sys);
    if (ret) {
        image->decoded = 1;
    }
    return ret;
}

/* the picture to show next: a B picture at once, a reference when the next one comes */
void _outputFrame(MpegSys *sys, int frame, int refFrames)
{
    if (refFrames) {
        if (sys->picture_structure == FRAME_PICTURE) {
            RefImage *image;

            if (sys->picture_coding_type == B_TYPE) {
                image = sys->frames.bidirectional;
            } else {
                image = sys->frames.forward;
            }
            _dispRefImage(sys, image, frame - 1);
        } else {
            RefImage *top;
            RefImage *bottom;

            if (sys->picture_coding_type == B_TYPE) {
                top = sys->topFields.bidirectional;
                bottom = sys->bottomFields.bidirectional;
            } else {
                top = sys->topFields.forward;
                bottom = sys->bottomFields.forward;
            }
            _dispRefImageField(sys, top, bottom, frame - 1);
        }
    }
    if (sys->ptmState == 1) {
        sys->ptmState = 2;
    }
}

/* the pictures' roles for the new picture, and its headers kept with it: 1 when its references are there */
int _updateRefImage(MpegSys *sys, int second)
{
    RefImage *image = NULL;
    int ok = 0;
    int need = sys->picture_structure == FRAME_PICTURE ? 2 : 4;

    if (sys->picture_coding_type == B_TYPE) {
        sys->frames.current = sys->frames.bidirectional;
        sys->topFields.current = sys->topFields.bidirectional;
        sys->bottomFields.current = sys->bottomFields.bidirectional;
        if (sys->iCount + sys->pCount >= need) {
            sys->brokenLink = 0;
            sys->broken_link = 0;
            sys->closed_gop = 0;
        }
        if ((sys->brokenLink || sys->broken_link) && !sys->closed_gop) {
            sys->frames.forward->decoded = 0;
            sys->topFields.forward->decoded = 0;
            sys->bottomFields.forward->decoded = 0;
        }
        sys->brokenLink = 0;
        sys->broken_link = 0;
        if (sys->picture_structure == FRAME_PICTURE) {
            if ((sys->frames.forward->decoded == 1 || sys->closed_gop) && sys->frames.backward->decoded == 1) {
                ok = 1;
            }
        } else {
            if (((sys->topFields.forward->decoded == 1 && sys->bottomFields.forward->decoded == 1) ||
                 sys->closed_gop) &&
                sys->topFields.backward->decoded == 1 && sys->bottomFields.backward->decoded == 1) {
                ok = 1;
            }
        }
    } else {
        if (!second) {
            RefImage *tmp;

            tmp = sys->frames.forward;
            sys->frames.forward = sys->frames.backward;
            sys->frames.backward = tmp;
            tmp = sys->topFields.forward;
            sys->topFields.forward = sys->topFields.backward;
            sys->topFields.backward = tmp;
            tmp = sys->bottomFields.forward;
            sys->bottomFields.forward = sys->bottomFields.backward;
            sys->bottomFields.backward = tmp;
        }
        sys->frames.current = sys->frames.backward;
        sys->topFields.current = sys->topFields.backward;
        sys->bottomFields.current = sys->bottomFields.backward;
        if (sys->picture_structure == FRAME_PICTURE) {
            if (sys->picture_coding_type != P_TYPE || sys->frames.forward->decoded == 1) {
                ok = 1;
            }
        } else {
            RefImage *other = sys->picture_structure == TOP_FIELD ? sys->bottomFields.current : sys->topFields.current;

            if (sys->picture_coding_type != P_TYPE || (second && other->decoded == 1) ||
                (sys->topFields.forward->decoded == 1 && sys->bottomFields.forward->decoded == 1)) {
                ok = 1;
            }
        }
    }
    switch (sys->picture_structure) {
    case FRAME_PICTURE:
        image = sys->frames.current;
        break;
    case TOP_FIELD:
        image = sys->topFields.current;
        break;
    case BOTTOM_FIELD:
        image = sys->bottomFields.current;
        break;
    }
    image->decoded = 0;
    image->pts = sys->pts;
    image->picture_coding_type = sys->picture_coding_type;
    image->dts = sys->dts;
    image->picture_structure = sys->picture_structure;
    image->progressive_sequence = sys->progressive_sequence;
    image->progressive_frame = sys->progressive_frame;
    image->top_field_first = sys->top_field_first;
    image->repeat_first_field = sys->repeat_first_field;
    image->frame_centre_horizontal_offset[0] = sys->frame_centre_horizontal_offset[0];
    image->frame_centre_horizontal_offset[1] = sys->frame_centre_horizontal_offset[1];
    image->frame_centre_horizontal_offset[2] = sys->frame_centre_horizontal_offset[2];
    image->frame_centre_vertical_offset[0] = sys->frame_centre_vertical_offset[0];
    image->frame_centre_vertical_offset[1] = sys->frame_centre_vertical_offset[1];
    image->frame_centre_vertical_offset[2] = sys->frame_centre_vertical_offset[2];
    image->display_horizontal_size = sys->display_horizontal_size;
    image->display_vertical_size = sys->display_vertical_size;
    return ok;
}

/* whether the caller's image holds the picture */
static int _isOutSizeOK(MpegSys *sys, RefImage *image)
{
    char message[256];
    int ok;

    if (sys->imageHeight) {
        ok = sys->imageWidth >= image->width && sys->imageHeight >= image->height;
    } else {
        ok = sys->imageMbs >= image->mbWidth * image->mbHeight;
    }
    if (!ok) {
        sprintf(message, "Too small buffer size for %dx%d picture\n", image->width, image->height);
        _Error(sys, message);
    }
    return ok;
}

/* copies a picture's macroblocks to the caller's image through the scratchpad, a column at a time; a frame of two
   fields goes in two passes */
void _cpr8(MpegSys *sys, RefImage *image)
{
    int srcStep;
    int dstStep;
    int qwc;
    int passes;
    int pass;
    int i;
    int intr;
    unsigned int src = (unsigned int)image->data & 0x0FFFFFFF;
    unsigned int dst = (unsigned int)sys->image & 0x0FFFFFFF;

    if (sys->picture_structure == FRAME_PICTURE || sys->imageHeight == 0) {
        srcStep = image->mbHeight * sizeof(sceIpuRAW8);
        qwc = srcStep >> 4;
        if (sys->imageHeight) {
            dstStep = (sys->imageHeight >> 4) * sizeof(sceIpuRAW8);
        } else {
            dstStep = srcStep;
        }
        passes = 1;
    } else {
        dstStep = (sys->imageHeight >> 4) * (sizeof(sceIpuRAW8) / 2);
        srcStep = (image->mbHeight >> 1) * sizeof(sceIpuRAW8);
        passes = 2;
        qwc = srcStep >> 4;
    }
    for (pass = 0; pass < passes; pass++) {
        unsigned int d = dst;

        for (i = 0; i < image->mbWidth; i++) {
            intr = DIntr();
            *D9_SADR = 0;
            *D9_MADR = src;
            *D9_QWC = qwc;
            *D9_CHCR = D_CHCR_STR_M | D_CHCR_DIR_M;
            if (intr) {
                EIntr();
            }
            while (*D9_CHCR & D_CHCR_STR_M) {
            }
            intr = DIntr();
            *D8_SADR = 0;
            *D8_MADR = d;
            *D8_QWC = qwc;
            *D8_CHCR = D_CHCR_STR_M;
            if (intr) {
                EIntr();
            }
            while (*D8_CHCR & D_CHCR_STR_M) {
            }
            while (*D8_QWC) {
            }
            d += dstStep;
            src += srcStep;
        }
        dst += sys->imageMbs * (sizeof(sceIpuRAW8) / 2);
    }
}

/* a picture is ready for the caller */
static void _markOutput(MpegSys *sys)
{
    if (sys->state != STATE_OUTPUT) {
        sys->state = STATE_OUTPUT;
        sys->frameBase = sys->frame;
    }
    sys->output = 1;
}

/* a picture's time stamps and flags for the caller: a missing pts is worked out from the last one and the time
   its picture was shown for */
static void _getPtsDtsFlags(MpegSys *sys, RefImage *image, long *pts, long *dts, unsigned long *flags)
{
    if (sys->ptsGapSet) {
        if (image->pts < 0 && sys->lastPts >= 0) {
            int last = sys->lastPts;
            int count = sys->lastShowCount;
            int odd = sys->ptsOdd;
            long half = count & 1;
            long oddHalf = odd & 1;
            long gapHalf = sys->ptsGap & 1;
            int carry = half & oddHalf & gapHalf;

            *pts = last + ((int)(sys->ptsGap * count >> 1) + carry);
            if (half & sys->ptsGap) {
                sys->ptsOdd = odd + 1;
            }
        } else {
            *pts = image->pts;
        }
    } else {
        *pts = image->pts;
    }
    if (sys->ptmState == 2 && sys->ptm >= 0) {
        *pts = sys->ptm;
        sys->ptmState = 0;
        sys->ptm = -1;
    }
    *dts = image->dts;
    *flags = ((long)image->progressive_sequence << 8) | ((long)image->progressive_frame << 7) |
             ((long)image->top_field_first << 6) | ((long)image->repeat_first_field << 5) |
             ((long)image->picture_structure << 3) | image->picture_coding_type;
}

/* gives a frame to the caller */
void _dispRefImage(MpegSys *sys, RefImage *image, int frame)
{
    _getPtsDtsFlags(sys, image, &sys->mp->pts, &sys->mp->dts, &sys->mp->flags);
    sys->lastPts = sys->mp->pts;
    sys->lastShowCount = _showCount[(int)(sys->mp->flags >> 5) & 0xF];
    sys->dispWidth = image->display_horizontal_size;
    sys->dispHeight = image->display_vertical_size;
    sys->centerOffX[0] = image->frame_centre_horizontal_offset[0];
    sys->centerOffX[1] = image->frame_centre_horizontal_offset[1];
    sys->centerOffX[2] = image->frame_centre_horizontal_offset[2];
    sys->centerOffY[0] = image->frame_centre_vertical_offset[0];
    sys->centerOffY[1] = image->frame_centre_vertical_offset[1];
    sys->centerOffY[2] = image->frame_centre_vertical_offset[2];
    if (_isOutSizeOK(sys, image) && image->decoded == 1) {
        if (sys->csc) {
            _csc_storeRefImage(sys, image);
        } else {
            _cpr8(sys, image);
        }
        _markOutput(sys);
    }
}

/* gives a frame decoded as two field pictures to the caller */
void _dispRefImageField(MpegSys *sys, RefImage *top, RefImage *bottom, int frame)
{
    RefImage *first;
    RefImage *second;
    int flag = 0;

    if (sys->picture_structure == BOTTOM_FIELD) {
        first = top;
        second = bottom;
        flag = 1 << 6; /* top_field_first, as the flags have it */
    } else {
        first = bottom;
        second = top;
    }
    _getPtsDtsFlags(sys, first, &sys->mp->pts, &sys->mp->dts, &sys->mp->flags);
    sys->lastPts = sys->mp->pts;
    sys->lastShowCount = 1;
    _getPtsDtsFlags(sys, second, &sys->mp->pts2nd, &sys->mp->dts2nd, &sys->mp->flags2nd);
    sys->lastPts = sys->mp->pts2nd;
    sys->lastShowCount = 1;
    sys->mp->flags |= flag;
    sys->mp->flags2nd |= flag;
    sys->dispWidth = first->display_horizontal_size;
    sys->dispHeight = first->display_vertical_size;
    sys->centerOffX[0] = first->frame_centre_horizontal_offset[0];
    sys->centerOffX[1] = second->frame_centre_horizontal_offset[1];
    sys->centerOffY[0] = first->frame_centre_vertical_offset[0];
    sys->centerOffY[1] = second->frame_centre_vertical_offset[1];
    if (_isOutSizeOK(sys, top) && top->decoded == 1 && bottom->decoded == 1) {
        top->mbHeight <<= 1;
        if (sys->csc) {
            _csc_storeRefImage(sys, top);
        } else {
            _cpr8(sys, top);
        }
        top->mbHeight >>= 1;
        _markOutput(sys);
    }
}

/* sends the macroblock's reference blocks to the scratchpad: two columns for each */
static void dmaRefImage(MpegSys *sys)
{
    static DmaTag _sprtagdata[32] __attribute__((aligned(64))); /* written uncached, a cache line of its own */
    DmaTag *tag = UNCACHED(_sprtagdata);
    int refs = sys->mc[sys->mcNo].refs;
    int i;
    int intr;

    i = 0;
    if (refs > 0) {
        do {
            unsigned int addr;
            int id;

            addr = (unsigned int)sys->mc[sys->mcNo].left[i] & 0x0FFFFFFF;
            tag[0].tag = ((unsigned long)addr << 32) | DMA_TAG_REF | REF_QWC;
            addr = (unsigned int)sys->mc[sys->mcNo].right[i] & 0x0FFFFFFF;
            id = i == refs - 1 ? DMA_TAG_REFE >> 28 : DMA_TAG_REF >> 28;
            tag[1].tag = ((unsigned long)addr << 32) | ((unsigned long)id << 28) | REF_QWC;
            tag += 2;
            i++;
        } while (i < refs);
    }
    intr = DIntr();
    __asm__ __volatile__("sync.l");
    *D9_SADR = (unsigned int)sys->mc[sys->mcNo].work;
    *D9_TADR = (unsigned int)_sprtagdata;
    *D9_QWC = 0;
    *D9_CHCR = D_CHCR_STR_M | D_CHCR_MOD_CHAIN | D_CHCR_DIR_M;
    if (intr) {
        EIntr();
    }
}

/* starts the transfer of the IPU's output to dst */
static void receiveDataFromIPU(void *dst, int size)
{
    int intr = DIntr();

    *D3_MADR = ((unsigned int)dst & 0x0FFFFFFF) | D_MADR_SPR_M;
    *D3_QWC = size >> 4;
    *D3_CHCR = D_CHCR_STR_M;
    if (intr) {
        EIntr();
    }
}
