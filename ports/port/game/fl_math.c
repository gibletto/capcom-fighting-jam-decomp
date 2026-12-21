/*
 * fl_math.c  The foundation library's maths (acrsdk/ps2/flps2math.c) in C: its routines run on VU0 in inline asm.
 * Each does the VU0 code's operations in its order, in single precision: the sine series and its terms, the
 * angle's reduction, the products' order of sums. VU0 rounds toward zero and has no denormals; the host rounds to
 * nearest, so a result can differ from the PS2's in its last bit.
 */

#include "decomp.h"

#define FL_PI 3.14159265f

static const union {
    uint32_t u[4];
    float f[4];
} at_tbl = { { 0x3EA2F983, 0x40490FDB, 0, 0 } }, /* 1/PI and PI */
  ss5432 = { { 0x362E9C14, 0xB94FB21F, 0x3C08873E, 0xBE2AAAA4 } }; /* the sine series' terms */

/* an angle outside -PI to PI brought back into it, as FL_ANGLE_WRAP: the multiple of 2 PI below it toward 0, the
   count's lowest bit cleared after adding 1 for a positive angle */
static float angle_wrap(float angle)
{
    if (angle <= -FL_PI || angle >= FL_PI) {
        int k = (int)(angle * at_tbl.f[0]) + (angle > 0.0f);

        k &= -2;
        angle = angle - (float)k * at_tbl.f[1];
    }
    return angle;
}

/* the series VU0_SINCOS sums: the cosine of a (-PI to PI), as the sine of PI/2 - |a|; *neg is a's sign */
static float cos_series(float a, int *neg)
{
    const float half_pi = 1.57079637f; /* 0x3FC90FDB */
    float t;
    float t2;
    float t4;
    float t6;
    float t8;
    float acc;

    if (a < 0.0f) {
        t = half_pi + a;
        *neg = 1;
    } else {
        t = half_pi - a;
        *neg = 0;
    }
    t2 = t * t;
    t4 = t2 * t2;
    t6 = t2 * t4;
    t8 = t4 * t4;
    acc = t * 1.0f;
    acc = acc + t2 * (ss5432.f[3] * t);
    acc = acc + t4 * (ss5432.f[2] * t);
    acc = acc + t6 * (ss5432.f[1] * t);
    return acc + t8 * (ss5432.f[0] * t);
}

static void sin_cos(float *s, float *c, float arg)
{
    int neg;
    float cs = cos_series(angle_wrap(arg), &neg);
    float q = sqrtf(fabsf(1.0f - cs * cs)); /* VU0's sqrt takes the magnitude */

    *s = neg ? 0.0f - q : 0.0f + q;
    *c = cs;
}

float flSin(float arg)
{
    float s;
    float c;

    sin_cos(&s, &c, arg);
    return s;
}

float flCos(float arg)
{
    int neg;

    return cos_series(angle_wrap(arg), &neg);
}

float flSqrt(float arg)
{
    return sqrtf(fabsf(arg)); /* VU0's sqrt takes the magnitude */
}

float flTan(float arg)
{
    return tanf(arg);
}

/* the rows of a times b: dst = a b (VU0_MUL44: each row's sum from x to w) */
static void mul44(MTX *dst, const MTX *a, const MTX *b)
{
    MTX r;
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            float acc = b->a[0][j] * a->a[i][0];

            acc = acc + b->a[1][j] * a->a[i][1];
            acc = acc + b->a[2][j] * a->a[i][2];
            r.a[i][j] = acc + b->a[3][j] * a->a[i][3];
        }
    }
    *dst = r;
}

/* the 3x3 parts: a = a b, each row's w and a's fourth row kept */
static void mul33(MTX *a, const float b[3][3])
{
    int i;
    int j;
    float r[3][3];

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            float acc = b[0][j] * a->a[i][0];

            acc = acc + b[1][j] * a->a[i][1];
            r[i][j] = acc + b[2][j] * a->a[i][2];
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            a->a[i][j] = r[i][j];
        }
    }
}

void flmatMul(MTX *lpdst, MTX *lpsrc1, MTX *lpsrc2)
{
    mul44(lpdst, lpsrc1, lpsrc2);
}

void flmatMul2(MTX *lpsrc1andres, MTX *lpsrc2)
{
    mul44(lpsrc1andres, lpsrc1andres, lpsrc2);
}

void flmatMul33_2(MTX *lpsrc1andres, MTX *lpsrc2)
{
    float b[3][3];
    int i;
    int j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            b[i][j] = lpsrc2->a[i][j];
        }
    }
    mul33(lpsrc1andres, b);
}

void flmatInit(MTX *lpmat)
{
    *lpmat = flPS2INITMATRIX;
}

/* the 3x3 part as the identity's, each row's w kept */
static void init33(MTX *lpmat)
{
    int i;
    int j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            lpmat->a[i][j] = flPS2INITMATRIX.a[i][j];
        }
    }
}

void flmatMakeScale(MTX *lpmat, float scale_x, float scale_y, float scale_z)
{
    *lpmat = flPS2INITMATRIX;
    lpmat->m._11 = scale_x;
    lpmat->m._22 = scale_y;
    lpmat->m._33 = scale_z;
}

static void make_scale33(MTX *lpmat, float scale_x, float scale_y, float scale_z)
{
    init33(lpmat);
    lpmat->m._11 = scale_x;
    lpmat->m._22 = scale_y;
    lpmat->m._33 = scale_z;
}

void flmatMakeTrans(MTX *lpmat, float trans_x, float trans_y, float trans_z)
{
    *lpmat = flPS2INITMATRIX;
    lpmat->m._41 = trans_x;
    lpmat->m._42 = trans_y;
    lpmat->m._43 = trans_z;
}

void flmatScaleFactor33(MTX *lpmat, float x, float y, float z)
{
    MTX tmp;

    /* flmatMakeScale33 sets tmp's 3x3 part; its w and fourth row are left as they were, and mul33 reads neither */
    make_scale33(&tmp, x, y, z);
    flmatMul33_2(lpmat, &tmp);
}

void flmatSetTrans(MTX *lpmat, float trans_x, float trans_y, float trans_z)
{
    lpmat->m._41 = trans_x;
    lpmat->m._42 = trans_y;
    lpmat->m._43 = trans_z;
}

/* the 3x3 part turned about x, y or z (VU0_ROTATE33: m = m R) */
static void rot33(MTX *lpmat, int axis, float angle)
{
    float s;
    float c;
    float r[3][3] = { { 0 } };

    sin_cos(&s, &c, angle);
    switch (axis) {
    case 0:
        r[0][0] = 1.0f;
        r[1][1] = c;
        r[1][2] = s;
        r[2][1] = 0.0f - s;
        r[2][2] = c;
        break;
    case 1:
        r[0][0] = c;
        r[0][2] = 0.0f - s;
        r[1][1] = 1.0f;
        r[2][0] = s;
        r[2][2] = c;
        break;
    default:
        r[0][0] = c;
        r[0][1] = s;
        r[1][0] = 0.0f - s;
        r[1][1] = c;
        r[2][2] = 1.0f;
        break;
    }
    mul33(lpmat, r);
}

void flmatRotX33(MTX *lpmat, float x)
{
    rot33(lpmat, 0, x);
}

void flmatRotY33(MTX *lpmat, float y)
{
    rot33(lpmat, 1, y);
}

void flmatRotZ33(MTX *lpmat, float z)
{
    rot33(lpmat, 2, z);
}

void flmatSetXYZ33(MTX *lpmat, float x, float y, float z)
{
    init33(lpmat);
    rot33(lpmat, 0, x);
    rot33(lpmat, 1, y);
    rot33(lpmat, 2, z);
}

static Vec3 outer(Vec3 a, Vec3 b)
{
    Vec3 r;

    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    return r;
}

static float inner(const Vec3 *a, const Vec3 *b)
{
    float r = a->x * b->x + a->y * b->y;

    return r + a->z * b->z;
}

void flvecNormalize(Vec3 *lpvec)
{
    float d = lpvec->x * lpvec->x + lpvec->y * lpvec->y;
    float q;

    d = d + lpvec->z * lpvec->z;
    q = 1.0f / sqrtf(d);
    lpvec->x *= q;
    lpvec->y *= q;
    lpvec->z *= q;
}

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
    v0 = outer(tup, v2);
    flvecNormalize(&v0);
    v1 = outer(v2, v0);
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
    lpmat->m._41 = -inner(posi, &v0);
    lpmat->m._42 = -inner(posi, &v1);
    lpmat->m._43 = -inner(posi, &v2);
}

void flvecApplyMatTrans(Vec4 *vertex_out, Vec3 *vertex_in, MTX *lpmat)
{
    float v[4];
    float q;
    int j;

    for (j = 0; j < 4; j++) {
        float acc = lpmat->a[0][j] * vertex_in->x;

        acc = acc + lpmat->a[1][j] * vertex_in->y;
        acc = acc + lpmat->a[2][j] * vertex_in->z;
        v[j] = acc + lpmat->a[3][j] * 1.0f;
    }
    q = 1.0f / v[3];
    vertex_out->x = v[0] * q;
    vertex_out->y = v[1] * q;
    vertex_out->z = v[2] * q;
    vertex_out->w = v[3];
}

void flvecRotZ(Vec3 *lpvec, float z)
{
    Vec3 vec = *lpvec;
    float s;
    float c;

    sin_cos(&s, &c, z);
    lpvec->x = c * vec.x - s * vec.y;
    lpvec->y = s * vec.x + c * vec.y;
}

void flmatrLoad(MTX *lpdst, int msrc)
{
    *lpdst = flMATRIX[msrc];
}

void flvecrRotTransPers(Vec4 *vout, Vec3 *vin)
{
    MTX mat;

    flmatMul(&mat, &flMATRIX[0], &flMATRIX[FLMAT_VIEW]);
    flmatMul2(&mat, &flACRVIEWPROJ);
    flvecApplyMatTrans(vout, vin, &mat);
}

/* flPS2CLIPPROJ: the projection widened from the viewport to the drawing area */
static void make_clip_projection(MTX *proj)
{
    float w;
    float h;

    flPS2CLIPPROJ = *proj;
    w = 0.5f * flViewportDW;
    h = 0.5f * flViewportDH;
    flPS2CLIPPROJ.m._11 = 2.0f * flPS2CLIPPROJ.m._11 / (flViewportLX / w);
    flPS2CLIPPROJ.m._22 = 2.0f * flPS2CLIPPROJ.m._22 / (flViewportLY / h);
}

void flmatrMakeProjection(int mdst, float farclip, float nearclip, float viewing_angle, float aspect)
{
    MTX *lpmat = &flMATRIX[mdst];
    float s;
    float c;

    sin_cos(&s, &c, viewing_angle * 0.5f);
    flmatInit(lpmat);
    lpmat->m._11 = c / s / aspect;
    lpmat->m._22 = c / s;
    lpmat->m._33 = -(farclip + nearclip) / (farclip - nearclip);
    lpmat->m._34 = -1.0f;
    lpmat->m._43 = -(2.0f * farclip * nearclip) / (farclip - nearclip);
    lpmat->m._44 = 0.0f;
    make_clip_projection(lpmat);
    flmatMul(&flPS2VIEWPROJ, &flMATRIX[FLMAT_PROJ], &flMATRIX[FLMAT_VIEWPORT]);
    flmatMul(&flACRVIEWPROJ, &flMATRIX[FLMAT_PROJ], &flACRVIEWPORT);
}

static void make_clip_viewport(int dwWidth, int dwHeight, float dvMinz, float dvMaxz)
{
    float width = dwWidth / 2;
    float height = dwHeight / 2;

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

void flmatMakeViewport(MTX *lpmat, int dwx, int dwy, int dwWidth, int dwHeight, float dvMinz, float dvMaxz)
{
    float width = dwWidth / 2;
    float height = dwHeight / 2;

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
    make_clip_viewport(flViewportLX, flViewportLY, dvMinz, dvMaxz);
}

void flmatrMakeViewport(int mdst, int dwx, int dwy, int dwWidth, int dwHeight, float dvMinz, float dvMaxz)
{
    MTX *lpmat = &flMATRIX[mdst];

    flmatMakeViewport(lpmat, dwx, dwy, dwWidth, dwHeight, dvMinz, dvMaxz);
    make_clip_projection(&flMATRIX[FLMAT_PROJ]);
    flmatMul(&flPS2VIEWPROJ, &flMATRIX[FLMAT_PROJ], &flMATRIX[FLMAT_VIEWPORT]);
    flmatMul(&flACRVIEWPROJ, &flMATRIX[FLMAT_PROJ], &flACRVIEWPORT);
    if (flPs2State.InterlaceMode == 0) {
        dwy /= 2;
        dwHeight /= 2;
    }
    flPS2SendRenderState_SCISSOR(dwx, dwy, dwWidth, dwHeight, 2);
}
