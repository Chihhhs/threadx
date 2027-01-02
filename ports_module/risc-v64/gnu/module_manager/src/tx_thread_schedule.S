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

/* As in ports/risc-v64/gnu, with a change of address space when the next
   thread belongs to another module or to the resident.  */
#include "txm_frame_restore.h"

    .section .text
    .align  2
    .global _tx_thread_schedule
_tx_thread_schedule:
    csrsi   sstatus, TXM_SSTATUS_SIE
    la      t0, _tx_thread_execute_ptr
1:  ld      t1, 0(t0)
#ifdef TX_USE_WFI_IDLE
    bnez    t1, 2f
    wfi
    j       1b
2:
#else
    beqz    t1, 1b
#endif
    csrci   sstatus, TXM_SSTATUS_SIE

    /* An interrupt may have changed it since.  */
    ld      t1, 0(t0)
    beqz    t1, _tx_thread_schedule

    la      t0, _tx_thread_current_ptr
    sd      t1, 0(t0)
    lw      t2, TXM_THREAD_RUN_COUNT(t1)
    lw      t3, TXM_THREAD_TIME_SLICE(t1)
    addi    t2, t2, 1
    sw      t2, TXM_THREAD_RUN_COUNT(t1)
    la      t2, _tx_timer_time_slice
    ld      sp, TXM_THREAD_STACK_PTR(t1)
    sw      t3, 0(t2)
#ifdef TX_ENABLE_EXECUTION_CHANGE_NOTIFY
    call    _tx_execution_thread_enter
    la      t0, _tx_thread_current_ptr
    ld      t1, 0(t0)
#endif

    /* Kernel stacks are mapped alike everywhere, so sp stays valid.  */
    ld      t2, TXM_THREAD_SATP(t1)
    bnez    t2, 3f
    ld      t2, _txm_module_manager_resident_satp
3:  csrr    t3, satp
    beq     t2, t3, 4f
    csrw    satp, t2
    lw      t3, _txm_module_manager_asid_enabled
    bnez    t3, 4f
    sfence.vma
4:
    ld      t2, TXM_FRAME_TYPE(sp)
    beqz    t2, solicited

    ld      t0, TXM_FRAME_SSTATUS(sp)
    srli    t0, t0, 13
    andi    t0, t0, 3
    beqz    t0, 5f
    TXM_LOAD_FP_SCRATCH
    TXM_LOAD_FP_SAVED
5:  ld      s1, 11*8(sp)
    .irp    r, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    ld      s\r, (12-\r)*8(sp)
    .endr
    TXM_RETURN_FROM_FRAME

solicited:
    /* What _tx_thread_system_return saved. Its sstatus has SUM when a module's
       request suspended.  */
    .irp    r, 8, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27
    .if     \r < 10
    fld     f\r, (15+\r-8)*8(sp)
    .else
    fld     f\r, (17+\r-18)*8(sp)
    .endif
    .endr
    ld      t0, 27*8(sp)
    csrw    fcsr, t0
    ld      ra, 13*8(sp)
    .irp    r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    ld      s\r, (12-\r)*8(sp)
    .endr
#ifdef TM_TRACE
    la      t0, tm_trace_resume_stamp   /* this return or switch ends here */
    ld      t0, 0(t0)
    csrr    t2, cycle
    sd      t2, 0(t0)
#endif
    ld      t0, 14*8(sp)
    addi    sp, sp, TX_RISCV_SOL_FRAME_SIZE
    csrw    sstatus, t0                 /* may enable interrupts */
    ret
