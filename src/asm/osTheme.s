;--------------------------------------
;
; atmOS - osTheme.s
; Drawing for the TI-OS side: a clock in the status bar, and the size column of the PRGM and
; Apps menus (file type icon + size) in DrSans. Both are called from the GetCSC hook in
; osSizeMenu.s, so they run from flash while the OS is in charge and keep nothing in RAM
; except on the stack. Everything goes straight to the OS's 16 bpp screen.
;
;--------------------------------------
	.assume	adl=1
	.include	"src/asm/include/equates.inc"
	.include	"src/asm/include/hook_vars.inc"

	.global	_asm_osTheme_clock
	.global	_asm_osTheme_row
	.global	_asm_osTheme_icon
	.global	_asm_osTheme_char

.equ	osTheme_vram, $D40000
.equ	osTheme_row0, osTheme_vram + 59 * 640 + 150 * 2	; size column, first menu row
.equ	osTheme_rowPitch, 20 * 640
.equ	osTheme_slot, 96 * 2				; bytes of one line the column covers
.equ	osTheme_field, 20 * 2				; the icon's share of it
.equ	osTheme_clockAt, osTheme_vram + 1 * 640 + 268 * 2
.equ	osTheme_barAt, osTheme_vram + 2 * 640 + 266 * 2	; status bar, right of the mode text

	.section	.text

; draw one glyph: hl -> advance, 14 rows; de = screen address of its top left pixel;
; ix -> foreground (2 bytes), background (2 bytes). de returns advanced by the width.
osTheme_glyph:
	ld	c, (hl)
	inc	hl
	push	de
	ld	a, 14
osTheme_glyphRow:
	push	af
	ld	a, (hl)
	inc	hl
	push	hl
	push	de
	ex	de, hl			; hl = screen
	ld	e, a			; e = the row's pixels
	ld	b, c
osTheme_pixel:
	sla	e
	jr	c, osTheme_ink
	ld	a, (ix + 2)
	ld	(hl), a
	inc	hl
	ld	a, (ix + 3)
	jr	osTheme_put
osTheme_ink:
	ld	a, (ix + 0)
	ld	(hl), a
	inc	hl
	ld	a, (ix + 1)
osTheme_put:
	ld	(hl), a
	inc	hl
	djnz	osTheme_pixel
	pop	de
	ld	hl, 640
	add	hl, de
	ex	de, hl			; de = next line
	pop	hl
	pop	af
	dec	a
	jr	nz, osTheme_glyphRow
	pop	hl			; hl = where the glyph began
	ld	de, 0
	ld	e, c
	add	hl, de
	add	hl, de
	ex	de, hl
	ret

; a = '0' .. ':' in the status bar's size, at de with the colours at ix
osTheme_digit:
	sub	a, '0'
	ld	l, a
	ld	h, 15
	mlt	hl
	ld	bc, osTheme_clockFont
	add	hl, bc
	jp	osTheme_glyph

; a = character (space to K) in the menu's size, drawn at de with the colours at ix
_asm_osTheme_char:
osTheme_char:
	sub	a, ' '
	ld	l, a
	ld	h, 15
	mlt	hl
	ld	bc, osTheme_font
	add	hl, bc
	jp	osTheme_glyph

; white behind the icon field of the row at de: 18 x 16 pixels from one line up
osTheme_clearField:
	push	af
	push	de
	ld	hl, -640 * 2
	add	hl, de
	ld	a, 18
osTheme_clearRow:
	push	hl
	ld	(hl), $FF
	push	hl
	pop	de
	inc	de
	ld	bc, osTheme_field - 1
	ldir
	pop	hl
	ld	bc, 640
	add	hl, bc
	dec	a
	jr	nz, osTheme_clearRow
	pop	de
	pop	af
	ret

; a 16 x 16 picture, one byte per pixel, drawn 18 x 18 (its 5th and 12th rows and columns are
; doubled): hl -> pixels, de = screen, bc -> 2 byte color per value
osTheme_art:
	push	ix
	push	hl
	pop	ix
	ld	a, 16
osTheme_artRow:
	push	af
	call	osTheme_artLine
	pop	af
	cp	a, 12
	jr	z, osTheme_artAgain
	cp	a, 5
	jr	nz, osTheme_artNext
osTheme_artAgain:
	push	af
	lea	ix, ix - 16
	call	osTheme_artLine
	pop	af
osTheme_artNext:
	dec	a
	jr	nz, osTheme_artRow
	pop	ix
	ret
osTheme_artLine:
	.irp	column, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	call	osTheme_artPixel
	.if	\column == 4 || \column == 11
	dec	ix
	call	osTheme_artPixel
	.endif
	.endr
	ld	hl, 640 - 36
	add	hl, de
	ex	de, hl
	ret
osTheme_artPixel:
	ld	l, (ix + 0)
	inc	ix
	ld	h, 2
	mlt	hl
	add	hl, bc
	ld	a, (hl)
	ld	(de), a
	inc	hl
	inc	de
	ld	a, (hl)
	ld	(de), a
	inc	de
	ret

; the icon of kind a (1-5), or the item's own, on the row whose text starts at de. Keeps de.
_asm_osTheme_icon:
osTheme_icon:
	ld	hl, (_os_size_menu_art)
	ld	bc, 0
	push	af
	or	a, a
	sbc	hl, bc
	jr	z, osTheme_typeIcon
	pop	af
	ld	bc, osTheme_tiColors
	ld	a, (_os_size_menu_art_dcs)
	or	a, a
	jr	z, osTheme_drawIcon
	ld	bc, osTheme_dcsColors - 2 * '0'
	jr	osTheme_drawIcon
osTheme_typeIcon:
	pop	af
	dec	a
	ld	l, a
	ld	h, 4
	mlt	hl
	ld	bc, osTheme_iconColors
	add	hl, bc
	push	hl			; its colors
	ld	hl, 0
	ld	h, a			; hl = 256 * type
	ld	bc, osTheme_icons
	add	hl, bc
	pop	bc
osTheme_drawIcon:
	push	de
	push	hl
	ld	hl, -640 * 2 + 2	; two lines up, one pixel in
	add	hl, de
	ex	de, hl
	pop	hl
	call	osTheme_art
	pop	de
	ret

;--------------------------------------
; the size column of one menu row
; a = row (0-8), hl -> text (0 terminated), c = icon (0 none, 1-5)
;--------------------------------------
_asm_osTheme_row:
	push	ix
	push	hl			; the text
	push	bc			; the icon
	ld	hl, osTheme_row0
	ld	de, osTheme_rowPitch
	or	a, a
	jr	z, osTheme_rowSet
osTheme_rowDown:
	add	hl, de
	dec	a
	jr	nz, osTheme_rowDown
osTheme_rowSet:
	ex	de, hl			; de = screen
	pop	bc
	ld	hl, osTheme_slot
	add	hl, de
	push	hl			; where the column ends
	; the icon field: cleared (a real icon is two lines taller than the text), then the
	; program's or app's own icon, else one for its type
	ld	a, c
	call	osTheme_clearField	; keeps a, de
	or	a, a
	jr	z, osTheme_fieldDone
	call	osTheme_icon
osTheme_fieldDone:
	ld	hl, osTheme_field
	add	hl, de
	ex	de, hl
	ld	ix, osTheme_black
	ld	a, ' '			; air between the icon and the size
	call	osTheme_char
	pop	bc			; end
	pop	hl			; text
	push	bc
osTheme_textLoop:
	ld	a, (hl)
	or	a, a
	jr	z, osTheme_fill
	inc	hl
	push	hl
	call	osTheme_char
	pop	hl
	jr	osTheme_textLoop
osTheme_fill:				; spaces to the end: they cover whatever was there
	pop	hl
	push	hl
	or	a, a
	sbc	hl, de
	jr	c, osTheme_rowDone
	jr	z, osTheme_rowDone
	ld	a, ' '
	call	osTheme_char
	jr	osTheme_fill
osTheme_rowDone:
	pop	hl
	pop	ix
	ret

;--------------------------------------
; the clock. Only when the screen is the OS's 16 bpp one and its status bar is there, so a
; program that reads keys through the OS while it owns the screen is left alone.
; 12 or 24 hour follows the calculator's own setting. Needs iy = flags.
;--------------------------------------
_asm_osTheme_clock:
	ld	a, ($E30018)		; LCD control: bits 1-3 = depth
	and	a, $0E
	cp	a, $0C			; 16 bpp 565
	ret	nz
	ld	hl, (osTheme_barAt)
	ld	de, (ti.statusBarBGColor)
	ld	a, l
	cp	a, e
	ret	nz
	ld	a, h
	cp	a, d
	ret	nz
	push	ix
	ld	ix, -4
	add	ix, sp
	ld	sp, ix			; ix -> colours: white on the bar's own colour
	ld	(ix + 0), $FF
	ld	(ix + 1), $FF
	ld	(ix + 2), e
	ld	(ix + 3), d
	ld	de, osTheme_clockAt
	ld	a, ($F30008)		; hours
	bit	ti.is24Hour, (iy + ti.clockFlags)
	jr	nz, osTheme_hours
osTheme_mod12:
	cp	a, 12
	jr	c, osTheme_under12
	sub	a, 12
	jr	osTheme_mod12
osTheme_under12:
	or	a, a
	jr	nz, osTheme_hours
	ld	a, 12
osTheme_hours:
	ld	b, 0			; b = tens
osTheme_hourTens:
	cp	a, 10
	jr	c, osTheme_hourDone
	sub	a, 10
	inc	b
	jr	osTheme_hourTens
osTheme_hourDone:
	push	af			; ones
	ld	a, b
	or	a, a
	jr	nz, osTheme_tensShown
	bit	ti.is24Hour, (iy + ti.clockFlags)
	jr	nz, osTheme_tensShown
	ld	c, (ix + 2)		; "9:05": paint the unused place in the bar colour
	ld	(ix + 0), c
	ld	c, (ix + 3)
	ld	(ix + 1), c
osTheme_tensShown:
	add	a, '0'
	call	osTheme_digit
	ld	(ix + 0), $FF
	ld	(ix + 1), $FF
	pop	af
	add	a, '0'
	call	osTheme_digit
	ld	a, ':'
	call	osTheme_digit
	ld	a, ($F30004)		; minutes
	ld	b, '0'
osTheme_minTens:
	cp	a, 10
	jr	c, osTheme_minDone
	sub	a, 10
	inc	b
	jr	osTheme_minTens
osTheme_minDone:
	push	af
	ld	a, b
	call	osTheme_digit
	pop	af
	add	a, '0'
	call	osTheme_digit
	ld	hl, 4
	add	hl, sp
	ld	sp, hl
	pop	ix
	ret

osTheme_black:
	db	$00, $00, $FF, $FF

	.include	"src/asm/include/os_font.inc"
