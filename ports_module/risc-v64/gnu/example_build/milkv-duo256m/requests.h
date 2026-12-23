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
/* The tests' own.  */
#define REQUEST_ECHO            3       /* a, ~a, a ^ ECHO_KEY */
#define REQUEST_INFO            4       /* struct test_info * */
#define REQUEST_CASE            5       /* name, length, passed */
#define REQUEST_BEAT            6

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

#endif
