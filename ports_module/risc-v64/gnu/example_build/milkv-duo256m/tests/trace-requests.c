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


/* Requests that ../trace-requests.c has to refuse, and their neighbours that it
   has to take. The module runs in the resident of the traced tm-all.  */
#include <string.h>
#include "requests.h"
#include "tm-operation.h"
#include "txm_module.h"

#define INVALID         TXM_MODULE_INVALID_MEMORY
#define RESIDENT        0x80200000UL            /* its first page */
#define WINDOW          0x84000000UL            /* of this module */
#define WINDOW_SIZE     0x200000UL
#define UNUSED_REQUEST  0x7fff                  /* far from every number in requests.h */
#define KEPT            0x5a5a5a5a5a5a5a5aUL

#define A(x)            ((ALIGN_TYPE)(x))

static const char       option[] = "--no-such-option";
static const ULONG64    constant[sizeof(struct tm_trace_info) / 8] = { KEPT };
static ULONG64          data[sizeof(struct tm_trace_info) / 8 + 1];
static struct tm_trace_record records[2];
static const uint32_t   gate;
extern char             __txm_bss_end[];        /* module.ld; no page follows its page */
static UINT             failed;

static VOID say(const char *text)
{
    txm_module_application_request(REQUEST_WRITE, A(text), strlen(text), 0);
}

static VOID check(const char *name, UINT passed)
{
    say("CASE ");
    say(name);
    say(passed ? " PASS\n" : " FAIL\n");
    failed |= !passed;
}

static VOID want(const char *name, UINT status, ULONG id, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c)
{
    check(name, txm_module_application_request(id, a, b, c) == status);
}

VOID txm_module_start(ULONG input)
{
    ALIGN_TYPE end = ((A(__txm_bss_end) + 4095) & ~4095UL) - 8;     /* the last 8 bytes */
    struct tm_trace_info info;
    UINT i, kept = 1;

    (VOID)input;
    for (i = 0; i < sizeof data / sizeof data[0]; i++)
        data[i] = KEPT;

    want("start-null", INVALID, REQUEST_TRACE_START, 0, 0, 0);
    want("start-resident", INVALID, REQUEST_TRACE_START, RESIDENT, 0, 0);
    want("start-other-window", INVALID, REQUEST_TRACE_START, WINDOW + WINDOW_SIZE, 0, 0);
    want("start-unmapped", INVALID, REQUEST_TRACE_START, WINDOW + WINDOW_SIZE - 4096, 0, 0);
    want("start-wraps", INVALID, REQUEST_TRACE_START, ~3UL, 0, 0);
    want("start-odd", INVALID, REQUEST_TRACE_START, A(data) + 1, 0, 0);

    want("stop-read-only", INVALID, REQUEST_TRACE_STOP, A(constant), 0, 0);
    want("stop-resident", INVALID, REQUEST_TRACE_STOP, RESIDENT, 0, 0);
    want("stop-odd", INVALID, REQUEST_TRACE_STOP, A(data) + 4, 0, 0);
    want("stop-page-end", INVALID, REQUEST_TRACE_STOP, end, 0, 0);

    want("read-before-stop", TX_SIZE_ERROR, REQUEST_TRACE_READ, 0, A(records), 1);
    want("read-wraps", TX_SIZE_ERROR, REQUEST_TRACE_READ, ~0UL, A(records), 2);
    want("read-nothing", TX_SIZE_ERROR, REQUEST_TRACE_READ, 0, A(records), 0);

    want("option-no-name", TX_SIZE_ERROR, REQUEST_TRACE_OPTION, A(option), 0, A(data));
    want("option-long-name", TX_SIZE_ERROR, REQUEST_TRACE_OPTION, A(option), 33, A(data));
    want("option-resident-name", INVALID, REQUEST_TRACE_OPTION, RESIDENT, 8, A(data));
    want("option-read-only-value", INVALID, REQUEST_TRACE_OPTION, A(option), sizeof option, A(constant));

    want("deadline-null", INVALID, REQUEST_TRACE_DEADLINE, 0, 0, 0);
    want("deadline-read-only", INVALID, REQUEST_TRACE_DEADLINE, A(constant), 0, 0);
    want("deadline-resident", INVALID, REQUEST_TRACE_DEADLINE, RESIDENT, 0, 0);
    want("deadline-other-window", INVALID, REQUEST_TRACE_DEADLINE, WINDOW + WINDOW_SIZE, 0, 0);
    want("deadline-wraps", INVALID, REQUEST_TRACE_DEADLINE, ~7UL, 0, 0);
    want("deadline-odd", INVALID, REQUEST_TRACE_DEADLINE, A(data) + 4, 0, 0);

    want("unknown-request", TX_NOT_AVAILABLE, UNUSED_REQUEST, A(data), A(data), 1);

    for (i = 0; i < sizeof data / sizeof data[0]; i++)
        kept &= data[i] == KEPT;
    check("refusals-wrote-nothing", kept);

    /* What a traced module asks for. After the refusals, as those of read need
       that nothing was traced.  */
    want("option", TX_SUCCESS, REQUEST_TRACE_OPTION, A(option), sizeof option, A(data));
    check("option-fallback", data[0] == KEPT);
    want("deadline", TX_SUCCESS, REQUEST_TRACE_DEADLINE, end, 0, 0);
    check("deadline-value", *(ULONG64 *)end != 0 && *(ULONG64 *)end != KEPT);
    want("start", TX_SUCCESS, REQUEST_TRACE_START, A(&gate), 0, 0);
    want("stop", TX_SUCCESS, REQUEST_TRACE_STOP, A(&info), 0, 0);
    want("read-past-the-end", TX_SIZE_ERROR, REQUEST_TRACE_READ, info.records, A(records), 1);

    txm_module_application_request(REQUEST_EXIT, failed, 0, 0);
    tx_thread_suspend(tx_thread_identify());
}
