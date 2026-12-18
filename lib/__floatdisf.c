/* libgcc2.c's __floatdisf: a long as a float, worked out as a double. */
#define WORD_SIZE 32
#define HIGH_HALFWORD_COEFF (((unsigned long)1) << (WORD_SIZE / 2))
#define HIGH_WORD_COEFF (((unsigned long)1) << WORD_SIZE)
#define DI_SIZE 64
#define DF_SIZE 53 /* IEEE */
#define SF_SIZE 24

float __floatdisf(long u)
{
    /* in a double, so as to lose none of the high word's precision while multiplying it */
    double f;

    /* against rounding twice: the low bits a double would drop are kept as one bit it doesn't, below where the
       float rounds */
    if (DF_SIZE < DI_SIZE && DF_SIZE > (DI_SIZE - DF_SIZE + SF_SIZE)) {
#define REP_BIT ((unsigned long)1 << (DI_SIZE - DF_SIZE))
        if (!(-((long)1 << DF_SIZE) < u && u < ((long)1 << DF_SIZE))) {
            if ((unsigned long)u & (REP_BIT - 1)) {
                u |= REP_BIT;
            }
        }
    }
    f = (int)(u >> WORD_SIZE);
    f *= HIGH_HALFWORD_COEFF;
    f *= HIGH_HALFWORD_COEFF;
    f += (unsigned int)(u & (HIGH_WORD_COEFF - 1));

    return (float)f;
}
