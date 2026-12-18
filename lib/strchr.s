# char *strchr(const char *s, int c), 16 or 8 bytes a step once s is aligned.

	.text
	.align	3
	.globl	strchr
	.ent	strchr
strchr:
	.set	noreorder
	andi	$2, $4, 7
	bne	$2, $0, $L5
	andi	$5, $5, 0xff
	dsll	$3, $5, 8
	lui	$6, 0x101
	ori	$6, $6, 0x101
	dsll	$6, $6, 16
	ori	$6, $6, 0x101
	dsll	$6, $6, 16
	ori	$6, $6, 0x101
	daddu	$10, $3, $5
	andi	$3, $4, 0xf
	dsll	$2, $10, 16
	lui	$8, 0x8080
	ori	$8, $8, 0x8080
	dsll	$8, $8, 16
	ori	$8, $8, 0x8080
	dsll	$8, $8, 16
	ori	$8, $8, 0x8080
	daddu	$2, $2, $10
	dsll32	$10, $2, 0
	bne	$3, $0, $L2
	daddu	$7, $2, $10
$L1:
	lq	$9, 0($4)
	pcpyld	$10, $6, $6
	pnor	$3, $0, $9
	psubb	$2, $9, $10
	pcpyld	$6, $8, $8
	pand	$2, $2, $3
	pcpyld	$8, $7, $7
	pand	$2, $2, $6
	pcpyud	$3, $2, $7
	or	$3, $2, $3
	bnel	$3, $0, $L6
	lbu	$2, 0($4)
	pxor	$2, $9, $8
	psubb	$3, $2, $10
	pnor	$2, $0, $2
	lui	$8, 0x8080
	ori	$8, $8, 0x8080
	dsll	$8, $8, 16
	ori	$8, $8, 0x8080
	dsll	$8, $8, 16
	ori	$8, $8, 0x8080
	pand	$3, $3, $2
	pand	$3, $3, $6
	lui	$6, 0x101
	ori	$6, $6, 0x101
	dsll	$6, $6, 16
	ori	$6, $6, 0x101
	dsll	$6, $6, 16
	ori	$6, $6, 0x101
	pcpyud	$2, $3, $5
	or	$3, $2, $3
	beql	$3, $0, $L1
	addiu	$4, $4, 16
	b	$L6
	lbu	$2, 0($4)
$L2:
	ld	$9, 0($4)
	nor	$3, $0, $9
	dsubu	$2, $9, $6
	and	$2, $2, $3
	and	$2, $2, $8
	bnel	$2, $0, $L6
	lbu	$2, 0($4)
	xor	$2, $9, $7
	dsubu	$3, $2, $6
	nor	$2, $0, $2
	and	$3, $3, $2
	and	$3, $3, $8
	bnel	$3, $0, $L6
	lbu	$2, 0($4)
	move	$9, $6
	addiu	$4, $4, 8
$L3:
	ld	$6, 0($4)
	dsubu	$2, $6, $9
	nor	$3, $0, $6
	and	$2, $2, $3
	and	$2, $2, $8
	bne	$2, $0, $L5
	xor	$2, $6, $7
	nor	$3, $0, $2
	dsubu	$2, $2, $9
	and	$2, $2, $3
	and	$2, $2, $8
	beql	$2, $0, $L3
	addiu	$4, $4, 8
	b	$L6
	lbu	$2, 0($4)
$L4:
	beql	$2, $5, $L7
	lbu	$3, 0($4)
	addiu	$4, $4, 1
$L5:
	lbu	$2, 0($4)
$L6:
	bne	$2, $0, $L4
	nop
	lbu	$3, 0($4)
$L7:
	move	$2, $0
	xor	$3, $3, $5
	jr	$31
	movz	$2, $4, $3
	.set	reorder
	.end	strchr
