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

/* Metric M2 on TXM, the resident's half: the latency of one GPIO interrupt whose
   handler is a thread of a U-mode module. All stamps are in cycle.

     t0   module     just before the output store
     t1   resident   the trap vector
     t2   resident   the first statement of the ISR (t2_resident)
     t2b  module     the handler thread, first after its wait (t2_module)
     t3   module     the thread that the handler wakes, first after its wait

   t3 is thus one wake-up later than on TX, where the ISR itself is the handler;
   it has the place of t3 on path ist of RTMux's chan-load.

   The ISR runs with SUM clear and on any page table, so it touches resident
   memory only and signals through a semaphore. After each edge, outside the
   timed part, the module hands its three stamps over in a request, and the
   record is put together here: a module has no room for 20 MB of them, and needs
   no more memory than its own.

   Arguments as in record.h, and to show that a bad run fails: --lose=<n> does not
   report sample n, --mute=<n> masks the interrupt after it.  */
#include "record.h"
#include "resident.h"

static TX_SEMAPHORE irq_semaphore;
static volatile uint64_t t1;
static unsigned long total, taken, mute;
static uint64_t masked, load_instret;
static int ended;

static void isr(void)
{
    t1 = trap_entry_cycle;      /* the next interrupt from any source overwrites it */
    tx_semaphore_put(&irq_semaphore);
}

static UINT sample(const struct m2_sample *s)
{
    if (s->seq != taken || taken == total)
        return TX_NOT_AVAILABLE;
    if (taken >= REC_WARMUP)
    {
        struct record *r = &records[taken - REC_WARMUP];

        r->seq = taken - REC_WARMUP;
        r->d1 = rec_span(t1 - s->t0);
        r->d2 = rec_span(irq_source_cycle - s->t0);
        r->d2b = rec_span(s->t2b - s->t0);
        r->d3 = rec_span(s->t3 - s->t0);
    }
    if (taken++ == mute)
        REG32(PLIC_THRESHOLD) = 7;
    return TX_SUCCESS;
}

UINT fixture_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;

    (void)b;
    (void)c;
    switch (request)
    {
    case REQUEST_M2_SETUP:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(struct m2_setup)))
            return TXM_MODULE_INVALID_MEMORY;
        *(struct m2_setup *)a = (struct m2_setup){ total, board_arg("--load"), board_arg_value("--lose", ~0UL) };
        return TX_SUCCESS;
    case REQUEST_M2_START:
        masked = masked_cycles();
        return TX_SUCCESS;
    case REQUEST_M2_SAMPLE:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(module, a, sizeof(struct m2_sample)))
            return TXM_MODULE_INVALID_MEMORY;
        return sample((const struct m2_sample *)a);
    case REQUEST_M2_END:
        masked = masked_cycles() - masked;
        load_instret = a;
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
    mute = board_arg_value("--mute", ~0UL);
    must("irq-semaphore", tx_semaphore_create(&irq_semaphore, "m2-irq", 0));
    irq_source_init(isr);
    if (module_run(image, 1) || !ended || taken != total)
        fail("samples-taken", taken);
    print_event24("M2", masked, total);
    if (board_arg("--load"))
    {
        console_puts("LOAD L1 instret=");
        console_dec(load_instret);
        console_puts("\n");
    }
    rec_print("M2", "module", "cycle", samples, REC_WARMUP);
}
