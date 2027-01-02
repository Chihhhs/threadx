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

/* The marks of a traced fixture (task L), which are nothing in any other. They
   stand beside the fixture's own stamps, outside the span that is traced. What
   each does is in tm-operation.h of the Thread-Metric tree; where they have to be
   is in docs/wcet/operations.tsv of RTMux, whose decompose.py compares the two.  */
#ifndef OPERATION_H
#define OPERATION_H

#ifdef TM_TRACE
#include <string.h>
#include "tm-operation.h"

/* Not 0 when the trace is incomplete; a CASE line has said why.  */
#define TM_OPERATION_FINISH()   tm_operation_finish()

/* The round of an M4 request: bytes 4 to 7 are its number from 0.  */
static inline uint64_t operation_of(const void *message)
{
    uint32_t sequence;

    memcpy(&sequence, (const char *)message + 4, sizeof sequence);
    return (uint64_t)sequence + 1;
}
#else
#define TM_OPERATION_BEGIN(context)             ((void)0)
#define TM_OPERATION_PASS(from, to)             ((void)0)
#define TM_OPERATION_TAKE(context)              ((void)0)
#define TM_OPERATION_END(context)               ((void)0)
#define TM_OPERATION_ARRIVE(context)            ((void)0)
#define TM_OPERATION_ARM(context)               ((void)0)
#define TM_OPERATION_BEGAN(context, stamp)      ((void)0)
#define TM_OPERATION_RELEASE(context, deadline) ((void)0)
#define TM_OPERATION_POST(context, box, id)     ((void)0)
#define TM_OPERATION_COLLECT(context, box)      ((void)0)
#define TM_OPERATION_FINISH()                   0
#endif

#endif
