;--------------------------------------
;
; atmOS - plugins.s
; Finding plugins, and the hook plugins: each of those is called from the GetCSC hook
; (osSizeMenu.s), in place, in RAM or in the archive, so its code must be position independent.
;
;--------------------------------------
	.assume	adl=1
	.include	"src/asm/include/equates.inc"
	.include	"src/asm/include/hook_vars.inc"

	.global	_asm_plugin_hooks
	.global	_asm_plugin_find

.equ	plugins_appVar, $15

	.section	.text

; Keeps every register and OP1. A hook gets a and b as the OS passed them to the GetCSC hook.
_asm_plugin_hooks:
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	ld	ix, 0
	add	ix, sp			; (ix + 10) = b, (ix + 13) = a
	ld	hl, ti.OP1
	ld	de, _plugin_op1
	ld	bc, 11
	ldir
	ld	hl, _plugin_hooks
	ld	b, 4
plugins_next:
	push	bc
	push	hl
	push	ix
	call	plugins_one
	pop	ix
	pop	hl
	ld	de, 9
	add	hl, de
	pop	bc
	djnz	plugins_next
	ld	hl, _plugin_op1
	ld	de, ti.OP1
	ld	bc, 11
	ldir
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	ret

; hl -> a variable name, 0 ended; ix as above
plugins_one:
	ld	c, 'H'
	call	_asm_plugin_find
	ret	c
	ld	b, (ix + 10)
	ld	a, (ix + 13)
	jp	(hl)

; hl -> a variable name, 0 ended, c = the kind wanted. Returns hl -> what follows the plugin's
; header and bc = its length, or carry set. Uses OP1.
_asm_plugin_find:
	ld	a, (hl)
	or	a, a
	scf
	ret	z
	push	bc				; the kind
	ld	de, ti.OP1
	ld	a, plugins_appVar
	ld	(de), a
	inc	de
	ld	bc, 9
	ldir
	ld	hl, ti.OP1 + 1		; the name's length, for the archive's header
	ld	c, 0
plugins_length:
	ld	a, (hl)
	or	a, a
	jr	z, plugins_find
	inc	hl
	inc	c
	ld	a, c
	cp	a, 8
	jr	c, plugins_length
plugins_find:
	push	bc
	push	ix
	call	ti.ChkFindSym
	pop	ix
	pop	bc
	jr	c, plugins_no
	push	bc
	call	ti.ChkInRam
	pop	bc
	ex	de, hl			; hl -> the size word, or the archive's header
	jr	z, plugins_data
	ld	a, c
	add	a, 10
	ld	bc, 0
	ld	c, a
	add	hl, bc
plugins_data:
	ld	bc, 0
	ld	c, (hl)
	inc	hl
	ld	b, (hl)
	inc	hl
	pop	de				; e = the kind
	ld	a, (hl)
	cp	a, 'A'
	jr	nz, plugins_not
	inc	hl
	ld	a, (hl)
	cp	a, 'T'
	jr	nz, plugins_not
	inc	hl
	ld	a, (hl)
	cp	a, 'P'
	jr	nz, plugins_not
	inc	hl
	ld	a, (hl)
	cp	a, e
	jr	nz, plugins_not
	ld	de, 10			; past the kind and the name
	add	hl, de
	push	hl
	push	bc
	pop	hl
	ld	de, -13
	add	hl, de
	push	hl
	pop	bc
	pop	hl
	or	a, a				; found
	ret
plugins_no:
	pop	bc
plugins_not:
	scf
	ret
