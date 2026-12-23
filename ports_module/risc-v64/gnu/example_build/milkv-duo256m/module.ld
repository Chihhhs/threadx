/***************************************************************************
 * Copyright (c) 2026-present Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

/* A module in window MODULE_SLOT (give it with --defsym). txm_module_port.h
   describes the parts; the linked address is the physical one.  */
OUTPUT_ARCH(riscv)
ENTRY(__txm_module_preamble)

MODULE_BASE = 0x84000000 + MODULE_SLOT * 0x200000;      /* TXM_MODULES_START */
__txm_start_stop_stack_size = 0x2000;
__txm_callback_stack_size = 0x1000;

PHDRS
{
    text PT_LOAD FLAGS(5);
    rodata PT_LOAD FLAGS(4);
    data PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = MODULE_BASE;
    .text : { KEEP(*(.txm_module_preamble)) *(.text .text.*) . = ALIGN(0x1000); } :text
    __txm_text_size = . - MODULE_BASE;

    .rodata : { *(.rodata .rodata.* .srodata .srodata.*) . = ALIGN(16); } :rodata
    __txm_data_load = .;
    __txm_code_size = . + SIZEOF(.data) - MODULE_BASE;

    . = ALIGN(MODULE_BASE + __txm_code_size, 0x1000) + 0x1000;
    __txm_data_offset = . - MODULE_BASE;
    .data : AT(__txm_data_load)
    {
        __txm_data_start = .;
        *(.data .data.* .sdata .sdata.*)
        . = ALIGN(16);
        __txm_data_end = .;
    } :data
    .bss (NOLOAD) :
    {
        *(.sbss .sbss.* .bss .bss.* COMMON)
        . = ALIGN(16);
        /* The module manager refuses a module without data.  */
        . += 16;
        __txm_bss_end = .;
    } :data
    __txm_data_size = . - MODULE_BASE - __txm_data_offset;

    . = ALIGN(0x1000) + 0x1000;
    __txm_start_stop_stack_offset = . - MODULE_BASE;
    . = . + __txm_start_stop_stack_size + 0x1000;
    __txm_callback_stack_offset = . - MODULE_BASE;
    . = . + __txm_callback_stack_size + 0x1000;
    ASSERT(. - MODULE_BASE <= 0x200000, "the module does not fit its window")

    /DISCARD/ : { *(.comment .note.* .eh_frame .eh_frame_hdr) }
}
