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

    .section .text
    .align  2
    .global trap_entry
trap_entry:
    /* The frame must be TX_RISCV_TRAP_FRAME_SIZE, which is what the port's
       restore code releases. bananapi-f3 reserves 8 bytes less.  */
    addi    sp, sp, -TX_RISCV_TRAP_FRAME_SIZE
    sd      ra, 28*8(sp)
#if defined(TX_TRAP_STAMP) || defined(TM_TRACE)
    sd      t0, 19*8(sp)                /* where the context save puts it too */
    csrr    t0, cycle
    la      ra, trap_entry_cycle
    sd      t0, 0(ra)
    ld      t0, 19*8(sp)
#endif
    call    _tx_thread_context_save     /* returns on the system stack */
    csrr    a0, scause
    csrr    a1, sepc
    csrr    a2, stval
    call    trap_handler
    j       _tx_thread_context_restore

    .global _tx_initialize_low_level
_tx_initialize_low_level:
    addi    sp, sp, -16
    sd      ra, 0(sp)

    /* An interrupt switches to this stack, so the kernel must not need what
       lies above it once the scheduler runs.  */
    la      t0, _tx_thread_system_stack_ptr
    la      t1, _sysstack_end
    sd      t1, 0(t0)
    la      t0, _tx_initialize_unused_memory
    la      t1, _end
    sd      t1, 0(t0)

    csrci   sstatus, 2
#ifdef __riscv_flen
    li      t0, 0x2000                  /* sstatus.FS = Initial */
    csrs    sstatus, t0
    fscsr   zero
#endif
    la      t0, trap_entry
    csrw    stvec, t0
    call    plic_init
    call    hwtimer_init
    li      t0, (1 << 5) | (1 << 9)     /* STIE | SEIE; SIE stays off */
    csrs    sie, t0

    ld      ra, 0(sp)
    addi    sp, sp, 16
    ret
