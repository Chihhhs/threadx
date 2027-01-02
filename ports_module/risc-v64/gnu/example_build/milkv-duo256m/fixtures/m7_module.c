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

/* Metric M7 on TXM, the module's half: see m7_resident.c. A thread at the highest
   priority that only reads time, in user mode, as in the plain m7_spin.c.  */
#include "module.h"

static ULONG64 stack[1][512];
static struct m7_setup setup;
static const struct m7_setup read_only;

static VOID entry(ULONG input)
{
    uint64_t length = setup.length, start = rdtime();

    (void)input;
    if (request(REQUEST_M7_START, start, 0, 0))
        fail("CASE start-refused FAIL\n");
    while (setup.hang || rdtime() - start < length)
        ;
    if (request(REQUEST_M7_END, 0, 0, 0))
        fail("CASE end-refused FAIL\n");
    request(REQUEST_EXIT, 0, 0, 0);
}

static UINT refused(ALIGN_TYPE pointer)
{
    return request(REQUEST_M7_SETUP, pointer, 0, 0) == TXM_MODULE_INVALID_MEMORY;
}

/* The spinner is created last: it has the priority of the resident's control thread
   and is ready before it, so after a failure here it would run to its end first and
   report that all is well.  */
VOID txm_module_start(ULONG input)
{
    (void)input;
    if (request(REQUEST_M7_SETUP, (ALIGN_TYPE)&setup, 0, 0))
        fail("CASE module-setup FAIL\n");
    /* The thread is in resident memory, which no request may write.  */
    if (!refused((ALIGN_TYPE)tx_thread_identify()))
        fail("CASE bad-pointer-refused FAIL\n");
    if (!refused((ALIGN_TYPE)&read_only))
        fail("CASE read-only-refused FAIL\n");
    if (!refused(page_end()))
        fail("CASE page-end-refused FAIL\n");
    if (start("m7 spin", entry, stack, 0))
        fail("CASE module-setup FAIL\n");
}
