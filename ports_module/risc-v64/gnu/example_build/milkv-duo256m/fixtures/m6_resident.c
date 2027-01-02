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

/* Metric M6 on TXM, the resident's half: event 0x24, the cycles in which an
   interrupt was pending and masked, over intervals of kernel calls with an edge
   every 50 to 150 us. The records are those of the plain m6_pmu.c: t1 - t0 is the
   event's total of an interval, t2 - t0 the edges and t3 - t0 the semaphore pairs.
   The pairs, the edges and the thread that each edge wakes are a module's; the ISR
   is here and wakes that thread with a semaphore, as in m2_resident.c.

   The resident reads the event, in the request that starts an interval and in the
   one that ends it, and the module may read nothing but time. A request is a longer
   way to the counter than the one instruction of the plain fixture, but that can
   not change the figure: the event counts only while an edge is pending, and the
   module asks only when the thread woken by the last one has run and it has raised
   no other. Time is not what is measured. So user mode needs no counter here, and
   the module can not report an event that the hardware did not count.

   The edges of the module have to be those that the ISR saw.

   Arguments as in record.h: --samples=<intervals>; and --ticks=<length in time
   ticks>. To show that a bad run fails: --lose=<n> does not report interval n,
   --mute=<n> masks the interrupt after it.  */
#include "record.h"
#include "resident.h"

static TX_SEMAPHORE woken;
static volatile unsigned raised;
static unsigned long taken, mute;
static unsigned first;
static uint64_t length, masked, all, edges;
static int started, ended;

static void isr(void)
{
    raised++;
    tx_semaphore_put(&woken);
}

static UINT sample(unsigned long seq, unsigned long handled, unsigned long pairs)
{
    uint64_t total = masked_cycles() - masked;
    struct record *r = &records[taken];

    if (!started || seq != taken || handled == 0 || handled != raised - first)
        return TX_NOT_AVAILABLE;
    r->seq = taken;
    r->d1 = rec_span(total);
    r->d2 = rec_span(handled);
    r->d3 = rec_span(pairs);
    all += total;
    edges += handled;
    started = 0;
    if (taken++ == mute)
        REG32(PLIC_THRESHOLD) = 7;
    return TX_SUCCESS;
}

UINT fixture_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;

    switch (request)
    {
    case REQUEST_M6_SETUP:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(struct m6_setup)))
            return TXM_MODULE_INVALID_MEMORY;
        *(struct m6_setup *)a = (struct m6_setup){ samples, length, board_arg_value("--lose", ~0UL) };
        return TX_SUCCESS;
    case REQUEST_M6_START:
        if (started || taken == samples)
            return TX_NOT_AVAILABLE;
        started = 1;
        first = raised;
        masked = masked_cycles();
        return TX_SUCCESS;
    case REQUEST_M6_SAMPLE:
        return sample(a, b, c);
    case REQUEST_M6_END:
        ended = 1;
        return TX_SUCCESS;
    }
    return TX_NOT_AVAILABLE;
}

void fixture_run(void)
{
    const struct module_image *image = module_find(board_mode);
    unsigned long wanted = board_arg_value("--samples", 10);

    if (wanted > (TXM_MODULES_START - RECORDS_START) / sizeof(struct record))
        fail("samples", wanted);
    rec_init((void *)RECORDS_START, 10);
    length = board_arg_value("--ticks", 30 * TIMEBASE_HZ);
    mute = board_arg_value("--mute", ~0UL);
    must("semaphore", tx_semaphore_create(&woken, "m6-woken", 0));
    irq_source_init(isr);
    if (module_run(image, 1) || !ended || taken != samples)
        fail("samples-taken", taken);
    print_event24("M6", all, edges);
    rec_print("M6", "event24", "cycle", samples, 0);
}
