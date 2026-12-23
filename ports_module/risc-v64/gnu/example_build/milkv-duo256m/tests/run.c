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

/* The resident's side of the test modes.  */
#include <string.h>
#include "tests.h"

volatile unsigned long test_beats;
static struct test_info test_infos[TXM_MODULES_COUNT];

void test_info_set(UINT slot, const struct test_info *info)
{
    test_infos[slot] = *info;
}

UINT test_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;
    char name[64];

    switch (request)
    {
    case REQUEST_ECHO:
        return context_echo(a, b, c);
    case REQUEST_BEAT:
        test_beats++;
        return TX_SUCCESS;
    case REQUEST_INFO:
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, a, sizeof(struct test_info)))
            return TXM_MODULE_INVALID_MEMORY;
        *(struct test_info *)a = test_infos[module->txm_module_instance_slot];
        return TX_SUCCESS;
    case REQUEST_CASE:
        if (b == 0 || b >= sizeof name || !TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(module, a, b))
            return TXM_MODULE_INVALID_MEMORY;
        memcpy(name, (const void *)a, b);
        name[b] = 0;
        check(name, c != 0);
        return TX_SUCCESS;
    }
    return TX_NOT_AVAILABLE;
}

int test_run(void)
{
    if (!strcmp(board_mode, "txm-context"))
        context_run();
    else if (!strcmp(board_mode, "txm-protection"))
    {
        fault_run();
        parameters_run();
    }
    else
        return 0;
    return 1;
}
