/* The layout of ModuleLeafMenu before mkcro.py makes the .cro of it. Each segment has a range of addresses of its own;
   .text and .rodata lie where they are in the file. */
ENTRY(nnroControlObject_)

SECTIONS
{
    .text 0x180 :
    {
        *(.text .text.*)
        . = ALIGN(4);
    }
    .rodata ALIGN(0x1000) :
    {
        *(.rodata .rodata.*)
        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end = .;
    }
    .data 0x1000000 :
    {
        *(.data .data.*)
        . = ALIGN(8);
    }
    .bss 0x2000000 (NOLOAD) :
    {
        *(.bss .bss.* COMMON)
        . = ALIGN(8);
    }
    /DISCARD/ :
    {
        *(.ARM.exidx* .ARM.extab* .comment .note* .fini_array* .eh_frame*)
    }
}
