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

/* The module manager port for RV64 with Sv39.

   Memory. Every module has a window of TXM_MODULE_WINDOW_SIZE bytes in the
   module area, at which module.ld links it; virtual and physical addresses
   are equal. A window holds, from its start:

       text              RX   the preamble comes first
       rodata            R    ends with the initial values of .data
       guard page
       .data and .bss    RW
       guard page
       start/stop stack  RW
       guard page
       callback stack    RW
       unmapped up to the next window, at least one page

   The offsets are in the reserved words of the preamble. The common loader
   also allocates data and stacks from the module manager's byte pool; this
   port reduces that block to TXM_MODULE_DATA_ALIGNMENT bytes and does not
   use it.  */
#ifndef TXM_MODULE_PORT_H
#define TXM_MODULE_PORT_H

#include "txm_trap_frame.h"

/* The dispatcher keeps its parameters in ALIGN_TYPE: a ULONG has 32 bits.  */
_Static_assert(sizeof(ULONG) == 4, "ULONG");
_Static_assert(sizeof(ALIGN_TYPE) == 8, "ALIGN_TYPE");
_Static_assert(sizeof(VOID *) == 8, "pointer");

#ifndef TXM_MODULE_KERNEL_STACK_SIZE
#define TXM_MODULE_KERNEL_STACK_SIZE            4096
#endif
_Static_assert(TXM_MODULE_KERNEL_STACK_SIZE >= 4096, "TXM_MODULE_KERNEL_STACK_SIZE");

/* Module stacks have to end on a page.  */
#define TXM_MODULE_DATA_ALIGNMENT               4096

#define TXM_MODULE_MEMORY_PROTECTION_ENABLED

#define TXM_MODULE_GNU_COMPILER                 0x02000000
#define TXM_MODULE_COMPILER_MASK                0xFF000000
#define TXM_MODULE_OPTIONS_MASK                 0x000000FF
#define TXM_MODULE_MEMORY_PROTECTION            0x00000002
#define TXM_MODULE_USER_MODE                    0x00000001

/* Every module runs in user mode behind its own page table.  */
#define TXM_MODULE_MANAGER_SUPPORTED_OPTIONS    (TXM_MODULE_USER_MODE | TXM_MODULE_MEMORY_PROTECTION)
#define TXM_MODULE_MANAGER_REQUIRED_OPTIONS     (TXM_MODULE_USER_MODE | TXM_MODULE_MEMORY_PROTECTION)

#define INLINE_DECLARE

#define TXM_MODULE_MEMORY_ALIGNMENT             4096
#define TXM_MODULE_WINDOW_SIZE                  0x200000UL

/* One window, one page table root and one ASID per loaded module.  */
#ifndef TXM_MAXIMUM_MODULES
#define TXM_MAXIMUM_MODULES                     16
#endif

/* Page tables for the resident and all modules.  */
#ifndef TXM_MODULE_PAGE_TABLES
#define TXM_MODULE_PAGE_TABLES                  80
#endif

/* The reserved words of the preamble: byte offsets from the module start.  */
#define txm_module_preamble_text_size           txm_module_preamble_reserved_0
#define txm_module_preamble_data_offset         txm_module_preamble_reserved_1
#define txm_module_preamble_stack_offset        txm_module_preamble_reserved_2
#define txm_module_preamble_callback_offset     txm_module_preamble_reserved_3

#ifndef TXM_MODULE
extern ULONG    _txm_module_manager_asid_enabled;
#endif

/* Regions the resident hands to _txm_module_manager_mm_initialize(). Start and
   size are multiples of a page. Devices are not identity-mapped for the
   resident but at TXM_MODULE_DEVICE_ALIAS + address: a page that a module may
   use has PTE_U set, and an interrupt handler could not touch it there with
   SUM clear.  */
#define TXM_MODULE_REGION_TEXT                  0       /* RX, global */
#define TXM_MODULE_REGION_USER_ENTRY            1       /* U+X, global */
#define TXM_MODULE_REGION_RODATA                2       /* R, global */
#define TXM_MODULE_REGION_DATA                  3       /* RW, global */
#define TXM_MODULE_REGION_SHARED                4       /* RW, may be enabled for a module */
#define TXM_MODULE_REGION_DEVICE                5       /* RW at the alias, may be enabled for a module */
#define TXM_MODULE_REGION_MODULES               6       /* the module windows */

#define TXM_MODULE_DEVICE_ALIAS                 0x2000000000UL

typedef struct TXM_MODULE_MANAGER_REGION_STRUCT
{
    ALIGN_TYPE          txm_module_manager_region_start;
    ALIGN_TYPE          txm_module_manager_region_size;
    UINT                txm_module_manager_region_type;
} TXM_MODULE_MANAGER_REGION;

/* Attributes of txm_module_manager_external_memory_enable(). Without the write
   attribute the module can only read.  */
#define TXM_MMU_ATTRIBUTE_WRITE                 0x00000001

#define TXM_MODULE_MANAGER_ACCESS_READ          0
#define TXM_MODULE_MANAGER_ACCESS_WRITE         1

/* The most pages one pointer argument may span. This bounds the time that a
   module can make the kernel spend on one check.  */
#ifndef TXM_MODULE_MANAGER_DATA_CHECK_MAX_PAGES
#define TXM_MODULE_MANAGER_DATA_CHECK_MAX_PAGES 1024
#endif

#define TXM_MODULE_EXTERNAL_MEMORY_ENABLE_ERROR 0xF7

/* The slot is the number of the window; the ASID is the slot plus 1.  */
#define TXM_MODULE_MANAGER_PORT_EXTENSION       \
    ULONG64             txm_module_instance_satp;                       \
    UINT                txm_module_instance_slot;

typedef struct TXM_MODULE_MANAGER_MEMORY_FAULT_INFO_STRUCT
{
    TX_THREAD           *txm_module_manager_memory_fault_info_thread_ptr;
    VOID                *txm_module_manager_memory_fault_info_module_ptr;
    ULONG64             txm_module_manager_memory_fault_info_scause;
    ULONG64             txm_module_manager_memory_fault_info_sepc;
    ULONG64             txm_module_manager_memory_fault_info_stval;
    ULONG64             txm_module_manager_memory_fault_info_sp;
} TXM_MODULE_MANAGER_MEMORY_FAULT_INFO;

#define TXM_MODULE_MANAGER_FAULT_INFO           \
    TXM_MODULE_MANAGER_MEMORY_FAULT_INFO    _txm_module_manager_memory_fault_info;

#define TXM_MODULE_MANAGER_CHECK_STACK_AVAILABLE

#define TXM_MODULE_MANAGER_CHECK_CODE_ALIGNMENT(module_location, code_alignment)                    \
    if (((ALIGN_TYPE) (module_location)) & (((ALIGN_TYPE) (code_alignment)) - 1))                   \
    {                                                                                               \
        _tx_mutex_put(&_txm_module_manager_mutex);                                                  \
        return(TXM_MODULE_ALIGNMENT_ERROR);                                                         \
    }

#define TXM_MODULE_MANAGER_ALIGNMENT_ADJUST(module_preamble, code_size, code_alignment, data_size, data_alignment) \
    _txm_module_manager_alignment_adjust(module_preamble, &code_size, &code_alignment, &data_size, &data_alignment);

/* The function offsets in the preamble need no adjustment. This is the last
   step of a load that can still refuse the module and that knows where the
   code is, so the layout is checked here.  */
#define TXM_MODULE_MANAGER_CALCULATE_ADJUSTMENTS(properties, shell_function_adjust, start_function_adjust, stop_function_adjust, callback_function_adjust) \
    shell_function_adjust =     0;                                                                  \
    start_function_adjust =     0;                                                                  \
    stop_function_adjust =      0;                                                                  \
    callback_function_adjust =  0;                                                                  \
    status =  _txm_module_manager_mm_layout_check(module_instance -> txm_module_instance_code_start, module_preamble, code_size); \
    if (status != TX_SUCCESS)                                                                       \
    {                                                                                               \
        _tx_mutex_put(&_txm_module_manager_mutex);                                                  \
        return(status);                                                                             \
    }

#define TXM_MODULE_MANAGER_THREAD_SETUP(thread_ptr, module_instance)                                \
    thread_ptr -> tx_thread_module_current_user_mode =  TXM_MODULE_USER_MODE;                       \
    thread_ptr -> tx_thread_module_user_mode =          TXM_MODULE_USER_MODE;                       \
    thread_entry_info -> txm_module_thread_entry_info_kernel_call_dispatcher =  _txm_module_manager_user_mode_entry;

#define TXM_MODULE_MANAGER_MODULE_SETUP(module_instance)    _txm_module_manager_mm_register_setup(module_instance);
#define TXM_MODULE_MANAGER_MODULE_UNLOAD(module_instance)   _txm_module_manager_mm_register_clear(module_instance);

/* A range is inside a module when every page of it is a user page of the
   module's own page table and grants the access.  */
#define TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_READ(module_instance, obj_ptr, obj_size) \
    _txm_module_manager_inside_data_check(module_instance, (ALIGN_TYPE) (obj_ptr), (ALIGN_TYPE) (obj_size), TXM_MODULE_MANAGER_ACCESS_READ)
#define TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module_instance, obj_ptr, obj_size) \
    _txm_module_manager_inside_data_check(module_instance, (ALIGN_TYPE) (obj_ptr), (ALIGN_TYPE) (obj_size), TXM_MODULE_MANAGER_ACCESS_WRITE)
#define TXM_MODULE_MANAGER_CHECK_INSIDE_DATA(module_instance, obj_ptr, obj_size) \
    TXM_MODULE_MANAGER_CHECK_INSIDE_DATA_WRITE(module_instance, obj_ptr, obj_size)
#define TXM_MODULE_MANAGER_CHECK_OUTSIDE_DATA(module_instance, obj_ptr, obj_size) \
    _txm_module_manager_outside_data_check(module_instance, (ALIGN_TYPE) (obj_ptr), (ALIGN_TYPE) (obj_size))

#ifndef TX_SOURCE_CODE
#define txm_module_manager_memory_fault_notify  _txm_module_manager_memory_fault_notify
#define txm_module_manager_mm_initialize        _txm_module_manager_mm_initialize
#endif

/* _txm_module_manager_mm_initialize() has to run with interrupts disabled and
   before tx_kernel_enter(). It returns with translation on. use_asid is
   TX_FALSE to flush the TLB at every change of address space instead.

   The fault notification runs on the faulting thread with preemption disabled,
   once every other thread of the module is terminated. It may not suspend, nor
   touch the module's memory. The module still has to be stopped and unloaded
   by a resident thread.

   Interrupt handlers of the resident run on whatever page table is loaded, and
   may not touch module memory. They may use objects that keep no data in a
   module, such as semaphores; not queues.  */
#define TXM_MODULE_MANAGER_ADDITIONAL_PROTOTYPES                                                                                \
VOID  _txm_module_manager_alignment_adjust(TXM_MODULE_PREAMBLE *module_preamble, ULONG *code_size, ULONG *code_alignment, ULONG *data_size, ULONG *data_alignment);   \
VOID  _txm_module_manager_memory_fault_handler(ULONG64 cause, ULONG64 pc, ULONG64 address, ULONG64 sp);                         \
UINT  _txm_module_manager_memory_fault_notify(VOID (*notify_function)(TX_THREAD *, TXM_MODULE_INSTANCE *));                     \
UINT  _txm_module_manager_mm_initialize(const TXM_MODULE_MANAGER_REGION *regions, UINT count, UINT use_asid);                    \
UINT  _txm_module_manager_mm_layout_check(VOID *location, TXM_MODULE_PREAMBLE *preamble, ULONG code_size);                       \
VOID  _txm_module_manager_mm_register_setup(TXM_MODULE_INSTANCE *module_instance);                                              \
VOID  _txm_module_manager_mm_register_clear(TXM_MODULE_INSTANCE *module_instance);                                              \
UINT  _txm_module_manager_mm_external_map(UINT slot, ALIGN_TYPE start, ALIGN_TYPE size, UINT attributes);                        \
UINT  _txm_module_manager_mm_user_check(UINT slot, ALIGN_TYPE address, UINT write_request);                                     \
VOID  _txm_module_manager_mm_dump(VOID (*emit)(UINT root, ALIGN_TYPE address, ALIGN_TYPE physical, ALIGN_TYPE size, UINT level, ULONG64 entry)); \
UINT  _txm_module_manager_inside_data_check(TXM_MODULE_INSTANCE *module_instance, ALIGN_TYPE obj_ptr, ALIGN_TYPE obj_size, UINT write_request);  \
UINT  _txm_module_manager_outside_data_check(TXM_MODULE_INSTANCE *module_instance, ALIGN_TYPE obj_ptr, ALIGN_TYPE obj_size);

#define TXM_MODULE_MANAGER_VERSION_ID   \
CHAR                            _txm_module_manager_version_id[] =  \
                                    "Copyright (c) 2026-present Eclipse ThreadX contributors.  *  ThreadX Module RISC-V64/Sv39/GNU Version 6.5.1 *";

#endif
