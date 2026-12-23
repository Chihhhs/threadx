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

#ifndef TXM_MODULE
#define TXM_MODULE
#endif

#ifndef TX_SOURCE_CODE
#define TX_SOURCE_CODE
#endif

#include "txm_module.h"

TXM_MODULE_THREAD_ENTRY_INFO    *_txm_module_entry_info;
ALIGN_TYPE                      (*_txm_module_kernel_call_dispatcher)(ULONG kernel_request, ALIGN_TYPE param_1, ALIGN_TYPE param_2, ALIGN_TYPE param3);

/* From module.ld.  */
extern ULONG64  __txm_data_load[], __txm_data_start[], __txm_data_end[], __txm_bss_end[];


/* Every thread of a module starts here, in user mode. thread_info lies above
   the thread's stack.  */
VOID  _txm_module_thread_shell_entry(TX_THREAD *thread_ptr, TXM_MODULE_THREAD_ENTRY_INFO *thread_info)
{
#ifndef TX_DISABLE_NOTIFY_CALLBACKS
VOID                (*entry_exit_notify)(TX_THREAD *, UINT);
#endif
volatile ULONG64    *to;
ULONG64             *from;

    if (thread_info -> txm_module_thread_entry_info_start_thread)
    {
        /* The start thread sets the module's data up; volatile keeps the
           compiler from calling memcpy() and memset() for it.  */
        from =  __txm_data_load;
        for (to = __txm_data_start; to < __txm_data_end; )
            *to++ =  *from++;
        for (; to < __txm_bss_end; )
            *to++ =  0;

        _txm_module_entry_info =               thread_info;
        _txm_module_kernel_call_dispatcher =   thread_info -> txm_module_thread_entry_info_kernel_call_dispatcher;

        /* The manager created the callback thread but did not start it.  */
        _txe_thread_resume(thread_info -> txm_module_thread_entry_info_callback_request_thread);
    }

#ifndef TX_DISABLE_NOTIFY_CALLBACKS
    entry_exit_notify =  thread_info -> txm_module_thread_entry_info_exit_notify;
    if (entry_exit_notify != TX_NULL)
        (entry_exit_notify)(thread_ptr, TX_THREAD_ENTRY);
#endif

    (thread_info -> txm_module_thread_entry_info_entry)(thread_info -> txm_module_thread_entry_info_parameter);

#ifndef TX_DISABLE_NOTIFY_CALLBACKS
    entry_exit_notify =  thread_info -> txm_module_thread_entry_info_exit_notify;
    if (entry_exit_notify != TX_NULL)
        (entry_exit_notify)(thread_ptr, TX_THREAD_EXIT);
#endif

    _txm_module_thread_system_suspend(thread_ptr);
}
