; app.s - installer support routines (eZ80, ADL)
	;
	;   os_FindAppStart   - OS jump-table wrapper (address depends on the OS version;
	;                       port_setup must have accepted the OS)
	;   find_last_app     - scans application headers to the end of the last app
	;   fix_relocations   - applies the app's relocation table at its flash address
	;   confirm_delete_vars - on-screen Yes/No prompt
	;   delete_var        - delete an archived or RAM variable by name + type

	.assume	adl=1
	.section	.text

	; Data-section base for CE toolchain Flash Apps. Official app_tools uses
	; $d1787c (not 0x0D0000). Wrong base → broken data relocs → reset on launch.
	.equ	APP_DATA_BASE, 0xD1787C

	.global	_os_FindAppStart
	.equ	_os_FindAppStart, 0x21100

	.global _find_last_app
_find_last_app:
	ld	hl,$3b0000		; applications start here
.L.find:
	push	hl
	call	$22044			; locates start of next application header
	pop	de
	jr	nz,.L.find
	ex	de,hl
	ret

	.global _fix_relocations
_fix_relocations:
	push	ix
	ld	ix,0
	add	ix,sp
	ld	hl,(ix+6)

	push	hl
	ld	de,$112
	add	hl,de
	ld	hl,(hl)			; hl = code offset
	ld	de,$100
	add	hl,de
	pop	de
	add	hl,de
	ex	de,hl			; de = code section start

	ld	bc,$12a
	add	hl,bc			; hl = relocation table start
.L.relocate:
	or	a,a
	sbc	hl,de
	add	hl,de
	jr	z,.L.endrelocate

	ld	ix,(hl)
	add	ix,de			; location to overwrite
	inc	hl
	inc	hl
	inc	hl			; hl points to value | base
	push	hl
	push	de
	ld	hl,(hl)

	ld	bc,$800000		; check if data or code relative
	or	a,a
	sbc	hl,bc
	add	hl,bc
	jr	c,.L.coderelative
	ld	de,APP_DATA_BASE - $800000
.L.coderelative:
	add	hl,de
	lea	de,ix + 0
	ld	($d02655),hl		; use tempFreeArc since it is spare ram
	ld	hl,$d02655
	ld	bc,3
	ld	iy,$d00080
	call	_port_unlock
	call	$02e0
	call	_port_lock
	pop	de
	pop	hl
	inc	hl
	inc	hl
	inc	hl
	jr	.L.relocate
.L.endrelocate:
	xor	a,a
	pop	ix
	ret

	.global _confirm_delete_vars
	.type _confirm_delete_vars, @function

	.equ	ti.flags, 0xD00080
	.equ	ti.curRow, 0xD00595
	.equ	ti.curCol, 0xD00596
	.equ	ti.textInverse, 3
	.equ	ti.textFlags, 5
	.equ	ti.ClearRect, 0x021218
	.equ	ti.PutS, 0x0207C0
	.equ	ti.GetCSC, 0x02014C
	.equ	ti.skRight, 0x03
	.equ	ti.skLeft, 0x02
	.equ	ti.skClear, 0x0F
	.equ	ti.skEnter, 0x09

_confirm_delete_vars:
	ld	iy, ti.flags
	ld	a, 4
	ld	(ti.curRow), a
	res	ti.textInverse, (iy + ti.textFlags)
.L.update_display:
	ld	hl, 72
	ld	de, 253
	ld	b, 117
	ld	c, 134
	call	ti.ClearRect
	ld	hl, 6
	ld.sis	(ti.curCol & $FFFF), hl
	ld	hl, .L.option_yes
	call	ti.PutS
	ld	hl, 16
	ld.sis	(ti.curCol & $FFFF), hl
	ld	a, (iy + ti.textFlags)
	xor	a, 8
	ld	(iy + ti.textFlags), a
	ld	hl, .L.option_no
	call	ti.PutS
.L.get_key:
	call	ti.GetCSC
	cp	a, ti.skRight
	jr	z, .L.update_display
	cp	a, ti.skLeft
	jr	z, .L.update_display
	cp	a, ti.skClear
	jr	z, .L.exit
	cp	a, ti.skEnter
	jr	nz, .L.get_key
	bit	ti.textInverse, (iy + ti.textFlags)
	res	ti.textInverse, (iy + ti.textFlags)
	ld	a, 1
	ret	z
.L.exit:
	res	ti.textInverse, (iy + ti.textFlags)
	xor	a, a
	ret
.L.option_yes:
	db	" Yes ", 0
.L.option_no:
	db	" No ", 0

	.global _delete_var
	.type _delete_var, @function

	.equ	ti.Mov9ToOP1, 0x020320
	.equ	ti.ChkFindSym, 0x02050C
	.equ	ti.DelVarArc, 0x021434
	.equ	ti.OP1, 0xD005F8

_delete_var:
	ld	iy, ti.flags
	pop	de
	pop	hl
	pop	bc
	push	bc
	push	hl
	push	de
	ld	a, c
	dec	hl
	push	af
	call	ti.Mov9ToOP1
	pop	af
	ld	(ti.OP1), a
	call	ti.ChkFindSym
	ret	c
	jp	ti.DelVarArc

	; ---- leaving into the new app ----
	; void open_app(void *app) - does not return. The app is started directly, as Cesium and
	; atmOS's own launcher do (TI-OS will not open an unsigned app asked for by name). The
	; installer's program has to be out of RAM first, so this runs from a copy in the LCD
	; cursor's memory.
	.equ	STUB, 0xE30800 + 512

	.global _open_app
	.type _open_app, @function
_open_app:
	pop	de
	pop	bc			; the app's header
	push	bc
	ld	hl,.L.stub
	ld	de,STUB
	ld	bc,.L.stub_end - .L.stub
	ldir
	pop	bc
	jp	STUB

.L.stub:				; position independent: absolute addresses only
	di
	ld	sp,(0xD007FA)		; ti.onSP
	push	bc
	ld	de,(0xD0118C)		; ti.asm_prgm_size
	ld	hl,0xD1A881		; ti.userMem
	call	0x020590		; ti.DelMem: the installer itself
	or	a,a
	sbc	hl,hl
	ld	(0xD0118C),hl
	ld	(0xD0058D),a		; ti.kbdGetKy
	ld	(0xD00824),a		; ti.menuCurrent
	ld	iy,0xD00080		; ti.flags
	res	4,(iy + 0x09)		; ti.onInterrupt
	set	0,(iy + 0x03)		; ti.graphDraw
	call	0x021DC4		; ti.ReloadAppEntryVecs
	call	0x021148		; ti.AppSetup
	set	4,(iy + 0x28)		; ti.appRunning
	set	6,(iy + 0x28)
	res	0,(iy + 0x2C)
	set	0,(iy + 0x28)		; ti.appAllowContext
	ld	hl,0xD1787C		; the app's data: zeros, then what it starts with
	ld	bc,0xFFF
	call	0x0210DC		; ti.MemClear
	pop	hl
	ld	sp,(0xD007FA)
	push	hl
	call	0x02103C		; ti.ResetStacks
	pop	hl
	ld	de,0x100
	add	hl,de
	push	hl			; the code's base
	ex	de,hl
	ld	hl,0x18
	add	hl,de
	ld	hl,(hl)			; length of the initialised data
	add	hl,de
	or	a,a
	sbc	hl,de
	jr	z,.L.no_data
	push	hl
	pop	bc
	ld	hl,0x15
	add	hl,de
	ld	hl,(hl)
	add	hl,de
	ld	de,0xD1787C
	ldir
.L.no_data:
	pop	de
	ld	hl,0x1B
	add	hl,de
	ld	hl,(hl)
	add	hl,de
	ld	de,0x020160		; ti.JForceCmdNoChar, should the app return
	push	de
	ei
	jp	(hl)
.L.stub_end:

	; ---- replacing an installed app (after TIpy-asm's installlib.asm, which follows Cesium) ----
	; Apps are found by walking FindAppUp, as the APPS menu does. A deleted app stays in flash
	; until the archive is garbage collected, and os_FindAppStart still finds it; FindAppUp
	; does not. delete_app deletes the app at the address FindAppUp returns and sets the flag
	; that makes the OS garbage collect (defragment) the archive when the installer exits.

	.equ	ti.FindAppUp, 0x0210F4
	.equ	ti.DeleteApp, 0x02126C
	.equ	ti.ZeroOP3, 0x02038C
	.equ	ti.OP3ToOP1, 0x0202D0
	.equ	ti.OP1ToOP3, 0x0202AC
	.equ	ti.OP3, 0xD0060E
	.equ	ti.AppObj, 0x14

	; void *find_app(const char *name) - the installed (not deleted) app's address, or NULL
	.global _find_app
	.type _find_app, @function
_find_app:
	pop	de
	ex	(sp),hl
	push	de
	call	.L.find_app
	ld	hl,0
	ret	c
	ex	de,hl
	ret

	; bool delete_app(const char *name) - true when the app was found and deleted
	.global _delete_app
	.type _delete_app, @function
_delete_app:
	pop	de
	ex	(sp),hl
	push	de
	call	.L.find_app
	ld	a,0
	ret	c
	push	ix
	ex	de,hl			; the app's address, as Cesium passes it
	call	ti.DeleteApp
	pop	ix
	ld	iy,ti.flags
	set	3,(iy + $25)		; garbage collect the archive on exit
	ld	a,1
	ret

	; hl = name (zero-terminated, up to 8 chars). Carry set = not installed; otherwise
	; carry clear and de = the app's address from FindAppUp.
.L.find_app:
	ld	(.L.find_name),hl
	push	ix
	call	ti.ZeroOP3
	ld	a,ti.AppObj
	ld	(ti.OP3),a
.L.find_next:
	call	ti.OP3ToOP1
	call	ti.FindAppUp
	push	hl
	push	de
	call	ti.OP1ToOP3
	pop	de
	pop	hl
	jr	c,.L.find_done		; no more apps
	ld	hl,(.L.find_name)
	ld	ix,ti.OP1 + 1
	ld	b,8
.L.find_cmp:
	ld	a,(hl)
	cp	a,(ix)
	jr	z,.L.find_same
	or	a,a			; our name ended where OP1 has another char:
	jr	nz,.L.find_next		; a match only if OP1 pads with spaces
	ld	a,(ix)
	cp	a,' '
	jr	nz,.L.find_next
	jr	.L.find_found
.L.find_same:
	or	a,a
	jr	z,.L.find_found		; both names ended together
	inc	hl
	inc	ix
	djnz	.L.find_cmp
.L.find_found:
	or	a,a			; carry clear: found
.L.find_done:
	pop	ix
	ld	iy,ti.flags
	ret

	.section	.data
.L.find_name:
	db	0,0,0
