/* The EE's DMA tags, VIF codes, GIF tags and GS registers, as the PS2's libraries spell them. */
#ifndef EESTRUCT_H
#define EESTRUCT_H

/* a DMA tag's id: cnt sends the quadwords after the tag, ref the ones at its address, end those after it and stops */
#define DMA_TAG_REFE (0 << 28) /* sends the ones at its address and stops */
#define DMA_TAG_CNT (1 << 28)
#define DMA_TAG_NEXT (2 << 28) /* sends the ones after it and goes on to the tag at its address */
#define DMA_TAG_REF (3 << 28)
#define DMA_TAG_CALL (5 << 28) /* as next, coming back after a ret */
#define DMA_TAG_RET (6 << 28)  /* sends the ones after it and goes back after the call */
#define DMA_TAG_END (7 << 28)
#define DMA_TAG_ID (7 << 28)
#define DMA_TAG_IRQ (1 << 31) /* interrupts when the tag is done */
#define DMA_TAG_SPR (1 << 31) /* in a tag's address: the address is in the scratchpad */

/* the VIF1 codes sending count quadwords on to the GIF: DIRECT, and DIRECTHL, which waits for PATH3 */
#define SCE_VIF1_SET_DIRECT(count, irq) ((unsigned int)(count) | (0x50 << 24) | ((unsigned int)(irq) << 31))
#define SCE_VIF1_SET_DIRECTHL(count, irq) ((unsigned int)(count) | (0x51 << 24) | ((unsigned int)(irq) << 31))
/* the VIF1 codes masking PATH3, waiting for the GIF's paths to finish, and starting VU1's program where it stopped */
#define SCE_VIF1_SET_MSKPATH3(mask, irq) ((unsigned int)(mask) | (0x06 << 24) | ((unsigned int)(irq) << 31))
#define SCE_VIF1_SET_FLUSHA(irq) ((0x13 << 24) | ((unsigned int)(irq) << 31))
#define SCE_VIF1_SET_MSCNT(irq) ((0x17 << 24) | ((unsigned int)(irq) << 31))
/* the VIF1 codes setting the unpack's write and cycle lengths, and unpacking num items to VU1's vuaddr past TOPS */
#define SCE_VIF1_SET_STCYCL(wl, cl, irq)                                                                             \
    ((unsigned int)(cl) | ((unsigned int)(wl) << 8) | (0x01 << 24) | ((unsigned int)(irq) << 31))
#define SCE_VIF1_SET_UNPACKR(vuaddr, num, cmd, irq)                                                                  \
    ((unsigned int)(vuaddr) | 0x8000 | ((unsigned int)(num) << 16) | ((unsigned int)(0x60 | (cmd)) << 24) |         \
     ((unsigned int)(irq) << 31))
#define SCE_VIF1_SET_UNPACK(vuaddr, num, cmd, irq)                                                                   \
    ((unsigned int)(vuaddr) | ((unsigned int)(num) << 16) | ((unsigned int)(0x60 | (cmd)) << 24) |                   \
     ((unsigned int)(irq) << 31))
#define SCE_VIF_V4_32 0x0C /* unpack each item as four 32-bit words */
/* the VIF1 code starting VU1's program at vuaddr once the GIF's paths are done */
#define SCE_VIF1_SET_MSCALF(vuaddr, irq) ((unsigned int)(vuaddr) | (0x15 << 24) | ((unsigned int)(irq) << 31))

#define SCE_GIF_PACKED_AD 0x0E /* a GIF tag's register list for A+D data */
#define SCE_GIF_PACKED 0       /* a GIF tag's flags: its data in quadwords, in doublewords, or an image */
#define SCE_GIF_REGLIST 1
#define SCE_GIF_IMAGE 2

#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg)                                                          \
    ((unsigned long)(nloop) | ((unsigned long)(eop) << 15) | ((unsigned long)(pre) << 46) |                         \
     ((unsigned long)(prim) << 47) | ((unsigned long)(flg) << 58) | ((unsigned long)(nreg) << 60))

#define SCE_GS_PRIM 0x00
#define SCE_GS_RGBAQ 0x01
#define SCE_GS_ST 0x02
#define SCE_GS_UV 0x03
#define SCE_GS_XYZ2 0x05
#define SCE_GS_TEX0_1 0x06
#define SCE_GS_TEX0_2 0x07
#define SCE_GS_CLAMP_1 0x08
#define SCE_GS_CLAMP_2 0x09
#define SCE_GS_TEX1_1 0x14
#define SCE_GS_TEX1_2 0x15
#define SCE_GS_XYOFFSET_1 0x18
#define SCE_GS_XYOFFSET_2 0x19
#define SCE_GS_PRMODECONT 0x1A
#define SCE_GS_MIPTBP1_1 0x34
#define SCE_GS_MIPTBP1_2 0x35
#define SCE_GS_MIPTBP2_1 0x36
#define SCE_GS_MIPTBP2_2 0x37
#define SCE_GS_TEXA 0x3B
#define SCE_GS_FOGCOL 0x3D
#define SCE_GS_SCISSOR_1 0x40
#define SCE_GS_SCISSOR_2 0x41
#define SCE_GS_ALPHA_1 0x42
#define SCE_GS_ALPHA_2 0x43
#define SCE_GS_DIMX 0x44
#define SCE_GS_DTHE 0x45
#define SCE_GS_COLCLAMP 0x46
#define SCE_GS_TEST_1 0x47
#define SCE_GS_TEST_2 0x48
#define SCE_GS_PABE 0x49
#define SCE_GS_FBA_1 0x4A
#define SCE_GS_FBA_2 0x4B
#define SCE_GS_FRAME_1 0x4C
#define SCE_GS_FRAME_2 0x4D
#define SCE_GS_ZBUF_1 0x4E
#define SCE_GS_ZBUF_2 0x4F
#define SCE_GS_BITBLTBUF 0x50
#define SCE_GS_TRXPOS 0x51
#define SCE_GS_TRXREG 0x52
#define SCE_GS_TRXDIR 0x53
#define SCE_GS_TEXFLUSH 0x3F
#define SCE_GS_FINISH 0x61

#define SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, dbp, dbw, dpsm)                                                       \
    ((unsigned long)(sbp) | ((unsigned long)(sbw) << 16) | ((unsigned long)(spsm) << 24) |                         \
     ((unsigned long)(dbp) << 32) | ((unsigned long)(dbw) << 48) | ((unsigned long)(dpsm) << 56))
#define SCE_GS_SET_TRXPOS(ssax, ssay, dsax, dsay, dir)                                                             \
    ((unsigned long)(ssax) | ((unsigned long)(ssay) << 16) | ((unsigned long)(dsax) << 32) |                       \
     ((unsigned long)(dsay) << 48) | ((unsigned long)(dir) << 59))
#define SCE_GS_SET_TRXREG(rrw, rrh) ((unsigned long)(rrw) | ((unsigned long)(rrh) << 32))
#define SCE_GS_SET_TRXDIR(xdr) ((unsigned long)(xdr))

#define SCE_GS_PRIM_LINE 1
#define SCE_GS_PRIM_TRI 3
#define SCE_GS_PRIM_TRISTRIP 4
#define SCE_GS_PRIM_SPRITE 6

#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix)                                             \
    ((unsigned long)(prim) | ((unsigned long)(iip) << 3) | ((unsigned long)(tme) << 4) |                           \
     ((unsigned long)(fge) << 5) | ((unsigned long)(abe) << 6) | ((unsigned long)(aa1) << 7) |                     \
     ((unsigned long)(fst) << 8) | ((unsigned long)(ctxt) << 9) | ((unsigned long)(fix) << 10))
#define SCE_GS_SET_RGBAQ(r, g, b, a, q)                                                                            \
    ((unsigned long)(r) | ((unsigned long)(g) << 8) | ((unsigned long)(b) << 16) | ((unsigned long)(a) << 24) |   \
     ((unsigned long)(q) << 32))
#define SCE_GS_SET_ST(s, t) ((unsigned long)(s) | ((unsigned long)(t) << 32))
#define SCE_GS_SET_UV(u, v) ((unsigned long)(u) | ((unsigned long)(v) << 16))
#define SCE_GS_SET_XYZ(x, y, z) ((unsigned long)(x) | ((unsigned long)(y) << 16) | ((unsigned long)(z) << 32))
#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld)                                 \
    ((unsigned long)(tbp) | ((unsigned long)(tbw) << 14) | ((unsigned long)(psm) << 20) |                          \
     ((unsigned long)(tw) << 26) | ((unsigned long)(th) << 30) | ((unsigned long)(tcc) << 34) |                    \
     ((unsigned long)(tfx) << 35) | ((unsigned long)(cbp) << 37) | ((unsigned long)(cpsm) << 51) |                 \
     ((unsigned long)(csm) << 55) | ((unsigned long)(csa) << 56) | ((unsigned long)(cld) << 61))
#define SCE_GS_SET_TEX1(lcm, mxl, mmag, mmin, mtba, l, k)                                                          \
    ((unsigned long)(lcm) | ((unsigned long)(mxl) << 2) | ((unsigned long)(mmag) << 5) |                           \
     ((unsigned long)(mmin) << 6) | ((unsigned long)(mtba) << 9) | ((unsigned long)(l) << 19) |                    \
     ((unsigned long)(k) << 32))
#define SCE_GS_SET_TEXA(ta0, aem, ta1) ((unsigned long)(ta0) | ((unsigned long)(aem) << 15) | ((unsigned long)(ta1) << 32))
#define SCE_GS_SET_FOGCOL(fcr, fcg, fcb) ((unsigned long)(fcr) | ((unsigned long)(fcg) << 8) | ((unsigned long)(fcb) << 16))
#define SCE_GS_SET_CLAMP(wms, wmt, minu, maxu, minv, maxv)                                                         \
    ((unsigned long)(wms) | ((unsigned long)(wmt) << 2) | ((unsigned long)(minu) << 4) |                           \
     ((unsigned long)(maxu) << 14) | ((unsigned long)(minv) << 24) | ((unsigned long)(maxv) << 34))
#define SCE_GS_SET_MIPTBP1(tbp1, tbw1, tbp2, tbw2, tbp3, tbw3)                                                     \
    ((unsigned long)(tbp1) | ((unsigned long)(tbw1) << 14) | ((unsigned long)(tbp2) << 20) |                       \
     ((unsigned long)(tbw2) << 34) | ((unsigned long)(tbp3) << 40) | ((unsigned long)(tbw3) << 54))
#define SCE_GS_SET_MIPTBP2(tbp4, tbw4, tbp5, tbw5, tbp6, tbw6)                                                     \
    ((unsigned long)(tbp4) | ((unsigned long)(tbw4) << 14) | ((unsigned long)(tbp5) << 20) |                       \
     ((unsigned long)(tbw5) << 34) | ((unsigned long)(tbp6) << 40) | ((unsigned long)(tbw6) << 54))
#define SCE_GS_SET_XYOFFSET(ofx, ofy) ((unsigned long)(ofx) | ((unsigned long)(ofy) << 32))
#define SCE_GS_SET_SCISSOR(scax0, scax1, scay0, scay1)                                                             \
    ((unsigned long)(scax0) | ((unsigned long)(scax1) << 16) | ((unsigned long)(scay0) << 32) |                    \
     ((unsigned long)(scay1) << 48))
#define SCE_GS_SET_ALPHA(a, b, c, d, fix)                                                                          \
    ((unsigned long)(a) | ((unsigned long)(b) << 2) | ((unsigned long)(c) << 4) |                                  \
     ((unsigned long)(d) << 6) | ((unsigned long)(fix) << 32))
#define SCE_GS_SET_TEST(ate, atst, aref, afail, date, datm, zte, ztst)                                             \
    ((unsigned long)(ate) | ((unsigned long)(atst) << 1) | ((unsigned long)(aref) << 4) |                          \
     ((unsigned long)(afail) << 12) | ((unsigned long)(date) << 14) | ((unsigned long)(datm) << 15) |              \
     ((unsigned long)(zte) << 16) | ((unsigned long)(ztst) << 17))
#define SCE_GS_SET_FRAME(fbp, fbw, psm, fbmsk)                                                                     \
    ((unsigned long)(fbp) | ((unsigned long)(fbw) << 16) | ((unsigned long)(psm) << 24) |                          \
     ((unsigned long)(fbmsk) << 32))
#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) ((unsigned long)(zbp) | ((unsigned long)(psm) << 24) | ((unsigned long)(zmsk) << 32))
/* the 4x4 dither matrix, each entry a 3-bit two's complement offset */
#define SCE_GS_SET_DIMX(dm00, dm01, dm02, dm03, dm10, dm11, dm12, dm13, dm20, dm21, dm22, dm23, dm30, dm31, dm32, dm33)\
    ((unsigned long)(dm00) | ((unsigned long)(dm01) << 4) | ((unsigned long)(dm02) << 8) |                         \
     ((unsigned long)(dm03) << 12) | ((unsigned long)(dm10) << 16) | ((unsigned long)(dm11) << 20) |               \
     ((unsigned long)(dm12) << 24) | ((unsigned long)(dm13) << 28) | ((unsigned long)(dm20) << 32) |               \
     ((unsigned long)(dm21) << 36) | ((unsigned long)(dm22) << 40) | ((unsigned long)(dm23) << 44) |               \
     ((unsigned long)(dm30) << 48) | ((unsigned long)(dm31) << 52) | ((unsigned long)(dm32) << 56) |               \
     ((unsigned long)(dm33) << 60))

/* the privileged registers' values: how the two read circuits merge, the video mode, and each circuit's frame
   buffer and display area */
#define SCE_GS_SET_PMODE(en1, en2, mmod, amod, slbg, alp)                                                          \
    ((unsigned long)(en1) | ((unsigned long)(en2) << 1) | ((unsigned long)1 << 2) |                                \
     ((unsigned long)(mmod) << 5) | ((unsigned long)(amod) << 6) | ((unsigned long)(slbg) << 7) |                  \
     ((unsigned long)(alp) << 8))
#define SCE_GS_SET_SMODE2(intr, ffmd, dpms) ((unsigned long)(intr) | ((unsigned long)(ffmd) << 1) | ((unsigned long)(dpms) << 2))
#define SCE_GS_SET_DISPFB(fbp, fbw, psm, dbx, dby)                                                                 \
    ((unsigned long)(fbp) | ((unsigned long)(fbw) << 9) | ((unsigned long)(psm) << 15) |                           \
     ((unsigned long)(dbx) << 32) | ((unsigned long)(dby) << 43))
#define SCE_GS_SET_DISPLAY(dx, dy, magh, magv, dw, dh)                                                             \
    ((unsigned long)(dx) | ((unsigned long)(dy) << 12) | ((unsigned long)(magh) << 23) |                           \
     ((unsigned long)(magv) << 27) | ((unsigned long)(dw) << 32) | ((unsigned long)(dh) << 44))

typedef struct {
    unsigned long NLOOP : 15;
    unsigned long EOP : 1;
    unsigned long pad16 : 16;
    unsigned long id : 14;
    unsigned long PRE : 1;
    unsigned long PRIM : 11;
    unsigned long FLG : 2;
    unsigned long NREG : 4;
    unsigned long REGS0 : 4;
    unsigned long REGS1 : 4;
    unsigned long REGS2 : 4;
    unsigned long REGS3 : 4;
    unsigned long REGS4 : 4;
    unsigned long REGS5 : 4;
    unsigned long REGS6 : 4;
    unsigned long REGS7 : 4;
    unsigned long REGS8 : 4;
    unsigned long REGS9 : 4;
    unsigned long REGS10 : 4;
    unsigned long REGS11 : 4;
    unsigned long REGS12 : 4;
    unsigned long REGS13 : 4;
    unsigned long REGS14 : 4;
    unsigned long REGS15 : 4;
} sceGifTag __attribute__((aligned(16)));

typedef struct {
    unsigned long PRIM : 3;
    unsigned long IIP : 1;
    unsigned long TME : 1;
    unsigned long FGE : 1;
    unsigned long ABE : 1;
    unsigned long AA1 : 1;
    unsigned long FST : 1;
    unsigned long CTXT : 1;
    unsigned long FIX : 1;
    unsigned long pad11 : 53;
} sceGsPrim;

typedef struct {
    unsigned int R : 8;
    unsigned int G : 8;
    unsigned int B : 8;
    unsigned int A : 8;
    float Q;
} sceGsRgbaq;

typedef struct {
    unsigned long X : 16;
    unsigned long Y : 16;
    unsigned long Z : 32;
} sceGsXyz;

typedef struct {
    unsigned long FBP : 9;
    unsigned long pad09 : 7;
    unsigned long FBW : 6;
    unsigned long pad22 : 2;
    unsigned long PSM : 6;
    unsigned long pad30 : 2;
    unsigned long FBMSK : 32;
} sceGsFrame;

typedef struct {
    unsigned long ZBP : 9;
    unsigned long pad09 : 15;
    unsigned long PSM : 4;
    unsigned long pad28 : 4;
    unsigned long ZMSK : 1;
    unsigned long pad33 : 31;
} sceGsZbuf;

typedef struct {
    unsigned long OFX : 16;
    unsigned long pad16 : 16;
    unsigned long OFY : 16;
    unsigned long pad48 : 16;
} sceGsXyoffset;

typedef struct {
    unsigned long SCAX0 : 11;
    unsigned long pad11 : 5;
    unsigned long SCAX1 : 11;
    unsigned long pad27 : 5;
    unsigned long SCAY0 : 11;
    unsigned long pad43 : 5;
    unsigned long SCAY1 : 11;
    unsigned long pad59 : 5;
} sceGsScissor;

typedef struct {
    unsigned long AC : 1;
    unsigned long pad01 : 63;
} sceGsPrmodecont;

typedef struct {
    unsigned long CLAMP : 1;
    unsigned long pad01 : 63;
} sceGsColclamp;

typedef struct {
    unsigned long DTHE : 1;
    unsigned long pad01 : 63;
} sceGsDthe;

typedef struct {
    unsigned long ATE : 1;
    unsigned long ATST : 3;
    unsigned long AREF : 8;
    unsigned long AFAIL : 2;
    unsigned long DATE : 1;
    unsigned long DATM : 1;
    unsigned long ZTE : 1;
    unsigned long ZTST : 2;
    unsigned long pad19 : 45;
} sceGsTest;

typedef struct {
    unsigned long SBP : 14;
    unsigned long pad14 : 2;
    unsigned long SBW : 6;
    unsigned long pad22 : 2;
    unsigned long SPSM : 6;
    unsigned long pad30 : 2;
    unsigned long DBP : 14;
    unsigned long pad46 : 2;
    unsigned long DBW : 6;
    unsigned long pad54 : 2;
    unsigned long DPSM : 6;
    unsigned long pad62 : 2;
} sceGsBitbltbuf;

typedef struct {
    unsigned long SSAX : 11;
    unsigned long pad11 : 5;
    unsigned long SSAY : 11;
    unsigned long pad27 : 5;
    unsigned long DSAX : 11;
    unsigned long pad43 : 5;
    unsigned long DSAY : 11;
    unsigned long DIR : 2;
    unsigned long pad61 : 3;
} sceGsTrxpos;

typedef struct {
    unsigned long RRW : 12;
    unsigned long pad12 : 20;
    unsigned long RRH : 12;
    unsigned long pad44 : 20;
} sceGsTrxreg;

typedef struct {
    unsigned long XDR : 2;
    unsigned long pad02 : 62;
} sceGsTrxdir;

#endif
