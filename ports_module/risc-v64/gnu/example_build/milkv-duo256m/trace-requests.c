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

/* What a traced module asks of tm-trace.c. Nothing that the module
   passes is used before it is checked, and a refusal changes nothing.  */
#include "resident.h"
#include "tm-operation.h"

/* As many as tm-operation.c puts into a block. It bounds the time of a request.  */
#define READ_MOST               (4096 / sizeof(struct tm_trace_record))

static struct tm_trace_info stopped;    /* what there is to read */

static int writable(TXM_MODULE_INSTANCE *module, ALIGN_TYPE to, ALIGN_TYPE size)
{
    return !(to & 7) && TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module, to, size);
}

UINT trace_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    TXM_MODULE_INSTANCE *module = tx_thread_identify()->tx_thread_module_instance_ptr;
    char name[32];
    ALIGN_TYPE i;

    switch (request)
    {
    case REQUEST_TRACE_OPTION:
        if (b == 0 || b > sizeof name)
            return TX_SIZE_ERROR;
        if (!TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(module, a, b) ||
            !writable(module, c, sizeof(unsigned long)))
            return TXM_MODULE_INVALID_MEMORY;
        /* Another thread of the module could change it after a check.  */
        for (i = 0; i < b; i++)
            name[i] = ((const char *)a)[i];
        name[b - 1] = 0;
        *(unsigned long *)c = board_arg_value(name, *(unsigned long *)c);
        return TX_SUCCESS;
    case REQUEST_TRACE_START:
        if (a & 3 || !TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(module, a, sizeof(uint32_t)))
            return TXM_MODULE_INVALID_MEMORY;
        stopped.records = 0;
        tm_trace_start((const volatile uint32_t *)a);
        return TX_SUCCESS;
    case REQUEST_TRACE_STOP:
        if (!writable(module, a, sizeof stopped))
            return TXM_MODULE_INVALID_MEMORY;
        tm_trace_stop(&stopped);
        *(struct tm_trace_info *)a = stopped;
        return TX_SUCCESS;
    case REQUEST_TRACE_READ:
        if (c == 0 || c > READ_MOST || a > stopped.records || c > stopped.records - a)
            return TX_SIZE_ERROR;
        if (!writable(module, b, c * sizeof(struct tm_trace_record)))
            return TXM_MODULE_INVALID_MEMORY;
        tm_trace_read(a, (struct tm_trace_record *)b, (unsigned)c);
        return TX_SUCCESS;
    case REQUEST_TRACE_DESCRIBE:
        tm_trace_describe();
        return TX_SUCCESS;
    case REQUEST_TRACE_DEADLINE:
        if (!writable(module, a, sizeof(uint64_t)))
            return TXM_MODULE_INVALID_MEMORY;
        *(uint64_t *)a = hwtimer_deadline;
        return TX_SUCCESS;
    default:
        return TX_NOT_AVAILABLE;
    }
}

/* Before the module's memory goes away: a module that failed did not stop the
   trace, and its gate is there.  */
void trace_close(void)
{
    tm_trace_stop(&stopped);
}
