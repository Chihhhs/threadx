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

/* What a module asks of the resident with txm_module_application_request().  */
#ifndef REQUESTS_H
#define REQUESTS_H

#define REQUEST_WRITE           1       /* text, length */
#define REQUEST_EXIT            2       /* 0: passed, 1: failed, 2: reported an error */
/* Thread-Metric's own: event 0x24 of the C906, which a module may not read. Not
   available without the argument --event24.  */
#define REQUEST_EVENT24         7       /* unsigned long * */
/* The tests' own.  */
#define REQUEST_ECHO            3       /* a, ~a, a ^ ECHO_KEY */
#define REQUEST_INFO            4       /* struct test_info * */
#define REQUEST_CASE            5       /* name, length, passed */
#define REQUEST_BEAT            6

/* The M2 fixture's own.  */
#define REQUEST_M2_SETUP        16      /* struct m2_setup * */
#define REQUEST_M2_START        17
#define REQUEST_M2_SAMPLE       18      /* const struct m2_sample * */
#define REQUEST_M2_END          19      /* instructions of load L1 */

/* The M3 fixture's own.  */
#define REQUEST_M3_SETUP        20      /* struct m3_setup * */
#define REQUEST_M3_START        21      /* the last tick was release 0 */
#define REQUEST_M3_SAMPLE       22      /* sequence number, time after the wake */
#define REQUEST_M3_END          23      /* instructions of load L1 */

/* The M5 fixture's own.  */
#define REQUEST_M5_SETUP        24      /* struct m5_setup * */
#define REQUEST_M5_SAMPLE       25      /* const struct m5_sample * */
#define REQUEST_M5_END          26      /* instructions of load L1 */

/* The M4 fixture's own.  */
#define REQUEST_M4_SETUP        27      /* struct m4_setup * */
#define REQUEST_M4_SAMPLE       28      /* sequence number, t0, t3 in cycle */
#define REQUEST_M4_END          29      /* instructions of load L1 */

/* The M7 fixture's own.  */
#define REQUEST_M7_SETUP        30      /* struct m7_setup * */
#define REQUEST_M7_START        31      /* the time at which the spin starts */
#define REQUEST_M7_END          32

/* The M6 fixture's own.  */
#define REQUEST_M6_SETUP        33      /* struct m6_setup * */
#define REQUEST_M6_START        34      /* an interval */
#define REQUEST_M6_SAMPLE       35      /* its number, edges, semaphore pairs */
#define REQUEST_M6_END          36

/* The traced modules' own: the tm_trace_*() of tm-operation.h. Not
   available in any other resident.  */
#define REQUEST_TRACE_OPTION    37      /* name, its size, unsigned long *: in the fallback */
#define REQUEST_TRACE_START     38      /* const uint32_t *: the gate */
#define REQUEST_TRACE_STOP      39      /* struct tm_trace_info * */
#define REQUEST_TRACE_READ      40      /* first, struct tm_trace_record *, count */
#define REQUEST_TRACE_DESCRIBE  41
#define REQUEST_TRACE_DEADLINE  42      /* uint64_t *: the comparator of the last tick */

/* The page that modules may share when the resident maps it into them.  */
#define TXM_SHARED_PAGE         0x84800000UL

#define ECHO_KEY                0x5a5aa5a5c3c33c3cUL

struct test_info
{
    unsigned long   kind;               /* which fault */
    unsigned long   target;             /* the address it goes to */
    unsigned long   slot;               /* window of this module */
    unsigned long   other;              /* data of the other module */
    unsigned long   shared;             /* page that is enabled for the module */
    unsigned long   resident;           /* top of a part of resident memory */
    unsigned long   stop;               /* enough requests and preemptions */
};

struct m2_setup
{
    unsigned long   total;              /* edges, the warm-up included */
    unsigned long   load;               /* 1: load L1 */
    unsigned long   lose;               /* do not report this sample */
};

struct m3_setup
{
    unsigned long   total;              /* releases, the warm-up included */
    unsigned long   load;               /* priority of load L1, 0: none */
    unsigned long   lose, miss, early, early_by;    /* see m3_resident.c */
};

struct m4_setup
{
    unsigned long   total;              /* round trips, the warm-up included */
    unsigned long   load;               /* priority of load L1, 0: none */
    unsigned long   lose;               /* do not report this sample */
    unsigned long   corrupt;            /* spoil this reply, counted from 1, 0: none */
};

struct m5_setup
{
    unsigned long   total;              /* pairs, the warm-up included */
    unsigned long   load;               /* priority of load L1, 0: none */
    unsigned long   lose;               /* do not report this sample */
};

struct m6_setup
{
    unsigned long   total;              /* intervals */
    unsigned long   length;             /* of one in time ticks */
    unsigned long   lose;               /* do not report this one */
};

struct m7_setup
{
    unsigned long   length;             /* of the spin in time ticks */
    unsigned long   hang;               /* 1: never end */
};

/* The module's stamps of one pair, in cycle: see m5_resident.c.  */
struct m5_sample
{
    unsigned long   seq, a, t0, t2, t3;
};

/* The module's stamps of one edge, in cycle; the resident has t1 and t2.  */
struct m2_sample
{
    unsigned long   seq, t0, t2b, t3;
};

#endif
