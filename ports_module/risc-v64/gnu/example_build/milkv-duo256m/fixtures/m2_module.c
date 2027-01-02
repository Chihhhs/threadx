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

/* Metric M2 on TXM, the module's half: see m2_resident.c for the stamps. These
   threads run in user mode, one above the other: the handler, which the
   resident's ISR wakes, the thread that the handler wakes, and the one that
   raises the edges, at the lowest priority with load L1.  */
#include <string.h>
#include "gap.h"
#include "operation.h"
#include "requests.h"
#include "txm_module.h"

static TX_SEMAPHORE *irq, *woken;
static ULONG64 stacks[3][512];
static struct m2_setup setup;
static volatile uint64_t t2b, t3;
static volatile unsigned long handled;

/* gpio.c refers to it for the resident's half of the job.  */
void plic_attach(unsigned irq_number, void (*isr)(void))
{
    (void)irq_number;
    (void)isr;
}

static UINT request(ULONG id, ALIGN_TYPE a)
{
    return txm_module_application_request(id, a, 0, 0);
}

static void fail(const char *line)
{
    txm_module_application_request(REQUEST_WRITE, (ALIGN_TYPE)line, strlen(line), 0);
    request(REQUEST_EXIT, 1);
    for (;;)
        tx_thread_suspend(tx_thread_identify());
}

static VOID handler_entry(ULONG input)
{
    (void)input;
    for (;;)
    {
        UINT status = tx_semaphore_get(irq, TX_WAIT_FOREVER);

        t2b = rdcycle();
        TM_OPERATION_TAKE(TM_OPERATION_HANDLER);
        TM_OPERATION_PASS(TM_OPERATION_HANDLER, 1);
        if (status || tx_semaphore_put(woken))
            fail("CASE handler FAIL\n");
    }
}

static VOID woken_entry(ULONG input)
{
    (void)input;
    for (;;)
    {
        UINT status = tx_semaphore_get(woken, TX_WAIT_FOREVER);

        t3 = rdcycle();
        TM_OPERATION_ARRIVE(1);
        if (status)
            fail("CASE woken FAIL\n");
        handled++;
    }
}

static VOID fire_entry(ULONG input)
{
    uint64_t load = 0;
    unsigned long i;

    (void)input;
    request(REQUEST_M2_START, 0);
    for (i = 0; i < setup.total; i++)
    {
        struct m2_sample s;
        uint64_t start;

        load += gap_spin();
        if (handled != i)
            fail("CASE one-interrupt-an-edge FAIL\n");
        s.seq = i;
        start = rdtime();
        TM_OPERATION_BEGIN(0);
        TM_OPERATION_PASS(0, TM_OPERATION_HANDLER);
        s.t0 = rdcycle();
        irq_source_fire();
        while (handled == i)
            if (rdtime() - start > TIMEBASE_HZ / 10)
                fail("CASE no-interrupt FAIL\n");
        s.t2b = t2b;
        s.t3 = t3;
        if (i != setup.lose && request(REQUEST_M2_SAMPLE, (ALIGN_TYPE)&s))
            fail("CASE sample-refused FAIL\n");
    }
    request(REQUEST_M2_END, load);
    if (TM_OPERATION_FINISH())
        fail("CASE trace FAIL\n");
    request(REQUEST_EXIT, 0);
}

static UINT start(CHAR *name, VOID (*entry)(ULONG), UINT number, UINT priority)
{
    TX_THREAD *thread;

    return txm_module_object_allocate((VOID **)&thread, sizeof *thread) ||
           tx_thread_create(thread, name, entry, 0, stacks[number], sizeof stacks[0], priority, priority,
                            TX_NO_TIME_SLICE, TX_AUTO_START);
}

/* The start thread is above the others: none runs before all is set up.  */
VOID txm_module_start(ULONG input)
{
    static CHAR irq_name[] = "m2-irq";

    (void)input;
    if (request(REQUEST_M2_SETUP, (ALIGN_TYPE)&setup) ||
        txm_module_object_pointer_get_extended(TXM_SEMAPHORE_OBJECT, irq_name, sizeof irq_name - 1, (VOID **)&irq) ||
        txm_module_object_allocate((VOID **)&woken, sizeof *woken) || tx_semaphore_create(woken, "m2-woken", 0) ||
        start("m2 handler", handler_entry, 0, 1) || start("m2 woken", woken_entry, 1, 2) ||
        start("m2 fire", fire_entry, 2, setup.load ? 31 : 3))
        fail("CASE module-setup FAIL\n");
    /* The semaphore is in resident memory, which no request may read or write.  */
    if (request(REQUEST_M2_SETUP, (ALIGN_TYPE)irq) != TXM_MODULE_INVALID_MEMORY ||
        request(REQUEST_M2_SAMPLE, (ALIGN_TYPE)irq) != TXM_MODULE_INVALID_MEMORY)
        fail("CASE bad-pointer-refused FAIL\n");
    /* The resident set the pins up; this copy of gpio.c has yet to read them.  */
    irq_source_prepare();
}
