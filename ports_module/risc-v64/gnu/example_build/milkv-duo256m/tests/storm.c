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

/* trap.c for the tests: besides the tick, the timer interrupt can fire every
   few microseconds, at an interval that changes so that it hits everywhere.  */
#include "tests.h"

#define SCAUSE_INTERRUPT        (1UL << 63)
#define TICK                    (TIMEBASE_HZ / TX_TIMER_TICKS_PER_SECOND)

extern VOID _tx_timer_interrupt(VOID);
extern TX_THREAD *_tx_thread_current_ptr;

#ifdef TX_TRAP_STAMP
volatile uint64_t trap_entry_cycle;
#endif
volatile struct storm storm;
static TX_SEMAPHORE *volatile storm_semaphore;
static uint64_t next_tick, next_storm;
static uint32_t seed = 1;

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

static uint64_t interval(void)
{
    seed = seed * 1664525u + 1013904223u;
    return TIMEBASE_HZ / 100000 + (seed >> 16) % (TIMEBASE_HZ / 40000);     /* 10 to 35 us */
}

void storm_start(TX_SEMAPHORE *semaphore)
{
    TX_INTERRUPT_SAVE_AREA

    TX_DISABLE
    storm.total = storm.user = storm.request = storm.scheduler = 0;
    storm_semaphore = semaphore;
    next_tick = hwtimer_deadline + TICK;
    next_storm = rdtime() + interval();
    sbi_set_timer(next_storm < next_tick ? next_storm : next_tick);
    TX_RESTORE
}

void storm_stop(void)
{
    TX_INTERRUPT_SAVE_AREA

    TX_DISABLE
    storm_semaphore = TX_NULL;
    sbi_set_timer(next_tick);
    TX_RESTORE
}

static void timer(void)
{
    unsigned long sstatus;

    if (!storm_semaphore || rdtime() >= next_tick)
    {
        hwtimer_handler();
        _tx_timer_interrupt();
        next_tick = hwtimer_deadline + TICK;
    }
    if (!storm_semaphore)
        return;
    if (rdtime() >= next_storm)
    {
        __asm__ volatile("csrr %0, sstatus" : "=r"(sstatus));
        storm.total++;
        if (!(sstatus & 0x100))
            storm.user++;
        else if (!_tx_thread_current_ptr)
            storm.scheduler++;
        else if (_tx_thread_current_ptr->tx_thread_module_instance_ptr)
            storm.request++;
        tx_semaphore_ceiling_put(storm_semaphore, 1);
        next_storm = rdtime() + interval();
    }
    sbi_set_timer(next_storm < next_tick ? next_storm : next_tick);
}

void trap_handler(unsigned long cause, unsigned long epc, unsigned long tval)
{
    if (cause == (SCAUSE_INTERRUPT | 5))
        timer();
    else if (cause == (SCAUSE_INTERRUPT | 9))
        plic_dispatch();
    else
        trap_fatal(cause, epc, tval);
}
