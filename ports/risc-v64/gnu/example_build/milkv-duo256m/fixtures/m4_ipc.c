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

/* Metric M4: a 32-byte request and its 32-byte reply between two threads, over
   two queues that hold one message each. Words 0 and 1 of a request follow the
   RTMux fixture: an opcode byte, then the sequence number. --corrupt=<n> spoils
   the last byte of the nth reply, which has to fail the run.  */
#include "operation.h"
#include "record.h"

#define BYTES                   32

static TX_THREAD server_thread, client_thread;
static TX_QUEUE requests, replies;
static ULONG64 request_slot[BYTES / 8], reply_slot[BYTES / 8];
#ifdef TM_TRACE
static struct tm_operation_box box;
#endif

static VOID server_entry(ULONG input)
{
    ULONG64 m[BYTES / 8];
    unsigned corrupt = (unsigned)board_arg_value("--corrupt", 0), n = 0;

    (void)input;
    for (;;)
    {
        must("receive", tx_queue_receive(&requests, m, TX_WAIT_FOREVER));
        TM_OPERATION_POST(1, &box, operation_of(m));
        if (++n == corrupt)
            ((unsigned char *)m)[BYTES - 1] ^= 1;
        must("reply", tx_queue_send(&replies, m, TX_WAIT_FOREVER));
    }
}

static VOID client_entry(ULONG input)
{
    ULONG64 req[BYTES / 8], rep[BYTES / 8];
    unsigned i;

    (void)input;
    memset(req, 0xa5, sizeof req);
    ((unsigned char *)req)[0] = 0;
    for (i = 0; i < samples + REC_WARMUP; i++)
    {
        uint64_t t0, t3;
        UINT sent, got;

        memcpy((unsigned char *)req + 4, &i, sizeof i);
        TM_OPERATION_BEGIN(0);
        t0 = rdcycle();
        sent = tx_queue_send(&requests, req, TX_WAIT_FOREVER);
        got = tx_queue_receive(&replies, rep, TX_WAIT_FOREVER);
        t3 = rdcycle();
        TM_OPERATION_END(0);
        TM_OPERATION_COLLECT(1, &box);
        if (sent || got || memcmp(req, rep, sizeof req))
            fail("round-trip", i);
        if (i >= REC_WARMUP)
        {
            records[i - REC_WARMUP].seq = i - REC_WARMUP;
            records[i - REC_WARMUP].d3 = rec_span(t3 - t0);
        }
    }
    if (TM_OPERATION_FINISH())
        board_finish(1);
    load_report();
    rec_print("M4", "-", "cycle", samples, REC_WARMUP);
    board_finish(0);
}

VOID tx_application_define(VOID *memory)
{
    rec_init(memory, 1000000);
    must("queue", tx_queue_create(&requests, "requests", BYTES / sizeof(ULONG), request_slot, sizeof request_slot));
    must("queue", tx_queue_create(&replies, "replies", BYTES / sizeof(ULONG), reply_slot, sizeof reply_slot));
    thread_start(&server_thread, server_entry, 1);
    thread_start(&client_thread, client_entry, 2);
    load_start();
}
