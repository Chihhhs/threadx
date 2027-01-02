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

/* As in the plain port's board support, with the module manager's trap entry.  */
#include "tx_port.h"

    .section .text
    .align  2
    .global _tx_initialize_low_level
_tx_initialize_low_level:
    addi    sp, sp, -16
    sd      ra, 0(sp)

    la      t0, _tx_thread_system_stack_ptr
    la      t1, _sysstack_end
    sd      t1, 0(t0)
    la      t0, _tx_initialize_unused_memory
    la      t1, _end
    sd      t1, 0(t0)

    csrci   sstatus, 2
    li      t0, 0x2000                  /* sstatus.FS = Initial */
    csrs    sstatus, t0
    fscsr   zero
    csrw    sscratch, zero
#ifdef TX_TRAP_STAMP
    li      t0, 7                       /* a fixture's module stamps with cycle and counts instret */
#elif defined(TXM_USER_CYCLE)
    li      t0, 3                       /* a fixture's module stamps with cycle; the trap entry is the plain one */
#else
    li      t0, 2                       /* modules may read time, not cycle or instret */
#endif
    csrw    scounteren, t0
    la      t0, _txm_module_manager_trap_entry
    csrw    stvec, t0
    call    plic_init
    call    hwtimer_init
    li      t0, (1 << 5) | (1 << 9)     /* STIE | SEIE; SIE stays off */
    csrs    sie, t0

    ld      ra, 0(sp)
    addi    sp, sp, 16
    ret
