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

/* Metric M5: one uncontended tx_semaphore_get and tx_semaphore_put. t3 - t0 is
   the pair, t2 - t0 the get alone, t1 - t0 two stamps with nothing between.  */
#include "operation.h"
#include "record.h"

static TX_THREAD thread;
static TX_SEMAPHORE semaphore;

static VOID entry(ULONG input)
{
    unsigned i;

    (void)input;
    for (i = 0; i < samples + REC_WARMUP; i++)
    {
        uint64_t a = rdcycle();
        TM_OPERATION_BEGIN(0);          /* a traced t0 - a includes this */
        uint64_t t0 = rdcycle(), t2, t3;
        UINT get = tx_semaphore_get(&semaphore, TX_NO_WAIT), put;

        t2 = rdcycle();
        put = tx_semaphore_put(&semaphore);
        t3 = rdcycle();
        TM_OPERATION_END(0);
        if (get || put)
            fail("pair", i);
        if (i >= REC_WARMUP)
        {
            struct record *r = &records[i - REC_WARMUP];

            r->seq = i - REC_WARMUP;
            r->d1 = rec_span(t0 - a);
            r->d2 = rec_span(t2 - t0);
            r->d3 = rec_span(t3 - t0);
        }
    }
    if (TM_OPERATION_FINISH())
        board_finish(1);
    load_report();
    rec_print("M5", "sem", "cycle", samples, REC_WARMUP);
    board_finish(0);
}

VOID tx_application_define(VOID *memory)
{
    rec_init(memory, 100000);
    must("semaphore", tx_semaphore_create(&semaphore, "pair", 1));
    thread_start(&thread, entry, 2);
    load_start();
}
