/* The menu plugin runs in free RAM, where atmOS's hook copies what follows the 13 byte header. */
SECTIONS {
    . = 0xD30100 - 13;
    .plugin : { KEEP(*(.header)) KEEP(*(.entry)) *(.text .text.*) *(.rodata .rodata.*) }
    /DISCARD/ : { *(.comment) *(.note*) }
}
ASSERT(SIZEOF(.plugin) - 13 <= 16384, "too big")
