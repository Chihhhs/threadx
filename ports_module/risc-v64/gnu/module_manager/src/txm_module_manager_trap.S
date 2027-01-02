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

/* stvec, and the way of a module's request into the kernel and back.

   sscratch is 0 in S-mode; in user mode it is the top of the thread's kernel
   stack, which is empty then.  */
#include "tx_port.h"

    .section .text
    .align  2
    .global _txm_module_manager_trap_entry
_txm_module_manager_trap_entry:
    csrrw   sp, sscratch, sp
    bnez    sp, from_user
    csrrw   sp, sscratch, sp
    addi    sp, sp, -TXM_FRAME_SIZE
    sd      ra, TXM_FRAME_RA(sp)
#if defined(TX_TRAP_STAMP) || defined(TM_TRACE)
    /* t1 of the metric fixtures, as in the plain port's board support.  */
    sd      t0, TXM_FRAME_T0(sp)        /* where the context save puts it too */
    csrr    t0, cycle
    la      ra, trap_entry_cycle
    sd      t0, 0(ra)
    ld      t0, TXM_FRAME_T0(sp)
#endif
save:
    call    _tx_thread_context_save     /* returns on the system stack */
    csrr    a0, scause
    csrr    a1, sepc
    csrr    a2, stval
    call    trap_handler
    j       _tx_thread_context_restore

from_user:
    addi    sp, sp, -TXM_FRAME_SIZE
    sd      t0, TXM_FRAME_T0(sp)
#if defined(TX_TRAP_STAMP) || defined(TM_TRACE)
    csrr    t0, cycle
#endif
    sd      t1, TXM_FRAME_T1(sp)
#ifdef TM_TRACE
    la      t1, trap_entry_cycle        /* of a request, too */
    sd      t0, 0(t1)
#elif defined(TX_TRAP_STAMP)
    csrr    t1, scause                  /* a request leaves the stamp alone */
    bgez    t1, 1f
    la      t1, trap_entry_cycle
    sd      t0, 0(t1)
1:
#endif
    csrr    t0, scause
    bgez    t0, user_exception

    sd      ra, TXM_FRAME_RA(sp)
    sd      gp, TXM_FRAME_GP(sp)
    sd      tp, TXM_FRAME_TP(sp)
    csrrw   t0, sscratch, zero
    sd      t0, TXM_FRAME_USER_SP(sp)
    ld      t0, TXM_FRAME_T0(sp)        /* context_save stores them again */
    ld      t1, TXM_FRAME_T1(sp)
    j       save

user_exception:
    addi    sp, sp, TXM_FRAME_SIZE
    li      t1, 8                       /* environment call from U-mode */
    bne     t0, t1, fault
    li      t1, TXM_ECALL_ENTER
    bne     a7, t1, fault

    /* A request. It runs as an ordinary piece of the calling thread, so it can
       be interrupted and can suspend. t0 to t6 are the caller's to lose.  */
    la      t0, _tx_thread_current_ptr
    ld      t0, 0(t0)
    csrr    t1, sepc
    addi    t1, t1, 4
    sd      t1, TXM_THREAD_USER_PC(t0)
    csrrw   t1, sscratch, zero
    sd      t1, TXM_THREAD_USER_SP(t0)
    csrr    t1, sstatus
    sd      t1, TXM_THREAD_USER_SSTATUS(t0)
    /* A frame of an interrupt in S-mode does not hold gp and tp, and the next
       thread may change them: save them before the sret enables interrupts.  */
    addi    sp, sp, -32
    sd      ra, 0(sp)
    sd      gp, 8(sp)
    sd      tp, 16(sp)
#ifdef TM_TRACE
    /* Before an interrupt can come, whose record has to follow.  */
    addi    sp, sp, -32
    sd      a0, 0(sp)
    sd      a1, 8(sp)
    sd      a2, 16(sp)
    sd      a3, 24(sp)
    call    tm_trace_request_enter
    ld      a0, 0(sp)
    ld      a1, 8(sp)
    ld      a2, 16(sp)
    ld      a3, 24(sp)
    addi    sp, sp, 32
#endif
    li      t0, TXM_SSTATUS_SPP | TXM_SSTATUS_SPIE | TXM_SSTATUS_SUM
    csrs    sstatus, t0
    la      t0, request
    csrw    sepc, t0
    sret

request:
    call    _txm_module_manager_kernel_dispatch     /* a0 to a3 are the caller's */
    csrci   sstatus, TXM_SSTATUS_SIE
#ifdef TM_TRACE
    sd      a0, 24(sp)
    call    tm_trace_request_exit
    ld      a0, 24(sp)
#endif
    ld      ra, 0(sp)
    ld      gp, 8(sp)
    ld      tp, 16(sp)
    addi    sp, sp, 32
    la      t0, _tx_thread_current_ptr
    ld      t0, 0(t0)
    ld      t1, TXM_THREAD_USER_PC(t0)
    csrw    sepc, t1
    ld      t1, TXM_THREAD_USER_SSTATUS(t0)         /* SPP, SUM and SIE are 0 */
    li      t2, TXM_SSTATUS_SPIE | 0x6000           /* FS = Dirty */
    or      t1, t1, t2
    csrw    sstatus, t1
    csrw    sscratch, sp
#ifdef TM_TRACE
    la      t1, tm_trace_resume_stamp   /* the request ends here */
    ld      t1, 0(t1)
    csrr    t2, cycle
    sd      t2, 0(t1)
#endif
    ld      sp, TXM_THREAD_USER_SP(t0)
    sret

fault:
    /* The thread will not run again: its registers are given up. The handler
       has to be a part of the thread because it terminates it.  */
    csrr    a0, scause
    csrr    a1, sepc
    csrr    a2, stval
    csrrw   a3, sscratch, zero
    li      t0, TXM_SSTATUS_SPP | TXM_SSTATUS_SPIE
    csrs    sstatus, t0
    la      t0, _txm_module_manager_memory_fault_handler
    csrw    sepc, t0
    sret

    /* The only page that every module can execute besides its own text:
       ALIGN_TYPE _txm_module_manager_user_mode_entry(ULONG, ALIGN_TYPE, ALIGN_TYPE, ALIGN_TYPE)  */
    .section .txm_user_entry, "ax"
    .balign 4096
    .global _txm_module_manager_user_mode_entry
_txm_module_manager_user_mode_entry:
    li      a7, TXM_ECALL_ENTER
    ecall
    ret
    .balign 4096
