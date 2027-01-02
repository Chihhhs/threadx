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

/* The way out of a trap that context_restore and schedule share.  */
#ifndef TXM_FRAME_RESTORE_H
#define TXM_FRAME_RESTORE_H

#include "tx_port.h"

    /* Floating point registers that a C function may change.  */
    .macro  TXM_LOAD_FP_SCRATCH
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 13, 14, 15, 16, 17, 28, 29, 30, 31
    fld     f\r, (31+\r)*8(sp)
    .endr
    ld      t0, TXM_FRAME_FCSR(sp)
    csrw    fcsr, t0
    .endm

    .macro  TXM_LOAD_FP_SAVED
    .irp    r, 8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27
    fld     f\r, (31+\r)*8(sp)
    .endr
    .endm

    /* Return through the frame at sp, with every register but the saved ones.
       The saved sstatus decides the mode and carries SUM of a thread that was
       interrupted inside a request; SIE is 0 in it. Interrupts are disabled and
       sscratch is 0.  */
    .macro  TXM_RETURN_FROM_FRAME
    ld      t0, TXM_FRAME_SEPC(sp)
    csrw    sepc, t0
    ld      t1, TXM_FRAME_SSTATUS(sp)
    li      t0, 0x6000                  /* the registers were just loaded: FS = Dirty */
    or      t0, t0, t1
    csrw    sstatus, t0
#ifdef TM_TRACE
    la      t0, tm_trace_resume_stamp   /* this return or switch ends here */
    ld      t0, 0(t0)
    csrr    t2, cycle
    sd      t2, 0(t0)
#endif
    ld      ra, TXM_FRAME_RA(sp)
    ld      s0, TXM_FRAME_S0(sp)
    ld      t6, 13*8(sp)
    ld      t5, 14*8(sp)
    ld      t4, 15*8(sp)
    ld      t3, 16*8(sp)
    ld      t2, 17*8(sp)
    ld      a7, 20*8(sp)
    ld      a6, 21*8(sp)
    ld      a5, 22*8(sp)
    ld      a4, 23*8(sp)
    ld      a3, 24*8(sp)
    ld      a2, 25*8(sp)
    ld      a1, TXM_FRAME_A1(sp)
    ld      a0, TXM_FRAME_A0(sp)
    andi    t1, t1, TXM_SSTATUS_SPP
    beqz    t1, 9f
    ld      t1, TXM_FRAME_T1(sp)
    ld      t0, TXM_FRAME_T0(sp)
    addi    sp, sp, TXM_FRAME_SIZE
    sret
9:  /* To user mode: the frame is the only thing on the kernel stack, whose top
       goes back to sscratch.  */
    addi    t0, sp, TXM_FRAME_SIZE
    csrw    sscratch, t0
    ld      gp, TXM_FRAME_GP(sp)
    ld      tp, TXM_FRAME_TP(sp)
    ld      t1, TXM_FRAME_T1(sp)
    ld      t0, TXM_FRAME_T0(sp)
    ld      sp, TXM_FRAME_USER_SP(sp)
    sret
    .endm

#endif
