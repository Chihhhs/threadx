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

/* What the modules of M4 to M7 share: requests, the end of a bad run, and their
   threads, with load L1 of M4 and M5.  */
#ifndef FIXTURE_MODULE_H
#define FIXTURE_MODULE_H

#include <string.h>
#include "board.h"
#include "requests.h"
#include "txm_module.h"

#define LOAD_ROUNDS             64
#define LOAD_ROUND_INSTRET      5       /* the loop of load_entry() */

static volatile uint64_t load_runs;

static inline UINT request(ULONG id, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    return txm_module_application_request(id, a, b, c);
}

static inline void fail(const char *line)
{
    request(REQUEST_WRITE, (ALIGN_TYPE)line, strlen(line), 0);
    request(REQUEST_EXIT, 1, 0, 0);
    for (;;)
        tx_thread_suspend(tx_thread_identify());
}

static inline UINT start(CHAR *name, VOID (*entry)(ULONG), ULONG64 (*stack)[512], UINT priority)
{
    TX_THREAD *thread;

    return txm_module_object_allocate((VOID **)&thread, sizeof *thread) ||
           tx_thread_create(thread, name, entry, 0, stack, sizeof *stack, priority, priority,
                            TX_NO_TIME_SLICE, TX_AUTO_START);
}

/* As in m3_module.c: user mode may not read instret in these images, so the load
   counts its own instructions, those of a loop whose length is fixed here.  */
static inline VOID load_entry(ULONG input)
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

static inline uint64_t load_instret(void)
{
    return load_runs * LOAD_ROUNDS * LOAD_ROUND_INSTRET;
}

/* The first byte of the last 8 that the module's data pages hold: what is longer
   ends on the page after them, which no module has.  */
static inline ALIGN_TYPE page_end(void)
{
    extern char __txm_bss_end[];        /* module.ld */

    return (((ALIGN_TYPE)__txm_bss_end + 0xfff) & ~(ALIGN_TYPE)0xfff) - 8;
}

#endif
