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

/* Metric M3: how late the highest-priority thread wakes from tx_thread_sleep(1).
   Tick k is due at d0 + k * period on the time counter; hwtimer.c gives the
   comparator value of the last tick, and each wake must belong to the next.  */
#include "m3_wake.h"
#include "operation.h"

static TX_THREAD wake_thread;

static VOID wake_entry(ULONG input)
{
    const uint64_t period = TIMEBASE_HZ / TX_TIMER_TICKS_PER_SECOND;
    uint64_t due;
    unsigned k;

    (void)input;
    tx_thread_sleep(1);
    due = hwtimer_deadline;
    for (k = 0; k < samples + REC_WARMUP; k++)
    {
        uint64_t now;

        TM_OPERATION_ARM(0);
        tx_thread_sleep(1);
        now = rdtime();
        TM_OPERATION_END(0);
        due += period;
        if (hwtimer_deadline != due)
            missing_release(k, now, due, hwtimer_deadline, period);
        if (now < due)
            fail("early-wake", k);
        TM_OPERATION_RELEASE(TM_OPERATION_HANDLER, due);
        if (k >= REC_WARMUP)
        {
            records[k - REC_WARMUP].seq = k - REC_WARMUP;
            records[k - REC_WARMUP].d3 = (uint32_t)(int32_t)(now - due);
        }
    }
    if (TM_OPERATION_FINISH())
        board_finish(1);
    load_report();
    rec_print("M3", "-", "time", samples, REC_WARMUP);
    board_finish(0);
}

VOID tx_application_define(VOID *memory)
{
    rec_init(memory, 1000000);
    thread_start(&wake_thread, wake_entry, 1);
    load_start();
}
