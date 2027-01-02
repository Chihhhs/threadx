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

/* As in ports/risc-v64/gnu, except that a frame may return to user mode.  */
#include "txm_frame_restore.h"

    .section .text
    .align  2
    .global _tx_thread_context_restore
_tx_thread_context_restore:
    csrci   sstatus, TXM_SSTATUS_SIE
#ifdef TX_ENABLE_EXECUTION_CHANGE_NOTIFY
    call    _tx_execution_isr_exit
#endif

    la      t0, _tx_thread_system_state
    lw      t1, 0(t0)
    addi    t1, t1, -1
    sw      t1, 0(t0)
    bnez    t1, restore                 /* nested: the frame is on this stack */

    la      t0, _tx_thread_current_ptr
    ld      t1, 0(t0)
    beqz    t1, _tx_thread_schedule     /* the scheduler was waiting */
    la      t0, _tx_thread_preempt_disable
    lw      t2, 0(t0)
    bnez    t2, no_preempt
    la      t0, _tx_thread_execute_ptr
    ld      t2, 0(t0)
    bne     t1, t2, preempt

no_preempt:
    ld      sp, TXM_THREAD_STACK_PTR(t1)
restore:
    ld      t0, TXM_FRAME_SSTATUS(sp)
    srli    t0, t0, 13
    andi    t0, t0, 3
    beqz    t0, 1f                      /* FS was off: nothing was saved */
    TXM_LOAD_FP_SCRATCH
1:  TXM_RETURN_FROM_FRAME

preempt:
    /* Complete the frame with the registers that C preserves.  */
    ld      t0, TXM_THREAD_STACK_PTR(t1)
    li      t3, 1
    sd      t3, TXM_FRAME_TYPE(t0)
    .irp    r, 8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27
    fsd     f\r, (31+\r)*8(t0)
    .endr
    sd      s1, 11*8(t0)
    .irp    r, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    sd      s\r, (12-\r)*8(t0)
    .endr

    la      t0, _tx_timer_time_slice
    lw      t2, 0(t0)
    beqz    t2, 2f
    sw      t2, TXM_THREAD_TIME_SLICE(t1)
    sw      zero, 0(t0)
2:  la      t0, _tx_thread_current_ptr
    sd      zero, 0(t0)
    j       _tx_thread_schedule
