# char *strcat(char *dst, const char *src): finds dst's end 16 or 8 bytes a step, then strcpy.

	.text
	.align	3
	.globl	strcat
	.ent	strcat
strcat:
	.set	noreorder
	addiu	$sp, $sp, -32
	sq	$16, 0($sp)
	move	$16, $4
	andi	$2, $16, 7
	bne	$2, $0, $L15
	sq	$31, 16($sp)
	andi	$2, $16, 0xf
	lui	$3, 0x101
	ori	$3, $3, 0x101
	dsll	$3, $3, 16
	ori	$3, $3, 0x101
	dsll	$3, $3, 16
	ori	$3, $3, 0x101
	lui	$4, 0x8080
	ori	$4, $4, 0x8080
	dsll	$4, $4, 16
	ori	$4, $4, 0x8080
	dsll	$4, $4, 16
	ori	$4, $4, 0x8080
	bne	$2, $0, $L3
	ld	$6, 0($16)
	lq	$2, 0($16)
	pcpyld	$7, $3, $3
	pcpyld	$8, $4, $4
	psubb	$3, $2, $7
	pnor	$2, $0, $2
	pand	$3, $3, $2
	pand	$3, $3, $8
	pcpyud	$2, $3, $3
	or	$3, $2, $3
	bne	$3, $0, $L15
	move	$4, $16
	addiu	$6, $4, 16
$L14:
	lq	$2, 0($6)
	pnor	$3, $0, $2
	psubb	$2, $2, $7
	pand	$2, $2, $3
	pand	$2, $2, $8
	pcpyud	$3, $2, $2
	or	$2, $2, $3
	beql	$2, $0, $L14
	addiu	$6, $6, 16
	b	$L15
	move	$4, $6
$L3:
	move	$7, $3
	move	$8, $4
	dsubu	$3, $6, $3
	nor	$2, $0, $6
	and	$3, $3, $2
	and	$3, $3, $4
	bne	$3, $0, $L15
	move	$4, $16
	addiu	$6, $16, 8
$L16:
	ld	$2, 0($6)
	nor	$3, $0, $2
	dsubu	$2, $2, $7
	and	$2, $2, $3
	and	$2, $2, $8
	beql	$2, $0, $L16
	addiu	$6, $6, 8
	move	$4, $6
$L15:
	lb	$2, 0($4)
	nop
	nop
	nop
	nop
	bnel	$2, $0, $L15
	addiu	$4, $4, 1
	jal	strcpy
	nop
	move	$2, $16
	lq	$31, 16($sp)
	lq	$16, 0($sp)
	jr	$31
	addiu	$sp, $sp, 32
	.set	reorder
	.end	strcat
