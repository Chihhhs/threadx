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

/* Metric M4 on TXM, the client's module: see m4_resident.c. The timed part is that
   of the plain m4_ipc.c, statement for statement, in user mode. The load is here,
   as it is beside the client there.  */
#include "m4_module.h"

static ULONG64 stacks[2][512];

static VOID client_entry(ULONG input)
{
    ULONG64 req[BYTES / 8], rep[BYTES / 8];
    unsigned i;

    (void)input;
    memset(req, 0xa5, sizeof req);
    ((unsigned char *)req)[0] = 0;
    for (i = 0; i < setup.total; i++)
    {
        uint64_t t0, t3;
        UINT sent, got;

        memcpy((unsigned char *)req + 4, &i, sizeof i);
        TM_OPERATION_BEGIN(0);
        t0 = rdcycle();
        sent = tx_queue_send(requests, req, TX_WAIT_FOREVER);
        got = tx_queue_receive(replies, rep, TX_WAIT_FOREVER);
        t3 = rdcycle();
        TM_OPERATION_END(0);
        TM_OPERATION_COLLECT(1, &box);
        if (sent || got || memcmp(req, rep, sizeof req))
            fail("CASE round-trip FAIL\n");
        if (i != setup.lose && request(REQUEST_M4_SAMPLE, i, t0, t3))
            fail("CASE sample-refused FAIL\n");
    }
    if (request(REQUEST_M4_END, load_instret(), 0, 0))
        fail("CASE end-refused FAIL\n");
    if (TM_OPERATION_FINISH())
        fail("CASE trace FAIL\n");
    request(REQUEST_EXIT, 0, 0, 0);
}

VOID txm_module_start(ULONG input)
{
    (void)input;
    prepare();
    if (start("m4 client", client_entry, &stacks[0], 2) ||
        (setup.load && start("m4 load", load_entry, &stacks[1], (UINT)setup.load)))
        fail("CASE module-setup FAIL\n");
}
