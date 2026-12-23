/***************************************************************************
 * Copyright (c) 2026-present Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

/* The plain port's link.ld with page-aligned parts, one per permission.  */
OUTPUT_ARCH(riscv)
ENTRY(_start)

PHDRS
{
    text PT_LOAD FLAGS(5);
    rodata PT_LOAD FLAGS(4);
    data PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = 0x80200000;
    _image_start = .;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) . = ALIGN(0x1000); } :text
    .txm_user_entry : { _user_entry_start = .; KEEP(*(.txm_user_entry)) _user_entry_end = .; } :text
    ASSERT(SIZEOF(.txm_user_entry) == 0x1000, "user entry")
    _rodata_start = .;
    .rodata : { *(.rodata .rodata.* .srodata .srodata.*) . = ALIGN(0x1000); } :rodata
    _data_start = .;
    .data : { *(.data .data.*) . = ALIGN(16); *(.sdata .sdata.*) . = ALIGN(16); } :data
    .bss (NOLOAD) : ALIGN(16)
    {
        _bss_start = .;
        *(.sbss .sbss.* .bss .bss.* COMMON)
        . = ALIGN(16);
        _bss_end = .;
    } :data
    .stack (NOLOAD) : ALIGN(16)
    {
        . += 0x4000;
        _sysstack_end = .;
        . = ALIGN(0x1000);
    } :data
    _end = .;
    _image_size = _end - _image_start;
    ASSERT(_end <= 0x84000000, "the image reaches the module windows")
    /DISCARD/ : { *(.comment .note.* .eh_frame .eh_frame_hdr) }
}
