/* The place of the patch (the memory PATCH) comes from config/<title>/version.json, by framework/tools/module.py. */
SECTIONS
{
    .patch :
    {
        KEEP(*(.text.LeafMenuLoader))
        *(.text .text.* .rodata .rodata.*)
        . = ALIGN(4);
    } > PATCH
    .forbidden :
    {
        *(.data .data.* .bss .bss.* COMMON .init_array*)
    } > PATCH
    ASSERT(SIZEOF(.forbidden) == 0, "the patch has no memory for variables")
    /DISCARD/ :
    {
        *(.ARM.exidx* .ARM.extab* .comment .note* .eh_frame*)
    }
}
