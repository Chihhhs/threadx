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

/* What a module can reach, in lines that rtmux/scripts/milkv-duo reads:
     PTE     a mapping of a page table, neighbours joined; root 0 is the
             resident's, and a module has the one of its window plus 1
     REACH   the module that the following PTE lines are about
     OBJECT  an object of the resident. txm_module_object_pointer_get() gives
             a pointer to any of them to a module that knows its name. That is no
             permission: memory needs a PTE line with U, and the module manager
             checks each service that gets the pointer  */
#include "resident.h"
#include "tx_block_pool.h"
#include "tx_byte_pool.h"
#include "tx_event_flags.h"
#include "tx_mutex.h"
#include "tx_queue.h"
#include "tx_semaphore.h"
#include "tx_thread.h"
#include "tx_timer.h"

static const char *const fields[] = { "V", "R", "W", "X", "U", "G", "A", "D" };

void pte_line(UINT root, ALIGN_TYPE va, ALIGN_TYPE pa, ALIGN_TYPE size, UINT level, ULONG64 entry)
{
    unsigned i;

    console_puts("PTE\t");
    console_dec(root);
    console_puts("\t0x");
    console_hex(va);
    console_puts("\t0x");
    console_hex(pa);
    console_puts("\t0x");
    console_hex(size);
    console_puts("\t");
    console_dec(level);
    console_puts("\t");
    for (i = 0; i < 8; i++)
        console_puts(entry >> i & 1 ? fields[i] : "-");
    console_puts("\t0x");
    console_hex(entry >> 59);
    console_puts("\n");
}

#ifdef TXM_REACH
/* NAME is the member name of the type, in TX_<TYPE>.  */
#define OBJECTS(type, name, first, count)                       \
    do                                                          \
    {                                                           \
        type *object = first;                                   \
        ULONG n;                                                \
        for (n = 0; n < count; n++)                             \
        {                                                       \
            object_line(#name, object->tx_##name##_name);       \
            object = object->tx_##name##_created_next;          \
        }                                                       \
    } while (0)

static void object_line(const char *type, const char *name)
{
    console_puts("OBJECT\t");
    console_puts(type);
    console_puts("\t");
    console_puts(name ? name : "-");
    console_puts("\n");
}

/* The module is loaded and not started, so every object is the resident's.  */
void reach_report(const char *name)
{
    console_puts("REACH\t");
    console_puts(name);
    console_puts("\n");
    _txm_module_manager_mm_dump(pte_line);
    OBJECTS(TX_THREAD, thread, _tx_thread_created_ptr, _tx_thread_created_count);
    OBJECTS(TX_TIMER, timer, _tx_timer_created_ptr, _tx_timer_created_count);
    OBJECTS(TX_QUEUE, queue, _tx_queue_created_ptr, _tx_queue_created_count);
    OBJECTS(TX_EVENT_FLAGS_GROUP, event_flags_group, _tx_event_flags_created_ptr, _tx_event_flags_created_count);
    OBJECTS(TX_SEMAPHORE, semaphore, _tx_semaphore_created_ptr, _tx_semaphore_created_count);
    OBJECTS(TX_MUTEX, mutex, _tx_mutex_created_ptr, _tx_mutex_created_count);
    OBJECTS(TX_BLOCK_POOL, block_pool, _tx_block_pool_created_ptr, _tx_block_pool_created_count);
    OBJECTS(TX_BYTE_POOL, byte_pool, _tx_byte_pool_created_ptr, _tx_byte_pool_created_count);
}
#endif
