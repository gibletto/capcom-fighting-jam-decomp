# splat's label macros (macro.inc) for the assembler ee-gcc 2.96 ships, GNU as 2.10-ee: it takes no quoted
# names, no macro argument defaults and no .internal, so these are the plain forms. tools/gcc.py includes it for
# a GCC module's INCLUDE_ASM'd routines.

.macro glabel label
    .globl \label
    .type \label, @function
    \label:
    .ent \label
.endm

.macro endlabel label
    .size \label, . - \label
    .end \label
.endm

.macro alabel label
    .globl \label
    .type \label, @function
    \label:
    .aent \label
.endm

.macro jlabel label
    .globl \label
    \label:
.endm

.macro dlabel label
    .globl \label
    .type \label, @object
    \label:
.endm

.macro enddlabel label
    .size \label, . - \label
.endm

# splat marks a run's data with it; the routines' cut (tools/match.py) drops it
.macro nonmatching label size
.endm
