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

#include "board.h"

static uint64_t first_deadline;
static uint64_t tick;
volatile uint64_t hwtimer_deadline;

/* Tick k is due at first_deadline + k * TIMEBASE_HZ / ticks per second, so a
   late handler does not move the ticks after it.  */
static uint64_t deadline(uint64_t k)
{
    return first_deadline + k * TIMEBASE_HZ / TX_TIMER_TICKS_PER_SECOND;
}

void hwtimer_init(void)
{
    first_deadline = rdtime() + TIMEBASE_HZ / TX_TIMER_TICKS_PER_SECOND;
    tick = 0;
    sbi_set_timer(first_deadline);
}

void hwtimer_handler(void)
{
    hwtimer_deadline = deadline(tick);
    tick++;
    sbi_set_timer(deadline(tick));
}
