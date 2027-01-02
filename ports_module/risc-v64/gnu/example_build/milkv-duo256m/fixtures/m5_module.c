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

/* Metric M5 on TXM, the module's half: see m5_resident.c. The timed part is that
   of the plain m5_sem.c, statement for statement, in user mode.  */
#include "module.h"
#include "operation.h"

static TX_SEMAPHORE *semaphore;
static ULONG64 stacks[2][512];
static struct m5_setup setup;
static const struct m5_setup read_only;

static VOID entry(ULONG input)
{
    unsigned long i;

    (void)input;
    for (i = 0; i < setup.total; i++)
    {
        uint64_t a = rdcycle();
        TM_OPERATION_BEGIN(0);          /* a traced t0 - a includes this */
        uint64_t t0 = rdcycle(), t2, t3;
        UINT get = tx_semaphore_get(semaphore, TX_NO_WAIT), put;
        struct m5_sample s;

        t2 = rdcycle();
        put = tx_semaphore_put(semaphore);
        t3 = rdcycle();
        TM_OPERATION_END(0);
        if (get || put)
            fail("CASE pair FAIL\n");
        s = (struct m5_sample){ i, a, t0, t2, t3 };
        if (i != setup.lose && request(REQUEST_M5_SAMPLE, (ALIGN_TYPE)&s, 0, 0))
            fail("CASE sample-refused FAIL\n");
    }
    if (request(REQUEST_M5_END, load_instret(), 0, 0))
        fail("CASE end-refused FAIL\n");
    if (TM_OPERATION_FINISH())
        fail("CASE trace FAIL\n");
    request(REQUEST_EXIT, 0, 0, 0);
}

static UINT refused(ULONG id, ALIGN_TYPE pointer)
{
    return request(id, pointer, 0, 0) == TXM_MODULE_INVALID_MEMORY;
}

/* The start thread is above the others: none runs before all is set up.  */
VOID txm_module_start(ULONG input)
{
    (void)input;
    if (request(REQUEST_M5_SETUP, (ALIGN_TYPE)&setup, 0, 0) ||
        txm_module_object_allocate((VOID **)&semaphore, sizeof *semaphore) ||
        tx_semaphore_create(semaphore, "pair", 1) || start("m5 pair", entry, &stacks[0], 2) ||
        (setup.load && start("m5 load", load_entry, &stacks[1], (UINT)setup.load)))
        fail("CASE module-setup FAIL\n");
    /* The semaphore is in resident memory, which no request may read or write.  */
    if (!refused(REQUEST_M5_SETUP, (ALIGN_TYPE)semaphore) || !refused(REQUEST_M5_SAMPLE, (ALIGN_TYPE)semaphore))
        fail("CASE bad-pointer-refused FAIL\n");
    if (!refused(REQUEST_M5_SETUP, (ALIGN_TYPE)&read_only))
        fail("CASE read-only-refused FAIL\n");
    if (!refused(REQUEST_M5_SETUP, page_end()) || !refused(REQUEST_M5_SAMPLE, page_end()))
        fail("CASE page-end-refused FAIL\n");
}
