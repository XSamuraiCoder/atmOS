;--------------------------------------
;
; atmOS - osMenu.s
; The PRGM and Apps menus' rows, redrawn: number, icon, name and size, and a blue bar on the
; highlighted one. The OS's own tab line stays. TI-OS still runs the menu underneath; osSizeMenu.s calls in here.
;
; The OS marks the highlighted row (and the EXEC tab) with a black box at the left edge, and
; osSizeMenu.s finds them by one pixel at x = 1. We paint over the boxes and put that one pixel
; back where it was.
;
;--------------------------------------
	.assume	adl=1
	.include	"src/asm/include/equates.inc"
	.include	"src/asm/include/hook_vars.inc"

	.global	_asm_osMenu_row
	.global	_asm_osMenu_blank
	.global	_asm_osMenu_named
	.global	_asm_osMenu_sayEmpty
	.global	_asm_osMenu_saidEmpty
	.extern	_asm_osTheme_icon
	.extern	_asm_osTheme_char

.equ	osMenu_vram, $D40000
.equ	osMenu_top, 56			; y of the first row
.equ	osMenu_pitch, 20

.equ	osMenu_white, $FFFF
.equ	osMenu_blue, $2BDD
.equ	osMenu_ink, $18E7
.equ	osMenu_soft, $7BF1

	.section	.text

; a filled rectangle: hl = screen address, de = colour, bc = width in pixels (2 or more),
; a = lines. Returns hl = the line below. Lays the first pixel and lets LDIR copy it along.
osMenu_rect:
	push	af
	push	bc
	push	hl
	ld	(hl), e
	inc	hl
	ld	(hl), d
	inc	hl
	push	de			; colour
	push	hl			; second pixel
	push	bc
	pop	hl
	dec	hl
	add	hl, hl
	push	hl
	pop	bc			; bytes still to lay
	pop	de			; de = second pixel
	pop	hl			; (colour)
	ex	(sp), hl		; hl = first pixel, colour on the stack
	push	hl
	ldir
	pop	hl
	ld	bc, 640
	add	hl, bc
	pop	de			; colour
	pop	bc
	pop	af
	dec	a
	jr	nz, osMenu_rect
	ret

; a = row -> hl = address of (0, top of the row)
osMenu_rowAddress:
	ld	hl, osMenu_vram + osMenu_top * 640
	ld	de, osMenu_pitch * 640
	or	a, a
	ret	z
osMenu_rowDown:
	add	hl, de
	dec	a
	jr	nz, osMenu_rowDown
	ret

; text: hl -> characters (0 ends), de = screen address, ix -> colours
osMenu_text:
	ld	a, (hl)
	or	a, a
	ret	z
	inc	hl
	push	hl
	call	_asm_osTheme_char
	pop	hl
	jr	osMenu_text

; a = row: an empty row, white
_asm_osMenu_blank:
	call	osMenu_rowAddress
	ld	de, osMenu_white
	ld	bc, 320
	ld	a, osMenu_pitch
	jp	osMenu_rect

; The empty EDIT tab's line. A pixel one shade off white tells that it is still on screen.
.equ	osMenu_emptyMark, osMenu_vram + (osMenu_top + 10) * 640 + 2
.equ	osMenu_offWhite, $FFDF

_asm_osMenu_sayEmpty:
	push	ix
	ld	ix, osMenu_plain
	ld	de, osMenu_vram + (osMenu_top + 3) * 640 + 12 * 2
	ld	hl, osMenu_empty
	call	osMenu_text
	pop	ix
	ld	hl, osMenu_emptyMark
	ld	(hl), osMenu_offWhite & $FF
	inc	hl
	ld	(hl), osMenu_offWhite >> 8
	ret
; Z when it is on screen
_asm_osMenu_saidEmpty:
	ld	hl, (osMenu_emptyMark)
	ld	a, l
	cp	a, osMenu_offWhite & $FF
	ret	nz
	ld	a, h
	cp	a, osMenu_offWhite >> 8
	ret
osMenu_empty:
	db	"No programs yet to edit", 0

; a = row, the program's name in OP1, its size text in _os_size_menu_buf, its icon kind in
; _os_size_menu_icon
_asm_osMenu_row:
	ld	hl, ti.OP1 + 9			; an 8 letter name has no 0 of its own
	ld	(hl), 0
	ld	hl, ti.OP1 + 1
; the same with the name at hl
_asm_osMenu_named:
	push	ix
	ld	(_os_menu_loop), a
	ld	(_os_menu_name), hl
	call	_asm_osMenu_blank
	ld	a, (_os_menu_loop)
	ld	ix, osMenu_plain
	ld	hl, _os_menu_sig		; the highlighted row
	cp	a, (hl)
	jr	nz, osMenu_coloured
	ld	ix, osMenu_chosen
	; the blue bar, its corners nipped
	call	osMenu_rowAddress
	ld	de, 640 + 6 * 2
	add	hl, de
	ld	de, osMenu_blue
	ld	bc, 308
	ld	a, 1
	call	osMenu_rect
	ld	de, -2 * 2
	add	hl, de
	ld	de, osMenu_blue
	ld	bc, 312
	ld	a, 16
	call	osMenu_rect
	ld	de, 2 * 2
	add	hl, de
	ld	de, osMenu_blue
	ld	bc, 308
	ld	a, 1
	call	osMenu_rect
osMenu_coloured:
	; the number key that runs it: 1-9 then 0
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 3 * 640 + 12 * 2
	add	hl, de
	ex	de, hl
	ld	a, (_os_menu_loop)
	inc	a
	cp	a, 10
	jr	c, osMenu_digit
	xor	a, a
osMenu_digit:
	add	a, '0'
	call	_asm_osTheme_char
	; icon
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 3 * 640 + 30 * 2
	add	hl, de
	ex	de, hl
	ld	a, (_os_size_menu_icon)
	or	a, a
	call	nz, _asm_osTheme_icon
	; name
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 3 * 640 + 58 * 2
	add	hl, de
	ex	de, hl
	ld	hl, (_os_menu_name)
	ld	b, 10
osMenu_name:
	ld	a, (hl)
	or	a, a
	jr	z, osMenu_named
	inc	hl
	push	hl
	push	bc
	call	_asm_osTheme_char
	pop	bc
	pop	hl
	djnz	osMenu_name
osMenu_named:
	; size, on the right
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 3 * 640 + 240 * 2
	add	hl, de
	ex	de, hl
	ld	hl, _os_size_menu_buf
osMenu_size:
	ld	a, (hl)
	or	a, a
	jr	z, osMenu_done
	cp	a, ' '				; the buffer is padded with spaces
	jr	z, osMenu_done
	inc	hl
	push	hl
	call	_asm_osTheme_char
	pop	hl
	jr	osMenu_size
osMenu_done:
	ld	a, (_os_menu_loop)
	ld	hl, _os_menu_sig
	cp	a, (hl)
	jr	nz, osMenu_unmarked
	call	osMenu_rowAddress
	ld	de, 10 * 640 + 2		; the highlight's mark: black at (1, top + 10)
	add	hl, de
	ld	(hl), 0
	inc	hl
	ld	(hl), 0
osMenu_unmarked:
	pop	ix
	ret

; text colour, then what is behind it
osMenu_plain:
	dw	osMenu_ink, osMenu_white
osMenu_chosen:
	dw	osMenu_white, osMenu_blue
