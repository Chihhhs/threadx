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

/* The module in window 1 that has to go on while another one faults. Its first
   data word is what that one tries to overwrite.  */
#include "tests.h"

ULONG64         probe_word = 0x9e0be9e0be9e0beUL;

VOID txm_module_start(ULONG input)
{
    (VOID)input;
    txm_module_application_request(REQUEST_EXIT, 0, 0, 0);
    for (;;)
    {
        tx_thread_sleep(1);
        if (*(volatile ULONG64 *)&probe_word == 0x9e0be9e0be9e0beUL)
            txm_module_application_request(REQUEST_BEAT, 0, 0, 0);
    }
}
