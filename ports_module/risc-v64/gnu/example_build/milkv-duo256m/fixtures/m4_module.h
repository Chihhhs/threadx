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

/* What the client and the server of M4 do alike before their threads run.  */
#ifndef M4_MODULE_H
#define M4_MODULE_H

#include "module.h"
#include "operation.h"

#define BYTES                   32
#define WINDOW                  0x200000UL      /* TXM_MODULE_WINDOW_SIZE; there are two */

#ifdef TM_TRACE
/* In the page that both modules may write; the resident clears it.  */
#define box                     (*(struct tm_operation_box *)TXM_SHARED_PAGE)
#endif

static TX_QUEUE *requests, *replies;
static struct m4_setup setup;
static const struct m4_setup read_only;

static inline UINT refused(ALIGN_TYPE pointer)
{
    return request(REQUEST_M4_SETUP, pointer, 0, 0) == TXM_MODULE_INVALID_MEMORY;
}

/* The queues are the resident's; a module finds them by name.  */
static inline void prepare(void)
{
    static CHAR requests_name[] = "m4-requests", replies_name[] = "m4-replies";

    if (request(REQUEST_M4_SETUP, (ALIGN_TYPE)&setup, 0, 0) ||
        txm_module_object_pointer_get_extended(TXM_QUEUE_OBJECT, requests_name, sizeof requests_name - 1,
                                               (VOID **)&requests) ||
        txm_module_object_pointer_get_extended(TXM_QUEUE_OBJECT, replies_name, sizeof replies_name - 1,
                                               (VOID **)&replies))
        fail("CASE module-setup FAIL\n");
    /* A queue is in resident memory, which no request may write.  */
    if (!refused((ALIGN_TYPE)requests))
        fail("CASE bad-pointer-refused FAIL\n");
    /* The same place in the other module, which is mapped but not for this one.  */
    if (!refused((ALIGN_TYPE)&setup ^ WINDOW))
        fail("CASE other-module-refused FAIL\n");
    if (!refused((ALIGN_TYPE)&read_only))
        fail("CASE read-only-refused FAIL\n");
    if (!refused(page_end()))
        fail("CASE page-end-refused FAIL\n");
}

#endif
