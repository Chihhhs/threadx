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
#include "tx_mutex.h"
#include "txm_module.h"

/* Map pages of a shared or device region into a loaded module that has not been
   started yet, as U+R, or as U+RW with TXM_MMU_ATTRIBUTE_WRITE. The start must
   be on a page; the length is rounded up.  */
UINT  _txm_module_manager_external_memory_enable(TXM_MODULE_INSTANCE *module_instance, VOID *start_address, ULONG length, UINT attributes)
{
ALIGN_TYPE  start =  (ALIGN_TYPE) start_address;
ALIGN_TYPE  size =   (((ALIGN_TYPE) length) + TXM_MODULE_MEMORY_ALIGNMENT - 1) & ~((ALIGN_TYPE) TXM_MODULE_MEMORY_ALIGNMENT - 1);
UINT        status;

    if (_txm_module_manager_ready != TX_TRUE)
        return(TX_NOT_AVAILABLE);
    if (module_instance == TX_NULL)
        return(TX_PTR_ERROR);

    _tx_mutex_get(&_txm_module_manager_mutex, TX_WAIT_FOREVER);
    if (module_instance -> txm_module_instance_id != TXM_MODULE_ID)
        status =  TX_PTR_ERROR;
    else if (module_instance -> txm_module_instance_state != TXM_MODULE_LOADED)
        status =  TX_START_ERROR;
    else if (start & (TXM_MODULE_MEMORY_ALIGNMENT - 1))
        status =  TXM_MODULE_ALIGNMENT_ERROR;
    else if ((size == 0) || (size > (~((ALIGN_TYPE) 0) - start)) || (attributes & ~((UINT) TXM_MMU_ATTRIBUTE_WRITE)))
        status =  TXM_MODULE_EXTERNAL_MEMORY_ENABLE_ERROR;
    else
        status =  _txm_module_manager_mm_external_map(module_instance -> txm_module_instance_slot, start, size, attributes);
    _tx_mutex_put(&_txm_module_manager_mutex);
    return(status);
}
