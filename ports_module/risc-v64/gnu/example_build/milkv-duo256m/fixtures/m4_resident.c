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

/* Metric M4 on TXM, the resident's half: a 32-byte request and its 32-byte reply
   between two U-mode modules, the client in window 0 and the server in window 1,
   over two queues of the resident that hold one message each. The message, the
   priorities (server 1, client 2) and the stamps are those of the plain m4_ipc.c:
   t0 just before the client's send, t3 first after its receive.

   The server waits in its receive when the client sends, so the kernel copies the
   request straight into the server's buffer, on the client's page table: each
   page table maps both modules, the other one for the kernel only. Then

     client   send      wakes the server, which is above it     -> server
     server   receive   returns
     server   send      leaves the reply in the queue
     server   receive   waits                                   -> client
     client   send      returns
     client   receive   takes the reply, without waiting

   On TXM these four calls are each an ecall with the dispatcher's checks of the
   queue and the buffer, and each arrow is a change of address space: a write of
   satp, and with the argument noasid a flush of the TLB too. TX has neither.

   A module has no room for the records, so after the reply is checked the client
   hands t0 and t3 over, by value, in one request per round trip. The request is
   outside the timed part, but what it leaves behind is not. It takes the same trap
   entry and dispatcher as the timed calls and so keeps them in the caches; it also
   brings in the code below and a record, 20 bytes further each time, whose lines
   and TLB entry may evict those of the next round trip, the server's included. The
   plain fixture writes the same record there, without a request. The request runs
   on the client's page table and wakes nobody, so it adds no change of address
   space and no flush. Every round trip follows one hand-over, the warm-up included,
   so none is a special case.

   As on TX, one of the two threads is always ready, so load L1 exists and is ready
   but gets no time, and its line says 0.

   Arguments as in record.h, and to show that a bad run fails: --corrupt=<n> spoils
   the last byte of the nth reply, as in the plain fixture, --lose=<n> does not
   report sample n.  */
#include "record.h"
#include "resident.h"

#define BYTES                   32

static TX_QUEUE requests, replies;
static ULONG64 request_slot[BYTES / 8], reply_slot[BYTES / 8];
static unsigned long total, taken;
static uint64_t load_instret;
static int ended;

static UINT sample(unsigned long seq, uint64_t t0, uint64_t t3)
{
    if (seq != taken || taken == total)
        return TX_NOT_AVAILABLE;
    if (taken >= REC_WARMUP)
    {
        struct record *r = &records[taken - REC_WARMUP];

        r->seq = taken - REC_WARMUP;
        r->d3 = rec_span(t3 - t0);
    }
    taken++;
    return TX_SUCCESS;
}

UINT fixture_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;

    switch (request)
    {
    case REQUEST_M4_SETUP:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(struct m4_setup)))
            return TXM_MODULE_INVALID_MEMORY;
        *(struct m4_setup *)a = (struct m4_setup){ total, board_arg("--load") ? LOAD_PRIORITY : 0,
                                                   board_arg_value("--lose", ~0UL),
                                                   board_arg_value("--corrupt", 0) };
        return TX_SUCCESS;
    case REQUEST_M4_SAMPLE:
        return sample(a, b, c);
    case REQUEST_M4_END:
        load_instret = a;
        ended = 1;
        return TX_SUCCESS;
    }
    return TX_NOT_AVAILABLE;
}

void fixture_run(void)
{
    const struct module_image *client = module_find(board_mode), *server = module_find("m4-ipc.1");
    unsigned long wanted = board_arg_value("--samples", 1000000);
    TXM_MODULE_INSTANCE *serving;
    int code;

    if (client == server)
        fail("mode-in-image", 0);       /* the server is no mode */
    if (wanted > (TXM_MODULES_START - RECORDS_START) / sizeof(struct record))
        fail("samples", wanted);
    rec_init((void *)RECORDS_START, 1000000);
    total = samples + REC_WARMUP;
    must("queue", tx_queue_create(&requests, "m4-requests", BYTES / sizeof(ULONG), request_slot, sizeof request_slot));
    must("queue", tx_queue_create(&replies, "m4-replies", BYTES / sizeof(ULONG), reply_slot, sizeof reply_slot));
#ifdef TM_TRACE
    /* The joins of the server, for the client to collect.  */
    memset((void *)TXM_SHARED_PAGE, 0, 4096);
#endif
    /* Both start threads run once this one waits, the server's first.  */
    serving = module_load(server);
    module_start(serving);
    code = module_run(client, 0);
    module_remove(serving);
    if (code || !ended || taken != total)
        fail("samples-taken", taken);
    if (board_arg("--load"))
    {
        console_puts("LOAD L1 instret=");
        console_dec(load_instret);
        console_puts("\n");
    }
    rec_print("M4", "-", "cycle", samples, REC_WARMUP);
}
