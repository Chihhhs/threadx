/***************************************************************************
 * Copyright (c) 2026-present Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/


/* U-Boot's booti and QEMU virt both start S-mode images 2 MiB into RAM.  */
OUTPUT_ARCH(riscv)
ENTRY(_start)

PHDRS
{
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = 0x80200000;
    _image_start = .;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) } :text
    .rodata : ALIGN(16) { *(.rodata .rodata.* .srodata .srodata.*) } :text
    . = ALIGN(0x1000);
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
    } :data
    _end = .;
    /* U-Boot keeps this much free, .bss and stack included.  */
    _image_size = _end - _image_start;
    /DISCARD/ : { *(.comment .note.* .eh_frame .eh_frame_hdr) }
}
