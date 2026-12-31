; atmOS 2: what the hooks keep between their steps. They run while atmOS is closed, when its own
; variables' memory belongs to TI-OS: writing there corrupted the OS (programs started from
; TI-OS came back to atmOS). This is the LCD's cursor image, which TI-OS does not use.
.equ	_os_launch_flags, 0xE30800 + 0
.equ	_os_launch_kind, 0xE30800 + 1
.equ	_os_launch_return_os_flag, 0xE30800 + 2
.equ	_os_size_menu_flags, 0xE30800 + 3
.equ	_os_size_menu_row, 0xE30800 + 4
.equ	_os_size_menu_vat, 0xE30800 + 5
.equ	_os_size_menu_tenth, 0xE30800 + 8
.equ	_os_size_menu_begun, 0xE30800 + 9
.equ	_os_size_menu_buf, 0xE30800 + 10
.equ	_os_size_menu_icon, 0xE30800 + 26
.equ	_os_size_menu_art_dcs, 0xE30800 + 27
.equ	_os_size_menu_art, 0xE30800 + 28
.equ	_os_menu_op1, 0xE30800 + 31		; 11 bytes: the OS's OP1, kept while we walk
.equ	_os_menu_loop, 0xE30800 + 42
.equ	_os_menu_sig, 0xE30800 + 85		; 11 bytes: highlighted row, name and tab last drawn
.equ	_os_menu_stock, 0xE30800 + 53		; $A5: leave the TI-OS menus as they are (Settings)
.equ	_os_apps_op3, 0xE30800 + 54		; 11 bytes: the OS's OP3
.equ	_os_apps_cur, 0xE30800 + 65		; 9 bytes: app on this row (name, 0 ended)
.equ	_os_apps_best, 0xE30800 + 74		; 9 bytes: best neighbour so far
.equ	_os_apps_prev, 0xE30800 + 83		; 1: looking upwards
.equ	_os_menu_tab, 0xE30800 + 84
.equ	_os_menu_name, 0xE30800 + 96
.equ	_plugin_hooks, 0xE30800 + 112	; 4 x 9 bytes: hook plugins' variable names
.equ	_plugin_op1, 0xE30800 + 148		; 11 bytes: OP1, kept while hooks run
.equ	_menu_plugin, 0xE30800 + 160	; 9 bytes: the menu plugin's variable name
.equ	_menu_run, 0xD30100		; free RAM: where the menu plugin is linked to run
