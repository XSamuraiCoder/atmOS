/* A plugin is one flat binary. The code after the 13 byte header lands at PLUGIN_BASE, where atmOS
 * loads an app's. Variables are inside it, so they start afresh each time. */
SECTIONS {
    . = 0xD30100 - 13;
    .plugin : { KEEP(*(.header)) KEEP(*(.entry)) *(.text .text.*) *(.rodata .rodata.*)
                *(.data .data.*) *(.bss .bss.* COMMON) }
    /DISCARD/ : { *(.comment) *(.note*) }
}
