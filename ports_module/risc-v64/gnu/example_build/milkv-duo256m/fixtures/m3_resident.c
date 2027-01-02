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

/* Metric M3 on TXM, the resident's half: how late the highest-priority thread of a
   U-mode module wakes from tx_thread_sleep(1). As in the plain m3_wake.c, release
   k is due at d0 + k * period on the time counter, and hwtimer.c gives the
   comparator value of the last tick, which each wake must match.

   The module takes the stamp first after its wait and hands it over by value, in
   one request per release. The request is outside the timed part; were it still
   running at the next release, that release would be missing and the run fail.
   HANDOVER shows how much of the period had passed when the last work on a
   sample was done, at most. The deadlines stay here, out of the module's reach.

   Arguments as in record.h, and to show that a bad run fails: --lose=<n> does not
   report sample n, --miss=<n> sleeps through release n, --early=<n> hands
   over a stamp for it that is --early-by=<ticks> too early, a period if not given.  */
#include "m3_wake.h"
#include "resident.h"
#include "tx_thread.h"

static const uint64_t period = TIMEBASE_HZ / TX_TIMER_TICKS_PER_SECOND;
static uint64_t d0, handover, load_instret;
static unsigned long total, taken;
static int ended;

static UINT sample(unsigned long seq, uint64_t now)
{
    uint64_t due = d0 + (taken + 1) * period;
    int64_t late = (int64_t)(now - due);

    if (seq != taken || taken == total)
        return TX_NOT_AVAILABLE;
    if (late < 0)
    {
        console_puts("early by ");
        console_dec((unsigned long)-late);
        console_puts(" ticks\n");
        fail("early-wake", taken);
    }
    if (hwtimer_deadline != due)
        missing_release(taken, now, due, hwtimer_deadline, period);
    if (taken >= REC_WARMUP)
    {
        struct record *r = &records[taken - REC_WARMUP];

        r->seq = taken - REC_WARMUP;
        r->d3 = (uint32_t)(int32_t)late;
    }
    taken++;
    now = rdtime() - due;
    if (now > handover)
        handover = now;
    return TX_SUCCESS;
}

/* The module's threads at the priority of load L1.  */
static unsigned load_threads(const TXM_MODULE_INSTANCE *module)
{
    TX_THREAD *t = _tx_thread_created_ptr;
    unsigned n = 0;
    ULONG i;

    for (i = 0; i < _tx_thread_created_count; i++, t = t->tx_thread_created_next)
        n += t->tx_thread_module_instance_ptr == module && t->tx_thread_priority == LOAD_PRIORITY;
    return n;
}

UINT fixture_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;

    (void)c;
    switch (request)
    {
    case REQUEST_M3_SETUP:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(struct m3_setup)))
            return TXM_MODULE_INVALID_MEMORY;
        *(struct m3_setup *)a = (struct m3_setup){ total, board_arg("--load") ? LOAD_PRIORITY : 0,
                                                   board_arg_value("--lose", ~0UL), board_arg_value("--miss", ~0UL),
                                                   board_arg_value("--early", ~0UL),
                                                   board_arg_value("--early-by", period) };
        return TX_SUCCESS;
    case REQUEST_M3_START:
        d0 = hwtimer_deadline;
        return TX_SUCCESS;
    case REQUEST_M3_SAMPLE:
        return sample(a, b);
    case REQUEST_M3_END:
        load_instret = a;
        if (load_threads(module) != (unsigned)board_arg("--load") || !load_instret != !board_arg("--load"))
            fail("load", load_instret);
        ended = 1;
        return TX_SUCCESS;
    }
    return TX_NOT_AVAILABLE;
}

void fixture_run(void)
{
    const struct module_image *image = module_find(board_mode);
    unsigned long wanted = board_arg_value("--samples", 1000000);

    if (wanted > (TXM_MODULES_START - RECORDS_START) / sizeof(struct record))
        fail("samples", wanted);
    rec_init((void *)RECORDS_START, 1000000);
    total = samples + REC_WARMUP;
    if (module_run(image, 0) || !ended || taken != total)
        fail("samples-taken", taken);
    console_puts("HANDOVER max=");
    console_dec(handover);
    console_puts(" period=");
    console_dec(period);
    console_puts("\n");
    if (board_arg("--load"))
    {
        console_puts("LOAD L1 instret=");
        console_dec(load_instret);
        console_puts("\n");
    }
    rec_print("M3", "-", "time", samples, REC_WARMUP);
}
