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

#include <string.h>
#include "tests.h"

UINT object(UINT type, CHAR *name, VOID *pointer)
{
    return txm_module_object_pointer_get_extended(type, name, (UINT)strlen(name), (VOID **)pointer);
}

VOID info_get(struct test_info *info)
{
    txm_module_application_request(REQUEST_INFO, (ALIGN_TYPE)info, 0, 0);
}

VOID report(CHAR *name, UINT passed)
{
    txm_module_application_request(REQUEST_CASE, (ALIGN_TYPE)name, strlen(name), passed);
}

VOID finish(UINT code)
{
    txm_module_application_request(REQUEST_EXIT, code, 0, 0);
    tx_thread_suspend(tx_thread_identify());
}
