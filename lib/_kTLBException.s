# The TLB and debug exception handlers. Each saves every register (all 128 bits) and HI, LO and SA at EEREG, runs
# the C handler on the stack below hstack with the cause registers as arguments, then returns through eret.
# EEREG holds register n at n * 16.

	.set	noreorder
	.set	noat

	.globl	_kTLBException
	.globl	_kExitTLBHandler
	.globl	_kDebugException

	.text

	.align	6
	.ent	_kTLBException
_kTLBException:
	lui	$26, %hi(EEREG)
	addiu	$26, $26, %lo(EEREG)
	sq	$1, 16($26)
	sq	$2, 32($26)
	sq	$3, 48($26)
	sq	$4, 64($26)
	sq	$5, 80($26)
	sq	$6, 96($26)
	sq	$7, 112($26)
	sq	$8, 128($26)
	sq	$9, 144($26)
	sq	$10, 160($26)
	sq	$11, 176($26)
	sq	$12, 192($26)
	sq	$13, 208($26)
	sq	$14, 224($26)
	sq	$15, 240($26)
	sq	$16, 256($26)
	sq	$17, 272($26)
	sq	$18, 288($26)
	sq	$19, 304($26)
	sq	$20, 320($26)
	sq	$21, 336($26)
	sq	$22, 352($26)
	sq	$23, 368($26)
	sq	$24, 384($26)
	sq	$25, 400($26)
	sq	$28, 448($26)
	sq	$sp, 464($26)
	sq	$fp, 480($26)
	sq	$31, 496($26)
	mfhi	$2
	lui	$1, %hi(EERH0)
	sd	$2, %lo(EERH0)($1)
	mfhi1	$2
	lui	$1, %hi(EERH1)
	sd	$2, %lo(EERH1)($1)
	mflo	$2
	lui	$1, %hi(EERL0)
	sd	$2, %lo(EERL0)($1)
	mflo1	$2
	lui	$1, %hi(EERL1)
	sd	$2, %lo(EERL1)($1)
	mfsa	$2
	lui	$1, %hi(EERSA)
	sd	$2, %lo(EERSA)($1)
	mfc0	$4, $12
	mfc0	$5, $13
	mfc0	$6, $14
	mfc0	$7, $8
	lui	$8, %hi(EEREG)
	addiu	$8, $8, %lo(EEREG)
	lui	$1, %hi(EEEPC)
	sw	$6, %lo(EEEPC)($1)
	lui	$1, %hi(_xlaunch)
	addiu	$1, $1, %lo(_xlaunch)
	mtc0	$1, $14
	sync.p
	mfc0	$1, $12
	li	$2, -2
	and	$1, $1, $2
	mtc0	$1, $12
	sync.p
	eret
_xlaunch:
	lui	$1, %hi(_kTLBRefillHandler)
	lw	$1, %lo(_kTLBRefillHandler)($1)
	lui	$sp, %hi(hstack)
	jalr	$1
	addiu	$sp, $sp, %lo(hstack)
	li	$3, -84
	syscall
	.end	_kTLBException

	.align	6
	.ent	_kExitTLBHandler
_kExitTLBHandler:
	mfc0	$1, $12
	li	$26, -28
	and	$1, $1, $26
	mtc0	$1, $12
	sync.p
	lui	$2, %hi(EEEPC)
	lw	$2, %lo(EEEPC)($2)
	mtc0	$2, $14
	sync.p
	lui	$2, %hi(EERH0)
	ld	$2, %lo(EERH0)($2)
	mthi	$2
	lui	$2, %hi(EERH1)
	ld	$2, %lo(EERH1)($2)
	mthi1	$2
	lui	$2, %hi(EERL0)
	ld	$2, %lo(EERL0)($2)
	mtlo	$2
	lui	$2, %hi(EERL1)
	ld	$2, %lo(EERL1)($2)
	mtlo1	$2
	lui	$2, %hi(EERSA)
	ld	$2, %lo(EERSA)($2)
	mtsa	$2
	sync.p
	lui	$26, %hi(EEREG)
	addiu	$26, $26, %lo(EEREG)
	lq	$1, 16($26)
	lq	$2, 32($26)
	lq	$3, 48($26)
	lq	$4, 64($26)
	lq	$5, 80($26)
	lq	$6, 96($26)
	lq	$7, 112($26)
	lq	$8, 128($26)
	lq	$9, 144($26)
	lq	$10, 160($26)
	lq	$11, 176($26)
	lq	$12, 192($26)
	lq	$13, 208($26)
	lq	$14, 224($26)
	lq	$15, 240($26)
	lq	$16, 256($26)
	lq	$17, 272($26)
	lq	$18, 288($26)
	lq	$19, 304($26)
	lq	$20, 320($26)
	lq	$21, 336($26)
	lq	$22, 352($26)
	lq	$23, 368($26)
	lq	$24, 384($26)
	lq	$25, 400($26)
	lq	$28, 448($26)
	lq	$sp, 464($26)
	lq	$fp, 480($26)
	lq	$31, 496($26)
	mfc0	$26, $12
	ori	$26, $26, 0x13
	mtc0	$26, $12
	sync.p
	eret
	.end	_kExitTLBHandler

	.align	6
	.ent	_kDebugException
_kDebugException:
	lui	$26, %hi(EEREG)
	addiu	$26, $26, %lo(EEREG)
	sq	$1, 16($26)
	sq	$2, 32($26)
	sq	$3, 48($26)
	sq	$4, 64($26)
	sq	$5, 80($26)
	sq	$6, 96($26)
	sq	$7, 112($26)
	sq	$8, 128($26)
	sq	$9, 144($26)
	sq	$10, 160($26)
	sq	$11, 176($26)
	sq	$12, 192($26)
	sq	$13, 208($26)
	sq	$14, 224($26)
	sq	$15, 240($26)
	sq	$16, 256($26)
	sq	$17, 272($26)
	sq	$18, 288($26)
	sq	$19, 304($26)
	sq	$20, 320($26)
	sq	$21, 336($26)
	sq	$22, 352($26)
	sq	$23, 368($26)
	sq	$24, 384($26)
	sq	$25, 400($26)
	sq	$28, 448($26)
	sq	$sp, 464($26)
	sq	$fp, 480($26)
	sq	$31, 496($26)
	mfhi	$2
	lui	$1, %hi(EERH0)
	sd	$2, %lo(EERH0)($1)
	mfhi1	$2
	lui	$1, %hi(EERH1)
	sd	$2, %lo(EERH1)($1)
	mflo	$2
	lui	$1, %hi(EERL0)
	sd	$2, %lo(EERL0)($1)
	mflo1	$2
	lui	$1, %hi(EERL1)
	sd	$2, %lo(EERL1)($1)
	mfsa	$2
	lui	$1, %hi(EERSA)
	sd	$2, %lo(EERSA)($1)
	mfc0	$4, $12
	mfc0	$5, $13
	mfc0	$6, $14
	mfc0	$7, $8
	mfc0	$8, $23
	lui	$9, %hi(EEREG)
	addiu	$9, $9, %lo(EEREG)
	lui	$1, %hi(1f)
	addiu	$1, $1, %lo(1f)
	mtc0	$1, $14
	sync.p
	mfc0	$1, $12
	li	$2, -2
	and	$1, $1, $2
	mtc0	$1, $12
	sync.p
	eret
1:
	andi	$2, $5, 0x7c
	lui	$1, %hi(_kDebugHandler)
	addu	$1, $1, $2
	lw	$1, %lo(_kDebugHandler)($1)
	lui	$sp, %hi(hstack)
	jalr	$1
	addiu	$sp, $sp, %lo(hstack)
	break	1023, 1023
	.end	_kDebugException

	.bss
	.align	6
	.space	0x1000
hstack:
EEREG:
EER00:	.space	16
EERAT:	.space	16
EERV0:	.space	16
EERV1:	.space	16
EER04:	.space	16
EER05:	.space	16
EER06:	.space	16
EER07:	.space	16
EER08:	.space	16
EER09:	.space	16
EER10:	.space	16
EER11:	.space	16
EER12:	.space	16
EER13:	.space	16
EER14:	.space	16
EER15:	.space	16
EER16:	.space	16
EER17:	.space	16
EER18:	.space	16
EER19:	.space	16
EER20:	.space	16
EER21:	.space	16
EER22:	.space	16
EER23:	.space	16
EER24:	.space	16
EER25:	.space	16
EER26:	.space	16
EER27:	.space	16
EERGP:	.space	16
EERSP:	.space	16
EERFP:	.space	16
EERRA:	.space	16
EERH0:	.space	8
EERH1:	.space	8
EERL0:	.space	8
EERL1:	.space	8
EERSA:	.space	8
EEEPC:	.space	8
