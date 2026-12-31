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

	.global	osMenu_rect
	.global	osMenu_text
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
.equ	osMenu_bg, $18C7		; atmOS's window color (header.s: osHeader_navy)
.equ	osMenu_ink, $FFDF
.equ	osMenu_soft, $A537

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

; a = row: an empty row, left alone when it is one already
_asm_osMenu_blank:
	push	af
	call	osMenu_rowAddress
	ld	de, 4 * 640 + 6 * 2
	add	hl, de
	call	osMenu_isBg
	jr	nz, osMenu_blankNow
	ld	de, 15 * 640 + 298 * 2		; to (304, top + 19), the first of the signature
	add	hl, de
	ld	b, 16
osMenu_blankLook:
	call	osMenu_isBg
	jr	nz, osMenu_blankNow
	inc	hl
	inc	hl
	djnz	osMenu_blankLook
	pop	af
	ret
osMenu_blankNow:
	pop	af
osMenu_fill:
	call	osMenu_rowAddress
	ld	de, osMenu_bg
	ld	bc, 320
	ld	a, osMenu_pitch
	jp	osMenu_rect

; Z when the pixel at hl is the background. Keeps hl.
osMenu_isBg:
	ld	a, (hl)
	cp	a, osMenu_bg & $FF
	ret	nz
	inc	hl
	ld	a, (hl)
	dec	hl
	cp	a, osMenu_bg >> 8
	ret

; A painted row carries a signature: 16 pixels at the end of its last line, each the background
; or one step greener, spelling a 16 bit sum of what the row shows. A cursor move then repaints
; only the two rows that changed.
;
; -> de = the sum for row _os_menu_loop: its place, name, size, icon and whether it is highlighted
osMenu_hashRow:
	ld	de, 0
	ld	a, (_os_menu_loop)		; its place first: the OS scrolls by moving the pixels
	inc	a
	call	osMenu_hashByte
	ld	hl, (_os_menu_name)
	ld	b, 10
	call	osMenu_hashText
	ld	hl, _os_size_menu_buf
	ld	b, 14
	call	osMenu_hashText
	ld	a, (_os_size_menu_icon)
	call	osMenu_hashByte
	ld	hl, _os_size_menu_art
	ld	b, 3
osMenu_hashArt:
	ld	a, (hl)
	inc	hl
	call	osMenu_hashByte
	djnz	osMenu_hashArt
	ld	a, (_os_menu_sig)
	ld	hl, _os_menu_loop
	sub	a, (hl)
	ld	a, 1
	jr	z, osMenu_hashLit
	inc	a
osMenu_hashLit:
	call	osMenu_hashByte
	set	0, e				; never all background, as a blank row is
	ret
; the b characters (or up to a 0) at hl
osMenu_hashText:
	ld	a, (hl)
	or	a, a
	ret	z
	inc	hl
	call	osMenu_hashByte
	djnz	osMenu_hashText
	ret
; de = de * 33 + a. Keeps hl and bc.
osMenu_hashByte:
	push	hl
	ld	h, d
	ld	l, e
	.rept	5
	add	hl, hl
	.endr
	add	hl, de
	ld	de, 0
	ld	e, a
	add	hl, de
	ex	de, hl
	pop	hl
	ret

; de = the sum -> Z when row _os_menu_loop is signed with it, and nothing has drawn over it
; (the OS writes its labels at the left, and repaints its names well past x = 130)
osMenu_isThere:
	push	de
	ld	a, (_os_menu_loop)
	ld	hl, _os_menu_sig
	ld	bc, osMenu_bg
	cp	a, (hl)
	jr	nz, osMenu_behind
	ld	bc, osMenu_blue
osMenu_behind:
	call	osMenu_rowAddress
	ld	de, 640 + 130 * 2
	add	hl, de
	call	osMenu_isColour
	jr	nz, osMenu_notThere
	ld	de, 3 * 640 - 124 * 2		; (6, top + 4)
	add	hl, de
	call	osMenu_isColour
	jr	nz, osMenu_notThere
	ld	de, -2 * 640 + 8 * 2		; (14, top + 2): where the OS puts its arrows
	add	hl, de
	call	osMenu_isColour
	jr	nz, osMenu_notThere
	ld	de, 17 * 640 + 290 * 2		; (304, top + 19)
	add	hl, de
	pop	de
	ld	b, 16
osMenu_compareBit:
	call	osMenu_bitColour		; c = the low byte wanted
	ld	a, (hl)
	cp	a, c
	ret	nz
	inc	hl
	ld	a, (hl)
	cp	a, osMenu_bg >> 8
	ret	nz
	inc	hl
	djnz	osMenu_compareBit
	xor	a, a
	ret
osMenu_notThere:
	pop	de
	ret
; Z when the pixel at hl is bc. Keeps hl.
osMenu_isColour:
	ld	a, (hl)
	cp	a, c
	ret	nz
	inc	hl
	ld	a, (hl)
	dec	hl
	cp	a, b
	ret
; shifts the next bit out of de -> c = the low byte of its pixel
osMenu_bitColour:
	ld	c, osMenu_bg & $FF
	sla	e
	rl	d
	ret	nc
	ld	c, (osMenu_bg & $FF) | $20
	ret
; signs row _os_menu_loop with the sum in de
osMenu_signRow:
	push	de
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 19 * 640 + 304 * 2
	add	hl, de
	pop	de
	ld	b, 16
osMenu_signBit:
	call	osMenu_bitColour
	ld	(hl), c
	inc	hl
	ld	(hl), osMenu_bg >> 8
	inc	hl
	djnz	osMenu_signBit
	ret

; The empty EDIT tab's line. A pixel one shade off the background tells that it is still on screen.
.equ	osMenu_emptyMark, osMenu_vram + (osMenu_top + 10) * 640 + 2
.equ	osMenu_offBg, $18C8

_asm_osMenu_sayEmpty:
	push	ix
	ld	ix, osMenu_plain
	ld	de, osMenu_vram + (osMenu_top + 3) * 640 + 12 * 2
	ld	hl, osMenu_empty
	call	osMenu_text
	pop	ix
	ld	hl, osMenu_emptyMark
	ld	(hl), osMenu_offBg & $FF
	inc	hl
	ld	(hl), osMenu_offBg >> 8
	ret
; Z when it is on screen
_asm_osMenu_saidEmpty:
	ld	hl, (osMenu_emptyMark)
	ld	a, l
	cp	a, osMenu_offBg & $FF
	ret	nz
	ld	a, h
	cp	a, osMenu_offBg >> 8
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
	call	osMenu_hashRow			; de = what this row will say
	push	de
	call	osMenu_isThere			; Z: it says so already
	pop	de
	jr	nz, osMenu_paint
	pop	ix
	ret
osMenu_paint:
	push	de
	ld	a, (_os_menu_loop)
	call	osMenu_fill
	pop	de
	call	osMenu_signRow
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
	dw	osMenu_ink, osMenu_bg
osMenu_chosen:
	dw	osMenu_white, osMenu_blue
