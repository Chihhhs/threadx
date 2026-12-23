/***************************************************************************
 * Copyright (c) 2026-present Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

// Portions of this file were generated with AI assistance.

/* The words that the module manager reads (TXM_MODULE_PREAMBLE). Functions are
   offsets from the start of the module. module.ld provides the sizes.  */
    .section .txm_module_preamble, "a"
    .balign 4096
    .global __txm_module_preamble
__txm_module_preamble:
    .word   0x4D4F4455                          /* module ID */
    .word   6                                   /* major version */
    .word   1                                   /* minor version */
    .word   32                                  /* preamble size in words */
    .word   0x54584D01                          /* application module ID */
    .word   0x02000003                          /* GNU, memory protection, user mode */
    .word   _txm_module_thread_shell_entry - __txm_module_preamble
    .word   txm_module_start - __txm_module_preamble
    .word   0                                   /* no stop thread */
    .word   0                                   /* start/stop priority */
    .word   __txm_start_stop_stack_size
    .word   _txm_module_callback_request_thread_entry - __txm_module_preamble
    .word   0                                   /* callback priority */
    .word   __txm_callback_stack_size
    .word   __txm_code_size
    .word   __txm_data_size
    .word   __txm_text_size                     /* the port's words, see txm_module_port.h */
    .word   __txm_data_offset
    .word   __txm_start_stop_stack_offset
    .word   __txm_callback_stack_offset
    .rept   12
    .word   0
    .endr
