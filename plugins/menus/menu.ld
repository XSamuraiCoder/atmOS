/* The menu plugin runs in saveSScreen, where atmOS's hook copies what follows the 13 byte header. */
SECTIONS {
    . = 0xD0EA1F - 13;
    .plugin : { KEEP(*(.header)) KEEP(*(.entry)) *(.text .text.*) *(.rodata .rodata.*) }
    /DISCARD/ : { *(.comment) *(.note*) }
}
ASSERT(SIZEOF(.plugin) - 13 <= 21945, "too big for saveSScreen")
