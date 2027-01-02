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

/* Metric M5 on TXM, the resident's half: one uncontended tx_semaphore_get and
   tx_semaphore_put by a thread of a U-mode module. The spans are those of the
   plain m5_sem.c: t3 - t0 is the pair, t2 - t0 the get alone, t1 - t0 two stamps
   with nothing between. All stamps are taken in the module, so a span holds the
   way into the kernel and back: the library's stub, the ecall, the dispatcher and
   its check of the semaphore, and the sret, once for the get and once for the put.

   A module has no room for the records, so after t3 it hands its stamps over in
   one request per pair. The request is outside the timed part, but what it leaves
   behind is not. It takes the same trap entry and dispatcher as the two calls and
   so keeps them in the caches; it also brings in the code below, the page table
   entries that the pointer check reads, and a record, 20 bytes further each time,
   whose lines and TLB entry may evict those of the next pair. The plain fixture
   writes the same record between pairs, without a request. There is no change of
   address space: a request runs on the page table of its module. Every pair
   follows one hand-over, the warm-up included, so none is a special case.

   As on TX, the measured thread never blocks, so load L1 exists and is ready but
   gets no time, and its line says 0.

   Arguments as in record.h, and to show that a bad run fails: --lose=<n> does not
   report sample n.  */
#include "record.h"
#include "resident.h"

static unsigned long total, taken;
static uint64_t load_instret;
static int ended;

static UINT sample(const struct m5_sample *s)
{
    if (s->seq != taken || taken == total)
        return TX_NOT_AVAILABLE;
    if (taken >= REC_WARMUP)
    {
        struct record *r = &records[taken - REC_WARMUP];

        r->seq = taken - REC_WARMUP;
        r->d1 = rec_span(s->t0 - s->a);
        r->d2 = rec_span(s->t2 - s->t0);
        r->d3 = rec_span(s->t3 - s->t0);
    }
    taken++;
    return TX_SUCCESS;
}

UINT fixture_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;

    (void)b;
    (void)c;
    switch (request)
    {
    case REQUEST_M5_SETUP:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(struct m5_setup)))
            return TXM_MODULE_INVALID_MEMORY;
        *(struct m5_setup *)a = (struct m5_setup){ total, board_arg("--load") ? LOAD_PRIORITY : 0,
                                                   board_arg_value("--lose", ~0UL) };
        return TX_SUCCESS;
    case REQUEST_M5_SAMPLE:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(module, a, sizeof(struct m5_sample)))
            return TXM_MODULE_INVALID_MEMORY;
        return sample((const struct m5_sample *)a);
    case REQUEST_M5_END:
        load_instret = a;
        ended = 1;
        return TX_SUCCESS;
    }
    return TX_NOT_AVAILABLE;
}

void fixture_run(void)
{
    const struct module_image *image = module_find(board_mode);
    unsigned long wanted = board_arg_value("--samples", 100000);

    if (wanted > (TXM_MODULES_START - RECORDS_START) / sizeof(struct record))
        fail("samples", wanted);
    rec_init((void *)RECORDS_START, 100000);
    total = samples + REC_WARMUP;
    if (module_run(image, 0) || !ended || taken != total)
        fail("samples-taken", taken);
    if (board_arg("--load"))
    {
        console_puts("LOAD L1 instret=");
        console_dec(load_instret);
        console_puts("\n");
    }
    rec_print("M5", "sem", "cycle", samples, REC_WARMUP);
}
