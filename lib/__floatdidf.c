/* libgcc2.c's __floatdidf: a long as a double. */
#define WORD_SIZE 32
#define HIGH_HALFWORD_COEFF (((unsigned long)1) << (WORD_SIZE / 2))
#define HIGH_WORD_COEFF (((unsigned long)1) << WORD_SIZE)

double __floatdidf(long u)
{
    double d;

    d = (int)(u >> WORD_SIZE);
    d *= HIGH_HALFWORD_COEFF;
    d *= HIGH_HALFWORD_COEFF;
    d += (unsigned int)(u & (HIGH_WORD_COEFF - 1));

    return d;
}
