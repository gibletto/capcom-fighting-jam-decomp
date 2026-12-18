/* Routines not yet written in C: tools/match.py assembles them from splat's output with mwccgap. */
#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

#ifdef __GNUC__
/* A GCC module's (config/compilers.txt): the routine goes through ee-gcc's own assembler where the macro stands,
   from the copy tools/gcc.py writes in that assembler's dialect. .previous goes back to gcc's section, which gcc
   doesn't know the macro left (else its next string literal lands in .text); the routines' .s never switch. */
__asm__(".include \"macro_gcc.inc\"\n");
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__(".text\n.align 3\n.include \"" FOLDER "/" #NAME ".s\"\n.set reorder\n.set at\n.previous\n")
/* A parked routine's data inside its module's run (the asm run MODULE/NAME in config/fjmload.yaml), where the
   macro stands: splat's file switches to its section itself, so .previous goes back to gcc's. */
#define INCLUDE_RODATA(FOLDER, NAME) __asm__(".include \"" FOLDER "/" #NAME ".rodata.s\"\n.previous\n")
#else
#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)
#endif

#endif
