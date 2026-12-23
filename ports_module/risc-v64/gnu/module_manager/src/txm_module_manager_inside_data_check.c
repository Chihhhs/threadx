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
#include "txm_module.h"

/* The first and last page of a range; TX_FALSE for one that is empty, wraps
   or spans too many pages.  */
static UINT  range_pages(ALIGN_TYPE obj_ptr, ALIGN_TYPE obj_size, ALIGN_TYPE *first, ALIGN_TYPE *last)
{
    if ((obj_size == 0) || ((obj_size - 1) > (~((ALIGN_TYPE) 0) - obj_ptr)))
        return(TX_FALSE);
    *first =  obj_ptr / TXM_MODULE_MEMORY_ALIGNMENT;
    *last =   (obj_ptr + (obj_size - 1)) / TXM_MODULE_MEMORY_ALIGNMENT;
    return(((*last - *first) < TXM_MODULE_MANAGER_DATA_CHECK_MAX_PAGES) ? TX_TRUE : TX_FALSE);
}


UINT  _txm_module_manager_inside_data_check(TXM_MODULE_INSTANCE *module_instance, ALIGN_TYPE obj_ptr, ALIGN_TYPE obj_size, UINT write_request)
{
ALIGN_TYPE  page, last;

    if ((module_instance == TX_NULL) || (range_pages(obj_ptr, obj_size, &page, &last) != TX_TRUE))
        return(TX_FALSE);
    for (; page <= last; page++)
        if (_txm_module_manager_mm_user_check(module_instance -> txm_module_instance_slot,
                                              page * TXM_MODULE_MEMORY_ALIGNMENT, write_request) != TX_TRUE)
            return(TX_FALSE);
    return(TX_TRUE);
}


UINT  _txm_module_manager_outside_data_check(TXM_MODULE_INSTANCE *module_instance, ALIGN_TYPE obj_ptr, ALIGN_TYPE obj_size)
{
ALIGN_TYPE  page, last;

    if ((module_instance == TX_NULL) || (range_pages(obj_ptr, obj_size, &page, &last) != TX_TRUE))
        return(TX_FALSE);
    for (; page <= last; page++)
        if (_txm_module_manager_mm_user_check(module_instance -> txm_module_instance_slot,
                                              page * TXM_MODULE_MEMORY_ALIGNMENT, TXM_MODULE_MANAGER_ACCESS_READ) == TX_TRUE)
            return(TX_FALSE);
    return(TX_TRUE);
}
