;--------------------------------------
;
; atmOS - osMenu.s
; The PRGM menu's EXEC tab, redrawn: a header, and a card for each program with its number,
; icon, name and size. TI-OS still runs the menu underneath; osSizeMenu.s calls in here.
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
	.global	_asm_osMenu_header
	.global	_asm_osMenu_clear
	.extern	_asm_osTheme_icon
	.extern	_asm_osTheme_char

.equ	osMenu_vram, $D40000
.equ	osMenu_top, 56			; y of the first row
.equ	osMenu_pitch, 20

.equ	osMenu_white, $FFFF
.equ	osMenu_card, $EF7D		; very light grey
.equ	osMenu_blue, $2BDD
.equ	osMenu_ink, $18E7
.equ	osMenu_soft, $7BF1
.equ	osMenu_header, $1929		; night sky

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

; a = 0: the programs header, 1: the apps one
_asm_osMenu_header:
	ld	(_os_apps_prev), a		; which header, kept while we draw
	ld	hl, osMenu_vram + 31 * 640
	ld	de, osMenu_header
	ld	bc, 320
	ld	a, 23
	call	osMenu_rect
	ld	hl, 0			; the EXEC tab's mark, at (1, 45)
	ld	(osMenu_vram + 45 * 640 + 2), hl
	ld	hl, osMenu_vram + 36 * 640 + 14 * 2
	ex	de, hl
	push	ix
	ld	ix, osMenu_onHeader
	ld	hl, osMenu_title
	ld	a, (_os_apps_prev)
	or	a, a
	jr	z, osMenu_titled
	ld	hl, osMenu_appsTitle
osMenu_titled:
	call	osMenu_text
	ld	hl, osMenu_vram + 36 * 640 + 214 * 2
	ex	de, hl
	ld	hl, osMenu_tabs
	pop	ix
	ld	a, (_os_apps_prev)
	or	a, a
	ret	nz				; the Apps menu has no tabs
	push	ix
	ld	ix, osMenu_onHeader
	call	osMenu_text
	pop	ix
	ret
osMenu_appsTitle:
	db	"APPLICATIONS", 0
osMenu_title:
	db	"PROGRAMS", 0
osMenu_tabs:
	db	"EDIT  NEW", 0

; a = row, the program's name in OP1, its size text in _os_size_menu_buf, its icon kind in
; _os_size_menu_icon
_asm_osMenu_row:
	push	ix
	ld	(_os_menu_loop), a
	ld	ix, osMenu_plain
	ld	hl, _os_menu_sig		; the highlighted row
	cp	a, (hl)
	jr	nz, osMenu_colours
	ld	ix, osMenu_chosen
osMenu_colours:
	; white, then the card with its corners nipped
	call	_asm_osMenu_blank
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 640 + 7 * 2
	add	hl, de
	ld	e, (ix + 2)
	ld	d, (ix + 3)
	ld	bc, 310
	ld	a, 1
	call	osMenu_rect
	ld	de, -2 * 2
	add	hl, de
	ld	e, (ix + 2)
	ld	d, (ix + 3)
	ld	bc, 314
	ld	a, 16
	call	osMenu_rect
	ld	de, 2 * 2
	add	hl, de
	ld	e, (ix + 2)
	ld	d, (ix + 3)
	ld	bc, 310
	ld	a, 1
	call	osMenu_rect
	; the number key that runs it: 1-9 then 0
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 3 * 640 + 13 * 2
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
	ld	hl, ti.OP1 + 1
	ld	b, 8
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
	; the left edge, over what is left of the OS's row label
	ld	a, (_os_menu_loop)
	call	osMenu_rowAddress
	ld	de, 640
	add	hl, de
	push	hl
	ld	e, (ix + 2)
	ld	d, (ix + 3)
	ld	bc, 7
	ld	a, 18
	call	osMenu_rect
	pop	de			; line 1 of the row
	ld	a, (_os_menu_loop)
	ld	hl, _os_menu_sig
	cp	a, (hl)
	jr	nz, osMenu_unmarked
	ld	hl, 9 * 640 + 2		; the highlight's mark: black at (1, top + 10)
	add	hl, de
	ld	(hl), 0
	inc	hl
	ld	(hl), 0
osMenu_unmarked:
	pop	ix
	ret

; leaving the EXEC tab: the OS redraws the left of the screen, but not what we put further right
_asm_osMenu_clear:
	; the sliver above the tab names, then right of the tabs, then right of the list: the OS
	; draws its tabs up to x = 157 and its names up to x = 120
	ld	hl, osMenu_vram + 31 * 640
	ld	de, osMenu_white
	ld	bc, 320
	ld	a, 5
	call	osMenu_rect
	ld	hl, osMenu_vram + 36 * 640 + 160 * 2
	ld	de, osMenu_white
	ld	bc, 160
	ld	a, 18
	call	osMenu_rect
	ld	hl, osMenu_vram + 54 * 640 + 124 * 2
	ld	de, osMenu_white
	ld	bc, 196
	ld	a, 182
	jp	osMenu_rect

; text colour, then what is behind it
osMenu_plain:
	dw	osMenu_ink, osMenu_card
osMenu_chosen:
	dw	osMenu_white, osMenu_blue
osMenu_onHeader:
	dw	osMenu_white, osMenu_header
