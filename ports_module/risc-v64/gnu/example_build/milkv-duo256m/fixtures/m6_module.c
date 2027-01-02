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

/* Metric M6 on TXM, the module's half: see m6_resident.c. The loop of an interval is
   that of the plain m6_pmu.c, statement for statement, in user mode.  */
#include "module.h"

static TX_SEMAPHORE *semaphore, *woken;
static ULONG64 stacks[2][512];
static struct m6_setup setup;
static const struct m6_setup read_only;
static volatile unsigned handled;

/* gpio.c refers to it for the resident's half of the job.  */
void plic_attach(unsigned irq, void (*isr)(void))
{
    (void)irq;
    (void)isr;
}

static VOID woken_entry(ULONG input)
{
    (void)input;
    for (;;)
    {
        if (tx_semaphore_get(woken, TX_WAIT_FOREVER))
            fail("CASE get FAIL\n");
        handled++;
    }
}

static VOID entry(ULONG input)
{
    uint64_t length = setup.length;
    unsigned long i;

    (void)input;
    for (i = 0; i < setup.total; i++)
    {
        uint64_t start = rdtime(), next = start, now;
        unsigned first = handled, pairs = 0;

        if (request(REQUEST_M6_START, 0, 0, 0))
            fail("CASE start-refused FAIL\n");
        while ((now = rdtime()) - start < length)
        {
            if ((int64_t)(now - next) >= 0)
            {
                unsigned before = handled;

                irq_source_fire();
                while (handled == before)
                    if (rdtime() - now > TIMEBASE_HZ / 10)
                        fail("CASE no-interrupt FAIL\n");
                next = now + TIMEBASE_HZ / 20000 + pairs * 2654435761u % (2 * (TIMEBASE_HZ / 20000));
            }
            if (tx_semaphore_get(semaphore, TX_NO_WAIT) || tx_semaphore_put(semaphore))
                fail("CASE pair FAIL\n");
            pairs++;
        }
        if (i != setup.lose && request(REQUEST_M6_SAMPLE, i, handled - first, pairs))
            fail("CASE sample-refused FAIL\n");
    }
    if (request(REQUEST_M6_END, 0, 0, 0))
        fail("CASE end-refused FAIL\n");
    request(REQUEST_EXIT, 0, 0, 0);
}

static UINT refused(ALIGN_TYPE pointer)
{
    return request(REQUEST_M6_SETUP, pointer, 0, 0) == TXM_MODULE_INVALID_MEMORY;
}

/* The start thread is above the others: none runs before all is set up.  */
VOID txm_module_start(ULONG input)
{
    static CHAR woken_name[] = "m6-woken";

    (void)input;
    if (request(REQUEST_M6_SETUP, (ALIGN_TYPE)&setup, 0, 0) ||
        txm_module_object_pointer_get_extended(TXM_SEMAPHORE_OBJECT, woken_name, sizeof woken_name - 1,
                                               (VOID **)&woken) ||
        txm_module_object_allocate((VOID **)&semaphore, sizeof *semaphore) ||
        tx_semaphore_create(semaphore, "pair", 1) || start("m6 woken", woken_entry, &stacks[0], 1) ||
        start("m6 pairs", entry, &stacks[1], 2))
        fail("CASE module-setup FAIL\n");
    /* The semaphore is in resident memory, which no request may write.  */
    if (!refused((ALIGN_TYPE)woken))
        fail("CASE bad-pointer-refused FAIL\n");
    if (!refused((ALIGN_TYPE)&read_only))
        fail("CASE read-only-refused FAIL\n");
    if (!refused(page_end()))
        fail("CASE page-end-refused FAIL\n");
    /* The resident set the pins up; this copy of gpio.c has yet to read them.  */
    irq_source_prepare();
}
