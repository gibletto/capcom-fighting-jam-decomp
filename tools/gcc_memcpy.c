/* memcpy as memmove, preloaded into ee-gcc 2.96 by tools/gcc_cc.sh. The old assembler's md_convert_frag moves the
   chosen variant of a relaxed macro (lui, addu, lw for a table jump) down over the variant it drops with memcpy,
   12 bytes overlapping by 8; today's glibc may copy those in any order, so the lui could come out as the lw. */
void *memcpy(void *dst, const void *src, unsigned int n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    if (d < s) {
        while (n--)
            *d++ = *s++;
    } else {
        d += n;
        s += n;
        while (n--)
            *--d = *--s;
    }
    return dst;
}
