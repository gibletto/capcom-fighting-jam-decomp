/* SCE's libvu0: vector and matrix arithmetic, most of it in VU0's macro mode with interrupts held off. */
#include "eekernel.h"
#include "eeregs.h"
#include "libvu0.h"

static char __ps2_libinfo__[16] = "PsIIlibvu0  2800";

/* v0 = m0 v1 */
void sceVu0ApplyMatrix(sceVu0FVECTOR v0, sceVu0FMATRIX m0, sceVu0FVECTOR v1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x10(%1)\n"
        "lqc2 $vf6, 0x20(%1)\n"
        "lqc2 $vf7, 0x30(%1)\n"
        "lqc2 $vf8, 0x0(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n"
        "sqc2 $vf9, 0x0(%0)\n"
        :
        : "r"(v0), "r"(m0), "r"(v1));
    if (intr) {
        EIntr();
    }
}

/* m0 = m1 m2 */
void sceVu0MulMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FMATRIX m2)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x10(%1)\n"
        "lqc2 $vf6, 0x20(%1)\n"
        "lqc2 $vf7, 0x30(%1)\n"
        "li $7, 4\n"
        "1:\n"
        "lqc2 $vf8, 0x0(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n"
        "sqc2 $vf9, 0x0(%0)\n"
        "addi $7, $7, -1\n"
        "addi %2, %2, 0x10\n"
        ".set noreorder\n"
        "bne $0, $7, 1b\n"
        "addi %0, %0, 0x10\n"
        ".set reorder\n"
        :
        : "r"(m0), "r"(m1), "r"(m2));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 x v2 */
void sceVu0OuterProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x0(%2)\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w $vf6, $vf6, $vf6\n"
        "sqc2 $vf6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "r"(v2));
    if (intr) {
        EIntr();
    }
}

/* v0 . v1 */
float sceVu0InnerProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1)
{
    int intr = DIntr();
    float ret;

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x0(%2)\n"
        "vmul.xyz $vf5, $vf4, $vf5\n"
        "vaddy.x $vf5, $vf5, $vf5y\n"
        "vaddz.x $vf5, $vf5, $vf5z\n"
        "qmfc2 $2, $vf5\n"
        "mtc1 $2, %0\n"
        : "=f"(ret)
        : "r"(v0), "r"(v1)
        : "$2");
    if (intr) {
        EIntr();
    }
    return ret;
}

/* v0 = v1 / |v1| */
void sceVu0Normalize(sceVu0FVECTOR v0, sceVu0FVECTOR v1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "vmul.xyz $vf5, $vf4, $vf4\n"
        "vaddy.x $vf5, $vf5, $vf5y\n"
        "vaddz.x $vf5, $vf5, $vf5z\n"
        "vsqrt Q, $vf5x\n"
        "vwaitq\n"
        "vaddq.x $vf5, $vf0, Q\n"
        "vnop\n"
        "vnop\n"
        "vdiv Q, $vf0w, $vf5x\n"
        "vsub.xyzw $vf6, $vf0, $vf0\n"
        "vwaitq\n"
        "vmulq.xyz $vf6, $vf4, Q\n"
        "sqc2 $vf6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1));
    if (intr) {
        EIntr();
    }
}

/* m0 = m1 transposed */
void sceVu0TransposeMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lq $8, 0x0(%1)\n"
        "lq $9, 0x10(%1)\n"
        "lq $10, 0x20(%1)\n"
        "lq $11, 0x30(%1)\n"
        "pextlw $12, $9, $8\n"
        "pextuw $13, $9, $8\n"
        "pextlw $14, $11, $10\n"
        "pextuw $15, $11, $10\n"
        "pcpyld $8, $14, $12\n"
        "pcpyud $9, $12, $14\n"
        "pcpyld $10, $15, $13\n"
        "pcpyud $11, $13, $15\n"
        "sq $8, 0x0(%0)\n"
        "sq $9, 0x10(%0)\n"
        "sq $10, 0x20(%0)\n"
        "sq $11, 0x30(%0)\n"
        :
        : "r"(m0), "r"(m1));
    if (intr) {
        EIntr();
    }
}

/* m0 = the inverse of m1, a rotation and a translation */
void sceVu0InversMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lq $8, 0x0(%1)\n"
        "lq $9, 0x10(%1)\n"
        "lq $10, 0x20(%1)\n"
        "lqc2 $vf4, 0x30(%1)\n"
        "vmove.xyzw $vf5, $vf4\n"
        "vsub.xyz $vf4, $vf4, $vf4\n"
        "vmove.xyzw $vf9, $vf4\n"
        "qmfc2 $11, $vf4\n"
        "pextlw $12, $9, $8\n"
        "pextuw $13, $9, $8\n"
        "pextlw $14, $11, $10\n"
        "pextuw $15, $11, $10\n"
        "pcpyld $8, $14, $12\n"
        "pcpyud $9, $12, $14\n"
        "pcpyld $10, $15, $13\n"
        "qmtc2 $8, $vf6\n"
        "qmtc2 $9, $vf7\n"
        "qmtc2 $10, $vf8\n"
        "vmulax.xyz ACC, $vf6, $vf5x\n"
        "vmadday.xyz ACC, $vf7, $vf5y\n"
        "vmaddz.xyz $vf4, $vf8, $vf5z\n"
        "vsub.xyz $vf4, $vf9, $vf4\n"
        "sq $8, 0x0(%0)\n"
        "sq $9, 0x10(%0)\n"
        "sq $10, 0x20(%0)\n"
        "sqc2 $vf4, 0x30(%0)\n"
        :
        : "r"(m0), "r"(m1));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 / q */
void sceVu0DivVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float q)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "mfc1 $8, %2\n"
        "qmtc2 $8, $vf5\n"
        "vdiv Q, $vf0w, $vf5x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2 $vf4, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "f"(q));
    if (intr) {
        EIntr();
    }
}

/* v0's x, y and z = v1's / q */
void sceVu0DivVectorXYZ(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float q)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "mfc1 $8, %2\n"
        "qmtc2 $8, $vf5\n"
        "vdiv Q, $vf0w, $vf5x\n"
        "vwaitq\n"
        "vmulq.xyz $vf4, $vf4, Q\n"
        "sqc2 $vf4, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "f"(q));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 r + v2 (1 - r) */
void sceVu0InterVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2, float r)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x0(%2)\n"
        "mfc1 $8, %3\n"
        "qmtc2 $8, $vf6\n"
        "vaddw.x $vf7, $vf0, $vf0w\n"
        "vsub.x $vf8, $vf7, $vf6\n"
        "vmulax.xyzw ACC, $vf4, $vf6x\n"
        "vmaddx.xyzw $vf9, $vf5, $vf8x\n"
        "sqc2 $vf9, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "r"(v2), "f"(r));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 + v2 */
void sceVu0AddVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x0(%2)\n"
        "vadd.xyzw $vf6, $vf4, $vf5\n"
        "sqc2 $vf6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "r"(v2));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 - v2 */
void sceVu0SubVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x0(%2)\n"
        "vsub.xyzw $vf6, $vf4, $vf5\n"
        "sqc2 $vf6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "r"(v2));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 v2, element by element */
void sceVu0MulVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x0(%2)\n"
        "vmul.xyzw $vf6, $vf4, $vf5\n"
        "sqc2 $vf6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "r"(v2));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 s */
void sceVu0ScaleVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float s)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "mfc1 $8, %2\n"
        "qmtc2 $8, $vf5\n"
        "vmulx.xyzw $vf6, $vf4, $vf5x\n"
        "sqc2 $vf6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "f"(s));
    if (intr) {
        EIntr();
    }
}

/* m0 = m1 moved by tv */
void sceVu0TransMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FVECTOR tv)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%2)\n"
        "lqc2 $vf5, 0x30(%1)\n"
        "lq $7, 0x0(%1)\n"
        "lq $8, 0x10(%1)\n"
        "lq $9, 0x20(%1)\n"
        "vadd.xyz $vf5, $vf5, $vf4\n"
        "sq $7, 0x0(%0)\n"
        "sq $8, 0x10(%0)\n"
        "sq $9, 0x20(%0)\n"
        "sqc2 $vf5, 0x30(%0)\n"
        :
        : "r"(m0), "r"(m1), "r"(tv));
    if (intr) {
        EIntr();
    }
}

void sceVu0CopyVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lq $6, 0x0(%1)\n"
        "sq $6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1));
    if (intr) {
        EIntr();
    }
}

void sceVu0CopyMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lq $6, 0x0(%1)\n"
        "lq $7, 0x10(%1)\n"
        "lq $8, 0x20(%1)\n"
        "lq $9, 0x30(%1)\n"
        "sq $6, 0x0(%0)\n"
        "sq $7, 0x10(%0)\n"
        "sq $8, 0x20(%0)\n"
        "sq $9, 0x30(%0)\n"
        :
        : "r"(m0), "r"(m1));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 in 12.4 fixed point */
void sceVu0FTOI4Vector(sceVu0IVECTOR v0, sceVu0FVECTOR v1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "vftoi4.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 as integers */
void sceVu0FTOI0Vector(sceVu0IVECTOR v0, sceVu0FVECTOR v1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "vftoi0.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1, 12.4 fixed point, as floats */
void sceVu0ITOF4Vector(sceVu0FVECTOR v0, sceVu0IVECTOR v1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "vitof4.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1, integers, as floats */
void sceVu0ITOF0Vector(sceVu0FVECTOR v0, sceVu0IVECTOR v1)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "vitof0.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1));
    if (intr) {
        EIntr();
    }
}

/* m0 = the identity */
void sceVu0UnitMatrix(sceVu0FMATRIX m0)
{
    int intr = DIntr();

    __asm__ volatile(
        "vsub.xyzw $vf4, $vf0, $vf0\n"
        "vadd.w $vf4, $vf4, $vf0\n"
        "vmr32.xyzw $vf5, $vf4\n"
        "vmr32.xyzw $vf6, $vf5\n"
        "vmr32.xyzw $vf7, $vf6\n"
        "sqc2 $vf4, 0x30(%0)\n"
        "sqc2 $vf5, 0x20(%0)\n"
        "sqc2 $vf6, 0x10(%0)\n"
        "sqc2 $vf7, 0x0(%0)\n"
        :
        : "r"(m0));
    if (intr) {
        EIntr();
    }
}

/* the series _sceVu0ecossin sums for sin: the x^9, x^7, x^5 and x^3 terms' coefficients */
static sceVu0FVECTOR S5432 = {2.601887e-06f, -1.9807414e-04f, 8.3330255e-03f, -1.6666657e-01f};

/* the rotations' helper, called from their asm with pi/2 - |angle| in vf6x and $7 set if the angle is negative:
   the angle's sin in vf4x and cos in vf4y, vf5 cleared. It keeps $6, which holds their return address. */
__asm__(
    ".text\n"
    ".p2align 3\n"
    ".globl _sceVu0ecossin\n"
    ".ent _sceVu0ecossin\n"
    "_sceVu0ecossin:\n"
    "la $8, S5432\n"
    "lqc2 $vf5, 0x0($8)\n"
    "vmr32.w $vf6, $vf6\n"
    "vaddx.x $vf4, $vf0, $vf6x\n"
    "vmul.x $vf6, $vf6, $vf6\n"
    "vmulx.yzw $vf4, $vf4, $vf0x\n"
    "vmulw.xyzw $vf8, $vf5, $vf6w\n"
    "vsub.xyzw $vf5, $vf0, $vf0\n"
    "vmulx.xyzw $vf8, $vf8, $vf6x\n"
    "vmulx.xyz $vf8, $vf8, $vf6x\n"
    "vaddw.x $vf4, $vf4, $vf8w\n"
    "vmulx.xy $vf8, $vf8, $vf6x\n"
    "vaddz.x $vf4, $vf4, $vf8z\n"
    "vmulx.x $vf8, $vf8, $vf6x\n"
    "vaddy.x $vf4, $vf4, $vf8y\n"
    "vaddx.x $vf4, $vf4, $vf8x\n"
    "vaddx.xy $vf4, $vf5, $vf4x\n"
    "vmul.x $vf7, $vf4, $vf4\n"
    "vsubx.w $vf7, $vf0, $vf7x\n"
    "vsqrt Q, $vf7w\n"
    "vwaitq\n"
    "vaddq.x $vf7, $vf0, Q\n"
    "bne $7, $0, 1f\n"
    "vaddx.x $vf4, $vf5, $vf7x\n"
    "b 2f\n"
    "1:\n"
    "vsubx.x $vf4, $vf5, $vf7x\n"
    "2:\n"
    "jr $31\n"
    ".end _sceVu0ecossin\n");

/* the angle's sign test and _sceVu0ecossin's call, shared by the rotations: vf4 then holds sin and cos */
#define ROT_ECOSSIN                                                                                                \
    "mtc1 $0, $f0\n"                                                                                               \
    "c.lt.s %2, $f0\n"                                                                                             \
    "li.s $f0, 1.57079637050628662109e0\n"                                                                         \
    "bc1f 1f\n"                                                                                                    \
    "add.s %2, $f0, %2\n"                                                                                          \
    ".set noreorder\n"                                                                                             \
    "j 2f\n"                                                                                                       \
    "li $7, 1\n"                                                                                                   \
    ".set reorder\n"                                                                                               \
    "1:\n"                                                                                                         \
    "sub.s %2, $f0, %2\n"                                                                                          \
    "move $7, $0\n"                                                                                                \
    "2:\n"                                                                                                         \
    "mfc1 $8, %2\n"                                                                                                \
    "qmtc2 $8, $vf6\n"                                                                                             \
    "move $6, $31\n"                                                                                               \
    "jal _sceVu0ecossin\n"                                                                                         \
    "move $31, $6\n"

/* m0 = m1 turned by the matrix in vf6-vf9 */
#define ROT_APPLY                                                                                                  \
    "li $7, 4\n"                                                                                                   \
    "3:\n"                                                                                                         \
    "lqc2 $vf4, 0x0(%1)\n"                                                                                         \
    "vmulax.xyzw ACC, $vf6, $vf4x\n"                                                                               \
    "vmadday.xyzw ACC, $vf7, $vf4y\n"                                                                              \
    "vmaddaz.xyzw ACC, $vf8, $vf4z\n"                                                                              \
    "vmaddw.xyzw $vf5, $vf9, $vf4w\n"                                                                              \
    "sqc2 $vf5, 0x0(%0)\n"                                                                                         \
    "addi $7, $7, -1\n"                                                                                            \
    "addi %1, %1, 0x10\n"                                                                                          \
    ".set noreorder\n"                                                                                             \
    "bne $0, $7, 3b\n"                                                                                             \
    "addi %0, %0, 0x10\n"                                                                                          \
    ".set reorder\n"

/* m0 = m1 turned by rz about z */
void sceVu0RotMatrixZ(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float rz)
{
    int intr = DIntr();

    __asm__ volatile(ROT_ECOSSIN
                     "vmove.xyzw $vf6, $vf5\n"
                     "vmove.xyzw $vf7, $vf5\n"
                     "vmove.xyzw $vf9, $vf0\n"
                     "vsub.xyz $vf9, $vf9, $vf9\n"
                     "vmr32.xyzw $vf8, $vf9\n"
                     "vsub.zw $vf4, $vf4, $vf4\n"
                     "vaddx.y $vf6, $vf5, $vf4x\n"
                     "vaddy.x $vf6, $vf5, $vf4y\n"
                     "vsubx.x $vf7, $vf5, $vf4x\n"
                     "vaddy.y $vf7, $vf5, $vf4y\n" ROT_APPLY
                     :
                     : "r"(m0), "r"(m1), "f"(rz));
    if (intr) {
        EIntr();
    }
}

/* m0 = m1 turned by rx about x */
void sceVu0RotMatrixX(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float rx)
{
    int intr = DIntr();

    __asm__ volatile(ROT_ECOSSIN
                     "vmove.xyzw $vf6, $vf5\n"
                     "vmove.xyzw $vf7, $vf5\n"
                     "vmove.xyzw $vf8, $vf5\n"
                     "vmove.xyzw $vf9, $vf5\n"
                     "vaddw.x $vf6, $vf5, $vf0w\n"
                     "vaddw.w $vf9, $vf5, $vf0w\n"
                     "vsub.zw $vf4, $vf4, $vf4\n"
                     "vaddx.z $vf7, $vf5, $vf4x\n"
                     "vaddy.y $vf7, $vf5, $vf4y\n"
                     "vsubx.y $vf8, $vf5, $vf4x\n"
                     "vaddy.z $vf8, $vf5, $vf4y\n" ROT_APPLY
                     :
                     : "r"(m0), "r"(m1), "f"(rx));
    if (intr) {
        EIntr();
    }
}

/* m0 = m1 turned by ry about y */
void sceVu0RotMatrixY(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float ry)
{
    int intr = DIntr();

    __asm__ volatile(ROT_ECOSSIN
                     "vmove.xyzw $vf6, $vf5\n"
                     "vmove.xyzw $vf7, $vf5\n"
                     "vmove.xyzw $vf8, $vf5\n"
                     "vmove.xyzw $vf9, $vf5\n"
                     "vaddw.y $vf7, $vf5, $vf0w\n"
                     "vaddw.w $vf9, $vf5, $vf0w\n"
                     "vsub.zw $vf4, $vf4, $vf4\n"
                     "vsubx.z $vf6, $vf5, $vf4x\n"
                     "vaddy.x $vf6, $vf5, $vf4y\n"
                     "vaddx.x $vf8, $vf5, $vf4x\n"
                     "vaddy.z $vf8, $vf5, $vf4y\n" ROT_APPLY
                     :
                     : "r"(m0), "r"(m1), "f"(ry));
    if (intr) {
        EIntr();
    }
}

/* m0 = m1 turned by rot's z, then y, then x */
void sceVu0RotMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FVECTOR rot)
{
    sceVu0RotMatrixZ(m0, m1, rot[2]);
    sceVu0RotMatrixY(m0, m0, rot[1]);
    sceVu0RotMatrixX(m0, m0, rot[0]);
}

/* v0 = v1 held within min and max */
void sceVu0ClampVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float min, float max)
{
    int intr = DIntr();

    __asm__ volatile(
        "mfc1 $8, %2\n"
        "mfc1 $9, %3\n"
        "lqc2 $vf6, 0x0(%1)\n"
        "qmtc2 $8, $vf4\n"
        "qmtc2 $9, $vf5\n"
        "vmaxx.xyzw $vf6, $vf6, $vf4x\n"
        "vminix.xyzw $vf6, $vf6, $vf5x\n"
        "sqc2 $vf6, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "f"(min), "f"(max));
    if (intr) {
        EIntr();
    }
}

/* m = the world-to-view matrix of a camera at p looking along zd with yd up */
void sceVu0CameraMatrix(sceVu0FMATRIX m, sceVu0FVECTOR p, sceVu0FVECTOR zd, sceVu0FVECTOR yd)
{
    sceVu0FMATRIX m0;
    sceVu0FVECTOR xd;

    sceVu0UnitMatrix(m0);
    sceVu0OuterProduct(xd, yd, zd);
    sceVu0Normalize(m0[0], xd);
    sceVu0Normalize(m0[2], zd);
    sceVu0OuterProduct(m0[1], m0[2], m0[0]);
    sceVu0TransMatrix(m0, m0, p);
    sceVu0InversMatrix(m, m0);
}

/* m = the normal light matrix of the lights along l0, l1 and l2 */
void sceVu0NormalLightMatrix(sceVu0FMATRIX m, sceVu0FVECTOR l0, sceVu0FVECTOR l1, sceVu0FVECTOR l2)
{
    sceVu0FVECTOR t;

    sceVu0ScaleVector(t, l0, -1.0f);
    sceVu0Normalize(m[0], t);
    sceVu0ScaleVector(t, l1, -1.0f);
    sceVu0Normalize(m[1], t);
    sceVu0ScaleVector(t, l2, -1.0f);
    sceVu0Normalize(m[2], t);
    m[3][0] = m[3][1] = m[3][2] = 0.0f;
    m[3][3] = 1.0f;
    sceVu0TransposeMatrix(m, m);
}

/* m = the light color matrix of the lights' colors c0, c1 and c2 and the ambient a */
void sceVu0LightColorMatrix(sceVu0FMATRIX m, sceVu0FVECTOR c0, sceVu0FVECTOR c1, sceVu0FVECTOR c2, sceVu0FVECTOR a)
{
    sceVu0CopyVector(m[0], c0);
    sceVu0CopyVector(m[1], c1);
    sceVu0CopyVector(m[2], c2);
    sceVu0CopyVector(m[3], a);
}

/* m = the view-to-screen matrix: the screen at scrz, aspect ax and ay, centre cx and cy, z mapped from nearz to
   farz onto zmin to zmax */
void sceVu0ViewScreenMatrix(sceVu0FMATRIX m, float scrz, float ax, float ay, float cx, float cy, float zmin,
                            float zmax, float nearz, float farz)
{
    float cz = (-zmax * nearz + zmin * farz) / (-nearz + farz);
    float az = farz * nearz * (-zmin + zmax) / (-nearz + farz);
    sceVu0FMATRIX mt;

    sceVu0UnitMatrix(m);
    m[0][0] = scrz;
    m[1][1] = scrz;
    m[2][2] = 0.0f;
    m[3][2] = 1.0f;
    m[2][3] = 1.0f;
    m[3][3] = 0.0f;
    sceVu0UnitMatrix(mt);
    mt[0][0] = ax;
    mt[1][1] = ay;
    mt[2][2] = az;
    mt[3][0] = cx;
    mt[3][1] = cy;
    mt[3][2] = cz;
    sceVu0MulMatrix(m, mt, m);
}

/* m = the matrix casting shadows onto the plane ax + by + cz = 1: from a point light at lp if mode, else along the
   direction lp */
void sceVu0DropShadowMatrix(sceVu0FMATRIX m, sceVu0FVECTOR lp, float a, float b, float c, int mode)
{
    if (mode) {
        float x = lp[0];
        float y = lp[1];
        float z = lp[2];
        float d = 1.0f - (a * x + b * y + c * z);

        m[0][0] = a * x + d;
        m[1][0] = b * x;
        m[2][0] = c * x;
        m[3][0] = -x;
        m[0][1] = a * y;
        m[1][1] = b * y + d;
        m[2][1] = c * y;
        m[3][1] = -y;
        m[0][2] = a * z;
        m[1][2] = b * z;
        m[2][2] = c * z + d;
        m[3][2] = -z;
        m[0][3] = a;
        m[1][3] = b;
        m[2][3] = c;
        m[3][3] = d - 1.0f;
    } else {
        float x = lp[0];
        float y = lp[1];
        float z = lp[2];
        float d = a * x + b * y + c * z;
        float e = -1.0f / d;

        m[0][0] = e * (a * x - d);
        m[1][0] = e * (b * x);
        m[2][0] = e * (c * x);
        m[3][0] = e * -x;
        m[0][1] = e * (a * y);
        m[1][1] = e * (b * y - d);
        m[2][1] = e * (c * y);
        m[3][1] = e * -y;
        m[0][2] = e * (a * z);
        m[1][2] = e * (b * z);
        m[2][2] = e * (c * z - d);
        m[3][2] = e * -z;
        m[0][3] = 0.0f;
        m[1][3] = 0.0f;
        m[2][3] = 0.0f;
        m[3][3] = e * -d;
    }
}

/* v0[i] = v1[i] through m0 and the perspective divide, as 12.4 fixed point (z and w integers if mode), for n
   vectors */
void sceVu0RotTransPersN(sceVu0IVECTOR *v0, sceVu0FMATRIX m0, sceVu0FVECTOR *v1, int n, int mode)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x10(%1)\n"
        "lqc2 $vf6, 0x20(%1)\n"
        "lqc2 $vf7, 0x30(%1)\n"
        "1:\n"
        "lqc2 $vf8, 0x0(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n"
        "vdiv Q, $vf0w, $vf9w\n"
        "vwaitq\n"
        "vmulq.xyz $vf9, $vf9, Q\n"
        "vftoi4.xyzw $vf10, $vf9\n"
        "beqz %4, 2f\n"
        "vftoi0.zw $vf10, $vf9\n"
        "2:\n"
        "sqc2 $vf10, 0x0(%0)\n"
        "addi %3, %3, -1\n"
        "addi %2, %2, 0x10\n"
        ".set noreorder\n"
        "bne $0, %3, 1b\n"
        "addi %0, %0, 0x10\n"
        ".set reorder\n"
        :
        : "r"(v0), "r"(m0), "r"(v1), "r"(n), "r"(mode));
    if (intr) {
        EIntr();
    }
}

/* v0 = v1 through m0 and the perspective divide, as 12.4 fixed point (z and w integers if mode) */
void sceVu0RotTransPers(sceVu0IVECTOR v0, sceVu0FMATRIX m0, sceVu0FVECTOR v1, int mode)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x10(%1)\n"
        "lqc2 $vf6, 0x20(%1)\n"
        "lqc2 $vf7, 0x30(%1)\n"
        "lqc2 $vf8, 0x0(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n"
        "vdiv Q, $vf0w, $vf9w\n"
        "vwaitq\n"
        "vmulq.xyz $vf9, $vf9, Q\n"
        "vftoi4.xyzw $vf10, $vf9\n"
        "beqz %3, 1f\n"
        "vftoi0.zw $vf10, $vf9\n"
        "1:\n"
        "sqc2 $vf10, 0x0(%0)\n"
        :
        : "r"(v0), "r"(m0), "r"(v1), "r"(mode));
    if (intr) {
        EIntr();
    }
}

void sceVu0CopyVectorXYZ(sceVu0FVECTOR v0, sceVu0FVECTOR v1)
{
    v0[0] = v1[0];
    v0[1] = v1[1];
    v0[2] = v1[2];
}

/* v0's x, y and z = v1's r + v2's (1 - r) */
void sceVu0InterVectorXYZ(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2, float r)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "lqc2 $vf5, 0x0(%2)\n"
        "mfc1 $8, %3\n"
        "qmtc2 $8, $vf6\n"
        "vmove.w $vf9, $vf4\n"
        "vaddw.x $vf7, $vf0, $vf0w\n"
        "vsub.x $vf8, $vf7, $vf6\n"
        "vmulax.xyz ACC, $vf4, $vf6x\n"
        "vmaddx.xyz $vf9, $vf5, $vf8x\n"
        "sqc2 $vf9, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "r"(v2), "f"(r));
    if (intr) {
        EIntr();
    }
}

/* v0's x, y and z = v1's s */
void sceVu0ScaleVectorXYZ(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float s)
{
    int intr = DIntr();

    __asm__ volatile(
        "lqc2 $vf4, 0x0(%1)\n"
        "mfc1 $8, %2\n"
        "qmtc2 $8, $vf5\n"
        "vmulx.xyz $vf4, $vf4, $vf5x\n"
        "sqc2 $vf4, 0x0(%0)\n"
        :
        : "r"(v0), "r"(v1), "f"(s));
    if (intr) {
        EIntr();
    }
}

/* the clip flags of v0 against the 4096 by 4096 screen: 0 inside */
int sceVu0ClipScreen(sceVu0FVECTOR v0)
{
    int intr = DIntr();
    int ret;

    __asm__ volatile(
        "vsub.xyzw $vf4, $vf0, $vf0\n"
        "dli $3, 0x4580000045800000\n"
        "lqc2 $vf7, 0x0(%1)\n"
        "qmtc2 $3, $vf6\n"
        "ctc2 $0, $vi16\n"
        "vsub.xyw $vf5, $vf7, $vf4\n"
        "vsub.xy $vf5, $vf6, $vf7\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "cfc2 %0, $vi16\n"
        "andi %0, %0, 0xc0\n"
        : "=&r"(ret)
        : "r"(v0));
    if (intr) {
        EIntr();
    }
    return ret;
}

/* the clip flags of the triangle v0, v1, v2 against the 4096 by 4096 screen: 0 inside */
int sceVu0ClipScreen3(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2)
{
    int intr = DIntr();
    int ret;

    __asm__ volatile(
        "vsub.xyzw $vf4, $vf0, $vf0\n"
        "dli $3, 0x4580000045800000\n"
        "lqc2 $vf6, 0x0(%1)\n"
        "lqc2 $vf8, 0x0(%2)\n"
        "lqc2 $vf9, 0x0(%3)\n"
        "qmtc2 $3, $vf7\n"
        "ctc2 $0, $vi16\n"
        "vsub.xyw $vf5, $vf6, $vf4\n"
        "vsub.xy $vf5, $vf7, $vf6\n"
        "vsub.xyw $vf5, $vf8, $vf4\n"
        "vsub.xy $vf5, $vf7, $vf8\n"
        "vsub.xyw $vf5, $vf9, $vf4\n"
        "vsub.xy $vf5, $vf7, $vf9\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "cfc2 %0, $vi16\n"
        "andi %0, %0, 0xc0\n"
        : "=&r"(ret)
        : "r"(v0), "r"(v1), "r"(v2));
    if (intr) {
        EIntr();
    }
    return ret;
}

/* whether all n vectors at vm, through ms, lie outside the box minv to maxv: 1, else 0 */
int sceVu0ClipAll(sceVu0FVECTOR minv, sceVu0FVECTOR maxv, sceVu0FMATRIX ms, sceVu0FVECTOR *vm, int n)
{
    int intr = DIntr();
    int ret;

    __asm__ volatile(
        "lqc2 $vf8, 0x0(%4)\n"
        "lqc2 $vf4, 0x0(%3)\n"
        "lqc2 $vf5, 0x10(%3)\n"
        "lqc2 $vf6, 0x20(%3)\n"
        "lqc2 $vf7, 0x30(%3)\n"
        "lqc2 $vf9, 0x0(%1)\n"
        "lqc2 $vf10, 0x0(%2)\n"
        "lqc2 $vf11, 0x0(%1)\n"
        "lqc2 $vf12, 0x0(%2)\n"
        "1:\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf8, $vf7, $vf8w\n"
        "vmulw.xyz $vf11, $vf9, $vf8w\n"
        "vmulw.xyz $vf12, $vf10, $vf8w\n"
        "vnop\n"
        "vnop\n"
        "ctc2 $0, $vi16\n"
        "vsub.xyw $vf11, $vf8, $vf11\n"
        "vsub.xyw $vf12, $vf12, $vf8\n"
        "vmove.w $vf11, $vf9\n"
        "vmove.w $vf12, $vf10\n"
        "vnop\n"
        "addi %4, %4, 0x10\n"
        "lqc2 $vf8, 0x0(%4)\n"
        "addi %5, %5, -1\n"
        "cfc2 %0, $vi16\n"
        "andi %0, %0, 0xc0\n"
        "beqz %0, 2f\n"
        "bne $0, %5, 1b\n"
        "addi %0, $0, 1\n"
        "2:\n"
        : "=&r"(ret)
        : "r"(minv), "r"(maxv), "r"(ms), "r"(vm), "r"(n));
    if (intr) {
        EIntr();
    }
    return ret;
}

/* resets VIF0 and VU0, then clears VIF0's registers */
void sceVpu0Reset(void)
{
    /* STCYCL 4,4; STMASK 0; STMOD 0; ITOP 0 */
    static unsigned int init_vif_regs[8] __attribute__((aligned(16))) = {
        0x01000404, 0x20000000, 0x00000000, 0x05000000, 0x04000000, 0x00000000, 0x00000000, 0x00000000,
    };
    int intr = DIntr();

    *VIF0_MARK = 0;
    *VIF0_ERR = 0;
    *VIF0_FBRST = VIF_FBRST_RST;
    /* VU0's reset: RS0 in its FBRST */
    __asm__ volatile(
        "cfc2 $8, $vi28\n"
        "ori $8, $8, 0x2\n"
        "ctc2 $8, $vi28\n"
        "sync.p\n"
        :
        :
        : "$8");
    *VIF0_FIFO = *(long128 *)&init_vif_regs[0];
    *VIF0_FIFO = *(long128 *)&init_vif_regs[4];
    if (intr) {
        EIntr();
    }
}
