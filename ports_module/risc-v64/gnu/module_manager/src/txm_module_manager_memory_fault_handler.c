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

#include "tx_api.h"
#include "tx_thread.h"
#include "tx_timer.h"
#include "txm_module.h"

VOID    (*_txm_module_manager_fault_notify)(TX_THREAD *, TXM_MODULE_INSTANCE *);

TXM_MODULE_MANAGER_FAULT_INFO


UINT  _txm_module_manager_memory_fault_notify(VOID (*notify_function)(TX_THREAD *, TXM_MODULE_INSTANCE *))
{
    _txm_module_manager_fault_notify =  notify_function;
    return(TX_SUCCESS);
}


/* A synchronous exception of a module other than its request. The trap code
   enters this in S-mode on the kernel stack of the faulting thread, as that
   thread and with interrupts enabled. It never returns.  */
VOID  _txm_module_manager_memory_fault_handler(ULONG64 cause, ULONG64 pc, ULONG64 address, ULONG64 sp)
{
TX_INTERRUPT_SAVE_AREA
TX_THREAD           *thread_ptr, *other, *next;
TX_TIMER            *timer_ptr;
TXM_MODULE_INSTANCE *module_instance;
ULONG               i;

    TX_THREAD_GET_CURRENT(thread_ptr)
    module_instance =  thread_ptr -> tx_thread_module_instance_ptr;

    /* No thread runs before the whole module is stopped.  */
    TX_DISABLE
    _tx_thread_preempt_disable++;
    TX_RESTORE

    _txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_thread_ptr =  thread_ptr;
    _txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_module_ptr =  module_instance;
    _txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_scause =      cause;
    _txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_sepc =        pc;
    _txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_stval =       address;
    _txm_module_manager_memory_fault_info.txm_module_manager_memory_fault_info_sp =          sp;

    timer_ptr =  _tx_timer_created_ptr;
    for (i = _tx_timer_created_count; i; i--)
    {
        if (timer_ptr -> tx_timer_module_instance == module_instance)
            _tx_timer_deactivate(timer_ptr);
        timer_ptr =  timer_ptr -> tx_timer_created_next;
    }
    other =  _tx_thread_created_ptr;
    for (i = _tx_thread_created_count; i; i--)
    {
        next =  other -> tx_thread_created_next;
        if ((other != thread_ptr) && (other -> tx_thread_module_instance_ptr == module_instance))
            _tx_thread_terminate(other);
        other =  next;
    }

    if (_txm_module_manager_fault_notify != TX_NULL)
        (_txm_module_manager_fault_notify)(thread_ptr, module_instance);

    TX_DISABLE
    _tx_thread_preempt_disable--;
    TX_RESTORE
    _tx_thread_terminate(thread_ptr);
    for (;;)
    {
    }
}
