;--------------------------------------
;
; atmOS - osSizeMenu.s
; Shows size of the currently selected program in PRGM EXEC,
; and app sizes in the Apps menu.
;
; APPS MENU LOOKUP: the hovered app is named by ti.progCurrent ($14 + name, empty name on
; Finance..., which is an OS menu entry and not a flash app). ti.FindAppStart turns that name
; into the header, the same pair the OS uses itself (OS 5.8.5, $24325). Never map a menu row to
; an app by walking with ti.FindAppUp: the OS builds this menu with FindAppCustom A = $0D
; (case-insensitive, filtered), while FindAppUp is case-sensitive and unfiltered, so the two
; orders differ, and a row number also stops naming an app once the list scrolls.
;
;--------------------------------------
	.assume	adl=1
	.include	"src/asm/include/equates.inc"
	.include	"src/asm/include/hook_vars.inc"
	.ifndef OSSIZEMENU_DEBUG
	.set	OSSIZEMENU_DEBUG, 0		; make DEBUG_SIZEMENU=1 defines it as 1; or set 1 here by hand
	.endif
	.global	_asm_osSizeMenu_install
	.extern	_asm_plugin_hooks
	.extern	_asm_osTheme_clock
	.extern	_asm_osTheme_row
	.extern	_asm_osMenu_row
	.extern	_asm_osMenu_blank
	.extern	_asm_osMenu_named
	.extern	_asm_osMenu_sayEmpty
	.extern	_asm_osMenu_saidEmpty

_asm_osSizeMenu_install:
	ld	iy, ti.flags
	ld	hl, osSizeMenu_hook
	jp	ti.SetGetCSCHook

	.section	.text
osSizeMenu_hook:
	db	$83
	call	_asm_plugin_hooks
	push	af
	cp	a, $1A
	jr	z, osSizeMenu_update
	pop	af
	push	af			; keep the key for the tests below
	; Only keys that close the menu or change tab hide the size. (Other nonzero values reach this
	; hook too - a hide on "any key" erased the size right after it was drawn.)
	cp	a, ti.skEnter
	jr	z, osSizeMenu_keyHide
	cp	a, ti.skClear
	jr	z, osSizeMenu_keyHide
	cp	a, ti.skLeft
	jr	z, osSizeMenu_keyHide
	cp	a, ti.skRight
	jr	z, osSizeMenu_keyHide
	cp	a, ti.skMode
	jr	z, osSizeMenu_keyHide
	cp	a, ti.skPrgm
	jr	z, osSizeMenu_keyHide
	cp	a, 39			; Apps (this toolchain has no ti.skApps)
	jr	z, osSizeMenu_keyHide
	jr	osSizeMenu_noKey
osSizeMenu_keyHide:
	ld	a, (_os_size_menu_buf + 15)
	or	a, a
	jr	z, osSizeMenu_noKey	; no size on screen
	call	osSizeMenu_hideSlot
osSizeMenu_noKey:
	xor	a, a
	ld	(_os_size_menu_flags), a
	pop	af
	cp	a, $1B
	ret	nz
	or	a, a
	ld	a, b
	ret

osSizeMenu_update:
	push	bc
	push	de
	push	hl
	push	ix
	call	_asm_osTheme_clock
	ld	a, (_os_menu_stock)		; Settings: the OS's own menus
	cp	a, $A5
	jp	z, osSizeMenu_pass
	ld	a, (ti.menuCurrent)
	cp	a, ti.mProgramHome
	jr	z, osSizeMenu_execMenu
	cp	a, ti.mApps
	jr	z, osSizeMenu_appsMenu
	jr	osSizeMenu_pass
osSizeMenu_appsMenu:
	ld	a, (ti.menuNumItems)
	or	a, a
	jr	nz, osSizeMenu_appsDraw
	jr	osSizeMenu_pass
osSizeMenu_appsDraw:
	call	osSizeMenu_drawApps
	jr	osSizeMenu_pass

osSizeMenu_execMenu:
	; 0 EXEC, 1 EDIT, 2 NEW, told by the black box the OS draws round the tab
	ld	c, 0
	ld	hl, ($D40000 + 45 * 640 + 2 * 1)
	call	osSizeMenu_isBlack
	jr	z, osSizeMenu_haveTab
	inc	c
	ld	hl, ($D40000 + 38 * 640 + 2 * 61)
	call	osSizeMenu_isBlack
	jr	z, osSizeMenu_haveTab
	inc	c
	ld	hl, ($D40000 + 38 * 640 + 2 * 121)
	call	osSizeMenu_isBlack
	jr	nz, osSizeMenu_notExec
osSizeMenu_haveTab:
	ld	a, c
	ld	(_os_menu_tab), a
	call	osSizeMenu_drawSelected
	jr	osSizeMenu_pass
; Z when the 16 bit pixel in hl (low bytes) is black
osSizeMenu_isBlack:
	ld	a, l
	or	a, h
	ret
osSizeMenu_notExec:
	call	osSizeMenu_noSel
osSizeMenu_pass:
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	cp	a, $1B
	ret	nz
	or	a, a
	ld	a, b
	ret

; App header: first field is $80/$81 $0F, then a 4-byte big-endian length. Total app size =
; length + 269 (6 master-field bytes + 4 signature-field bytes + 256 signature bytes + 3 size
; bytes), per WikiTI 84PCE:OS:Applications. (Observed: the first app starts 81 0F 00 01 1B 99,
; so 0x11B99 + 269 = 72870 bytes.)
; de -> header; returns hl = size in bytes, carry clear; carry set (hl = 0) when it is not a header.
osSizeMenu_hdrLen:
	ld	hl, 0
	ld	a, (de)
	inc	de
	and	a, $FE
	cp	a, $80
	jr	nz, osSizeMenu_hdrBad
	ld	a, (de)
	inc	de
	cp	a, $0F
	jr	nz, osSizeMenu_hdrBad
	inc	de				; skip the top length byte
	ld	a, (de)
	inc	de
	ld	l, a				; hl = b1
	ld	a, (de)
	inc	de
	ld	h, l
	ld	l, a				; hl = b1:b2
	ld	a, (de)
	add	hl, hl				; hl <<= 8 (24-bit), low byte now 0
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	add	hl, hl
	ld	l, a				; hl = b1:b2:b3
	ld	bc, 269			; was 6: the master field value needs + 269 for the app size
	add	hl, bc
	or	a, a				; carry clear
	ret
osSizeMenu_hdrBad:
	ld	hl, 0
	scf
	ret

osSizeMenu_appSize:
	ld	de, (_os_size_menu_vat)
	call	osSizeMenu_hdrLen		; hl = size in bytes, carry = not a header
	jr	nc, osSizeMenu_appSizeDone
	ld	bc, 0				; bad header: caller shows "?"
	scf
	ret
osSizeMenu_appSizeDone:
	ld	bc, 0
	ld	de, 1024
osSizeMenu_appKBLoop:
	or	a, a
	sbc	hl, de
	jr	c, osSizeMenu_appKBDone
	inc	bc
	jr	osSizeMenu_appKBLoop
osSizeMenu_appKBDone:
	add	hl, de
	or	a, a				; carry clear: size is valid
	ret

; bc = size in KB, hl = remainder (0-1023): builds "N[.T]KB" in the buffer with the same
; tenth scheme as osSizeMenu_format's KB path (tenth = remainder * 10 / 1024 = (r*5)>>9),
; so the Apps menu reads "70.9KB" like the EXEC menu's "9.4KB". A zero tenth prints "70KB".
osSizeMenu_formatAppKB:
	xor	a, a
	ld	(_os_size_menu_begun), a
	; tenth = (remainder * 5) >> 9
	ld	d, h
	ld	e, l				; de = r
	add	hl, hl
	add	hl, hl				; hl = 4r
	add	hl, de				; hl = 5r
	ld	a, h
	srl	a				; a = 5r >> 9 = r / 102.4 = tenth (0-9)
	push	af				; keep it across the digit extraction
	ld	de, _os_size_menu_buf
	push	de
	ld	l, 0
osSizeMenu_appThousands:
	ld	a, c
	sub	a, 232
	ld	e, a
	ld	a, b
	sbc	a, 3
	jr	c, osSizeMenu_appThousandsDone
	ld	c, e
	ld	b, a
	inc	l
	jr	osSizeMenu_appThousands
osSizeMenu_appThousandsDone:
	ld	a, l
	ld	(_os_size_menu_tenth), a
	ld	l, 0
osSizeMenu_appHundreds:
	ld	a, c
	sub	a, 100
	ld	e, a
	ld	a, b
	sbc	a, 0
	jr	c, osSizeMenu_appHundredsDone
	ld	c, e
	ld	b, a
	inc	l
	jr	osSizeMenu_appHundreds
osSizeMenu_appHundredsDone:
	ld	b, 0
osSizeMenu_appTens:
	ld	a, c
	sub	a, 10
	jr	c, osSizeMenu_appTensDone
	ld	c, a
	inc	b
	jr	osSizeMenu_appTens
osSizeMenu_appTensDone:
	pop	de
	ld	a, (_os_size_menu_tenth)
	call	osSizeMenu_emit
	ld	a, l
	call	osSizeMenu_emit
	ld	a, b
	call	osSizeMenu_emit
	ld	a, c
	call	osSizeMenu_emit
	ld	a, (_os_size_menu_begun)
	or	a, a
	jr	nz, osSizeMenu_appTenth
	ld	a, '0'
	ld	(de), a
	inc	de
osSizeMenu_appTenth:
	pop	af				; a = tenth digit (0-9)
	or	a, a
	jr	z, osSizeMenu_appUnit		; remainder < ~51 bytes: no ".0"
	push	af
	ld	a, '.'
	ld	(de), a
	inc	de
	pop	af
	add	a, '0'
	ld	(de), a
	inc	de
osSizeMenu_appUnit:
	ld	a, 'K'
	ld	(de), a
	inc	de
	ld	a, 'B'
	ld	(de), a
	inc	de
	xor	a, a
	ld	(de), a
	ret

; ---- Selected program size (EXEC) ----
; ti.progCurrent is the hovered program: its size comes from ChkFindSym on that name (this part
; is what showed the right "9.4KB"). Which ROW it is on is read off the screen: the OS draws the
; selected row's "N:" label as a black box at x = 0, every other row's label has a white
; background (see osSizeMenu_hoverRow). The text is built first and padded with spaces to a fixed
; width, then painted with ONE VPutS (no clear + draw flash). When the hover moves, only the
; previous row's slot is blanked (the OS does not repaint x = 152 on a cursor move). The OS's pen
; position and text colors are saved and restored around every paint.
;
; Scratch in _os_size_menu_buf (16 bytes; formatted text never exceeds 9):
;   buf + 15 = last painted row + 1 (0 = none)
osSizeMenu_drawSelected:
	call	osSizeMenu_hoverRow		; a = hovered row (0-8), carry = none found
	jp	c, osSizeMenu_noRow
	ld	(_os_size_menu_row), a
	call	osSizeMenu_changed		; Z: what is on screen is still right
	ret	z
	ld	a, (_os_menu_tab)
	cp	a, 2
	jp	z, osSizeMenu_newTab

	; every row: the highlighted program is known by name, and the menu lists programs in
	; the order the OS's own alphabetical search walks them
	ld	hl, ti.OP1
	ld	de, _os_menu_op1
	ld	bc, 11
	ldir
	ld	hl, ti.progCurrent
	call	ti.Mov9ToOP1
	ld	a, (_os_size_menu_row)
osSizeMenu_toTop:				; back up to the program on the first row
	or	a, a
	jr	z, osSizeMenu_atTop
	push	af
osSizeMenu_back:
	ld	iy, ti.flags
	call	ti.FindAlphaDn
	jr	c, osSizeMenu_noneAbove
	call	osSizeMenu_listed
	jr	nz, osSizeMenu_back
	pop	af
	dec	a
	jr	osSizeMenu_toTop
osSizeMenu_noneAbove:
	pop	af
osSizeMenu_atTop:
	xor	a, a
osSizeMenu_eachRow:
	ld	(_os_menu_loop), a
	ld	(_os_size_menu_row), a
	call	osSizeMenu_item			; the program named in OP1, on this row
osSizeMenu_forward:
	ld	iy, ti.flags
	call	ti.FindAlphaUp
	jr	c, osSizeMenu_noMore
	call	osSizeMenu_listed
	jr	nz, osSizeMenu_forward
	ld	a, (_os_menu_loop)
	inc	a
	cp	a, 9
	jr	c, osSizeMenu_eachRow
	jr	osSizeMenu_rowsDone
osSizeMenu_noMore:
	call	osSizeMenu_blankBelow
osSizeMenu_rowsDone:
	ld	hl, _os_menu_op1
	ld	de, ti.OP1
	ld	bc, 11
	ldir
	ret

; blank every row after _os_menu_loop
osSizeMenu_blankBelow:
	ld	a, (_os_menu_loop)
	inc	a
	cp	a, 9
	ret	nc
	ld	(_os_menu_loop), a
	call	_asm_osMenu_blank
	jr	osSizeMenu_blankBelow

; No row is highlighted. On EDIT that can mean there is nothing to edit: say so.
osSizeMenu_noRow:
	call	osSizeMenu_noSel
	ld	a, (_os_menu_tab)
	cp	a, 1
	ret	nz
	call	_asm_osMenu_saidEmpty		; Z: already on screen
	ret	z
	ld	hl, ti.OP1
	ld	de, _os_menu_op1
	ld	bc, 11
	ldir
	ld	hl, osSizeMenu_anyProgram
	ld	de, ti.OP1
	ld	bc, 11
	ldir
osSizeMenu_anyNext:
	ld	iy, ti.flags
	call	ti.FindAlphaUp
	jr	c, osSizeMenu_nothingToEdit
	call	osSizeMenu_listed
	jr	nz, osSizeMenu_anyNext
	jr	osSizeMenu_anyDone		; there is one
osSizeMenu_nothingToEdit:
	ld	a, 8
	ld	(_os_menu_loop), a
osSizeMenu_clearRows:
	ld	a, (_os_menu_loop)
	call	_asm_osMenu_blank
	ld	hl, _os_menu_loop
	dec	(hl)
	jp	p, osSizeMenu_clearRows
	call	_asm_osMenu_sayEmpty
osSizeMenu_anyDone:
	ld	hl, _os_menu_op1
	ld	de, ti.OP1
	ld	bc, 11
	ldir
	ret
osSizeMenu_anyProgram:
	db	ti.ProgObj, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0

; the NEW tab: one row
osSizeMenu_newTab:
	xor	a, a
	ld	(_os_menu_loop), a
	ld	(_os_size_menu_row), a
	ld	(_os_size_menu_buf), a
	call	osSizeMenu_noArt
	ld	a, 7				; a plus sign
	ld	(_os_size_menu_icon), a
	xor	a, a
	ld	hl, osSizeMenu_createNew
	call	_asm_osMenu_named
	jp	osSizeMenu_blankBelow
osSizeMenu_createNew:
	db	"Create New", 0

; Z when the program in OP1 is on the current tab. EXEC lists them all; EDIT leaves out
; protected programs and assembly ones (EF 7B). Keeps OP1.
osSizeMenu_listed:
	ld	a, (_os_menu_tab)
	or	a, a
	ret	z
	call	ti.ChkFindSym
	ret	c
	ld	a, (hl)
	and	a, $1F
	cp	a, ti.ProgObj
	ret	nz
	call	ti.ChkInRam
	jr	z, osSizeMenu_listedData
	ld	bc, -6
	add	hl, bc
	ld	a, (hl)				; name length
	ld	hl, 10
	add	hl, de
	ld	bc, 0
	ld	c, a
	add	hl, bc
	ex	de, hl
osSizeMenu_listedData:
	inc	de				; past the size word (a short program has no EF 7B
	inc	de				; either way)
	ld	a, (de)
	cp	a, $EF
	jr	nz, osSizeMenu_yes
	inc	de
	ld	a, (de)
	cp	a, $7B
	jr	z, osSizeMenu_no
osSizeMenu_yes:
	xor	a, a
	ret
osSizeMenu_no:
	or	a, 1
	ret

; -> Z when the column is already drawn for this highlighted row and name; otherwise notes
; them. The OS repaints and scrolls the menu under us, so the first row is looked at too.
osSizeMenu_changed:
	ld	a, (_os_menu_tab)
	ld	hl, _os_menu_sig + 10
	cp	a, (hl)
	jr	nz, osSizeMenu_isNew
	ld	hl, _os_menu_sig + 1
	ld	de, ti.progCurrent
	ld	b, 9
	ld	a, (_os_size_menu_row)
	ld	c, a
	ld	a, (_os_menu_sig)
	cp	a, c
	jr	nz, osSizeMenu_isNew
osSizeMenu_sameName:
	ld	a, (de)
	cp	a, (hl)
	jr	nz, osSizeMenu_isNew
	inc	de
	inc	hl
	djnz	osSizeMenu_sameName
	; The OS can repaint its own row over our card without the highlight moving (down on a
	; one program list). Its label covers (6, top + 4) of the highlighted row, where our card
	; is blue ($2BDD): anything else there, and we draw again.
	ld	a, (_os_size_menu_row)
	ld	hl, $D40000 + 60 * 640 + 6 * 2
	ld	de, 20 * 640
	or	a, a
	jr	z, osSizeMenu_probe
osSizeMenu_probeRow:
	add	hl, de
	dec	a
	jr	nz, osSizeMenu_probeRow
osSizeMenu_probe:
	ld	a, (hl)
	cp	a, $DD
	jr	nz, osSizeMenu_isNew
	inc	hl
	ld	a, (hl)
	cp	a, $2B
	jr	nz, osSizeMenu_isNew
osSizeMenu_stillThere:
	xor	a, a				; Z
	ret
osSizeMenu_isNew:
	ld	a, (_os_menu_tab)
	ld	(_os_menu_sig + 10), a
	ld	a, (_os_size_menu_row)
	ld	(_os_menu_sig), a
	ld	hl, ti.progCurrent
	ld	de, _os_menu_sig + 1
	ld	bc, 9
	ldir
	or	a, 1				; NZ
	ret

; ---- the Apps menu, every row ----
; The OS lists "Finance..." first, then the apps by name with case ignored. The highlighted one
; is named by ti.progCurrent (empty on Finance), so its neighbours are found by walking the
; apps: from it up to the first row, then down.
osSizeMenu_drawApps:
	call	osSizeMenu_hoverRow
	jp	c, osSizeMenu_noSel
	ld	(_os_size_menu_row), a
	call	osSizeMenu_changed
	ret	z
	ld	hl, ti.OP1
	ld	de, _os_menu_op1
	ld	bc, 11
	ldir
	ld	hl, ti.OP3
	ld	de, _os_apps_op3
	ld	bc, 11
	ldir
	ld	hl, ti.progCurrent + 1
	ld	de, _os_apps_cur
	ld	bc, 8
	ldir
	xor	a, a
	ld	(de), a
	ld	a, (_os_size_menu_row)
osSizeMenu_appUp:
	or	a, a
	jr	z, osSizeMenu_appTop
	push	af
	ld	a, (_os_apps_cur)
	or	a, a
	jr	z, osSizeMenu_appUpDone		; already Finance
	ld	a, 1
	call	osSizeMenu_neighbour		; none above the first app: Finance
	call	osSizeMenu_take
	pop	af
	dec	a
	jr	osSizeMenu_appUp
osSizeMenu_appUpDone:
	pop	af
osSizeMenu_appTop:
	xor	a, a
osSizeMenu_appRows:
	ld	(_os_menu_loop), a
	ld	(_os_size_menu_row), a
	call	osSizeMenu_appItem
	xor	a, a
	call	osSizeMenu_neighbour		; the next app down
	ld	a, (_os_apps_best)
	or	a, a
	jr	z, osSizeMenu_appsEnd
	call	osSizeMenu_take
	ld	a, (_os_menu_loop)
	inc	a
	cp	a, 9
	jr	c, osSizeMenu_appRows
	jr	osSizeMenu_appsDone
osSizeMenu_appsEnd:
	ld	a, (_os_menu_loop)
osSizeMenu_appBlank:
	inc	a
	cp	a, 9
	jr	nc, osSizeMenu_appsDone
	ld	(_os_menu_loop), a
	call	_asm_osMenu_blank
	ld	a, (_os_menu_loop)
	jr	osSizeMenu_appBlank
osSizeMenu_appsDone:
	ld	a, 1
	ld	(_os_size_menu_buf + 15), a
	ld	hl, _os_menu_op1
	ld	de, ti.OP1
	ld	bc, 11
	ldir
	ld	hl, _os_apps_op3
	ld	de, ti.OP3
	ld	bc, 11
	ldir
	ret

; _os_apps_best becomes the current app
osSizeMenu_take:
	ld	hl, _os_apps_best
	ld	de, _os_apps_cur
	ld	bc, 9
	ldir
	ret

; a = 0: the first app after _os_apps_cur (any, when that is empty); a = 1: the last one before
; it. Leaves it in _os_apps_best, empty when there is none.
osSizeMenu_neighbour:
	ld	(_os_apps_prev), a
	xor	a, a
	ld	(_os_apps_best), a
	ld	iy, ti.flags
	call	ti.ZeroOP3
	ld	a, ti.AppObj
	ld	(ti.OP3), a
osSizeMenu_nextApp:
	ld	iy, ti.flags
	call	ti.OP3ToOP1
	call	ti.FindAppUp
	push	af
	call	ti.OP1ToOP3
	pop	af
	ret	c				; no more apps
	ld	a, (_os_apps_cur)
	or	a, a
	jr	z, osSizeMenu_beatsBest
	ld	hl, ti.OP1 + 1			; on the wrong side of the current one?
	ld	de, _os_apps_cur
	call	osSizeMenu_compare		; carry: candidate < current
	jr	z, osSizeMenu_nextApp
	ld	a, (_os_apps_prev)
	jr	c, osSizeMenu_below
	or	a, a
	jr	nz, osSizeMenu_nextApp		; above it, but looking before
	jr	osSizeMenu_beatsBest
osSizeMenu_below:
	or	a, a
	jr	z, osSizeMenu_nextApp
osSizeMenu_beatsBest:
	ld	a, (_os_apps_best)
	or	a, a
	jr	z, osSizeMenu_keepIt
	ld	hl, ti.OP1 + 1
	ld	de, _os_apps_best
	call	osSizeMenu_compare		; carry: candidate < best
	ld	a, (_os_apps_prev)
	jr	c, osSizeMenu_smaller
	or	a, a
	jr	z, osSizeMenu_nextApp		; larger: only wanted when looking before
	jr	osSizeMenu_keepIt
osSizeMenu_smaller:
	or	a, a
	jr	nz, osSizeMenu_nextApp
osSizeMenu_keepIt:
	ld	hl, ti.OP1 + 1
	ld	de, _os_apps_best
	ld	bc, 8
	ldir
	xor	a, a
	ld	(de), a
	jr	osSizeMenu_nextApp

; compares the 8 byte names at hl and de with case ignored: Z equal, carry hl < de
osSizeMenu_compare:
	ld	b, 8
osSizeMenu_compareNext:
	ld	a, (de)
	call	osSizeMenu_fold
	ld	c, a
	ld	a, (hl)
	call	osSizeMenu_fold
	cp	a, c
	ret	nz
	or	a, a
	ret	z				; both ended
	inc	hl
	inc	de
	djnz	osSizeMenu_compareNext
	xor	a, a
	ret
osSizeMenu_fold:
	cp	a, 'a'
	ret	c
	cp	a, 'z' + 1
	ret	nc
	sub	a, 32
	ret

; the app named in _os_apps_cur (empty: Finance), on row _os_size_menu_row
osSizeMenu_appItem:
	call	osSizeMenu_noArt
	ld	a, 5				; the app icon, unless it has its own
	ld	(_os_size_menu_icon), a
	xor	a, a
	ld	(_os_size_menu_buf), a
	ld	a, (_os_apps_cur)
	or	a, a
	jr	nz, osSizeMenu_realApp
	ld	a, 6				; Finance has its own icon
	ld	(_os_size_menu_icon), a
	ld	hl, osSizeMenu_finance
	ld	de, ti.OP1 + 1
	ld	bc, 8
	ldir
	jr	osSizeMenu_appShow
osSizeMenu_realApp:
	ld	hl, _os_apps_cur
	ld	de, ti.OP1 + 1
	ld	bc, 9
	ldir
	ld	hl, _os_apps_cur
	ld	iy, ti.flags
	call	ti.FindAppStart			; hl = app header, carry = not found
	jr	c, osSizeMenu_appShow
	call	osSizeMenu_appArt
	ld	(_os_size_menu_vat), hl
	call	osSizeMenu_appSize
	jr	c, osSizeMenu_appShow
	call	osSizeMenu_formatAppKB
	call	osSizeMenu_pad
	; the name again: sizing the app used OP1
	ld	hl, _os_apps_cur
	ld	de, ti.OP1 + 1
	ld	bc, 9
	ldir
osSizeMenu_appShow:
	ld	a, (_os_size_menu_row)
	jp	_asm_osMenu_row
osSizeMenu_finance:
	db	"Finance", 0

; size and icon of the program named in OP1, on row _os_size_menu_row
osSizeMenu_item:
	call	ti.ChkFindSym
	jr	c, osSizeMenu_selFail
	ld	a, (hl)
	and	a, $1F
	cp	a, ti.ProgObj
	jr	z, osSizeMenu_selOk
	cp	a, ti.ProtProgObj
	jr	nz, osSizeMenu_selFail
osSizeMenu_selOk:
	ld	bc, -6
	add	hl, bc
	ld	a, (hl)				; name length
	ld	(_os_size_menu_buf + 12), a
	; ChkFindSym left de = the data pointer (RAM) or the flash entry (archived). The pointer
	; rebuilt from the VAT entry (page byte + 2 address bytes) is only right for archived
	; programs: RAM programs have no page byte, which broke the size for them.
	call	ti.ChkInRam
	jr	z, osSizeMenu_selData
	ld	hl, 10				; archived: skip the flash record header
	add	hl, de
	ld	a, (_os_size_menu_buf + 12)
	ld	bc, 0
	ld	c, a
	add	hl, bc
	ex	de, hl				; de += 10 + NL
osSizeMenu_selData:
	ld	a, (de)
	ld	l, a
	inc	de
	ld	a, (de)
	ld	h, a				; hl = raw data length
	call	osSizeMenu_kind			; which icon (keeps hl and de)
	ld	a, (_os_size_menu_buf + 12)
	add	a, 9				; size = length + NL + 9
	ld	c, a
	ld	b, 0
	add	hl, bc
	ld	b, h
	ld	c, l				; bc = size in bytes
	call	osSizeMenu_format
	call	osSizeMenu_pad
	jr	osSizeMenu_selPaint
osSizeMenu_selFail:
	call	osSizeMenu_noArt
	ld	(_os_size_menu_icon), a
	ld	de, _os_size_menu_buf		; lookup failed: show "?" (visible, not a wrong size)
	ld	a, '?'
	ld	(de), a
	inc	de
	call	osSizeMenu_pad
osSizeMenu_selPaint:
	ld	a, (_os_size_menu_row)
	call	_asm_osMenu_row
	ld	a, (_os_size_menu_row)
	inc	a
	ld	(_os_size_menu_buf + 15), a
	ret

; -> a = row (0-8) whose "N:" label is drawn selected, carry set when none.
; Measured from a CEmu capture: the selected label is a black box from x = 0, y = 57 + 20 * row to
; 74 + 20 * row, with the (white) glyph starting at x = 2. An unselected label is white at x = 1.
; So ONE pixel at x = 1 decides it: black = selected. (The earlier tests used x = 2, which lands on
; a glyph stroke: the "5" has one at y = 139-144, which is why row 5 was never found.)
; 16 bpp VRAM: pixel (1, y) is at $D40000 + (y * 320 + 1) * 2; y = 66 -> $D4A502, row pitch $3200.
; NOTE (Apps menu): this geometry was measured on the PRGM EXEC page. Verify the Apps menu has
; the same first-row y, pitch and row count (re-capture in CEmu) before trusting row math there.
; Also verify the Apps-menu highlight really reads 0x0000 there: a themed (non-black) selection
; bar makes this test fail, which shows up as sizes that never appear on the Apps page.
osSizeMenu_hoverRow:
	ld	hl, $D4A502
	ld	bc, $3200
	ld	d, 0
osSizeMenu_hoverLoop:
	ld	a, (hl)
	inc	hl
	or	a, (hl)				; both bytes zero = black
	dec	hl
	jr	z, osSizeMenu_hoverFound
	add	hl, bc
	inc	d
	ld	a, d
	cp	a, 9
	jr	nz, osSizeMenu_hoverLoop
	scf
	ret
osSizeMenu_hoverFound:
	ld	a, d
	or	a, a				; carry clear
	ret


; Forget what was drawn, so that the next update draws it again. Keeps af.
osSizeMenu_noSel:
osSizeMenu_hideSlot:
	push	af
	ld	a, $FF
	ld	(_os_menu_sig), a
	pop	af
	ret


; DE -> end of the text: pad with spaces up to 14 characters, then the 0. (The built-in font's
; space is only ~2 px wide, so 8 characters did not cover the old text; buf + 15 is kept.)
osSizeMenu_pad:
	ld	hl, _os_size_menu_buf + 14
osSizeMenu_padLoop:
	or	a, a
	sbc	hl, de				; hl = end - de
	jr	z, osSizeMenu_padEnd
	jr	c, osSizeMenu_padEnd
	add	hl, de				; back to the end address
	ld	a, ' '
	ld	(de), a
	inc	de
	jr	osSizeMenu_padLoop
osSizeMenu_padEnd:
	xor	a, a
	ld	(de), a
	ret

; de -> the second length byte of the hovered program, hl = its data length: picks the icon
; from the first bytes, the same way the shell classifies programs (program_kind.h).
; 1 BASIC, 2 assembly, 3 C, 4 ICE.
osSizeMenu_kind:
	push	hl
	push	de
	ld	bc, 3
	or	a, a
	sbc	hl, bc
	ld	c, 1				; BASIC unless shown otherwise
	jr	c, osSizeMenu_kindDone
	inc	de
	ld	a, (de)
	inc	de
	cp	a, $BB
	jr	nz, osSizeMenu_kindExt
	ld	a, (de)
	and	a, $FE
	cp	a, $6C				; BB 6C / BB 6D: AsmPrgm
	jr	nz, osSizeMenu_kindDone
	ld	c, 2
	jr	osSizeMenu_kindDone
osSizeMenu_kindExt:
	cp	a, $EF
	jr	nz, osSizeMenu_kindDone
	ld	c, 2
	ld	a, (de)
	inc	de
	cp	a, $7B				; EF 7B: native
	jr	nz, osSizeMenu_kindDone
	ld	a, (de)
	or	a, a
	jr	nz, osSizeMenu_kindICE
	ld	c, 3				; EF 7B 00: made by the C toolchain
	jr	osSizeMenu_kindDone
osSizeMenu_kindICE:
	cp	a, $7F
	jr	nz, osSizeMenu_kindDone
	ld	c, 4
osSizeMenu_kindDone:
	ld	a, c
	ld	(_os_size_menu_icon), a
	pop	de
	pop	hl
	jp	osSizeMenu_art			; and its own icon, if it has one

; hl = data length, de -> the second length byte: points _os_size_menu_art at the program's
; icon, or at 0. Looks in the first 32 bytes, as the shell does (files.c read_program_icon):
; 01 10 10 then 256 color bytes (C and assembly programs), or  :DCS  newline quote then 256
; color digits (BASIC). Keeps hl and de.
osSizeMenu_art:
	push	hl
	push	de
	call	osSizeMenu_noArt
	inc	de				; de -> data
	ld	bc, 259
	or	a, a
	sbc	hl, bc				; hl = last offset an icon can start at
	jr	c, osSizeMenu_artDone
	ld	b, 32
osSizeMenu_artScan:
	ld	a, (de)
	cp	a, $01
	jr	nz, osSizeMenu_artDCS
	inc	de
	ld	a, (de)
	cp	a, 16
	jr	nz, osSizeMenu_artBack
	inc	de
	ld	a, (de)
	cp	a, 16
	jr	nz, osSizeMenu_artBack2
	inc	de
	ld	(_os_size_menu_art), de
	jr	osSizeMenu_artDone
osSizeMenu_artBack2:
	dec	de
osSizeMenu_artBack:
	dec	de
	jr	osSizeMenu_artNext
osSizeMenu_artDCS:
	cp	a, $3E				; ':'
	jr	nz, osSizeMenu_artNext
	push	de
	push	bc
	ld	hl, osSizeMenu_dcsLine
	ld	b, 6
osSizeMenu_artMatch:
	ld	a, (de)
	cp	a, (hl)
	jr	nz, osSizeMenu_artNoMatch
	inc	de
	inc	hl
	djnz	osSizeMenu_artMatch
	push	de				; the digits; a closing quote must follow them
	ld	hl, 256
	add	hl, de
	ld	a, (hl)
	pop	de
	cp	a, $2A
	jr	nz, osSizeMenu_artNoMatch
	ld	(_os_size_menu_art), de
	ld	a, 1
	ld	(_os_size_menu_art_dcs), a
	pop	bc
	pop	de
	jr	osSizeMenu_artDone
osSizeMenu_artNoMatch:
	pop	bc
	pop	de
osSizeMenu_artNext:
	inc	de
	djnz	osSizeMenu_artScan
osSizeMenu_artDone:
	pop	de
	pop	hl
	ret
osSizeMenu_dcsLine:
	db	$3E, $44, $43, $53, $3F, $2A	; : D C S newline quote

; hl -> a flash app's header: its icon is found through the offset at code + $12
osSizeMenu_appArt:
	push	hl
	push	de
	call	osSizeMenu_noArt
	ld	de, $100
	add	hl, de				; hl -> the app's code
	push	hl
	ld	de, $12
	add	hl, de
	ld	de, (hl)
	pop	hl
	add	hl, de				; hl -> 01 width height pixels
	ld	a, (hl)
	or	a, a				; apps made by CEdev: 00, jp past the icon, then it
	jr	nz, osSizeMenu_appArtPlain
	ld	de, 5
	add	hl, de
	ld	a, (hl)
osSizeMenu_appArtPlain:
	cp	a, $01
	jr	nz, osSizeMenu_appArtDone
	inc	hl
	ld	a, (hl)
	cp	a, 16
	jr	nz, osSizeMenu_appArtDone
	inc	hl
	ld	a, (hl)
	cp	a, 16
	jr	nz, osSizeMenu_appArtDone
	inc	hl
	ld	(_os_size_menu_art), hl
osSizeMenu_appArtDone:
	pop	de
	pop	hl
	ret

osSizeMenu_noArt:
	push	bc
	ld	bc, 0
	ld	(_os_size_menu_art), bc
	xor	a, a
	ld	(_os_size_menu_art_dcs), a
	pop	bc
	ret

osSizeMenu_format:
	xor	a, a
	ld	(_os_size_menu_begun), a
	ld	de, _os_size_menu_buf
	ld	a, b
	cp	a, 4
	jr	nc, osSizeMenu_kbPath
	cp	a, 3
	jr	nz, osSizeMenu_bytesPath
	ld	a, c
	cp	a, 232
	jr	nc, osSizeMenu_kbPath
osSizeMenu_bytesPath:
	push	de
	ld	l, 0
osSizeMenu_hLoop:
	ld	a, c
	sub	a, 100
	ld	e, a
	ld	a, b
	sbc	a, 0
	jr	c, osSizeMenu_hDone
	ld	c, e
	ld	b, a
	inc	l
	jr	osSizeMenu_hLoop
osSizeMenu_hDone:
	pop	de
	ld	b, 0
osSizeMenu_tLoop:
	ld	a, c
	sub	a, 10
	jr	c, osSizeMenu_tDone
	ld	c, a
	inc	b
	jr	osSizeMenu_tLoop
osSizeMenu_tDone:
	ld	a, l
	call	osSizeMenu_emit
	ld	a, b
	call	osSizeMenu_emit
	ld	a, c
	call	osSizeMenu_emit
	ld	a, (_os_size_menu_begun)
	or	a, a
	jr	nz, osSizeMenu_bytesEnd
	ld	a, '0'
	ld	(de), a
	inc	de
osSizeMenu_bytesEnd:
	ld	a, 'B'
	ld	(de), a
	inc	de
	xor	a, a
	ld	(de), a
	ret
osSizeMenu_kbPath:
	push	de
	ld	a, b
	and	a, 3
	ld	h, a
	ld	l, c
	ld	e, l
	ld	d, h
	add	hl, hl
	add	hl, hl
	add	hl, de
	ld	a, h
	srl	a
	ld	(_os_size_menu_tenth), a
	pop	de
	ld	a, b
	srl	a
	srl	a
	cp	a, 10
	jr	c, osSizeMenu_kbOne
	ld	c, a
	ld	b, '0' - 1
osSizeMenu_kbTens:
	inc	b
	ld	a, c
	sub	a, 10
	jr	c, osSizeMenu_kbTensDone
	ld	c, a
	jr	osSizeMenu_kbTens
osSizeMenu_kbTensDone:
	ld	a, b
	ld	(de), a
	inc	de
	ld	a, c
osSizeMenu_kbOne:
	add	a, '0'
	ld	(de), a
	inc	de
	ld	a, (_os_size_menu_tenth)
	or	a, a
	jr	z, osSizeMenu_kbUnit
	ld	a, '.'
	ld	(de), a
	inc	de
	ld	a, (_os_size_menu_tenth)
	add	a, '0'
	ld	(de), a
	inc	de
osSizeMenu_kbUnit:
	ld	a, 'K'
	ld	(de), a
	inc	de
	ld	a, 'B'
	ld	(de), a
	inc	de
	xor	a, a
	ld	(de), a
	ret
osSizeMenu_emit:
	or	a, a
	jr	nz, osSizeMenu_emitNz
	ld	a, (_os_size_menu_begun)
	or	a, a
	ret	z
	ld	a, '0'
	ld	(de), a
	inc	de
	ret
osSizeMenu_emitNz:
	add	a, '0'
	ld	(de), a
	inc	de
	ld	a, 1
	ld	(_os_size_menu_begun), a
	ret

osSizeMenu_drawText:
	ld	a, (_os_size_menu_row)
	ld	l, a
	ld	h, 20
	mlt	hl
	ld	de, 62
	add	hl, de
	ld	a, l
	ld	(ti.penRow), a
	ld	de, 152
	ld.sis	(ti.penCol & $FFFF), de
	ld	de, $0000
	ld.sis	(ti.drawFGColor & $FFFF), de
	ld	de, $FFFF
	ld.sis	(ti.drawBGColor & $FFFF), de
	ld	hl, _os_size_menu_buf
	jp	ti.VPutS
