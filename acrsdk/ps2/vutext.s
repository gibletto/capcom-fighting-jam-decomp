# The shaders' VU1 microcode (flps2shader.c's tables point at each block): the DMA chains that load each
# program into VU1. The bytes are the game's, cut from FJMLOAD at build time (tools/cutdata.py, config/cutdata.txt).

	.section	.vutext
	.align	4

	.globl	Vu1Code_0006_0002
Vu1Code_0006_0002:
	.incbin	"vu/Vu1Code_0006_0002.bin"

	.globl	Vu1Code_000f_0002
Vu1Code_000f_0002:
	.incbin	"vu/Vu1Code_000f_0002.bin"

	.globl	Vu1Code_000f_0006
Vu1Code_000f_0006:
	.incbin	"vu/Vu1Code_000f_0006.bin"

	.globl	Vu1Code_0010_0002
Vu1Code_0010_0002:
	.incbin	"vu/Vu1Code_0010_0002.bin"

	.globl	Vu1Code_0010_0006
Vu1Code_0010_0006:
	.incbin	"vu/Vu1Code_0010_0006.bin"

	.globl	Vu1Code_0011_0002
Vu1Code_0011_0002:
	.incbin	"vu/Vu1Code_0011_0002.bin"

	.globl	Vu1Code_0011_0006
Vu1Code_0011_0006:
	.incbin	"vu/Vu1Code_0011_0006.bin"

	.globl	Vu1Code_0012_0002
Vu1Code_0012_0002:
	.incbin	"vu/Vu1Code_0012_0002.bin"

	.globl	Vu1Code_0012_0006
Vu1Code_0012_0006:
	.incbin	"vu/Vu1Code_0012_0006.bin"

	.globl	Vu1Code_0022_0002
Vu1Code_0022_0002:
	.incbin	"vu/Vu1Code_0022_0002.bin"

	.globl	Vu1Code_0023_0002
Vu1Code_0023_0002:
	.incbin	"vu/Vu1Code_0023_0002.bin"

	.globl	Vu1Code_0024_0002
Vu1Code_0024_0002:
	.incbin	"vu/Vu1Code_0024_0002.bin"

	.globl	Vu1Code_0025_0002
Vu1Code_0025_0002:
	.incbin	"vu/Vu1Code_0025_0002.bin"

	.globl	Vu1Code_003e_0002
Vu1Code_003e_0002:
	.incbin	"vu/Vu1Code_003e_0002.bin"

	.globl	Vu1Code_0057_0002
Vu1Code_0057_0002:
	.incbin	"vu/Vu1Code_0057_0002.bin"
