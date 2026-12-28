SECTIONS
{
    . = 0x08000000;
    .text : { *(.text) }
    . = 0x03000000;
    .fast_ram : AT(LOADADDR(.text) + SIZEOF(.text)) { *(.fast_ram) }
    . = 0x087b89a8;
    .tail : AT(LOADADDR(.fast_ram) + SIZEOF(.fast_ram)) { *(.tail) }
}
