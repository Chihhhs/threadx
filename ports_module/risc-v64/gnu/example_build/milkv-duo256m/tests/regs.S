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

/* Fill the registers with values that have all their upper bits in use, let
   something happen, and compare. On a mismatch the result is 1000 plus the
   number of the register, 32 and up for the floating point ones.  */
#include "tx_port.h"

#define VALUE(n)        (0x9e3779b97f4a0000 + (n) * 0x0001000100010001)

    .macro  SAVE_ALL
    addi    sp, sp, -256
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    sd      s\r, \r*8(sp)
    .endr
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    fsd     fs\r, (12+\r)*8(sp)
    .endr
    sd      ra, 24*8(sp)
    sd      gp, 25*8(sp)
    sd      tp, 26*8(sp)
    .endm

    .macro  LOAD_ALL
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    ld      s\r, \r*8(sp)
    .endr
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    fld     fs\r, (12+\r)*8(sp)
    .endr
    ld      ra, 24*8(sp)
    ld      gp, 25*8(sp)
    ld      tp, 26*8(sp)
    addi    sp, sp, 256
    .endm

    .macro  FILL_X list:vararg
    .irp    r, \list
    li      x\r, VALUE(\r)
    .endr
    .endm
    .macro  FILL_F list:vararg
    .irp    r, \list
    li      t0, VALUE(32 + \r)
    fmv.d.x f\r, t0
    .endr
    .endm
    /* s11 is free for the comparison, and t0 once it has been compared.  */
    .macro  CHECK_X list:vararg
    .irp    r, \list
    li      s11, VALUE(\r)
    bne     x\r, s11, 9f
    .endr
    .endm
    .macro  CHECK_F list:vararg
    .irp    r, \list
    li      s11, VALUE(32 + \r)
    fmv.x.d t0, f\r
    bne     t0, s11, 9f
    .endr
    .endm

    .text
    .align  2
    .global regs_request
regs_request:
    SAVE_ALL
    ld      t1, _txm_module_kernel_call_dispatcher
    FILL_F  8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27
    FILL_X  3, 4, 8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26
    mv      s11, sp
    beqz    a4, 1f
    mv      sp, a4
1:  mv      a5, sp
    sd      a5, 27*8(s11)
    jalr    t1
    ld      t1, 27*8(s11)
    mv      t2, sp
    mv      sp, s11
    bne     t1, t2, 9f
    bnez    a0, 9f
    CHECK_X 3, 4, 8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26
    CHECK_F 8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27
    li      a0, 0
    j       8f
9:  slli    a0, s11, 48                 /* the low half of VALUE(n) is n */
    srli    a0, a0, 48
    addi    a0, a0, 1000
8:  LOAD_ALL
    ret

    .global regs_spin
regs_spin:
    SAVE_ALL
    sd      a0, 27*8(sp)
    sd      a1, 28*8(sp)
    la      t0, spin_sp
    sd      sp, 0(t0)
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
    FILL_F  \r
    .endr
    ld      s11, 27*8(sp)
    ld      t0, 28*8(sp)
    beqz    t0, 1f
    mv      sp, t0
1:  FILL_X  1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 28, 29, 30, 31
2:  addi    s11, s11, -1
    bnez    s11, 2b
    CHECK_X 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 28, 29, 30, 31
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
    CHECK_F \r
    .endr
    ld      sp, spin_sp
    li      a0, 0
    j       8f
9:  ld      sp, spin_sp
    slli    a0, s11, 48                 /* the low half of VALUE(n) is n */
    srli    a0, a0, 48
    addi    a0, a0, 1000
8:  LOAD_ALL
    ret

    .bss
    .balign 8
spin_sp:
    .zero   8
