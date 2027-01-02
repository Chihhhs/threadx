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

/* Metric M2: the latency of one GPIO interrupt. t0 is just before the output
   store, t1 the trap vector, t2 the first statement of the ISR, t3 the first of
   the thread it wakes. One edge is outstanding at a time.

   With --load the edges come from the lowest priority, and the time between
   them is that thread spinning.  */
#include "operation.h"
#include "record.h"

static TX_THREAD fire_thread, woken_thread;
static TX_SEMAPHORE woken;
static volatile uint64_t t1, t3;
static volatile unsigned handled;

static void isr(void)
{
    t1 = trap_entry_cycle;      /* the next timer interrupt overwrites it */
    TM_OPERATION_TAKE(TM_OPERATION_HANDLER);
    TM_OPERATION_PASS(TM_OPERATION_HANDLER, 1);
    tx_semaphore_put(&woken);
}

static VOID woken_entry(ULONG input)
{
    (void)input;
    for (;;)
    {
        UINT status = tx_semaphore_get(&woken, TX_WAIT_FOREVER);

        t3 = rdcycle();
        TM_OPERATION_ARRIVE(1);
        must("get", status);
        handled++;
    }
}

static VOID fire_entry(ULONG input)
{
    unsigned i, total = samples + REC_WARMUP;
    uint64_t load = 0, masked;

    (void)input;
    irq_source_init(isr);
    masked = masked_cycles();
    for (i = 0; i < total; i++)
    {
        unsigned before = handled;
        uint64_t t0, start;

        load += random_gap();
        start = rdtime();
        TM_OPERATION_BEGIN(0);
        TM_OPERATION_PASS(0, TM_OPERATION_HANDLER);
        t0 = rdcycle();
        irq_source_fire();
        while (handled == before)
            if (rdtime() - start > TIMEBASE_HZ / 10)
                fail("no-interrupt", i);
        if (i >= REC_WARMUP)
        {
            struct record *r = &records[i - REC_WARMUP];

            r->seq = i - REC_WARMUP;
            r->d1 = rec_span(t1 - t0);
            r->d2 = rec_span(irq_source_cycle - t0);
            r->d3 = rec_span(t3 - t0);
        }
    }
    if (TM_OPERATION_FINISH())
        board_finish(1);
    print_event24("M2", masked_cycles() - masked, total);
    if (board_arg("--load"))
    {
        console_puts("LOAD L1 instret=");
        console_dec(load);
        console_puts("\n");
    }
    rec_print("M2", "isr", "cycle", samples, REC_WARMUP);
    board_finish(0);
}

VOID tx_application_define(VOID *memory)
{
    rec_init(memory, 1000000);
    must("semaphore", tx_semaphore_create(&woken, "woken", 0));
    thread_start(&woken_thread, woken_entry, 1);
    thread_start(&fire_thread, fire_entry, board_arg("--load") ? LOAD_PRIORITY : 2);
}
