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

#ifndef BOARD_VIRT_H
#define BOARD_VIRT_H

#define PLIC_BASE               0x0c000000UL
#define PLIC_NDEV               95
#define TIMEBASE_HZ             10000000UL

/* The goldfish RTC stands in for the GPIO loopback.  */
#define RTC_BASE                0x00101000UL
#define RTC_IRQ                 11

#endif
