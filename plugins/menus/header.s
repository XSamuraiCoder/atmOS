;--------------------------------------
;
; atmOS - MENUS plugin: our own strip over the OS's tab line. EXEC, EDIT and NEW (or Applications)
; as rounded tabs on the window color, the current one filled blue.
;
; It is drawn only after the OS has drawn its own (menus.s sees the OS's black box). A pixel in
; the top left corner then says which tab is up, as nothing else on screen does any more.
;
;--------------------------------------
	.assume	adl=1
	.section	.text,"ax",@progbits
	.global	_asm_osHeader_draw
	.extern	osMenu_rect
	.extern	osMenu_text
	.extern	osTheme_font

.equ	osHeader_vram, $D40000
.equ	osHeader_strip, osHeader_vram + 30 * 640	; just under the status bar
.equ	osHeader_tabs, osHeader_vram + 34 * 640 + 8 * 2
.equ	osHeader_mark, $18C8		; + the tab (3 is Applications): menus.s reads it
.equ	osHeader_bg, $18C7		; rows.s: osMenu_bg
.equ	osHeader_blue, $2BDD
.equ	osHeader_light, $FFDF
.equ	osHeader_soft, $A537

; a = the current tab: 0 EXEC, 1 EDIT, 2 NEW, 3 Applications
_asm_osHeader_draw:
	push	ix
	ld	(osHeader_current), a
	ld	hl, osHeader_strip
	ld	de, osHeader_bg
	ld	bc, 320
	ld	a, 26				; down to the first row
	call	osMenu_rect
	ld	hl, osHeader_vram + 236 * 640	; and under the last one
	ld	de, osHeader_bg
	ld	bc, 320
	ld	a, 4
	call	osMenu_rect
	; then the rows at once, so the OS's white is gone before anything is looked up (all but
	; x = 0 and 1, where menus.s finds the highlighted row by the OS's black box)
	ld	hl, osHeader_vram + 56 * 640 + 2 * 2
	ld	de, osHeader_bg
	ld	bc, 318
	ld	a, 180
	call	osMenu_rect
	; those two columns: only their white goes
	ld	hl, osHeader_vram + 56 * 640
	ld	b, 180
osHeader_edge:
	push	hl
	ld	c, 2
osHeader_edgePixel:
	ld	a, (hl)
	inc	hl
	and	a, (hl)
	inc	a
	jr	nz, osHeader_edgeNext
	ld	(hl), osHeader_bg >> 8
	dec	hl
	ld	(hl), osHeader_bg & $FF
	inc	hl
osHeader_edgeNext:
	inc	hl
	dec	c
	jr	nz, osHeader_edgePixel
	pop	hl
	ld	de, 640
	add	hl, de
	djnz	osHeader_edge
	ld	a, (osHeader_current)
	add	a, osHeader_mark & $FF
	ld	hl, osHeader_strip
	ld	(hl), a
	inc	hl
	ld	(hl), osHeader_mark >> 8

	ld	hl, osHeader_tabs
	ld	(osHeader_at), hl
	ld	a, (osHeader_current)
	cp	a, 3
	jr	z, osHeader_apps
	ld	b, 0
	ld	hl, osHeader_exec
	call	osHeader_tab
	ld	b, 1
	ld	hl, osHeader_edit
	call	osHeader_tab
	ld	b, 2
	ld	hl, osHeader_new
	call	osHeader_tab
	pop	ix
	ret
osHeader_apps:
	ld	b, 3
	ld	hl, osHeader_applications
	call	osHeader_tab
	pop	ix
	ret

; the tab numbered b, named at hl, at osHeader_at, which moves past it
osHeader_tab:
	ld	(osHeader_name), hl
	ld	a, (osHeader_current)
	cp	a, b
	ld	ix, osHeader_off
	jr	nz, osHeader_measure
	ld	ix, osHeader_on
osHeader_measure:
	ld	c, 20				; 10 pixels each side of the name
osHeader_letter:
	ld	a, (hl)
	or	a, a
	jr	z, osHeader_measured
	inc	hl
	push	hl
	sub	a, ' '
	ld	l, a
	ld	h, 15
	mlt	hl
	ld	de, osTheme_font
	add	hl, de
	ld	a, (hl)				; the glyph's advance
	add	a, c
	ld	c, a
	pop	hl
	jr	osHeader_letter
osHeader_measured:
	ld	a, c
	ld	(osHeader_width), a
	ld	a, (ix + 2)			; the pill: the colour behind the name
	cp	a, osHeader_bg & $FF
	jr	z, osHeader_label		; none for the others
	ld	hl, (osHeader_at)		; a line inset by 2, 16 full, one inset
	ld	de, 2 * 2
	add	hl, de
	ld	de, osHeader_blue
	ld	bc, 0
	ld	a, (osHeader_width)
	sub	a, 4
	ld	c, a
	ld	a, 1
	call	osMenu_rect
	ld	de, -2 * 2
	add	hl, de
	ld	de, osHeader_blue
	ld	bc, 0
	ld	a, (osHeader_width)
	ld	c, a
	ld	a, 16
	call	osMenu_rect
	ld	de, 2 * 2
	add	hl, de
	ld	de, osHeader_blue
	ld	bc, 0
	ld	a, (osHeader_width)
	sub	a, 4
	ld	c, a
	ld	a, 1
	call	osMenu_rect
osHeader_label:
	ld	hl, (osHeader_at)
	ld	de, 2 * 640 + 10 * 2
	add	hl, de
	ex	de, hl
	ld	hl, (osHeader_name)
	call	osMenu_text
	ld	hl, (osHeader_at)
	ld	de, 0
	ld	a, (osHeader_width)
	add	a, 6				; the gap
	ld	e, a
	add	hl, de
	add	hl, de
	ld	(osHeader_at), hl
	ret

osHeader_on:
	dw	osHeader_light, osHeader_blue
osHeader_off:
	dw	osHeader_soft, osHeader_bg
osHeader_exec:
	db	"EXEC", 0
osHeader_edit:
	db	"EDIT", 0
osHeader_new:
	db	"NEW", 0
osHeader_applications:
	db	"Applications", 0
; the plugin runs from a copy in RAM, so it can keep these here
osHeader_current:
	db	0
osHeader_width:
	db	0
osHeader_at:
	.byte	0, 0, 0
osHeader_name:
	.byte	0, 0, 0
