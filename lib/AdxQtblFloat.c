/* CRI ADX's tables for the decoders that work in floating point: a 4-bit sample's value, scaled to 16.16, and the
   values of a byte's two samples. */
#include "cri_xpt.h"

#define Q(n) ((n) * 65536.0f)
#define NIBBLES Q(0), Q(1), Q(2), Q(3), Q(4), Q(5), Q(6), Q(7), Q(-8), Q(-7), Q(-6), Q(-5), Q(-4), Q(-3), Q(-2), Q(-1)
#define Q16(n) Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n), Q(n)

const Float32 AdxQtblFloat[16] = {NIBBLES};

/* a byte's high nibble */
const Float32 AdxQtblFloat0[256] = {
    Q16(0),  Q16(1),  Q16(2),  Q16(3),  Q16(4),  Q16(5),  Q16(6),  Q16(7),
    Q16(-8), Q16(-7), Q16(-6), Q16(-5), Q16(-4), Q16(-3), Q16(-2), Q16(-1),
};

/* its low nibble */
const Float32 AdxQtblFloat1[256] = {
    NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES,
    NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES, NIBBLES,
};
