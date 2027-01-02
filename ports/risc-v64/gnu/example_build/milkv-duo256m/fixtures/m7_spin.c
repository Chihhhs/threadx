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

/* Metric M7: the timer interrupts that a highest-priority spinner takes in 60 s,
   and the cycles of each from the trap vector to just before the context
   restore. A record holds them in t1 - t0; t2 - t0 is 0, a plain tick, and
   t3 - t0 the time tick since the start. --ticks=<length>.  */
#include "operation.h"
#include "record.h"

#define MAX_RECORDS             200000u

static TX_THREAD thread;
static volatile uint64_t start;
static volatile unsigned count;

static void done(unsigned long cause)
{
    unsigned n = count;

    if (cause != (1UL << 63 | 5) || n == MAX_RECORDS)
        return;
    records[n].seq = n;
    records[n].d2 = 0;
    records[n].d3 = rec_span(rdtime() - start);
    records[n].d1 = rec_span(rdcycle() - trap_entry_cycle);
    TM_OPERATION_END(TM_OPERATION_HANDLER);
    TM_OPERATION_BEGAN(TM_OPERATION_HANDLER, trap_entry_cycle);
    TM_OPERATION_ARM(TM_OPERATION_HANDLER);
    count = n + 1;
}

static VOID entry(ULONG input)
{
    uint64_t length = board_arg_value("--ticks", 60 * TIMEBASE_HZ);

    (void)input;
    start = rdtime();
    TM_OPERATION_ARM(TM_OPERATION_HANDLER);
    trap_done = done;
    while (rdtime() - start < length)
        ;
    trap_done = NULL;
    if (count == MAX_RECORDS)
        fail("records", count);
    if (TM_OPERATION_FINISH())
        board_finish(1);
    console_puts("m7-spin: ticks=");
    console_dec(length);
    console_puts(" interrupts=");
    console_dec(count);
    console_puts(" stamped=1 records=");
    console_dec(count);
    console_puts("\n");
    rec_print("M7", "-", "cycle", count, 0);
    board_finish(0);
}

VOID tx_application_define(VOID *memory)
{
    rec_init(memory, MAX_RECORDS);
    thread_start(&thread, entry, 0);
}
