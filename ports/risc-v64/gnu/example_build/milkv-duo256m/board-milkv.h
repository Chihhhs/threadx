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

#ifndef BOARD_MILKV_H
#define BOARD_MILKV_H

/* SG2002 application core. The PLIC base is that of Linux's cv18xx.dtsi and
   still has to be checked against the DTB on the card (task C).  */
#define PLIC_BASE               0x70000000UL
#define PLIC_NDEV               101
#define TIMEBASE_HZ             25000000UL

/* The GPIO loopback is not chosen yet. build.sh writes wiring.h from
   wiring.tsv; without it the pins are unknown and this does not build.
   TX_UNWIRED is for compile and link checks only: every interrupt test of
   such an image reports FAIL.  */
#if defined(TX_UNWIRED)
#define GPIO_BASE               0UL
#define GPIO_IRQ                0
#define GPIO_OUT_BIT            0
#define GPIO_IN_BIT             0
#else
#include "wiring.h"
#endif

#endif
