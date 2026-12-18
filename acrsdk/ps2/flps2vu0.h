/* flps2math's VU0 code: the pieces of inline asm its routines share. They use flps2math's tables at_tbl (1/PI
   and PI) and SS5432 (the sine series' terms). */
#ifndef FLPS2VU0_H
#define FLPS2VU0_H

#define PI 3.14159265f

/* Brings angle outside -PI to PI back into it. The output operand is read before it is set, so this relies on
   the compiler giving angle's input and output the same register. */
#define FL_ANGLE_WRAP(angle)                                                                                   \
    if (angle <= -PI || angle >= PI) {                                                                         \
        __asm__ __volatile__("mfc1 $t0, %0\n"                                                                  \
                             "lqc2 vf6, 0x0(%1)\n"                                                             \
                             "qmtc2 $t0, vf4\n"                                                                \
                             "slt $t0, $zero, $t0\n"                                                           \
                             "ctc2 $t0, vi2\n"                                                                 \
                             "vmulx.x vf7, vf4, vf6x\n"                                                        \
                             "vftoi0.x vf7, vf7\n"                                                             \
                             "vmtir vi1, vf7x\n"                                                               \
                             "viaddi vi3, vi0, -2\n"                                                           \
                             "viadd vi1, vi1, vi2\n"                                                           \
                             "viand vi1, vi1, vi3\n"                                                           \
                             "vmfir.x vf7, vi1\n"                                                              \
                             "vitof0.x vf7, vf7\n"                                                             \
                             "vmuly.x vf7, vf7, vf6y\n"                                                        \
                             "vsub.x vf7, vf4, vf7\n"                                                          \
                             "qmfc2 $t0, vf7\n"                                                                \
                             "mtc1 $t0, %0\n"                                                                  \
                             : "=f"(angle)                                                                     \
                             : "r"(at_tbl)                                                                     \
                             : "$8");                                                                          \
    }

/* After a test of %1's sign under .set noreorder that leaves PI/2 in $f0: the sine and cosine of %1 (-PI to PI)
   into %2[0] and %2[1], from the series' terms at %3. It is back in reorder mode for the store. */
#define VU0_SINCOS                                                                                             \
    "vnop\n"                                                                                                   \
    "add.s %1, $f0, %1\n"                                                                                      \
    "j 2f\n"                                                                                                   \
    "addi $a3, $zero, 1\n"                                                                                     \
    "vnop\n"                                                                                                   \
    "1:\n"                                                                                                     \
    "sub.s %1, $f0, %1\n"                                                                                      \
    "addu $a3, $zero, $zero\n"                                                                                 \
    "2:\n"                                                                                                     \
    "mfc1 $t0, %1\n"                                                                                           \
    "nop\n"                                                                                                    \
    "qmtc2 $t0, vf6\n"                                                                                         \
    "vmulx.x vf7, vf6, vf6x\n"                                                                                 \
    "lqc2 vf5, 0x0(%3)\n"                                                                                      \
    "vmulx.xyzw vf5, vf5, vf6x\n"                                                                              \
    "vmulaw.x ACC, vf6, vf0w\n"                                                                                \
    "vmulx.x vf8, vf7, vf7x\n"                                                                                 \
    "vsub.zw vf6, vf0, vf0\n"                                                                                  \
    "vmulx.x vf9, vf7, vf8x\n"                                                                                 \
    "vmulx.x vf10, vf8, vf8x\n"                                                                                \
    "vmaddaw.x ACC, vf7, vf5w\n"                                                                               \
    "vmaddaz.x ACC, vf8, vf5z\n"                                                                               \
    "vmadday.x ACC, vf9, vf5y\n"                                                                               \
    "vmaddx.x vf6, vf10, vf5x\n"                                                                               \
    "vmul.x vf7, vf6, vf6\n"                                                                                   \
    "vaddx.y vf6, vf0, vf6x\n"                                                                                 \
    "vsubx.w vf7, vf0, vf7x\n"                                                                                 \
    "vsqrt Q, vf7w\n"                                                                                          \
    "bnez $a3, 3f\n"                                                                                           \
    "vwaitq\n"                                                                                                 \
    "vnop\n"                                                                                                   \
    "b 4f\n"                                                                                                   \
    "vaddq.x vf6, vf0, Q\n"                                                                                    \
    "vnop\n"                                                                                                   \
    "3:\n"                                                                                                     \
    "vsubq.x vf6, vf0, Q\n"                                                                                    \
    "4:\n"                                                                                                     \
    ".set reorder\n"                                                                                           \
    "sqc2 vf6, 0x0(%2)\n"

/* The 3x3 matrix at %2, loaded into vf4 to vf6, times the rotation in vf10 to vf12, stored back in reorder
   mode. */
#define VU0_ROTATE33                                                                                           \
    "vmulax.xyz ACC, vf10, vf4x\n"                                                                             \
    "vmadday.xyz ACC, vf11, vf4y\n"                                                                            \
    "vmaddz.xyz vf4, vf12, vf4z\n"                                                                             \
    "vmulax.xyz ACC, vf10, vf5x\n"                                                                             \
    "vmadday.xyz ACC, vf11, vf5y\n"                                                                            \
    "vmaddz.xyz vf5, vf12, vf5z\n"                                                                             \
    "vmulax.xyz ACC, vf10, vf6x\n"                                                                             \
    "vmadday.xyz ACC, vf11, vf6y\n"                                                                            \
    "vmaddz.xyz vf6, vf12, vf6z\n"                                                                             \
    ".set reorder\n"                                                                                           \
    "sqc2 vf4, 0x0(%2)\n"                                                                                      \
    "sqc2 vf5, 0x10(%2)\n"                                                                                     \
    "sqc2 vf6, 0x20(%2)\n"

/* The rows of the matrix in vf8 to vf11 times the matrix in vf4 to vf7, stored at %0. */
#define VU0_MUL44                                                                                            \
    "vmulax.xyzw ACC, vf4, vf8x\n"                                                                         \
    "vmadday.xyzw ACC, vf5, vf8y\n"                                                                        \
    "vmaddaz.xyzw ACC, vf6, vf8z\n"                                                                        \
    "vmaddw.xyzw vf8, vf7, vf8w\n"                                                                         \
    "vmulax.xyzw ACC, vf4, vf9x\n"                                                                         \
    "vmadday.xyzw ACC, vf5, vf9y\n"                                                                        \
    "vmaddaz.xyzw ACC, vf6, vf9z\n"                                                                        \
    "vmaddw.xyzw vf9, vf7, vf9w\n"                                                                         \
    "vmulax.xyzw ACC, vf4, vf10x\n"                                                                        \
    "vmadday.xyzw ACC, vf5, vf10y\n"                                                                       \
    "vmaddaz.xyzw ACC, vf6, vf10z\n"                                                                       \
    "vmaddw.xyzw vf10, vf7, vf10w\n"                                                                       \
    "vmulax.xyzw ACC, vf4, vf11x\n"                                                                        \
    "vmadday.xyzw ACC, vf5, vf11y\n"                                                                       \
    "vmaddaz.xyzw ACC, vf6, vf11z\n"                                                                       \
    "vmaddw.xyzw vf11, vf7, vf11w\n"                                                                       \
    "sqc2 vf8, 0x0(%0)\n"                                                                                  \
    "sqc2 vf9, 0x10(%0)\n"                                                                                 \
    "sqc2 vf10, 0x20(%0)\n"                                                                                \
    "sqc2 vf11, 0x30(%0)\n"

#endif
