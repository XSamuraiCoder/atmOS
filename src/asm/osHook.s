;--------------------------------------
;
; atmOS - osHook.s
; The GetCSC hook: runs the hook plugins, keeps the clock in the status bar, and while the PRGM
; or Apps menu is up, runs the MENUS plugin if there is one. It copies the plugin into free RAM
; each time, at the address it was linked to run at (plugins/menus/menu.ld).
;
;--------------------------------------
	.assume	adl=1
	.include	"src/asm/include/equates.inc"
	.include	"src/asm/include/hook_vars.inc"
	.global	_asm_osSizeMenu_install
	.extern	_asm_plugin_hooks
	.extern	_asm_plugin_find
	.extern	_asm_osTheme_clock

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
	ld	a, $FF			; draw it all again next time
	ld	(_os_menu_sig), a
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
	jr	z, osSizeMenu_pass
	ld	a, (ti.menuCurrent)
	cp	a, ti.mProgramHome
	jr	z, osSizeMenu_menus
	cp	a, ti.mApps
	jr	nz, osSizeMenu_pass
osSizeMenu_menus:
	call	osSizeMenu_runPlugin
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

; keeps OP1, which the menus go by
osSizeMenu_runPlugin:
	ld	hl, ti.OP1
	ld	de, _plugin_op1
	ld	bc, 11
	ldir
	ld	hl, _menu_plugin
	ld	c, 'M'
	call	_asm_plugin_find		; hl -> its code, bc = bytes
	push	af
	push	hl
	push	bc
	ld	hl, _plugin_op1
	ld	de, ti.OP1
	ld	bc, 11
	ldir
	pop	bc
	pop	hl
	pop	af
	ret	c				; not installed
	; only if that RAM is free: above the OS's number stack and below its symbol table
	push	hl
	ld	hl, _menu_run
	ld	de, (ti.FPS)
	or	a, a
	sbc	hl, de
	jr	c, osSizeMenu_noRoom
	ld	hl, _menu_run
	add	hl, bc
	ex	de, hl				; de = its end
	ld	hl, (ti.OPS)
	or	a, a
	sbc	hl, de
	jr	c, osSizeMenu_noRoom
	pop	hl
	ld	de, _menu_run
	ldir
	ld	iy, ti.flags
	jp	_menu_run
osSizeMenu_noRoom:
	pop	hl
	ret
