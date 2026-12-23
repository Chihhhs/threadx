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

#include "tx_port.h"

    /* RISC-V boot image header (Linux Documentation/arch/riscv/boot-image-
       header.rst), which U-Boot's booti checks. The code must stay
       uncompressed: code0 is one 4-byte jump.  */
    .section .text.entry, "ax"
    .option push
    .option norvc
    .option norelax
    .global _start
_start:
    j       _entry
    .word   0
    .dword  0x200000                    /* load offset from the start of RAM */
    .dword  _image_size
    .dword  0                           /* flags: little endian */
    .word   2                           /* header version 0.2 */
    .word   0
    .dword  0
    .ascii  "RISCV\0\0\0"
    .ascii  "RSC\x05"
    .word   0

_entry:
    csrw    sie, zero
    csrci   sstatus, 2
    csrw    satp, zero
    sfence.vma
    csrw    sscratch, zero
    la      t0, early_trap
    csrw    stvec, t0

    mv      s0, a0                      /* hart id */
    mv      s1, a1                      /* FDT */

    la      sp, _sysstack_end
    la      t0, _bss_start
    la      t1, _bss_end
1:  bgeu    t0, t1, 2f
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       1b
2:
    mv      a0, s0
    mv      a1, s1
    call    board_init
    li      a0, 0
    li      a1, 0
    call    main
3:  wfi
    j       3b

    .align  2
early_trap:
    csrr    a0, scause
    csrr    a1, sepc
    csrr    a2, stval
    la      sp, _sysstack_end
    call    trap_fatal
    .option pop
