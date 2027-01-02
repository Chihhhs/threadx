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

#ifndef RESIDENT_H
#define RESIDENT_H

#include "board.h"
#include "tx_api.h"
#include "txm_module.h"
#include "requests.h"

#define TXM_MODULES_START       0x84000000UL
#define TXM_MODULES_COUNT       2

/* The modules linked into the image; the Makefile writes the table.  */
struct module_image
{
    const char          *name;
    const unsigned char *start, *end;
    unsigned long       slot;
};
extern const struct module_image module_images[];
extern const unsigned long module_image_count;

extern TXM_MODULE_INSTANCE modules[TXM_MODULES_COUNT];
extern TX_SEMAPHORE module_done;        /* put at an exit and at a fault */
extern volatile int module_exit_code;   /* -1: none yet, -2: it faulted */
extern TXM_MODULE_MANAGER_MEMORY_FAULT_INFO _txm_module_manager_memory_fault_info;

const struct module_image *module_find(const char *name);
TXM_MODULE_INSTANCE *module_load(const struct module_image *image);
void module_start(TXM_MODULE_INSTANCE *module);
int module_wait(unsigned long seconds);
void module_remove(TXM_MODULE_INSTANCE *module);
int module_run(const struct module_image *image, int irq);
void check(const char *name, int passed);
void must(const char *what, UINT status);

/* reach.c: a line for a mapping, for _txm_module_manager_mm_dump(), and all that
   a loaded module can reach.  */
void pte_line(UINT root, ALIGN_TYPE va, ALIGN_TYPE pa, ALIGN_TYPE size, UINT level, ULONG64 entry);
void reach_report(const char *name);

/* The tests' part of the resident, in tests/.  */
UINT test_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c);
int test_run(void);

/* The traced build's part, trace-requests.c.  */
UINT trace_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c);
void trace_close(void);

/* The metric fixture's part, in fixtures/. Its sample records take what lies
   between the image and the module windows, from the first 2 MiB boundary on,
   so that large pages map them.  */
UINT fixture_request(ULONG request, ALIGN_TYPE a, ALIGN_TYPE b, ALIGN_TYPE c);
void fixture_run(void);
extern char _end[];
#define RECORDS_START           (((unsigned long)_end + 0x1fffffUL) & ~0x1fffffUL)

#endif
