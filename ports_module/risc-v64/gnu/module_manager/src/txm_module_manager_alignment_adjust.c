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

/* Code goes on a page. Data and stacks have fixed places in the module's
   window, so nothing of the loader's data allocation is used.  */
VOID  _txm_module_manager_alignment_adjust(TXM_MODULE_PREAMBLE *module_preamble, ULONG *code_size, ULONG *code_alignment, ULONG *data_size, ULONG *data_alignment)
{
    (VOID) module_preamble;
    (VOID) code_size;
    *code_alignment =  TXM_MODULE_MEMORY_ALIGNMENT;
    *data_size =       sizeof(ALIGN_TYPE);
    *data_alignment =  sizeof(ALIGN_TYPE);
}
