# The program's entry: clears every register and the .bss, sets up the main thread and its heap, then runs main.

	.set	noat
	.set	noreorder

	.globl	ENTRYPOINT
	.globl	_start
	.globl	_exit

	.text
	nop
	nop
ENTRYPOINT:
_start:
	padduw	$at, zero, zero
	padduw	v0, zero, zero
	padduw	v1, zero, zero
	padduw	a0, zero, zero
	padduw	a1, zero, zero
	padduw	a2, zero, zero
	padduw	a3, zero, zero
	padduw	t0, zero, zero
	padduw	t1, zero, zero
	padduw	t2, zero, zero
	padduw	t3, zero, zero
	padduw	t4, zero, zero
	padduw	t5, zero, zero
	padduw	t6, zero, zero
	padduw	t7, zero, zero
	padduw	s0, zero, zero
	padduw	s1, zero, zero
	padduw	s2, zero, zero
	padduw	s3, zero, zero
	padduw	s4, zero, zero
	padduw	s5, zero, zero
	padduw	s6, zero, zero
	padduw	s7, zero, zero
	padduw	t8, zero, zero
	padduw	t9, zero, zero
	padduw	gp, zero, zero
	padduw	sp, zero, zero
	padduw	s8, zero, zero
	padduw	ra, zero, zero
	mthi	zero
	mthi1	zero
	mtlo	zero
	mtlo1	zero
	mtsah	zero, 0
	mtc1	zero, $f0
	mtc1	zero, $f1
	mtc1	zero, $f2
	mtc1	zero, $f3
	mtc1	zero, $f4
	mtc1	zero, $f5
	mtc1	zero, $f6
	mtc1	zero, $f7
	mtc1	zero, $f8
	mtc1	zero, $f9
	mtc1	zero, $f10
	mtc1	zero, $f11
	mtc1	zero, $f12
	mtc1	zero, $f13
	mtc1	zero, $f14
	mtc1	zero, $f15
	mtc1	zero, $f16
	mtc1	zero, $f17
	mtc1	zero, $f18
	mtc1	zero, $f19
	mtc1	zero, $f20
	mtc1	zero, $f21
	mtc1	zero, $f22
	mtc1	zero, $f23
	mtc1	zero, $f24
	mtc1	zero, $f25
	mtc1	zero, $f26
	mtc1	zero, $f27
	mtc1	zero, $f28
	mtc1	zero, $f29
	mtc1	zero, $f30
	mtc1	zero, $f31
	adda.s	$f0, $f1
	sync.p
	ctc1	zero, $31

	# clear the .bss: bytes up to 16, then quadwords, then the bytes left
	lui	v0, %hi(_fbss)
	lui	v1, %hi(_end)
	addiu	v0, v0, %lo(_fbss)
	addiu	v1, v1, %lo(_end)
1:	andi	a0, v0, 15
	beq	a0, zero, 2f
	nop
	sb	zero, 0(v0)
	addiu	v0, v0, 1
	nop
	j	1b
	nop
2:	li	a0, 0xfffffff0
	and	a0, v1, a0
3:	beq	v0, a0, 4f
	nop
	sq	zero, 0(v0)
	addiu	v0, v0, 16
	nop
	nop
	j	3b
	nop
4:	beq	v0, v1, 5f
	nop
	sb	zero, 0(v0)
	addiu	v0, v0, 1
	nop
	nop
	j	4b
	nop

	# SetupThread(_gp, _stack, _stack_size, _args, _root)
5:	lui	a0, %hi(_gp)
	lui	a1, %hi(_stack)
	lui	a2, %hi(_stack_size)
	lui	a3, %hi(_args)
	lui	t0, %hi(_root)
	addiu	a0, a0, %lo(_gp)
	addiu	a1, a1, %lo(_stack)
	addiu	a2, a2, %lo(_stack_size)
	addiu	a3, a3, %lo(_args)
	addiu	t0, t0, %lo(_root)
	move	gp, a0
	li	v1, 60
	syscall
	move	sp, v0

	# SetupHeap(_end, _heap_size)
	lui	a0, %hi(_end)
	lui	a1, %hi(_heap_size)
	addiu	a0, a0, %lo(_end)
	addiu	a1, a1, %lo(_heap_size)
	li	v1, 61
	syscall

	jal	_InitSys
	nop
	jal	FlushCache
	move	a0, zero
	ei

	# exit(main(argc, argv))
	lui	v0, %hi(_args)
	addiu	v0, v0, %lo(_args)
	lw	a0, 0(v0)
	jal	main
	addiu	a1, v0, 4
	j	exit
	move	a0, v0

_exit:
	j	Exit
	nop

# the main thread's entry when it ends: ExitThread()
_root:
	li	v1, 35
	syscall
	# the object ends on 16 bytes, as SCE's did: MW's assembler aligns its .text only to 4
	.align	4

	.bss
	.align	6
# argc, then the pointers and the strings of argv
_args:
	.space	4 + 16 * 4 + 256
