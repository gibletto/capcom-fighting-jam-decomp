# Block copies, clears and fills of words, 8-byte or 16-byte aligned blocks: (src, dst, count) and (dst, count[, value]).

	.set	noreorder

	.text
	.align	4

	.globl	flPS2_Mem_move
	.globl	flPS2_Mem_move16
	.globl	flPS2_Mem_move16_8A
	.globl	flPS2_Mem_move16_16A
	.globl	flPS2_Mem_move32
	.globl	flPS2_Mem_move32_8A
	.globl	flPS2_Mem_move32_16A
	.globl	flPS2_Mem_move64
	.globl	flPS2_Clear_Mem
	.globl	flPS2_Clear_Mem16_16A
	.globl	flPS2_Fill_Mem
	.globl	flPS2_Fill_Mem16_16A

flPS2_Mem_move:
	lw	v0, 0(a0)
	addiu	a0, a0, 4
	addiu	a2, a2, -1
	sw	v0, 0(a1)
	bnez	a2, flPS2_Mem_move
	addiu	a1, a1, 4
	jr	ra
	nop

flPS2_Mem_move16:
	lw	v0, 0(a0)
	lw	v1, 4(a0)
	lw	t0, 8(a0)
	lw	t1, 12(a0)
	sw	v0, 0(a1)
	sw	v1, 4(a1)
	sw	t0, 8(a1)
	sw	t1, 12(a1)
	addiu	a2, a2, -1
	addiu	a0, a0, 16
	bnez	a2, flPS2_Mem_move16
	addiu	a1, a1, 16
	jr	ra
	nop

flPS2_Mem_move16_8A:
	ld	v0, 0(a0)
	ld	v1, 8(a0)
	sd	v0, 0(a1)
	sd	v1, 8(a1)
	addiu	a2, a2, -1
	addiu	a0, a0, 16
	bnez	a2, flPS2_Mem_move16_8A
	addiu	a1, a1, 16
	jr	ra
	nop

flPS2_Mem_move16_16A:
	addiu	a2, a2, -1
	lq	v0, 0(a0)
	addiu	a0, a0, 16
	sq	v0, 0(a1)
	bnez	a2, flPS2_Mem_move16_16A
	addiu	a1, a1, 16
	jr	ra
	nop

flPS2_Mem_move32:
	lw	v0, 0(a0)
	lw	v1, 4(a0)
	lw	t0, 8(a0)
	lw	t1, 12(a0)
	lw	t2, 16(a0)
	lw	t3, 20(a0)
	lw	t4, 24(a0)
	lw	t5, 28(a0)
	sw	v0, 0(a1)
	sw	v1, 4(a1)
	sw	t0, 8(a1)
	sw	t1, 12(a1)
	sw	t2, 16(a1)
	sw	t3, 20(a1)
	sw	t4, 24(a1)
	sw	t5, 28(a1)
	addiu	a2, a2, -1
	addiu	a0, a0, 32
	bnez	a2, flPS2_Mem_move32
	addiu	a1, a1, 32
	jr	ra
	nop

flPS2_Mem_move32_8A:
	ld	v0, 0(a0)
	ld	v1, 8(a0)
	ld	t0, 16(a0)
	ld	t1, 24(a0)
	sd	v0, 0(a1)
	sd	v1, 8(a1)
	sd	t0, 16(a1)
	sd	t1, 24(a1)
	addiu	a2, a2, -1
	addiu	a0, a0, 32
	bnez	a2, flPS2_Mem_move32_8A
	addiu	a1, a1, 32
	jr	ra
	nop

flPS2_Mem_move32_16A:
	lq	v0, 0(a0)
	lq	v1, 16(a0)
	sq	v0, 0(a1)
	sq	v1, 16(a1)
	addiu	a2, a2, -1
	addiu	a0, a0, 32
	bnez	a2, flPS2_Mem_move32_16A
	addiu	a1, a1, 32
	jr	ra
	nop

flPS2_Mem_move64:
	lq	v0, 0(a0)
	lq	v1, 16(a0)
	lq	t0, 32(a0)
	lq	t1, 48(a0)
	sq	v0, 0(a1)
	sq	v1, 16(a1)
	sq	t0, 32(a1)
	sq	t1, 48(a1)
	addiu	a2, a2, -1
	addiu	a0, a0, 64
	bnez	a2, flPS2_Mem_move64
	addiu	a1, a1, 64
	jr	ra
	nop

flPS2_Clear_Mem:
	addiu	a1, a1, -1
	sw	zero, 0(a0)
	bnez	a1, flPS2_Clear_Mem
	addiu	a0, a0, 4
	jr	ra
	nop

flPS2_Clear_Mem16_16A:
	addiu	a1, a1, -1
	sq	zero, 0(a0)
	bnez	a1, flPS2_Clear_Mem16_16A
	addiu	a0, a0, 16
	jr	ra
	nop

flPS2_Fill_Mem:
	addiu	a1, a1, -1
	sw	a2, 0(a0)
	bnez	a1, flPS2_Fill_Mem
	addiu	a0, a0, 4
	jr	ra
	nop

flPS2_Fill_Mem16_16A:
	addiu	a1, a1, -1
	sq	a2, 0(a0)
	bnez	a1, flPS2_Fill_Mem16_16A
	addiu	a0, a0, 16
	jr	ra
	nop
