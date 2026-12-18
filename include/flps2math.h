#ifndef FLPS2MATH_H
#define FLPS2MATH_H

#include "work.h"

/* The PS2 library's maths. Angles are in radians. */

/* a point through the perspective: x and y on screen, the depth and w */
typedef struct {
    float x; /* 0x0 */
    float y; /* 0x4 */
    float z; /* 0x8 */
    float w; /* 0xC */
} Vec4;

/* flMATRIX's fixed matrices, after the 32 world matrices */
#define FLMAT_PROJ 32
#define FLMAT_VIEW 33
#define FLMAT_VIEWPORT 34
#define FLMAT_TEXTURE 35

float flTan(float arg);
float flSqrt(float arg);
float flCos(float arg);
float flSin(float arg);
void flvecRotZ(Vec3 *lpvec, float z);
void flvecrRotTransPers(Vec4 *vout, Vec3 *vin);
void flmatInit(MTX *lpmat);
void flmatrLoad(MTX *lpdst, int msrc);
void flmatMakeTrans(MTX *lpmat, float trans_x, float trans_y, float trans_z);
void flmatMakeScale(MTX *lpmat, float scale_x, float scale_y, float scale_z);
void flmatSetTrans(MTX *lpmat, float trans_x, float trans_y, float trans_z);
void flmatScaleFactor33(MTX *lpmat, float x, float y, float z);
void flmatSetXYZ33(MTX *lpmat, float x, float y, float z);
void flmatRotX33(MTX *lpmat, float x);
void flmatRotY33(MTX *lpmat, float y);
void flmatRotZ33(MTX *lpmat, float z);
void flmatMul33_2(MTX *lpsrc1andres, MTX *lpsrc2);
void flmatMakeLookAt(MTX *lpmat, Vec3 *posi, Vec3 *target, Vec3 *up);
void flmatMul(MTX *lpdst, MTX *lpsrc1, MTX *lpsrc2);
void flvecNormalize(Vec3 *lpvec);
void flmatrMakeViewport(int mdst, int dwx, int dwy, int dwWidth, int dwHeight, float dvMinz, float dvMaxz);
void flmatrMakeProjection(int mdst, float farclip, float nearclip, float viewing_angle, float aspect);

#endif
