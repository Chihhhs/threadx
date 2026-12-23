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

/* The RISC-V64 GNU port with the control block extensions that the module
   manager needs and a trap frame that also holds the user's sp, gp and tp.  */
#ifndef TXM_TX_PORT_H
#define TXM_TX_PORT_H

#include "../../../../ports/risc-v64/gnu/inc/tx_port.h"
#include "txm_trap_frame.h"

#if !defined(TX_RISCV_SMODE) || !defined(__riscv_float_abi_double) || defined(__riscv_vector)
#error "The RISC-V64 module port needs TX_RISCV_SMODE and the LP64D ABI, without the vector extension."
#endif
#ifdef TX_ENABLE_EXECUTION_CHANGE_NOTIFY
#error "The RISC-V64 module port does not support TX_ENABLE_EXECUTION_CHANGE_NOTIFY."
#endif

#undef  TX_RISCV_TRAP_FRAME_SIZE
#define TX_RISCV_TRAP_FRAME_SIZE                TXM_FRAME_SIZE

/* The assembly files use the first four.  */
#undef  TX_THREAD_EXTENSION_2
#define TX_THREAD_EXTENSION_2                   ULONG64 tx_thread_module_satp;                  \
                                                ULONG64 tx_thread_module_user_pc;               \
                                                ULONG64 tx_thread_module_user_sp;               \
                                                ULONG64 tx_thread_module_user_sstatus;          \
                                                VOID    *tx_thread_module_instance_ptr;         \
                                                VOID    *tx_thread_module_entry_info_ptr;       \
                                                ULONG   tx_thread_module_current_user_mode;     \
                                                ULONG   tx_thread_module_user_mode;             \
                                                VOID    *tx_thread_module_kernel_stack_start;   \
                                                VOID    *tx_thread_module_kernel_stack_end;     \
                                                ULONG   tx_thread_module_kernel_stack_size;     \
                                                VOID    *tx_thread_module_stack_ptr;            \
                                                VOID    *tx_thread_module_stack_start;          \
                                                VOID    *tx_thread_module_stack_end;            \
                                                ULONG   tx_thread_module_stack_size;            \
                                                VOID    *tx_thread_module_reserved;

#undef  TX_EVENT_FLAGS_GROUP_EXTENSION
#define TX_EVENT_FLAGS_GROUP_EXTENSION          VOID    *tx_event_flags_group_module_instance;  \
                                                VOID   (*tx_event_flags_group_set_module_notify)(struct TX_EVENT_FLAGS_GROUP_STRUCT *group_ptr);
#undef  TX_QUEUE_EXTENSION
#define TX_QUEUE_EXTENSION                      VOID    *tx_queue_module_instance;              \
                                                VOID   (*tx_queue_send_module_notify)(struct TX_QUEUE_STRUCT *queue_ptr);
#undef  TX_SEMAPHORE_EXTENSION
#define TX_SEMAPHORE_EXTENSION                  VOID    *tx_semaphore_module_instance;          \
                                                VOID   (*tx_semaphore_put_module_notify)(struct TX_SEMAPHORE_STRUCT *semaphore_ptr);
#undef  TX_TIMER_EXTENSION
#define TX_TIMER_EXTENSION                      VOID    *tx_timer_module_instance;              \
                                                VOID   (*tx_timer_module_expiration_function)(ULONG id);

#endif
