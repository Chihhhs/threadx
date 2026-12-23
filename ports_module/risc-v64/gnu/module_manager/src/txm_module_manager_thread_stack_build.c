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

#define TX_SOURCE_CODE

#include <stddef.h>
#include "tx_api.h"
#include "tx_thread.h"
#include "txm_module.h"

_Static_assert(offsetof(TX_THREAD, tx_thread_run_count) == TXM_THREAD_RUN_COUNT, "run count");
_Static_assert(offsetof(TX_THREAD, tx_thread_stack_ptr) == TXM_THREAD_STACK_PTR, "stack pointer");
_Static_assert(offsetof(TX_THREAD, tx_thread_time_slice) == TXM_THREAD_TIME_SLICE, "time slice");
_Static_assert(offsetof(TX_THREAD, tx_thread_module_satp) == TXM_THREAD_SATP, "satp");
_Static_assert(offsetof(TX_THREAD, tx_thread_module_user_pc) == TXM_THREAD_USER_PC, "user pc");
_Static_assert(offsetof(TX_THREAD, tx_thread_module_user_sp) == TXM_THREAD_USER_SP, "user sp");
_Static_assert(offsetof(TX_THREAD, tx_thread_module_user_sstatus) == TXM_THREAD_USER_SSTATUS, "user sstatus");

static ULONG64  *frame_build(ALIGN_TYPE stack_end, ALIGN_TYPE entry, ULONG64 sstatus)
{
ULONG64 *frame =  (ULONG64 *) ((stack_end & ~15UL) - TXM_FRAME_SIZE);
UINT    i;

    for (i = 0; i < (TXM_FRAME_SIZE / 8); i++)
        frame[i] =  0;
    frame[TXM_FRAME_TYPE / 8] =     1;
    frame[TXM_FRAME_SEPC / 8] =     entry;
    frame[TXM_FRAME_SSTATUS / 8] =  sstatus | TXM_SSTATUS_SPIE | TXM_SSTATUS_FS_INITIAL;
    return(frame);
}


/* A resident thread: unlike the port's own, the frame says that it returns to
   S-mode, which the restore code here obeys.  */
VOID  _tx_thread_stack_build(TX_THREAD *thread_ptr, VOID (*function_ptr)(VOID))
{
    thread_ptr -> tx_thread_stack_ptr =
        frame_build((ALIGN_TYPE) thread_ptr -> tx_thread_stack_end, (ALIGN_TYPE) function_ptr, TXM_SSTATUS_SPP);
}


/* A module thread: the frame lies on the kernel stack and returns to U-mode.
   tx_thread_stack_ptr holds the entry information, which is just above the
   thread's own stack.  */
VOID  _txm_module_manager_thread_stack_build(TX_THREAD *thread_ptr, VOID (*shell_function)(TX_THREAD *, TXM_MODULE_INSTANCE *))
{
TXM_MODULE_INSTANCE *module_instance =  thread_ptr -> tx_thread_module_instance_ptr;
ALIGN_TYPE          entry_info =        (ALIGN_TYPE) thread_ptr -> tx_thread_stack_ptr;
ULONG64             *frame;

    /* A trap from user mode starts here, so it has to have the ABI's alignment.  */
    thread_ptr -> tx_thread_module_kernel_stack_end =
        (VOID *) (((ALIGN_TYPE) thread_ptr -> tx_thread_module_kernel_stack_end) & ~15UL);

    frame =  frame_build((ALIGN_TYPE) thread_ptr -> tx_thread_module_kernel_stack_end, (ALIGN_TYPE) shell_function, 0);
    frame[TXM_FRAME_A0 / 8] =       (ULONG64) thread_ptr;
    frame[TXM_FRAME_A1 / 8] =       entry_info;
    frame[TXM_FRAME_USER_SP / 8] =  entry_info & ~15UL;

    thread_ptr -> tx_thread_module_satp =  module_instance -> txm_module_instance_satp;
    thread_ptr -> tx_thread_stack_ptr =    frame;
}
