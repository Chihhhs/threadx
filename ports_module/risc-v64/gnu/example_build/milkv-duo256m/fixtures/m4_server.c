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

/* Metric M4 on TXM, the server's module: see m4_resident.c. The loop is that of
   the plain m4_ipc.c, in user mode.  */
#include "m4_module.h"

static ULONG64 stack[1][512];

static VOID server_entry(ULONG input)
{
    ULONG64 m[BYTES / 8];
    unsigned corrupt = (unsigned)setup.corrupt, n = 0;

    (void)input;
    for (;;)
    {
        if (tx_queue_receive(requests, m, TX_WAIT_FOREVER))
            fail("CASE receive FAIL\n");
        TM_OPERATION_POST(1, &box, operation_of(m));
        if (++n == corrupt)
            ((unsigned char *)m)[BYTES - 1] ^= 1;
        if (tx_queue_send(replies, m, TX_WAIT_FOREVER))
            fail("CASE reply FAIL\n");
    }
}

VOID txm_module_start(ULONG input)
{
    (void)input;
    prepare();
    if (start("m4 server", server_entry, &stack[0], 1))
        fail("CASE module-setup FAIL\n");
}
