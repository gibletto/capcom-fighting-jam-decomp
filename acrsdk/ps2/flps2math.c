/* The foundation library's maths: vectors and matrices on VU0, sines and cosines. */
#include "flps2math.h"
#include "flps2render.h"
#include "flps2vu0.h"
#include "foundaps2.h"
#include "math.h"

#pragma inline_depth(2) /* flmatInit inlines inside the inlined flmatMakeClipViewport */

static unsigned int at_tbl[4] = { 0x3EA2F983, 0x40490FDB, 0, 0 }; /* 1/PI and PI */
static unsigned int SS5432[4] = { 0x362E9C14, 0xB94FB21F, 0x3C08873E, 0xBE2AAAA4 }; /* the sine series' terms */

void flmatMakeViewport(MTX *lpmat, int dwx, int dwy, int dwWidth, int dwHeight, float dvMinz, float dvMaxz);
void flmatMakeScale33(MTX *lpmat, float scale_x, float scale_y, float scale_z);
void flmatMul2(MTX *lpsrc1andres, MTX *lpsrc2);
void flvecApplyMatTrans(Vec4 *vertex_out, Vec3 *vertex_in, MTX *lpmat);

/* flPS2CLIPPROJ, the projection proj widened from the viewport to the whole drawing area */
static inline void flPS2MakeClipProjection(MTX *proj)
{
    float w;
    float h;

    __asm__ __volatile__("lq $a2, 0x0(%1)\n"
                         "lq $a3, 0x10(%1)\n"
                         "lq $t0, 0x20(%1)\n"
                         "lq $t1, 0x30(%1)\n"
                         "sq $a2, 0x0(%0)\n"
                         "sq $a3, 0x10(%0)\n"
                         "sq $t0, 0x20(%0)\n"
                         "sq $t1, 0x30(%0)\n"
                         :
                         : "r"(&flPS2CLIPPROJ), "r"(proj)
                         : "$6", "$7", "$8", "$9");
    w = 0.5f * flViewportDW;
    h = 0.5f * flViewportDH;
    flPS2CLIPPROJ.m._11 = 2.0f * flPS2CLIPPROJ.m._11 / (flViewportLX / w);
    flPS2CLIPPROJ.m._22 = 2.0f * flPS2CLIPPROJ.m._22 / (flViewportLY / h);
}

/* lpmat as the projection */
static inline void flmatMakeProjection(MTX *lpmat, float farclip, float nearclip, float viewing_angle, float aspect)
{
    float sc[4];
    float c;
    float s;
    float ret = 0.0f; /* the asm's result operand, never set, as flSinCos's */

    viewing_angle *= 0.5f;
    FL_ANGLE_WRAP(viewing_angle);
    __asm__ __volatile__(".set noreorder\n"
                         "mtc1 $zero, $f0\n"
                         "nop\n"
                         "c.lt.s %1, $f0\n"
                         "li $v0, 0x3fc90fdb\n"
                         "bc1f 1f\n"
                         "mtc1 $v0, $f0\n" VU0_SINCOS
                         : "=f"(ret)
                         : "f"(viewing_angle), "r"(sc), "r"(SS5432)
                         : "$2", "$7", "$8");
    s = sc[0];
    c = sc[1];
    flmatInit(lpmat);
    lpmat->m._11 = c / s / aspect;
    lpmat->m._22 = c / s;
    lpmat->m._33 = -(farclip + nearclip) / (farclip - nearclip);
    lpmat->m._34 = -1.0f;
    lpmat->m._43 = -(2.0f * farclip * nearclip) / (farclip - nearclip);
    lpmat->m._44 = 0.0f;
}

/* Sets matrix mdst up as the projection, with the clip and view projections that go with it. */
void flmatrMakeProjection(int mdst, float farclip, float nearclip, float viewing_angle, float aspect)
{
    MTX *lpmat = &flMATRIX[mdst];

    flmatMakeProjection(lpmat, farclip, nearclip, viewing_angle, aspect);
    flPS2MakeClipProjection(lpmat);
    flmatMul(&flPS2VIEWPROJ, &flMATRIX[FLMAT_PROJ], &flMATRIX[FLMAT_VIEWPORT]);
    flmatMul(&flACRVIEWPROJ, &flMATRIX[FLMAT_PROJ], &flACRVIEWPORT);
}

/* Sets matrix mdst up as the viewport, with the clip and view projections that go with it, and the scissor. */
void flmatrMakeViewport(int mdst, int dwx, int dwy, int dwWidth, int dwHeight, float dvMinz, float dvMaxz)
{
    MTX *lpmat = &flMATRIX[mdst];

    flmatMakeViewport(lpmat, dwx, dwy, dwWidth, dwHeight, dvMinz, dvMaxz);
    flPS2MakeClipProjection(&flMATRIX[FLMAT_PROJ]);
    flmatMul(&flPS2VIEWPROJ, &flMATRIX[FLMAT_PROJ], &flMATRIX[FLMAT_VIEWPORT]);
    flmatMul(&flACRVIEWPROJ, &flMATRIX[FLMAT_PROJ], &flACRVIEWPORT);
    if (flPs2State.InterlaceMode == 0) {
        dwy /= 2;
        dwHeight /= 2;
    }
    flPS2SendRenderState_SCISSOR(dwx, dwy, dwWidth, dwHeight, 2);
}

/* flPS2VIEWPORT, the viewport dwWidth by dwHeight centred on flViewportCX, flViewportCY */
/* inlined into flmatMakeViewport */
static inline void flmatMakeClipViewport(int dwWidth, int dwHeight, float dvMinz, float dvMaxz)
{
    float width;
    float height;

    width = dwWidth / 2;
    height = dwHeight / 2;
    flmatInit(&flPS2VIEWPORT);
    flPS2VIEWPORT.m._11 = width;
    flPS2VIEWPORT.m._22 = -height;
    flPS2VIEWPORT.m._33 = dvMaxz - dvMinz;
    flPS2VIEWPORT.m._44 = 1.0f;
    flPS2VIEWPORT.m._33 *= 0.5f * -flPs2State.ZBuffMax;
    flPS2VIEWPORT.m._41 = flViewportCX;
    flPS2VIEWPORT.m._42 = flViewportCY;
    flPS2VIEWPORT.m._43 = 0.5f * flPs2State.ZBuffMax;
}

/* lpmat, the viewport dwWidth by dwHeight at dwx, dwy, with depths dvMinz to dvMaxz */
void flmatMakeViewport(MTX *lpmat, int dwx, int dwy, int dwWidth, int dwHeight, float dvMinz, float dvMaxz)
{
    float width;
    float height;
    float cwidth;
    float cheight;

    width = dwWidth / 2;
    height = dwHeight / 2;
    flmatInit(&flACRVIEWPORT);
    flACRVIEWPORT.m._11 = width;
    flACRVIEWPORT.m._22 = -height;
    flACRVIEWPORT.m._33 = dvMaxz - dvMinz;
    flACRVIEWPORT.m._41 = dwx + width;
    flACRVIEWPORT.m._42 = dwy + height;
    flACRVIEWPORT.m._43 = dvMinz;
    flACRVIEWPORT.m._44 = 1.0f;

    if (flPs2State.InterlaceMode == 0) {
        dwy /= 2;
        dwHeight /= 2;
    }

    width = dwWidth / 2;
    height = dwHeight / 2;
    flmatInit(lpmat);
    lpmat->m._11 = width;
    lpmat->m._22 = -height;
    lpmat->m._33 = dvMaxz - dvMinz;
    lpmat->m._41 = dwx + width;
    lpmat->m._42 = dwy + height;
    lpmat->m._44 = 1.0f;
    lpmat->m._33 *= 0.5f * -flPs2State.ZBuffMax;
    lpmat->m._41 += 2048 - (flWidth >> 1);
    lpmat->m._42 += 2048 - (flHeight >> 1);
    lpmat->m._43 = 0.5f * flPs2State.ZBuffMax;

    flViewportCX = lpmat->m._41;
    flViewportCY = lpmat->m._42;
    flViewportDX = dwx;
    flViewportDY = dwy;
    flViewportDW = dwWidth;
    flViewportDH = dwHeight;

    flViewportLX = 2048.0f - flViewportCX;
    if (flViewportLX < 0.0f) {
        flViewportLX *= -1.0f;
    }
    flViewportLX = 2048.0f - flViewportLX;
    flViewportLY = 2048.0f - flViewportCY;
    if (flViewportLY < 0.0f) {
        flViewportLY *= -1.0f;
    }
    flViewportLY = 2048.0f - flViewportLY;

    cwidth = flViewportLX;
    cheight = flViewportLY;
    flmatMakeClipViewport(cwidth, cheight, dvMinz, dvMaxz);
}

#pragma auto_inline on
/* inlined into flmatrMakeProjection and flmatMakeViewport */
void flmatInit(MTX *lpmat)
{
    __asm__ __volatile__("lqc2 vf4, 0x0(%1)\n"
                         "lqc2 vf5, 0x10(%1)\n"
                         "lqc2 vf6, 0x20(%1)\n"
                         "lqc2 vf7, 0x30(%1)\n"
                         "sqc2 vf4, 0x0(%0)\n"
                         "sqc2 vf5, 0x10(%0)\n"
                         "sqc2 vf6, 0x20(%0)\n"
                         "sqc2 vf7, 0x30(%0)\n"
                         :
                         : "r"(lpmat), "r"(&flPS2INITMATRIX));
}
#pragma auto_inline reset

/* lpmat's 3x3 part as the identity's, keeping the rest */
static inline void flmatInit33(MTX *lpmat)
{
    __asm__ __volatile__("lqc2 vf4, 0x0(%1)\n"
                         "lqc2 vf5, 0x10(%1)\n"
                         "lqc2 vf6, 0x20(%1)\n"
                         "lqc2 vf8, 0x0(%0)\n"
                         "lqc2 vf9, 0x10(%0)\n"
                         "lqc2 vf10, 0x20(%0)\n"
                         "vadd.xyz vf8, vf0, vf4\n"
                         "vadd.xyz vf9, vf0, vf5\n"
                         "vadd.xyz vf10, vf0, vf6\n"
                         "sqc2 vf8, 0x0(%0)\n"
                         "sqc2 vf9, 0x10(%0)\n"
                         "sqc2 vf10, 0x20(%0)\n"
                         :
                         : "r"(lpmat), "r"(&flPS2INITMATRIX));
}

void flmatMakeScale(MTX *lpmat, float scale_x, float scale_y, float scale_z)
{
    __asm__ __volatile__("mfc1 $a2, %0\n"
                         "mfc1 $a3, %1\n"
                         "mfc1 $t0, %2\n"
                         "lqc2 vf4, 0x0(%4)\n"
                         "qmtc2 $a2, vf8\n"
                         "qmtc2 $a3, vf9\n"
                         "qmtc2 $t0, vf10\n"
                         "lqc2 vf5, 0x10(%4)\n"
                         "lqc2 vf6, 0x20(%4)\n"
                         "lqc2 vf7, 0x30(%4)\n"
                         "vaddx.x vf4, vf0, vf8x\n"
                         "vaddx.y vf5, vf0, vf9x\n"
                         "vaddx.z vf6, vf0, vf10x\n"
                         "sqc2 vf7, 0x30(%3)\n"
                         "sqc2 vf4, 0x0(%3)\n"
                         "sqc2 vf5, 0x10(%3)\n"
                         "sqc2 vf6, 0x20(%3)\n"
                         :
                         : "f"(scale_x), "f"(scale_y), "f"(scale_z), "r"(lpmat), "r"(&flPS2INITMATRIX)
                         : "$6", "$7", "$8");
}

/* sets the 3x3 part of lpmat to the scale, keeping the rest */
void flmatMakeScale33(MTX *lpmat, float scale_x, float scale_y, float scale_z)
{
    __asm__ __volatile__("mfc1 $a2, %0\n"
                         "mfc1 $a3, %1\n"
                         "mfc1 $t0, %2\n"
                         "lqc2 vf4, 0x0(%4)\n"
                         "qmtc2 $a2, vf20\n"
                         "qmtc2 $a3, vf21\n"
                         "qmtc2 $t0, vf22\n"
                         "lqc2 vf5, 0x10(%4)\n"
                         "lqc2 vf6, 0x20(%4)\n"
                         "lqc2 vf8, 0x0(%3)\n"
                         "lqc2 vf9, 0x10(%3)\n"
                         "lqc2 vf10, 0x20(%3)\n"
                         "vaddx.x vf4, vf0, vf20x\n"
                         "vaddx.y vf5, vf0, vf21x\n"
                         "vaddx.z vf6, vf0, vf22x\n"
                         "vaddx.w vf4, vf8, vf0x\n"
                         "vaddx.w vf5, vf9, vf0x\n"
                         "vaddx.w vf6, vf10, vf0x\n"
                         "sqc2 vf4, 0x0(%3)\n"
                         "sqc2 vf5, 0x10(%3)\n"
                         "sqc2 vf6, 0x20(%3)\n"
                         :
                         : "f"(scale_x), "f"(scale_y), "f"(scale_z), "r"(lpmat), "r"(&flPS2INITMATRIX)
                         : "$6", "$7", "$8");
}

void flmatMakeTrans(MTX *lpmat, float trans_x, float trans_y, float trans_z)
{
    __asm__ __volatile__("mfc1 $a2, %0\n"
                         "mfc1 $a3, %1\n"
                         "mfc1 $t0, %2\n"
                         "lqc2 vf7, 0x30(%4)\n"
                         "qmtc2 $a2, vf20\n"
                         "qmtc2 $a3, vf21\n"
                         "qmtc2 $t0, vf22\n"
                         "lqc2 vf4, 0x0(%4)\n"
                         "lqc2 vf5, 0x10(%4)\n"
                         "lqc2 vf6, 0x20(%4)\n"
                         "vaddx.x vf7, vf0, vf20x\n"
                         "vaddx.y vf7, vf0, vf21x\n"
                         "vaddx.z vf7, vf0, vf22x\n"
                         "sqc2 vf4, 0x0(%3)\n"
                         "sqc2 vf5, 0x10(%3)\n"
                         "sqc2 vf6, 0x20(%3)\n"
                         "sqc2 vf7, 0x30(%3)\n"
                         :
                         : "f"(trans_x), "f"(trans_y), "f"(trans_z), "r"(lpmat), "r"(&flPS2INITMATRIX)
                         : "$6", "$7", "$8");
}

/* Scales the 3x3 part of lpmat by x, y and z. */
void flmatScaleFactor33(MTX *lpmat, float x, float y, float z)
{
    MTX tmp;

    flmatMakeScale33(&tmp, x, y, z);
    flmatMul33_2(lpmat, &tmp);
}

void flmatSetTrans(MTX *lpmat, float trans_x, float trans_y, float trans_z)
{
    lpmat->m._41 = trans_x;
    lpmat->m._42 = trans_y;
    lpmat->m._43 = trans_z;
}

/* *lpsin and *lpcos, the sine and cosine of arg */
static inline void flSinCos(float *lpsin, float *lpcos, float arg)
{
    float sc[4];
    float ret = 0.0f; /* the asm's result operand, as flSin's r; the asm stores into sc and never sets it */

    FL_ANGLE_WRAP(arg);
    __asm__ __volatile__(".set noreorder\n"
                         "mtc1 $zero, $f0\n"
                         "nop\n"
                         "c.lt.s %1, $f0\n"
                         "li $v1, 0x3fc90fdb\n"
                         "bc1f 1f\n"
                         "mtc1 $v1, $f0\n" VU0_SINCOS
                         : "=f"(ret)
                         : "f"(arg), "r"(sc), "r"(SS5432)
                         : "$3", "$7", "$8");
    *lpsin = sc[0];
    *lpcos = sc[1];
}

/* lpmat's 3x3 part turned by x about the x axis */
static inline void flPS2RotX33(MTX *lpmat, float x)
{
    float s;
    float c;

    flSinCos(&s, &c, x);
    __asm__ __volatile__("mfc1 $a2, %0\n"
                         "mfc1 $a3, %1\n"
                         "lqc2 vf4, 0x0(%2)\n"
                         "lqc2 vf5, 0x10(%2)\n"
                         "qmtc2 $a2, vf20\n"
                         "qmtc2 $a3, vf21\n"
                         "vadd.yz vf10, vf0, vf0\n"
                         "vaddw.x vf10, vf0, vf0w\n"
                         "vadd.x vf11, vf0, vf0\n"
                         "vaddx.y vf11, vf0, vf21x\n"
                         "vaddx.z vf11, vf0, vf20x\n"
                         "vadd.x vf12, vf0, vf0\n"
                         "vsubx.y vf12, vf0, vf20x\n"
                         "vaddx.z vf12, vf0, vf21x\n"
                         "lqc2 vf6, 0x20(%2)\n" VU0_ROTATE33
                         :
                         : "f"(s), "f"(c), "r"(lpmat)
                         : "$6", "$7");
}

void flmatRotX33(MTX *lpmat, float x)
{
    flPS2RotX33(lpmat, x);
}

/* lpmat's 3x3 part turned by y about the y axis */
static inline void flPS2RotY33(MTX *lpmat, float y)
{
    float s;
    float c;

    flSinCos(&s, &c, y);
    __asm__ __volatile__("mfc1 $a2, %0\n"
                         "mfc1 $a3, %1\n"
                         "lqc2 vf4, 0x0(%2)\n"
                         "lqc2 vf5, 0x10(%2)\n"
                         "qmtc2 $a2, vf20\n"
                         "qmtc2 $a3, vf21\n"
                         "vadd.xz vf11, vf0, vf0\n"
                         "vaddw.y vf11, vf0, vf0w\n"
                         "vadd.y vf10, vf0, vf0\n"
                         "vaddx.x vf10, vf0, vf21x\n"
                         "vsubx.z vf10, vf0, vf20x\n"
                         "vadd.y vf12, vf0, vf0\n"
                         "vaddx.x vf12, vf0, vf20x\n"
                         "vaddx.z vf12, vf0, vf21x\n"
                         "lqc2 vf6, 0x20(%2)\n" VU0_ROTATE33
                         :
                         : "f"(s), "f"(c), "r"(lpmat)
                         : "$6", "$7");
}

void flmatRotY33(MTX *lpmat, float y)
{
    flPS2RotY33(lpmat, y);
}

/* lpmat's 3x3 part turned by z about the z axis */
static inline void flPS2RotZ33(MTX *lpmat, float z)
{
    float s;
    float c;

    flSinCos(&s, &c, z);
    __asm__ __volatile__("mfc1 $a2, %0\n"
                         "mfc1 $a3, %1\n"
                         "lqc2 vf4, 0x0(%2)\n"
                         "lqc2 vf5, 0x10(%2)\n"
                         "qmtc2 $a2, vf20\n"
                         "qmtc2 $a3, vf21\n"
                         "vadd.z vf10, vf0, vf0\n"
                         "vaddx.y vf10, vf0, vf20x\n"
                         "vaddx.x vf10, vf0, vf21x\n"
                         "vadd.z vf11, vf0, vf0\n"
                         "vsubx.x vf11, vf0, vf20x\n"
                         "vaddx.y vf11, vf0, vf21x\n"
                         "vmr32.xyz vf12, vf0\n"
                         "lqc2 vf6, 0x20(%2)\n" VU0_ROTATE33
                         :
                         : "f"(s), "f"(c), "r"(lpmat)
                         : "$6", "$7");
}

void flmatRotZ33(MTX *lpmat, float z)
{
    flPS2RotZ33(lpmat, z);
}

/* Sets the 3x3 part of lpmat to the rotation by x, then y, then z, keeping the rest. */
void flmatSetXYZ33(MTX *lpmat, float x, float y, float z)
{
    flmatInit33(lpmat);
    flPS2RotX33(lpmat, x);
    flPS2RotY33(lpmat, y);
    flPS2RotZ33(lpmat, z);
}

/* a x b */
static inline Vec3 flvecOuterProduct(Vec3 a, Vec3 b)
{
    __asm__ __volatile__("lqc2 vf4, 0x0(%0)\n"
                         "lqc2 vf5, 0x0(%1)\n"
                         "vopmula.xyz ACC, vf4, vf5\n"
                         "vopmsub.xyz vf6, vf5, vf4\n"
                         "sqc2 vf6, 0x0(%0)\n"
                         :
                         : "r"(&a), "r"(&b));
    return a;
}

/* a . b, worked on copies of the two */
static inline float flvecInnerProduct(Vec3 *lpa, Vec3 *lpb)
{
    float ret = 0.0f;
    Vec3 a = *lpa;
    Vec3 b = *lpb;

    __asm__ __volatile__("lqc2 vf4, 0x0(%1)\n"
                         "lqc2 vf5, 0x0(%2)\n"
                         "vmul.xyz vf4, vf4, vf5\n"
                         "vaddy.x vf4, vf4, vf4y\n"
                         "vaddz.x vf4, vf4, vf4z\n"
                         "qmfc2 $v1, vf4\n"
                         "mtc1 $v1, %0\n"
                         : "=f"(ret)
                         : "r"(&a), "r"(&b)
                         : "$3");
    return ret;
}

/* The view from posi looking at target, with up upwards. */
void flmatMakeLookAt(MTX *lpmat, Vec3 *posi, Vec3 *target, Vec3 *up)
{
    Vec3 v0;
    Vec3 v1;
    Vec3 v2;
    Vec3 tup;

    v2.x = posi->x - target->x;
    v2.y = posi->y - target->y;
    v2.z = posi->z - target->z;
    tup = *up;
    flvecNormalize(&v2);
    flvecNormalize(&tup);
    v0 = flvecOuterProduct(tup, v2);
    flvecNormalize(&v0);
    v1 = flvecOuterProduct(v2, v0);
    lpmat->m._14 = 0.0f;
    lpmat->m._24 = 0.0f;
    lpmat->m._34 = 0.0f;
    lpmat->m._44 = 1.0f;
    lpmat->m._11 = v0.x;
    lpmat->m._21 = v0.y;
    lpmat->m._31 = v0.z;
    lpmat->m._12 = v1.x;
    lpmat->m._22 = v1.y;
    lpmat->m._32 = v1.z;
    lpmat->m._13 = v2.x;
    lpmat->m._23 = v2.y;
    lpmat->m._33 = v2.z;
    lpmat->m._41 = -flvecInnerProduct(posi, &v0);
    lpmat->m._42 = -flvecInnerProduct(posi, &v1);
    lpmat->m._43 = -flvecInnerProduct(posi, &v2);
}

/* lpdst = lpsrc1 x lpsrc2 */
void flmatMul(MTX *lpdst, MTX *lpsrc1, MTX *lpsrc2)
{
    __asm__ __volatile__(".set noreorder\n"
                         "lqc2 vf4, 0x0(%2)\n"
                         "lqc2 vf5, 0x10(%2)\n"
                         "lqc2 vf6, 0x20(%2)\n"
                         "lqc2 vf7, 0x30(%2)\n"
                         "lqc2 vf8, 0x0(%1)\n"
                         "lqc2 vf9, 0x10(%1)\n"
                         "lqc2 vf10, 0x20(%1)\n"
                         "lqc2 vf11, 0x30(%1)\n"
                         VU0_MUL44
                         ".set reorder\n"
                         :
                         : "r"(lpdst), "r"(lpsrc1), "r"(lpsrc2));
}

/* lpsrc1andres = lpsrc1andres x lpsrc2 */
void flmatMul2(MTX *lpsrc1andres, MTX *lpsrc2)
{
    __asm__ __volatile__(".set noreorder\n"
                         "lqc2 vf4, 0x0(%1)\n"
                         "lqc2 vf5, 0x10(%1)\n"
                         "lqc2 vf6, 0x20(%1)\n"
                         "lqc2 vf7, 0x30(%1)\n"
                         "lqc2 vf8, 0x0(%0)\n"
                         "lqc2 vf9, 0x10(%0)\n"
                         "lqc2 vf10, 0x20(%0)\n"
                         "lqc2 vf11, 0x30(%0)\n"
                         VU0_MUL44
                         ".set reorder\n"
                         :
                         : "r"(lpsrc1andres), "r"(lpsrc2));
}

/* the 3x3 parts: lpsrc1andres = lpsrc1andres x lpsrc2 */
void flmatMul33_2(MTX *lpsrc1andres, MTX *lpsrc2)
{
    __asm__ __volatile__(".set noreorder\n"
                         "lqc2 vf4, 0x0(%1)\n"
                         "lqc2 vf5, 0x10(%1)\n"
                         "lqc2 vf6, 0x20(%1)\n"
                         "lqc2 vf8, 0x0(%0)\n"
                         "lqc2 vf9, 0x10(%0)\n"
                         "lqc2 vf10, 0x20(%0)\n"
                         "vmulax.xyz ACC, vf4, vf8x\n"
                         "vmadday.xyz ACC, vf5, vf8y\n"
                         "vmaddz.xyz vf8, vf6, vf8z\n"
                         "vmulax.xyz ACC, vf4, vf9x\n"
                         "vmadday.xyz ACC, vf5, vf9y\n"
                         "vmaddz.xyz vf9, vf6, vf9z\n"
                         "vmulax.xyz ACC, vf4, vf10x\n"
                         "vmadday.xyz ACC, vf5, vf10y\n"
                         "vmaddz.xyz vf10, vf6, vf10z\n"
                         "sqc2 vf8, 0x0(%0)\n"
                         "sqc2 vf9, 0x10(%0)\n"
                         "sqc2 vf10, 0x20(%0)\n"
                         ".set reorder\n"
                         :
                         : "r"(lpsrc1andres), "r"(lpsrc2));
}

/* vertex_in through lpmat, divided by w */
void flvecApplyMatTrans(Vec4 *vertex_out, Vec3 *vertex_in, MTX *lpmat)
{
    Vec4 vec0;

    vec0.x = vertex_in->x;
    vec0.y = vertex_in->y;
    vec0.z = vertex_in->z;
    vec0.w = 1.0f;
    __asm__ __volatile__("lqc2 vf4, 0x0(%0)\n"
                         "lqc2 vf5, 0x0(%1)\n"
                         "lqc2 vf6, 0x10(%1)\n"
                         "lqc2 vf7, 0x20(%1)\n"
                         "lqc2 vf8, 0x30(%1)\n"
                         "vmulax.xyzw ACC, vf5, vf4x\n"
                         "vmadday.xyzw ACC, vf6, vf4y\n"
                         "vmaddaz.xyzw ACC, vf7, vf4z\n"
                         "vmaddw.xyzw vf4, vf8, vf4w\n"
                         "vdiv Q, vf0w, vf4w\n"
                         "vwaitq\n"
                         "vmulq.xyz vf4, vf4, Q\n"
                         "sqc2 vf4, 0x0(%0)\n"
                         :
                         : "r"(&vec0), "r"(lpmat));
    *vertex_out = vec0;
}

/* Rotates lpvec about z. */
void flvecRotZ(Vec3 *lpvec, float z)
{
    Vec3 vec;
    float sin_z;
    float cos_z;

    vec = *lpvec;
    flSinCos(&sin_z, &cos_z, z);
    lpvec->x = cos_z * vec.x - sin_z * vec.y;
    lpvec->y = sin_z * vec.x + cos_z * vec.y;
}

#pragma auto_inline on
/* inlined into flmatMakeLookAt */
void flvecNormalize(Vec3 *lpvec)
{
    Vec3 vec;

    vec = *lpvec;
    __asm__ __volatile__("lqc2 vf4, 0x0(%0)\n"
                         "vmul.xyz vf5, vf4, vf4\n"
                         "vaddy.x vf5, vf5, vf5y\n"
                         "vaddz.x vf5, vf5, vf5z\n"
                         "vrsqrt Q, vf0w, vf5x\n"
                         "vwaitq\n"
                         "vmulq.xyz vf4, vf4, Q\n"
                         "sqc2 vf4, 0x0(%0)\n"
                         :
                         : "r"(&vec));
    *lpvec = vec;
}
#pragma auto_inline reset

/* lpdst, a copy of matrix msrc */
void flmatrLoad(MTX *lpdst, int msrc)
{
    *lpdst = flMATRIX[msrc];
}

/* vin through world matrix 0, the view and the projection, onto the screen */
void flvecrRotTransPers(Vec4 *vout, Vec3 *vin)
{
    MTX mat;

    flmatMul(&mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW]);
    flmatMul2(&mat, &flACRVIEWPROJ);
    flvecApplyMatTrans(vout, vin, &mat);
}

/* arg's sine, by VU0's series */
static inline float flPS2Sin(float arg)
{
    float r;

    FL_ANGLE_WRAP(arg);
    __asm__ __volatile__(".set noreorder\n"
                         "mtc1 $zero, $f0\n"
                         "nop\n"
                         "c.lt.s %1, $f0\n"
                         "li $v0, 0x3fc90fdb\n"
                         "bc1f 1f\n"
                         "mtc1 $v0, $f0\n"
                         "vnop\n"
                         "add.s %1, $f0, %1\n"
                         "j 2f\n"
                         "addi $a3, $zero, 1\n"
                         "vnop\n"
                         "1:\n"
                         "sub.s %1, $f0, %1\n"
                         "addu $a3, $zero, $zero\n"
                         "2:\n"
                         "mfc1 $t0, %1\n"
                         "nop\n"
                         "qmtc2 $t0, vf6\n"
                         "vmulx.x vf7, vf6, vf6x\n"
                         "lqc2 vf5, 0x0(%2)\n"
                         "vmulx.xyzw vf5, vf5, vf6x\n"
                         "vmulaw.x ACC, vf6, vf0w\n"
                         "vmulx.x vf8, vf7, vf7x\n"
                         "vsub.zw vf6, vf0, vf0\n"
                         "vmulx.x vf9, vf7, vf8x\n"
                         "vmulx.x vf10, vf8, vf8x\n"
                         "vmaddaw.x ACC, vf7, vf5w\n"
                         "vmaddaz.x ACC, vf8, vf5z\n"
                         "vmadday.x ACC, vf9, vf5y\n"
                         "vmaddx.x vf6, vf10, vf5x\n"
                         "vmul.x vf7, vf6, vf6\n"
                         "vsubx.w vf7, vf0, vf7x\n"
                         "vsqrt Q, vf7w\n"
                         "bnez $a3, 3f\n"
                         "vwaitq\n"
                         "vnop\n"
                         "b 4f\n"
                         "vaddq.x vf6, vf0, Q\n"
                         "vnop\n"
                         "3:\n"
                         "vsubq.x vf6, vf0, Q\n"
                         "4:\n"
                         "qmfc2 $t0, vf6\n"
                         "mtc1 $t0, %0\n"
                         ".set reorder\n"
                         : "=f"(r)
                         : "f"(arg), "r"(SS5432)
                         : "$2", "$7", "$8");
    return r;
}

float flSin(float arg)
{
    return flPS2Sin(arg);
}

/* arg's cosine, by VU0's series */
static inline float flPS2Cos(float arg)
{
    float r;

    FL_ANGLE_WRAP(arg);
    __asm__ __volatile__(".set noreorder\n"
                         "mtc1 $zero, $f0\n"
                         "nop\n"
                         "c.lt.s %1, $f0\n"
                         "li $v0, 0x3fc90fdb\n"
                         "bc1f 1f\n"
                         "mtc1 $v0, $f0\n"
                         "vnop\n"
                         "j 2f\n"
                         "add.s %1, $f0, %1\n"
                         "vnop\n"
                         "1:\n"
                         "sub.s %1, $f0, %1\n"
                         "2:\n"
                         "mfc1 $t0, %1\n"
                         "nop\n"
                         "qmtc2 $t0, vf6\n"
                         "vmulx.x vf7, vf6, vf6x\n"
                         "lqc2 vf5, 0x0(%2)\n"
                         "vmulx.xyzw vf5, vf5, vf6x\n"
                         "vmulaw.x ACC, vf6, vf0w\n"
                         "vmulx.x vf8, vf7, vf7x\n"
                         "vsub.yzw vf6, vf0, vf0\n"
                         "vmulx.x vf9, vf7, vf8x\n"
                         "vmulx.x vf10, vf8, vf8x\n"
                         "vmaddaw.x ACC, vf7, vf5w\n"
                         "vmaddaz.x ACC, vf8, vf5z\n"
                         "vmadday.x ACC, vf9, vf5y\n"
                         "vmaddx.x vf6, vf10, vf5x\n"
                         "vnop\n"
                         "qmfc2 $t1, vf6\n"
                         "mtc1 $t1, %0\n"
                         ".set reorder\n"
                         : "=f"(r)
                         : "f"(arg), "r"(SS5432)
                         : "$2", "$8", "$9");
    return r;
}

float flCos(float arg)
{
    return flPS2Cos(arg);
}

float flSqrt(float arg)
{
    float ans;

    __asm__ __volatile__("mfc1 $t0, %1\n"
                         "qmtc2 $t0, vf4\n"
                         "vsqrt Q, vf4x\n"
                         "vwaitq\n"
                         "vaddq.x vf4, vf0, Q\n"
                         "qmfc2 $t0, vf4\n"
                         "mtc1 $t0, %0\n"
                         : "=f"(ans)
                         : "f"(arg)
                         : "$8");
    return ans;
}

float flTan(float arg)
{
    return tanf(arg);
}
