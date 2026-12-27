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

/* Metric M6: event 0x24, the cycles in which an interrupt was pending and
   masked, over intervals of kernel calls with an edge every 50 to 150 us. The
   Thread-Metric tests report the same event over their own intervals; this one
   has edges in every interval, so the event can not stay at 0.

   One record an interval: t1 - t0 is the event's total, t2 - t0 the edges and
   t3 - t0 the semaphore pairs. --samples=<intervals>, --ticks=<length in time
   ticks>.  */
#include "record.h"

static TX_THREAD thread, woken_thread;
static TX_SEMAPHORE semaphore, woken;
static volatile unsigned handled;

static void isr(void)
{
    tx_semaphore_put(&woken);
}

static VOID woken_entry(ULONG input)
{
    (void)input;
    for (;;)
    {
        must("get", tx_semaphore_get(&woken, TX_WAIT_FOREVER));
        handled++;
    }
}

static VOID entry(ULONG input)
{
    uint64_t length = board_arg_value("--ticks", 30 * TIMEBASE_HZ), all = 0;
    unsigned long edges = 0;
    unsigned i;

    (void)input;
    irq_source_init(isr);
    for (i = 0; i < samples; i++)
    {
        uint64_t start = rdtime(), next = start, masked = masked_cycles(), now;
        unsigned first = handled, pairs = 0;

        while ((now = rdtime()) - start < length)
        {
            if ((int64_t)(now - next) >= 0)
            {
                unsigned before = handled;

                irq_source_fire();
                while (handled == before)
                    if (rdtime() - now > TIMEBASE_HZ / 10)
                        fail("no-interrupt", i);
                next = now + TIMEBASE_HZ / 20000 + pairs * 2654435761u % (2 * (TIMEBASE_HZ / 20000));
            }
            if (tx_semaphore_get(&semaphore, TX_NO_WAIT) || tx_semaphore_put(&semaphore))
                fail("pair", i);
            pairs++;
        }
        masked = masked_cycles() - masked;
        records[i].seq = i;
        records[i].d1 = rec_span(masked);
        records[i].d2 = handled - first;
        records[i].d3 = pairs;
        all += masked;
        edges += handled - first;
    }
    print_event24("M6", all, edges);
    rec_print("M6", "event24", "cycle", samples, 0);
    board_finish(0);
}

VOID tx_application_define(VOID *memory)
{
    rec_init(memory, 10);
    must("semaphore", tx_semaphore_create(&semaphore, "pair", 1));
    must("semaphore", tx_semaphore_create(&woken, "woken", 0));
    thread_start(&woken_thread, woken_entry, 1);
    thread_start(&thread, entry, 2);
}
