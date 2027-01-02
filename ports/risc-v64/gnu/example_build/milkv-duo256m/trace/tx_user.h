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

#ifndef TX_USER_H
#define TX_USER_H

/* For the traced build alone, which has this directory on its include path: the
   frames that a thread has open, as tm-trace.c packs them. tx_thread_create()
   clears it.  */
#define TX_THREAD_USER_EXTENSION        unsigned long tm_trace_frames;

#endif
