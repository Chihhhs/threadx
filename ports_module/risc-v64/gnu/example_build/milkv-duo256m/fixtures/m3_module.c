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

/* Metric M3 on TXM, the module's half: see m3_resident.c. The highest-priority
   thread wakes from tx_thread_sleep(1) in user mode; with load L1 a thread spins
   at the lowest priority, in user mode too.  */
#include <string.h>
#include "board.h"
#include "operation.h"
#include "requests.h"
#include "txm_module.h"

#define LOAD_ROUNDS             64
#define LOAD_ROUND_INSTRET      5       /* the loop of load_entry() */

static ULONG64 stacks[2][512];
static struct m3_setup setup;
static const struct m3_setup read_only;
extern char __txm_bss_end[];           /* module.ld; no page follows its page */
static volatile uint64_t load_runs;

static UINT request(ULONG id, ALIGN_TYPE a, ALIGN_TYPE b)
{
    return txm_module_application_request(id, a, b, 0);
}

static void fail(const char *line)
{
    request(REQUEST_WRITE, (ALIGN_TYPE)line, strlen(line));
    request(REQUEST_EXIT, 1, 0);
    for (;;)
        tx_thread_suspend(tx_thread_identify());
}

#ifdef TM_TRACE
/* The resident keeps the deadlines; this is that of the last tick.  */
static uint64_t last_deadline(void)
{
    uint64_t deadline;

    if (request(REQUEST_TRACE_DEADLINE, (ALIGN_TYPE)&deadline, 0))
        fail("CASE trace-request FAIL\n");
    return deadline;
}
#endif

static VOID wake_entry(ULONG input)
{
    UINT status;
    unsigned long k;

    (void)input;
    status = tx_thread_sleep(1);
    if (status || request(REQUEST_M3_START, 0, 0))
        fail("CASE start FAIL\n");
    for (k = 0; k < setup.total; k++)
    {
        uint64_t now;

        TM_OPERATION_ARM(0);
        status = tx_thread_sleep(k == setup.miss ? 2 : 1);
        now = rdtime();         /* before anything else, the status too */
        TM_OPERATION_END(0);
        if (status)
            fail("CASE sleep FAIL\n");
        TM_OPERATION_RELEASE(TM_OPERATION_HANDLER, last_deadline());
        if (k == setup.early)
            now -= setup.early_by;
        if (k != setup.lose && request(REQUEST_M3_SAMPLE, k, now))
            fail("CASE sample-refused FAIL\n");
    }
    if (request(REQUEST_M3_END, load_runs * LOAD_ROUNDS * LOAD_ROUND_INSTRET, 0))
        fail("CASE end-refused FAIL\n");
    if (TM_OPERATION_FINISH())
        fail("CASE trace FAIL\n");
    request(REQUEST_EXIT, 0, 0);
}

/* User mode may not read instret in this image, so the load counts its own
   instructions: those of the loop, whose length is fixed here. It loads and
   stores like the loop of the plain fixtures.  */
static VOID load_entry(ULONG input)
{
    (void)input;
    for (;;)
    {
        uint32_t k = 0;

        __asm__ volatile("1: lw t0, %0\n addiw t0, t0, 1\n sw t0, %0\n lw t0, %0\n bltu t0, %1, 1b"
                         : "+m"(k) : "r"(LOAD_ROUNDS) : "t0");
        load_runs++;
    }
}

static UINT start(TX_THREAD **thread, CHAR *name, VOID (*entry)(ULONG), UINT number, UINT priority)
{
    return txm_module_object_allocate((VOID **)thread, sizeof **thread) ||
           tx_thread_create(*thread, name, entry, 0, stacks[number], sizeof stacks[0], priority, priority,
                            TX_NO_TIME_SLICE, TX_AUTO_START);
}

static UINT refused(ALIGN_TYPE pointer)
{
    return request(REQUEST_M3_SETUP, pointer, 0) == TXM_MODULE_INVALID_MEMORY;
}

/* The start thread is above the others: none runs before all is set up.  */
VOID txm_module_start(ULONG input)
{
    TX_THREAD *wake, *load;

    (void)input;
    if (request(REQUEST_M3_SETUP, (ALIGN_TYPE)&setup, 0) || start(&wake, "m3 wake", wake_entry, 0, 1) ||
        (setup.load && start(&load, "m3 load", load_entry, 1, (UINT)setup.load)))
        fail("CASE module-setup FAIL\n");
    /* The thread's control block is in resident memory, which no request may write.  */
    if (!refused((ALIGN_TYPE)wake))
        fail("CASE bad-pointer-refused FAIL\n");
    if (!refused((ALIGN_TYPE)&read_only))
        fail("CASE read-only-refused FAIL\n");
    /* Its first bytes are the module's, the rest is past the last page.  */
    if (!refused((((ALIGN_TYPE)__txm_bss_end + 0xfff) & ~(ALIGN_TYPE)0xfff) - 8))
        fail("CASE page-end-refused FAIL\n");
}
