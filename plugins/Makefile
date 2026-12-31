# The plugins: apps/, themes/ and fonts/ become ../bin/plugins/NAME.8xv
CEDEV := $(shell cedev-config --prefix)
TOOLS := $(CEDEV)/binutils/bin/z80-none-elf-
OUT := ../bin/plugins
OBJ := ../obj/plugins
# what TI-OS does (os_Eval), arithmetic and strings; the CE libraries are not to be had
LIBS := $(addprefix $(CEDEV)/lib/,crt/libcrt.a ce/libce.a softfloat/libsoftfloat.a libc/libc_os.a libc/libc.a)
CFLAGS := -S -Oz -Wall -Wextra -nostdinc -isystem $(CEDEV)/include -I../src -D__TICE__=1 \
          -fno-autolink -fno-addrsig -ffunction-sections -fdata-sections -mllvm -z80-gas-style

vpath %.c apps
vpath %.s themes menus

all: $(addprefix $(OUT)/,CALC.8xv MENUS.8xv SUNSET.8xv OCEAN.8xv FOREST.8xv \
     SANSERIF.8xv FREDOKA.8xv GROTESK.8xv BUNGEE.8xv)

$(OUT)/CALC.8xv: $(OBJ)/calc.bin
$(OUT)/MENUS.8xv: $(OBJ)/menus.bin

# the TI-OS menus: linked to run where atmOS's hook copies it
MENU_OBJS := $(addprefix $(OBJ)/,menus.o rows.o draw.o header.o)
$(OBJ)/menus.o $(OBJ)/rows.o $(OBJ)/draw.o $(OBJ)/header.o: $(OBJ)/%.o: menus/%.s ../src/asm/include/hook_vars.inc menus/art.inc
	@mkdir -p $(OBJ)
	$(TOOLS)as -march=ez80+full -I .. -I menus $< -o $@
$(OBJ)/menus.bin: $(MENU_OBJS) menus/menu.ld
	$(TOOLS)ld -T menus/menu.ld $(MENU_OBJS) -o $(OBJ)/menus.elf
	$(TOOLS)objcopy -O binary $(OBJ)/menus.elf $@
$(OUT)/SUNSET.8xv: $(OBJ)/sunset.bin
$(OUT)/OCEAN.8xv: $(OBJ)/ocean.bin
$(OUT)/FOREST.8xv: $(OBJ)/forest.bin
# Fonts are kept built, so that making needs no cefont. "make fonts" remakes them.
$(OUT)/SANSERIF.8xv $(OUT)/FREDOKA.8xv $(OUT)/GROTESK.8xv $(OUT)/BUNGEE.8xv: $(OUT)/%.8xv: fonts/%.8xv
	@mkdir -p $(OUT)
	cp $< $@

fonts:
	../build/make_fonts.py

$(OUT)/%.8xv:
	@mkdir -p $(OUT)
	$(CEDEV)/bin/convbin -r -j bin -k 8xv -i $< -o $@ -n $*

$(OBJ)/%.bin: $(OBJ)/%.o plugin.ld
	$(TOOLS)ld -T plugin.ld $< --start-group $(LIBS) --end-group -o $(OBJ)/$*.elf
	$(TOOLS)objcopy -O binary $(OBJ)/$*.elf $@

$(OBJ)/%.o: %.s
	@mkdir -p $(OBJ)
	$(TOOLS)as -march=ez80+full $< -o $@

$(OBJ)/%.o: %.c ../src/atmos_plugin.h
	@mkdir -p $(OBJ)
	$(CEDEV)/bin/ez80-clang $(CFLAGS) $< -o $(OBJ)/$*.s
	$(TOOLS)as -march=ez80+full $(OBJ)/$*.s -o $@
