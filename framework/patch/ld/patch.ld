/* The places of the patch (the memories PATCH and PATCH_DATA) come from config/<title>/version.json, by framework/tools/module.py. */
SECTIONS
{
    .patch :
    {
        KEEP(*(.text.LeafMenuLoader))
        *(.text .text.*)
        . = ALIGN(4);
    } > PATCH
    .patch_data :
    {
        *(.rodata .rodata.*)
        . = ALIGN(4);
    } > PATCH_DATA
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
