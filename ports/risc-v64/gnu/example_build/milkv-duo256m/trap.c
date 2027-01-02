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

#include "board.h"
#include "tx_api.h"

#define SCAUSE_INTERRUPT        (1UL << 63)

extern VOID _tx_timer_interrupt(VOID);

void trap_fatal(unsigned long cause, unsigned long epc, unsigned long tval)
{
    console_puts("\nCASE unexpected-trap FAIL scause=");
    console_hex(cause);
    console_puts(" sepc=");
    console_hex(epc);
    console_puts(" stval=");
    console_hex(tval);
    console_puts("\n");
    board_finish(1);
}

#if defined(TX_TRAP_STAMP) || defined(TM_TRACE)
volatile uint64_t trap_entry_cycle;
#endif
#ifdef TX_TRAP_STAMP
void (*volatile trap_done)(unsigned long cause);
#endif

void trap_handler(unsigned long cause, unsigned long epc, unsigned long tval)
{
    if (cause == (SCAUSE_INTERRUPT | 5))
    {
        hwtimer_handler();
        _tx_timer_interrupt();
    }
    else if (cause == (SCAUSE_INTERRUPT | 9))
        plic_dispatch();
    else
        trap_fatal(cause, epc, tval);
#ifdef TX_TRAP_STAMP
    if (trap_done)
        trap_done(cause);
#endif
}
