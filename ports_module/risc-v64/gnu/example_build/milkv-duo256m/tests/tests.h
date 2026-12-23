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

/* Shared by the two halves of each test: the module's, built with TXM_MODULE,
   and the resident's.  */
#ifndef TESTS_H
#define TESTS_H

#include "txm_module.h"
#include "requests.h"

#define CONTEXT_REQUESTS        100000UL
#define CONTEXT_PREEMPTIONS     100000UL
#define CONTEXT_ROUNDS          50000UL     /* two switches between modules each */

#define FAULT_RESIDENT_DATA     0
#define FAULT_OTHER_MODULE      1
#define FAULT_OWN_TEXT          2
#define FAULT_FETCH_UNMAPPED    3
#define FAULT_GUARD_PAGE        4
#define FAULT_PRIVILEGED        5
#define FAULT_KINDS             6

#ifdef TXM_MODULE
UINT object(UINT type, CHAR *name, VOID *pointer);
VOID info_get(struct test_info *info);
VOID report(CHAR *name, UINT passed);
VOID finish(UINT code);

/* regs.S. Both return 0 when every register held its value. sp, if not 0, is
   what the stack pointer is while they run.  */
UINT regs_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c, ALIGN_TYPE sp);
UINT regs_spin(ALIGN_TYPE loops, ALIGN_TYPE sp);
#else
#include "resident.h"
void context_run(void);
void fault_run(void);
void parameters_run(void);
UINT context_echo(ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c);
void test_info_set(UINT slot, const struct test_info *info);
extern volatile unsigned long test_beats;

/* storm.c: a timer interrupt every few microseconds that puts the semaphore.  */
struct storm { unsigned long total, user, request, scheduler; };
extern volatile struct storm storm;
void storm_start(TX_SEMAPHORE *semaphore);
void storm_stop(void);
#endif

#endif
