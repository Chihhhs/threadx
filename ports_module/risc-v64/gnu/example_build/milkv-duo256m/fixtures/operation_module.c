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

/* What tm-operation.c and its helpers of the Thread-Metric tree need in the module
   of a traced fixture.  */
#include <stdlib.h>
#include "requests.h"
#include "tm_api.h"
#include "txm_module.h"

/* One request per line.  */
void tm_putchar(int c)
{
    static char line[256];
    static unsigned used;

    line[used++] = (char)c;
    if (c != '\n' && used < sizeof line)
        return;
    txm_module_application_request(REQUEST_WRITE, (ALIGN_TYPE)line, used, 0);
    used = 0;
}

void exit(int code)
{
    txm_module_application_request(REQUEST_EXIT, code != 0, 0, 0);
    for (;;)
        tx_thread_suspend(tx_thread_identify());
}
